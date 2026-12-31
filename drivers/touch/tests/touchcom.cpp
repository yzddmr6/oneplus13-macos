// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "TouchCom.h"
#include "S3910Hw.h"
#include "TouchNative.h"
#include <cstdio>
#include <deque>
#include <random>
#include <string>
#include <vector>

using Bytes = std::vector<uint8_t>;
using namespace touchcom;

static int failures;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

// The configuration the phone's own driver writes (oplus_touchscreen_v2 synaptics_tcm_S3910.c, normal_config_version 2) in the 128
// bytes the controller keeps: no count, so the active list ends with the report.
static Bytes stockConfig()
{
  Bytes c = {0x10, 8, 0xc6, 48, 0xc7, 192, 0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x0b, 12, 0x0c, 12, 0xcb, 32, 0x03, 0x00};
  c.resize(128);
  return c;
}
constexpr unsigned kStockHead = 8 + 48 + 192, kStockObject = 4 + 4 + 16 + 16 + 12 + 12 + 32;
static const Bytes kCountedConfig = {0x18, 8, 0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x03, 0x00};

struct Writer {
  Bytes out;
  size_t at = 0;
  void put(uint64_t v, unsigned width)
  {
    for (unsigned b = 0; b < width; ++b, ++at) {
      if (at / 8 == out.size()) out.push_back(0);
      if (b < 64 && (v >> b & 1)) out[at / 8] = uint8_t(out[at / 8] | 1u << at % 8);
    }
  }
};

static Bytes stockReport(const std::vector<Contact> &contacts)
{
  Writer w;
  w.put(0, 8);
  w.put(0x123456789abc, 48);
  w.put(0, 192);
  for (const Contact &c : contacts) {
    w.put(c.index, 4); w.put(c.kind, 4); w.put(c.x, 16); w.put(c.y, 16);
    w.put(77, 12); w.put(88, 12); w.put(0xdeadbeef, 32);
  }
  return w.out;
}
static Bytes countedReport(const std::vector<Contact> &contacts)
{
  Writer w;
  w.put(contacts.size(), 8);
  for (const Contact &c : contacts) { w.put(c.index, 4); w.put(c.kind, 4); w.put(c.x, 16); w.put(c.y, 16); }
  return w.out;
}

static ReportConfig loaded(const Bytes &bytes)
{
  ReportConfig c;
  CHECK(c.load(bytes.data(), bytes.size()));
  return c;
}
static bool same(const Touch &t, const std::vector<Contact> &want)
{
  if (t.count != want.size()) return false;
  for (unsigned i = 0; i < t.count; ++i) {
    const Contact &a = t.contact[i], &b = want[i];
    if (a.index != b.index || a.kind != b.kind || a.x != b.x || a.y != b.y) return false;
  }
  return true;
}

static void configs()
{
  ReportConfig c;
  Bytes stock = stockConfig();
  CHECK(c.load(stock.data(), stock.size()) && c.length == 23);
  for (size_t n = 0; n < 23; ++n) {
    const Bytes cut(stock.begin(), stock.begin() + long(n));
    CHECK(!c.load(cut.data(), cut.size()) && !c.length);
  }
  stock.resize(512);
  CHECK(c.load(stock.data(), stock.size()) && c.length == 23);
  Bytes longest(sizeof c.bytes - kCountedConfig.size(), 0x04);
  longest.insert(longest.end(), kCountedConfig.begin(), kCountedConfig.end());
  CHECK(c.load(longest.data(), longest.size()));
  longest.insert(longest.begin(), 0x04);
  CHECK(!c.load(longest.data(), longest.size()));
  const std::vector<Bytes> refused = {
      {0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x03, 0x00},                                     // no Y
      {0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x00},                                       // no loop
      {0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x00},                                 // loop left open
      {0x01, 0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x03, 0x00},                     // loop inside a loop
      {0x03, 0x00},                                                                       // an end without a loop
      {0x01, 0x06, 0, 0x07, 4, 0x08, 16, 0x09, 16, 0x03, 0x00},                           // no width
      {0x01, 0x06, 4, 0x07, 4, 0x08, 33, 0x09, 16, 0x03, 0x00},                           // wider than a value
      {0x01, 0x18, 8, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x03, 0x00},                  // the count inside the loop
      {0x01, 0x06, 4, 0x07, 4, 0x08, 16, 0x09, 16, 0x03, 0x01, 0x03, 0x00},               // two loops
  };
  for (const Bytes &r : refused) CHECK(!c.load(r.data(), r.size()));
}

