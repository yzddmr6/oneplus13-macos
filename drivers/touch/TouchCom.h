// SPDX-License-Identifier: BSD-2-Clause-Patent
// Synaptics TouchComm, protocol version 1, over SPI: message framing, the commands that bring the controller up, and touch reports.
// Written from the vendor driver's behaviour: synaptics_hbp/tcm in OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750 at
// d50b305f7da9 (core_v1.c, func_base.c, func_touch.c), called "vendor" below.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace touchcom {

constexpr uint8_t kMarker = 0xa5, kEnd = 0x5a, kContinued = 0x03;
constexpr unsigned kHeaderBytes = 4;
constexpr unsigned kReceiveTries = 10, kReceiveRetryMs = 5;   // vendor: syna_tcm_v1_read
constexpr uint32_t kResponseMs = 3000;                        // vendor: CMD_RESPONSE_TIMEOUT_MS
constexpr unsigned kNudgeUs = 100;                            // wuxianlin/hakios_devices_dodge a13be6fe2f, read on the phone
constexpr unsigned kMaxObjects = 16;
constexpr uint8_t kModeApplication = 0x01;

enum Code : uint8_t { kIdle = 0x00, kOk = 0x01, kIdentifyReport = 0x10, kTouchReport = 0x11 };
constexpr bool isReport(uint8_t code) { return code >= kIdentifyReport; }

enum Command : uint8_t {
  kIdentify = 0x02,
  kEnableReport = 0x05,
  kNudge = 0x07,               // vendor: the byte syna_tcm_detect_device sends before the first read
  kGetAppInfo = 0x20,
  kSetDynamicConfig = 0x24,
  kGetReportConfig = 0x25,
  kEnterDeepSleep = 0x2c,
};

// The phone's S3910 driver (oplus_touchscreen_v2/Synaptics/Syna_tcm_S3910): DC_SET_REPORT_FRE, 3 = 240 Hz, which the phone's own device
// tree picks for 90 and 120 Hz (dodge-oplus-tp-23821.dtsi fps_report_rate).
constexpr uint8_t kReportRateField = 0xe6, kReportRate240 = 3;

constexpr uint16_t le16(const uint8_t *p) { return uint16_t(p[0] | p[1] << 8); }

struct Identity {
  uint8_t version = 0, mode = 0;
  char part[17] = {};
  uint32_t build = 0;

  bool parse(const uint8_t *p, size_t n)
  {
    if (n < 24) return false;
    version = p[0];
    mode = p[1];
    for (unsigned i = 0; i < 16; ++i) part[i] = p[2 + i] >= 0x20 && p[2 + i] < 0x7f ? char(p[2 + i]) : 0;
    part[16] = 0;
    build = uint32_t(le16(p + 18)) | uint32_t(le16(p + 20)) << 16;
    return true;
  }
};

struct AppInfo {
  uint16_t status = 0, maxX = 0, maxY = 0, objects = 0, rows = 0, columns = 0;

  bool parse(const uint8_t *p, size_t n)
  {
    if (n < 44) return false;
    status = le16(p + 2);
    maxX = le16(p + 32);
    maxY = le16(p + 34);
    objects = le16(p + 36);
    rows = le16(p + 40);
    columns = le16(p + 42);
    return true;
  }
  bool usable() const { return !status && maxX && maxY && objects && objects <= kMaxObjects; }
};

enum Kind : uint8_t { kLift = 0, kFinger = 1, kGloved = 2, kStylus = 3, kEraser = 4, kSmall = 5, kPalm = 6, kEdge = 8, kHover = 9 };
constexpr bool touches(uint8_t kind) { return (kind >= kFinger && kind <= kPalm) || kind == kEdge; }

struct Contact {
  uint8_t index, kind;
  uint32_t x, y;               // the controller's units, 0..maxX and 0..maxY; the panel's own axes, portrait
};
struct Touch {
  unsigned count = 0;
  Contact contact[kMaxObjects];
};

