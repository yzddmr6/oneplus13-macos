// SPDX-License-Identifier: BSD-2-Clause-Patent
// Synaptics TouchComm, protocol version 1, over SPI: message framing, the commands that bring the controller up, and touch reports.
// Protocol constants, framing, and report decoding live in tcm_v1.h, shared with boot/ram-linux/touch/s3910_touch.c.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "tcm_v1.h"

namespace touchcom {

constexpr uint8_t kMarker = TCM_MARKER, kEnd = TCM_END, kContinued = TCM_CONTINUED;
constexpr unsigned kHeaderBytes = TCM_HEADER_BYTES;
constexpr unsigned kReceiveTries = TCM_RECEIVE_TRIES, kReceiveRetryMs = TCM_RECEIVE_RETRY_MS;
constexpr uint32_t kResponseMs = TCM_RESPONSE_MS;
constexpr unsigned kNudgeUs = TCM_NUDGE_US;
constexpr unsigned kMaxObjects = TCM_MAX_OBJECTS;
constexpr uint8_t kModeApplication = TCM_MODE_APPLICATION;

enum Code : uint8_t {
  kIdle = TCM_CODE_IDLE,
  kOk = TCM_CODE_OK,
  kIdentifyReport = TCM_REPORT_IDENTIFY,
  kTouchReport = TCM_REPORT_TOUCH,
};
constexpr bool isReport(uint8_t code) { return code >= kIdentifyReport; }

enum Command : uint8_t {
  kIdentify = TCM_CMD_IDENTIFY,
  kEnableReport = TCM_CMD_ENABLE_REPORT,
  kNudge = TCM_CMD_NUDGE,
  kGetAppInfo = TCM_CMD_GET_APP_INFO,
  kSetDynamicConfig = TCM_CMD_SET_DYNAMIC_CONFIG,
  kGetReportConfig = TCM_CMD_GET_REPORT_CONFIG,
  kEnterDeepSleep = TCM_CMD_ENTER_DEEP_SLEEP,
};

constexpr uint8_t kReportRateField = TCM_DC_REPORT_RATE, kReportRate240 = TCM_REPORT_RATE_240;

constexpr uint16_t le16(const uint8_t *p) { return uint16_t(p[0] | p[1] << 8); }

struct Identity {
  uint8_t version = 0, mode = 0;
  char part[17] = {};
  uint32_t build = 0;

  bool parse(const uint8_t *p, size_t n)
  {
    tcm_identity id = {};
    if (!tcm_parse_identity(p, n, &id)) return false;
    version = id.version;
    mode = id.mode;
    memcpy(part, id.part, sizeof part);
    build = id.build;
    return true;
  }
};

struct AppInfo {
  uint16_t status = 0, maxX = 0, maxY = 0, objects = 0, rows = 0, columns = 0;

  bool parse(const uint8_t *p, size_t n)
  {
    tcm_app_info info = {};
    if (!tcm_parse_app_info(p, n, &info)) return false;
    status = info.status;
    maxX = info.max_x;
    maxY = info.max_y;
    objects = info.objects;
    rows = info.rows;
    columns = info.columns;
    return true;
  }
  bool usable() const
  {
    const tcm_app_info info = {status, maxX, maxY, objects, rows, columns};
    return tcm_app_info_usable(&info) != 0;
  }
};

enum Kind : uint8_t {
  kLift = TCM_KIND_LIFT,
  kFinger = TCM_KIND_FINGER,
  kGloved = TCM_KIND_GLOVED,
  kStylus = TCM_KIND_STYLUS,
  kEraser = TCM_KIND_ERASER,
  kSmall = TCM_KIND_SMALL,
  kPalm = TCM_KIND_PALM,
  kEdge = TCM_KIND_EDGE,
  kHover = TCM_KIND_HOVER,
};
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
    tcm_report_config cfg = {};
    length = 0;
    if (!tcm_config_load(&cfg, p, n)) return false;
    memcpy(bytes, cfg.bytes, cfg.length);
    length = cfg.length;
    return true;
  }

  // False: the report does not fit the configuration, and says nothing about the fingers.
  bool decode(const uint8_t *report, size_t n, unsigned objects, Touch &out) const
  {
    tcm_report_config cfg = {};
    tcm_touch decoded = {};
    out.count = 0;
    if (length > sizeof cfg.bytes) return false;
    memcpy(cfg.bytes, bytes, length);
    cfg.length = length;
    if (!tcm_config_decode(&cfg, report, n, objects, &decoded)) return false;
    out.count = decoded.count;
    for (unsigned i = 0; i < decoded.count; ++i) {
      out.contact[i].index = decoded.contact[i].index;
      out.contact[i].kind = decoded.contact[i].kind;
      out.contact[i].x = decoded.contact[i].x;
      out.contact[i].y = decoded.contact[i].y;
    }
    return true;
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