static void reports()
{
  const ReportConfig stock = loaded(stockConfig()), counted = loaded(kCountedConfig);
  const std::vector<Contact> three = {{0, kFinger, 100, 200}, {1, kFinger, 14399, 31679}, {4, kEdge, 0, 65535}};
  std::vector<Contact> ten;
  for (uint8_t i = 0; i < 10; ++i) ten.push_back({i, kFinger, 1000u * i, 2000u * i});
  Touch t;
  for (const auto &want : {three, ten, std::vector<Contact>{}}) {
    const Bytes a = stockReport(want), b = countedReport(want);
    CHECK(stock.decode(a.data(), a.size(), 10, t) && same(t, want));
    CHECK(counted.decode(b.data(), b.size(), 10, t) && same(t, want));
  }

  // A lift is an entry of class 0, or a finger that is gone from the list; hovering is no touch.
  const Bytes lift = stockReport({{0, kLift, 100, 200}, {1, kFinger, 5, 6}, {2, kHover, 7, 8}});
  CHECK(stock.decode(lift.data(), lift.size(), 10, t) && same(t, {{1, kFinger, 5, 6}}));

  // A packet cut short says nothing about the fingers, except where the uncounted list happens to end.
  const Bytes a = stockReport(three), b = countedReport(three);
  for (size_t n = 0; n < b.size(); ++n) {
    const Bytes cut(b.begin(), b.begin() + long(n));
    CHECK(!counted.decode(cut.data(), n, 10, t));
  }
  for (size_t n = 0; n < a.size(); ++n) {
    const Bytes cut(a.begin(), a.begin() + long(n));
    const bool boundary = n * 8 >= kStockHead && (n * 8 - kStockHead) % kStockObject < 8;
    CHECK(stock.decode(cut.data(), n, 10, t) == boundary);
  }
  // A longer one is read as far as its configuration goes.
  Bytes longer = b;
  longer.resize(b.size() + 40, 0xff);
  CHECK(counted.decode(longer.data(), longer.size(), 10, t) && same(t, three));

  for (const auto &bad : {std::vector<Contact>{{3, kFinger, 1, 1}, {3, kFinger, 2, 2}}, std::vector<Contact>{{10, kFinger, 1, 1}}}) {
    const Bytes r = stockReport(bad);
    CHECK(!stock.decode(r.data(), r.size(), 10, t));
  }

  // Every object, touched or not, and padding to the next byte.
  const ReportConfig each = loaded({0x11, 3, 0x04, 0x02, 0x06, 4, 0x07, 4, 0x08, 12, 0x09, 12, 0x04, 0x03, 0x00});
  Writer w;
  w.put(5, 3); w.put(0, 5);
  for (unsigned i = 0; i < 4; ++i) { w.put(i, 4); w.put(i == 2 ? kFinger : kLift, 4); w.put(1000 + i, 12); w.put(2000 + i, 12); }
  CHECK(each.decode(w.out.data(), w.out.size(), 4, t) && same(t, {{2, kFinger, 1002, 2002}}));
}

// The controller's side of the bus.
struct Chip {
  struct Message { uint8_t code; Bytes payload; };
  std::deque<Message> queue;
  std::vector<Bytes> written;
  std::vector<std::pair<uint8_t, Message>> replies;
  bool lineDead = false, continuing = false, brokenEnd = false, brokenMarker = false;
  unsigned slept = 0, garbage = 0, reads = 0;