// The report configuration is the controller's description of its touch reports: one byte a field code, then for most codes one byte
// with the field's width in bits. Fields follow each other least significant bit first.
class ReportConfig {
public:
  uint8_t bytes[256];
  uint16_t length = 0;

  // Takes a configuration only if every report made from it can be read: it ends, and its one loop has all that a contact needs.
  bool load(const uint8_t *p, size_t n)
  {
    length = 0;
    unsigned loops = 0, seen = 0;
    bool inLoop = false;
    for (size_t i = 0; i < n;) {
      const uint8_t code = p[i++];
      if (code == kConfigEnd) {
        if (inLoop || loops != 1 || seen != 0xf || i > sizeof bytes) return false;
        memcpy(bytes, p, i);
        length = uint16_t(i);
        return true;
      }
      if (code == kEachActive || code == kEachObject) {
        if (inLoop) return false;
        inLoop = true;
        ++loops;
        continue;
      }
      if (code == kEachEnd) {
        if (!inLoop) return false;
        inLoop = false;
        continue;
      }
      if (code == kPad) continue;
      if (i == n) return false;
      const uint8_t width = p[i++];
      const bool value = width >= 1 && width <= 32;
      if (code == kActiveCount && (inLoop || loops || !value)) return false;
      if (code >= kIndex && code <= kY) {
        if (!inLoop || !value) return false;
        seen |= 1u << (code - kIndex);
      }
    }
    return false;
  }

  // False: the report does not fit the configuration, and says nothing about the fingers.
  bool decode(const uint8_t *report, size_t n, unsigned objects, Touch &out) const
  {
    out.count = 0;
    const size_t end = n * 8;
    size_t at = 0;
    uint32_t left = 0, used = 0;
    unsigned loop = 0;
    bool counted = false, uncountedLoop = false;
    uint32_t active = 0;
    Contact now = {};
    for (unsigned i = 0; i < length;) {
      const uint8_t code = bytes[i++];
      switch (code) {
      case kConfigEnd: return true;
      case kEachActive:
      case kEachObject:
        uncountedLoop = code == kEachActive && !counted;
        left = code == kEachObject ? objects : active;
        // Without a count the list runs to the end of the report; less than a byte is its padding.
        if (uncountedLoop) left = end - at >= 8;
        if (!left) return true;
        loop = i;
        now = {};
        continue;
      case kEachEnd:
        if (touches(now.kind)) {
          if (now.index >= objects || (used & 1u << now.index)) return false;
          used |= 1u << now.index;
          out.contact[out.count++] = now;
        }
        if (uncountedLoop ? end - at < 8 : !--left) return true;
        now = {};
        i = loop;
        continue;
      case kPad: at = (at + 7) & ~size_t(7); continue;
      default: break;
      }
      const uint8_t width = bytes[i++];
      if (width > end - at) return false;
      const uint32_t value = width <= 32 ? bits(report, at, width) : 0;
      at += width;
      switch (code) {
      case kActiveCount: counted = true; active = value; break;
      case kIndex:
        if (value >= objects) return false;
        now.index = uint8_t(value);
        break;
      case kClass: now.kind = value <= 0xff ? uint8_t(value) : uint8_t(kLift); break;
      case kX: now.x = value; break;
      case kY: now.y = value; break;
      default: break;
      }
    }
    return false;
  }

private:
  enum : uint8_t {
    kConfigEnd = 0x00, kEachActive = 0x01, kEachObject = 0x02, kEachEnd = 0x03, kPad = 0x04,
    kIndex = 0x06, kClass = 0x07, kX = 0x08, kY = 0x09, kActiveCount = 0x18,
  };
  static uint32_t bits(const uint8_t *p, size_t at, unsigned width)
  {
    uint32_t v = 0;
    for (unsigned b = 0; b < width; ++b, ++at) v |= uint32_t(p[at >> 3] >> (at & 7) & 1) << b;
    return v;
  }
};