  void write(const uint8_t *p, size_t n)
  {
    written.emplace_back(p, p + n);
    if (n < 3) return;
    for (size_t i = 0; i < replies.size(); ++i)
      if (replies[i].first == p[0]) {
        queue.push_back(replies[i].second);
        replies.erase(replies.begin() + long(i));
        return;
      }
  }
  void read(uint8_t *out, size_t keep, size_t n)
  {
    ++reads;
    Bytes wire;
    if (garbage) {
      --garbage;
    } else if (continuing) {
      wire = {uint8_t(brokenMarker ? 0 : 0xa5), 0x03};
      const Bytes &p = queue.front().payload;
      wire.insert(wire.end(), p.begin(), p.end());
      if (brokenEnd) wire.push_back(0);
      continuing = false;
      CHECK(n == p.size() + 3);
      queue.pop_front();
    } else if (queue.empty()) {
      wire = {0xa5, 0, 0, 0};
    } else {
      const Message &m = queue.front();
      wire = {0xa5, m.code, uint8_t(m.payload.size()), uint8_t(m.payload.size() >> 8)};
      if (m.payload.empty()) queue.pop_front();
      else continuing = true;
    }
    for (size_t i = 0; i < keep; ++i) out[i] = i < wire.size() ? wire[i] : 0x5a;
  }
  bool attention(uint32_t ms) { return !lineDead && !queue.empty() ? true : (slept += ms, false); }
  void sleepMs(unsigned ms) { slept += ms; }
  void delayUs(unsigned) {}
};

static Bytes identityBytes(uint8_t mode)
{
  Bytes p = {1, mode};
  for (char c : std::string("S3910")) p.push_back(uint8_t(c));
  p.resize(24);
  p[18] = 0x78; p[19] = 0x56; p[20] = 0x34; p[21] = 0x12;
  return p;
}
// The range is what FW_S3910_SAMSUNG.img of the phone's own update has in its APP_CONFIG area.
static Bytes appBytes(uint16_t status = 0, uint16_t objects = 10)
{
  Bytes p(44);
  auto put = [&](size_t at, uint16_t v) { p[at] = uint8_t(v); p[at + 1] = uint8_t(v >> 8); };
  put(0, 2); put(2, status); put(32, 14399); put(34, 31679); put(36, objects); put(40, 17); put(42, 38);
  return p;
}
static Chip readyChip()
{
  Chip c;
  c.queue.push_back({kIdentifyReport, identityBytes(kModeApplication)});
  c.replies = {{kGetAppInfo, {kOk, appBytes()}}, {kGetReportConfig, {kOk, stockConfig()}}, {kSetDynamicConfig, {kOk, {}}},
               {kEnableReport, {kOk, {}}}};
  return c;
}
static std::string outcome(Chip &chip)
{
  Controller<Chip> c(chip);
  const char *step = c.bringUp();
  return step ? step : "";
}

static void controller()
{
  {
    Chip chip = readyChip();
    Controller<Chip> c(chip);
    CHECK(!c.bringUp());
    CHECK(std::string(c.identity.part) == "S3910" && c.identity.build == 0x12345678);
    CHECK(c.app.maxX == 14399 && c.app.maxY == 31679 && c.app.objects == 10 && c.app.rows == 17 && c.app.columns == 38);
    CHECK(c.rateReply == kOk && c.enableReply == kOk && c.config.length == 23);
    CHECK((chip.written == std::vector<Bytes>{{0x07}, {0x20, 0, 0}, {0x25, 0, 0}, {0x24, 3, 0, 0xe6, 3, 0}, {0x05, 1, 0, 0x11}}));

    // Frames as they come afterwards.
    const std::vector<Contact> two = {{0, kFinger, 1, 2}, {1, kFinger, 3, 4}};
    chip.queue.push_back({kTouchReport, stockReport(two)});
    Touch t;
    CHECK(c.next() && c.code == kTouchReport && c.config.decode(c.payload(), c.length, c.app.objects, t) && same(t, two));
    CHECK(!c.next());
    // A message that breaks its framing is dropped, and the one behind it is read in full.
    for (bool Chip::*broken : {&Chip::brokenEnd, &Chip::brokenMarker}) {
      chip.queue.push_back({kTouchReport, stockReport(two)});
      chip.*broken = true;
      CHECK(!c.next());
      chip.*broken = false;
      chip.queue.push_back({kTouchReport, stockReport({})});
      CHECK(c.next() && c.config.decode(c.payload(), c.length, c.app.objects, t) && !t.count);
    }
    for (size_t size : {size_t(1021), size_t(1022), size_t(65535)}) {
      chip.queue.push_back({0x9f, Bytes(size, 0xa5)});
      chip.queue.push_back({kTouchReport, stockReport(two)});
      CHECK(c.next() == (size == 1021));
      CHECK(c.next() && c.code == kTouchReport);
    }
  }
  {
    // No report of its own after the reset: asked for its identity instead.
    Chip chip = readyChip();
    chip.queue.clear();
    chip.replies.push_back({kIdentify, {kIdentifyReport, identityBytes(kModeApplication)}});
    CHECK(outcome(chip).empty() && chip.written[1] == (Bytes{0x02, 0, 0}));
  }
  {
    // Touch reports between a command and its reply, and a few unreadable headers.
    Chip chip = readyChip();
    chip.queue.push_back({kTouchReport, stockReport({})});
    chip.queue.push_back({kTouchReport, stockReport({})});
    CHECK(outcome(chip).empty());
    Chip noisy = readyChip();
    Controller<Chip> c(noisy);
    CHECK(!c.bringUp());
    noisy.queue.push_back({kOk, {}});
    noisy.garbage = kReceiveTries - 1;
    CHECK(c.command(kEnterDeepSleep) && c.code == kOk);
    noisy.queue.push_back({kOk, {}});
    noisy.garbage = kReceiveTries;
    CHECK(!c.command(kEnterDeepSleep));
  }
  {
    // A dead interrupt line and a silent controller fail alike, and the last header tells which it was.
    Chip chip = readyChip();
    chip.lineDead = true;
    Controller<Chip> c(chip);
    CHECK(std::string(c.bringUp()) == "application info" && chip.slept == kResponseMs && c.head[0] == kMarker && c.head[1] == kOk);
    Chip silent;
    silent.garbage = ~0u;
    Controller<Chip> d(silent);
    CHECK(std::string(d.bringUp()) == "identify" && d.head[0] == 0x5a);
  }
  {
    Chip chip = readyChip();
    chip.queue.front().payload = identityBytes(0x0b);
    CHECK(outcome(chip) == "application mode");
    for (const Bytes &app : {appBytes(1), appBytes(0, 0), appBytes(0, 17), Bytes(43)}) {
      chip = readyChip();
      chip.replies[0].second.payload = app;
      CHECK(outcome(chip) == "application info");
    }
    chip = readyChip();
    chip.replies[1].second.payload.assign(128, 0);
    CHECK(outcome(chip) == "report configuration");
    chip = readyChip();
    chip.replies[1].second.code = 0x0c;
    CHECK(outcome(chip) == "report configuration");
    // A firmware without the 240 Hz setting still reports touches.
    chip = readyChip();
    chip.replies[2].second.code = 0x0d;
    CHECK(outcome(chip).empty());
    // Reset under way: its identity comes in place of a reply.
    chip = readyChip();
    chip.replies[0].second = {kIdentifyReport, identityBytes(kModeApplication)};
    CHECK(outcome(chip) == "application info");
  }
}

static void power()
{
  struct Ops {
    std::vector<std::string> log;
    std::string refuse;
    bool did(const std::string &what) { log.push_back(what); return what != refuse; }
    bool avdd(bool on) { return did(on ? "avdd 1" : "avdd 0"); }
    bool vdd() { return did("vdd"); }
    void reset(bool high) { did(high ? "reset 1" : "reset 0"); }
    void sleepMs(unsigned ms) { did("sleep " + std::to_string(ms)); }
  };
  Ops ops;
  CHECK(!s3910::powerOn(ops));
  s3910::reset(ops);
  CHECK((ops.log == std::vector<std::string>{"avdd 0", "reset 1", "sleep 100", "avdd 1", "vdd", "sleep 200",
                                             "reset 0", "sleep 10", "reset 1", "sleep 80"}));
  for (const char *refused : {"avdd 0", "avdd 1", "vdd"}) {
    Ops failing;
    failing.refuse = refused;
    CHECK(s3910::powerOn(failing) && failing.log.back() == refused);
  }
  CHECK(s3910::driveField(s3910::kSpiPins[0].ma) == 2 && s3910::driveField(s3910::kSpiPins[1].ma) == 1 && s3910::driveField(s3910::kResetMa) == 3);
}