// Bus: write(bytes, n) and read(bytes, keep, n) are one chip select each, read clocks n bytes and stores the first `keep`;
// attention(ms) sleeps until the controller holds its interrupt line low, false after ms; sleepMs, delayUs.
template <class Bus>
class Controller {
public:
  Identity identity;
  AppInfo app;
  ReportConfig config;
  uint8_t head[kHeaderBytes] = {};       // as last read: tells a silent bus (00 or ff) from a talking controller
  uint8_t rateReply = 0, enableReply = 0;
  // The last whole message.
  uint8_t code = kIdle;
  uint16_t length = 0;

  explicit Controller(Bus &bus) : bus_(bus) {}
  const uint8_t *payload() const { return frame_ + 2; }
  bool idle() const { return head[0] == kMarker && head[1] == kIdle; }   // the last read found nothing to say

  // One message. False: none was there, or it was not framed as one.
  bool next()
  {
    bus_.read(head, sizeof head, sizeof head);
    if (head[0] != kMarker) return false;
    const uint16_t n = le16(head + 2);
    if (!n && head[1] == kIdle) return false;
    if (n) {
      // The rest comes behind a header of its own. What does not fit is clocked out all the same, or the next message starts inside it.
      const size_t all = size_t(n) + 3, keep = all < sizeof frame_ ? all : sizeof frame_;
      bus_.read(frame_, keep, all);
      if (keep != all || frame_[0] != kMarker || frame_[1] != kContinued || frame_[all - 1] != kEnd) return false;
    }
    code = head[1];
    length = n;
    return true;
  }

  // After power-on and reset. Null: touch reports are on; else the step that failed.
  const char *bringUp()
  {
    identity = {};
    app = {};
    config.length = 0;
    rateReply = enableReply = 0;
    if (!identify()) return "identify";
    if (identity.mode != kModeApplication) return "application mode";
    if (!command(kGetAppInfo) || code != kOk || !app.parse(payload(), length) || !app.usable()) return "application info";
    if (!command(kGetReportConfig) || code != kOk || !config.load(payload(), length)) return "report configuration";
    const uint8_t rate[] = {kReportRateField, kReportRate240, 0};
    if (!command(kSetDynamicConfig, rate, sizeof rate)) return "report rate";
    rateReply = code;
    const uint8_t touch[] = {kTouchReport};
    if (!command(kEnableReport, touch, sizeof touch)) return "touch reports";
    enableReply = code;
    return nullptr;
  }

  // Sends a command and waits for its reply; `code` and payload() are then the reply's.
  bool command(uint8_t cmd, const uint8_t *data = nullptr, uint8_t n = 0)
  {
    uint8_t out[3 + 8] = {cmd, n, 0};
    if (n > sizeof out - 3) return false;
    if (n) memcpy(out + 3, data, n);
    bus_.write(out, 3u + n);
    // Touch reports may already be on their way.
    for (unsigned messages = 0; messages < 64; ++messages) {
      if (!bus_.attention(kResponseMs)) {
        next();                // a reply in `head` now means the interrupt line is what does not work
        return false;
      }
      if (!receive()) return false;
      if (!isReport(code)) return true;
      if (code == kIdentifyReport) return cmd == kIdentify;
    }
    return false;
  }

private:
  bool receive()
  {
    for (unsigned tries = kReceiveTries; !next();) {
      if (!--tries) return false;
      bus_.sleepMs(kReceiveRetryMs);
    }
    return true;
  }

  bool identify()
  {
    const uint8_t nudge = kNudge;
    bus_.write(&nudge, 1);
    bus_.delayUs(kNudgeUs);
    if (!(next() && code == kIdentifyReport) && !command(kIdentify)) return false;
    return identity.parse(payload(), length);
  }

  Bus &bus_;
  uint8_t frame_[1024];
};

}  // namespace touchcom