// From the controller's bytes to the shared touch screen's HID report.
static void screen()
{
  using namespace sm8750touch;
  const ReportConfig stock = loaded(stockConfig());
  constexpr int32_t kWidth = 14400, kHeight = 31680;
  NativeRouter router;
  NativeOut out;
  auto deliver = [&](const std::vector<Contact> &contacts) {
    const Bytes r = stockReport(contacts);
    Touch t;
    CHECK(stock.decode(r.data(), r.size(), 10, t));
    NativeContact n[kMaxObjects];
    for (unsigned i = 0; i < t.count; ++i)
      n[i] = {t.contact[i].index, t.contact[i].kind == kPalm, int32_t(t.contact[i].x), int32_t(t.contact[i].y)};
    nativeUpdate(router, n, t.count, kWidth, kHeight, out);
  };
  auto slot = [&](unsigned report, unsigned s) { return Bytes(out.report[report] + 1 + 6 * s, out.report[report] + 7 + 6 * s); };

  CHECK(kScreenPhysW == 710 && kScreenPhysH == 1580);
  deliver({{0, kFinger, 0, 0}, {5, kFinger, 14399, 31679}});
  CHECK(out.count == 1 && out.report[0][0] == 1);
  CHECK((slot(0, 0) == Bytes{7, 1, 0, 0, 0, 0}) && (slot(0, 1) == Bytes{7, 2, 0xff, 0x7f, 0xff, 0x7f}) && slot(0, 2) == Bytes(6));
  // The first finger lifts, the other goes on in its slot; then none is left.
  deliver({{5, kFinger, 0, 31679}});
  CHECK((slot(0, 0) == Bytes{4, 1, 0, 0, 0, 0}) && (slot(0, 1) == Bytes{7, 2, 0, 0, 0xff, 0x7f}));
  deliver({});
  CHECK(out.count == 1 && (slot(0, 1) == Bytes{4, 2, 0, 0, 0xff, 0x7f}) && nativeIdle(router));
  deliver({});
  CHECK(!out.count);
  // A finger that turns into a palm is cancelled, not lifted.
  deliver({{2, kFinger, 100, 100}});
  deliver({{2, kPalm, 100, 100}});
  CHECK(out.count == 2 && out.report[0][1] == 0xf && out.report[1][1] == 4 && router.palms == 1);
  deliver({});
  CHECK(nativeIdle(router));
}

static void noise()
{
  std::mt19937 rng(3910);
  const uint8_t codes[] = {0, 1, 2, 3, 4, 6, 7, 8, 9, 0x0b, 0x10, 0x18, 0xcb};
  unsigned accepted = 0, decoded = 0;
  for (unsigned round = 0; round < 200000; ++round) {
    // Half of them start from a good configuration, or almost none would load.
    Bytes c = round & 1 ? kCountedConfig : Bytes(rng() % 40);
    for (size_t i = 0; i < c.size(); ++i)
      if (!(round & 1) || rng() % 12 == 0) c[i] = rng() % 3 ? codes[rng() % sizeof codes] : uint8_t(rng());
    ReportConfig config;
    if (!config.load(c.data(), c.size())) continue;
    ++accepted;
    Bytes r(rng() % 80);
    for (uint8_t &b : r) b = uint8_t(rng() % 4 ? rng() % 12 : rng());
    Touch t;
    decoded += config.decode(r.data(), r.size(), 1 + rng() % kMaxObjects, t);
    CHECK(t.count <= kMaxObjects);
  }
  CHECK(accepted > 1000 && decoded > 100);
}

int main()
{
  configs();
  reports();
  controller();
  power();
  screen();
  noise();
  if (failures) return 1;
  std::puts("touch: all passed");
}
