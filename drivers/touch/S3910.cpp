// SPDX-License-Identifier: BSD-2-Clause-Patent
// The OnePlus 13's touch screen: a Synaptics S3910 on bit-banged SPI, woken by its interrupt line, published as a HID touch screen.
// The bus, the screen and the wake machine are the tablet's (yzddmr6/onepluspad-2pro-macos drivers/common/touch). The sleep handling is
// derived from ErhaiTouch, copyright 2026 Leo Zhang and macOS-DroidVM contributors, by way of its drivers/board/erhai/touch/Nt36536.cpp.
#include <IOKit/IOLib.h>
#include <IOKit/IOLocks.h>
#include <IOKit/IOMessage.h>
#include <IOKit/pwr_mgt/RootDomain.h>
#include <kern/clock.h>
#include <kern/thread.h>
#include <sys/errno.h>
#include <sys/sysctl.h>
#include <Sm8750BoardServices.h>
#include <Sm8750DisplayFollow.h>
#include <Sm8750SpmiObserver.h>
#include <Sm8750TlmmIrq.h>
#include "../common/Ldo.h"
#include "S3910Hw.h"
#include "TouchCom.h"
#include "TouchScreen.h"
#include "TouchSpi.h"
#include "TouchWake.h"

using namespace sm8750touch;
using sm8750irq::dsb;
using sm8750irq::mapDevice;
using sm8750irq::nowMs;
using sm8750irq::rd32;
using sm8750irq::wr32;

extern "C" {
void sm8750_cpu_input_boost(void);
void sm8750_gpu_input_boost(void);
}

namespace {

// One register block of a PMIC, over the SPMI arbiter's observer (reads) and owner (writes) channels.
struct PmicBlock {
  uintptr_t core = 0, cnfg = 0, obsv = 0, channel = 0;
  sm8750spmi::Apid apid;

  static uint32_t read32(void *self, sm8750spmi::Window w, uint32_t offset)
  {
    return rd32(static_cast<PmicBlock *>(self)->base(w) + offset);
  }
  static void write32(void *self, sm8750spmi::Window w, uint32_t offset, uint32_t v)
  {
    wr32(static_cast<PmicBlock *>(self)->base(w) + offset, v);
  }
  static void delay(void *, unsigned us) { IODelay(us); }
  uintptr_t base(sm8750spmi::Window w) const
  {
    return w == sm8750spmi::Window::core ? core : w == sm8750spmi::Window::cnfg ? cnfg : obsv;
  }
  sm8750spmi::Io io() { return {this, read32, write32, delay}; }

  bool open(uint16_t ppid)
  {
    using namespace sm8750spmi;
    if (channel) return true;
    if (!core) core = mapDevice(kSpmiCore, kSpmiCoreBytes);
    if (!cnfg) cnfg = mapDevice(kSpmiCnfg, kSpmiCnfgBytes);
    if (!obsv) obsv = mapDevice(kSpmiObsv, kSpmiObsvBytes);
    if (!core || !cnfg || !obsv) return false;
    const Arbiter arbiter = spmiArbiter(io());
    if (!arbiter.v7) return false;
    apid = spmiFindApid(io(), arbiter, ppid);
    // Owner 0 is the application processor.
    if (apid.apid < 0 || apid.owner) return false;
    channel = mapDevice(0x0c500000 + 0x1000ull * uint32_t(apid.apid), 0x20);
    return channel != 0;
  }
  bool read(uint8_t reg, uint8_t *out, unsigned n)
  {
    return sm8750spmi::spmiRead(io(), apid.apid, reg, out, n) == sm8750spmi::ReadResult::ok;
  }
  bool write(uint8_t reg, uint8_t value)
  {
    const uintptr_t c = channel;
    return sm8750spmi::write([c](uint32_t off) { return rd32(c + off); },
                             [c](uint32_t off, uint32_t v) {
                               wr32(c + off, v);
                               if (off == sm8750spmi::kCmd) dsb();
                             },
                             [](unsigned us) { IODelay(us); }, reg, &value, 1) == sm8750spmi::Result::ok;
  }
};

// The controller's wiring: TouchCom.h's bus and S3910Hw.h's supplies.
struct Board {
  SpiBus spi;
  Pin resetPin{}, attentionPin{};
  sm8750tlmm::Pin irq{};
  PmicBlock avddPad;
  uint8_t padFound[7] = {}, padNow[7] = {};   // registers 0x40..0x46 before this driver and after its last write
  bool padRead = false, mapped = false;
  Ldo supply;

  bool open(char *why, size_t size)
  {
    bool open = resetPin.open(s3910::kReset) && attentionPin.open(s3910::kAttention);
    for (unsigned i = 0; open && i < 4; ++i) open = spi.open(i, s3910::kSpiPins[i].gpio);
    if (!open) {
      snprintf(why, size, "the pins do not map");
      return false;
    }
    spi.setRate(s3910::kSpiMaxHz);
    // Levels first, then the drivers: no edge on the bus while the pins change over.
    spi.pin[TOUCH_SPI_CS].set(true);
    spi.pin[TOUCH_SPI_CLK].set(false);
    spi.pin[TOUCH_SPI_MOSI].set(true);
    resetPin.set(true);
    for (unsigned i = 0; i < 4; ++i) spi.pin[i].configure(s3910::driveField(s3910::kSpiPins[i].ma), i != TOUCH_SPI_MISO);
    resetPin.configure(s3910::driveField(s3910::kResetMa), true);
    attentionPin.configure(s3910::driveField(s3910::kAttentionMa), false);
    dsb();
    mapped = true;
    return irq.open("DodgeTouch", s3910::kAttention, uintptr_t(attentionPin.regs), sm8750irq::tlmm::Trigger::levelLow, why, size);
  }
  void close()
  {
    if (irq.ok) {
      irq.mask();
      __atomic_store_n(&irq.s->gpio1[irq.slot], 0u, __ATOMIC_RELEASE);
      __atomic_fetch_and(&irq.s->claimed, ~(1u << irq.slot), __ATOMIC_RELEASE);
      irq.ok = false;
    }
    Pin *const pins[] = {&spi.pin[0], &spi.pin[1], &spi.pin[2], &spi.pin[3], &resetPin, &attentionPin};
    for (Pin *pin : pins) {
      if (mapped) pin->restore();
      OSSafeReleaseNULL(pin->map);
    }
    mapped = false;
  }

  void write(const uint8_t *bytes, size_t n)
  {
    int high = 1;
    touch_spi_set(&spi, TOUCH_SPI_MOSI, high);
    touch_spi_begin(&spi);
    for (size_t i = 0; i < n; ++i) touch_spi_write_byte(&spi, bytes[i], &high, 0);
    finish();
  }
  void read(uint8_t *bytes, size_t keep, size_t n)
  {
    touch_spi_set(&spi, TOUCH_SPI_MOSI, 1);
    touch_spi_begin(&spi);
    for (size_t i = 0; i < n; ++i) {
      const uint8_t v = touch_spi_read_byte(&spi);
      if (i < keep) bytes[i] = v;
    }
    finish();
  }
  // Longer than the bus's own times around the select line.
  void finish()
  {
    dsb();
    IODelay(s3910::kSelectHoldUs);
    touch_spi_end(&spi);
    IODelay(s3910::kSelectIdleUs);
  }

  bool called() const { return !attentionPin.high(); }
  // The line may have latched a status that is over; clearing it costs nothing, a line still low sets it again.
  void listen()
  {
    irq.clear();
    irq.arm();
  }
  bool attention(uint32_t ms)
  {
    const uint64_t end = nowMs() + ms;
    for (;;) {
      const uint32_t seen = irq.gen();
      listen();
      const bool low = called();
      const uint64_t now = nowMs();
      if (low || now >= end || !irq.wait(seen, uint32_t(end - now))) {
        irq.mask();
        return low;
      }
    }
  }
  void sleepMs(unsigned ms) const { IOSleep(ms); }
  void delayUs(unsigned us) const { IODelay(us); }

  void reset(bool high) { resetPin.set(high); }
  bool avdd(bool on)
  {
    if (!avddPad.open(s3910::kAvddPpid)) return false;
    if (!padRead) {
      uint8_t type = 0;
      if (!avddPad.read(s3910::kPmicType, &type, 1) || type != s3910::kPmicTypeGpio ||
          !avddPad.read(s3910::kPmicPad, padFound, sizeof padFound))
        return false;
      padRead = true;
    }
    for (const s3910::PmicWrite &w : s3910::kAvddPad)
      if (!avddPad.write(w.reg, w.value)) return false;
    return avddPad.write(s3910::kPmicOutput, on ? s3910::kPmicBit : 0) && avddPad.write(s3910::kPmicEnable, s3910::kPmicBit) &&
           avddPad.read(s3910::kPmicPad, padNow, sizeof padNow);
  }
  bool vdd() { return supply.on(s3910::kVddResource, s3910::kVddMv, Ldo::kHighPower); }
};

// Appends to a status line.
struct Line {
  char *out;
  size_t size, used = 0;
  __attribute__((format(printf, 2, 3))) void add(const char *format, ...)
  {
    if (used >= size) return;
    va_list args;
    va_start(args, format);
    used += size_t(vsnprintf(out + used, size - used, format, args));
    va_end(args);
  }
  void hex(const char *name, const uint8_t *bytes, size_t n)
  {
    add(" %s=", name);
    for (size_t i = 0; i < n; ++i) add("%02x", bytes[i]);
  }
};

}  // namespace

class DodgeTouch : public IOService {
  OSDeclareDefaultStructors(DodgeTouch)
public:
  bool start(IOService *provider) override;
  void stop(IOService *provider) override;
  void status(char *out, size_t size) const;

private:
  Board board{};
  touchcom::Controller<Board> chip{board};
  TouchWakeMachine wake{};
  bool powered = false, up = false;
  const char *step = "not started";
  uint32_t reports = 0, malformed = 0, badFrames = 0, idleReads = 0, badInRow = 0, readMaxUs = 0;
  uint32_t rawMaxX = 0, rawMaxY = 0;     // the largest coordinates seen, to hold against the range the controller states

  TouchScreen screen{"DodgeTouch", "S3910 Touch Screen", "DodgeTouchScreen"};
  void *pendingSleep = nullptr;          // under the screen's lock

  sm8750display::Follow display{};
  IONotifier *sleepNotifier = nullptr;
  uint32_t displayDark = 0, systemAsleep = 0, stopping = 0, running = 0;

  static void worker(void *context, wait_result_t);
  static void displayPower(void *context, int state);
  static void displayPublished(void *context, IOService *service);
  static bool servicePublished(void *target, void *, IOService *service, IONotifier *);
  static IOReturn sleepWake(void *target, void *, UInt32 type, IOService *, void *argument, vm_size_t);
  void kick() { sm8750irq::kick(&board.irq.s->gen[board.irq.slot]); }
  uint32_t serve();
  bool bringUp();
  bool readFrame();
  void ackSleep();
  void release();
};
OSDefineMetaClassAndStructors(DodgeTouch, IOService)

namespace {
DodgeTouch *gTouch;
struct sysctl_oid gStatusOid;

int statusSysctl(struct sysctl_oid *, void *, int, struct sysctl_req *req)
{
  DodgeTouch *touch = __atomic_load_n(&gTouch, __ATOMIC_ACQUIRE);
  if (!touch) return ENOENT;
  char line[1024];
  touch->status(line, sizeof line);
  return SYSCTL_OUT(req, line, strlen(line) + 1);
}

void publishStatus(DodgeTouch *touch)
{
  __atomic_store_n(&gTouch, touch, __ATOMIC_RELEASE);
  gStatusOid = {};
  gStatusOid.oid_parent = &sysctl__machdep_children;
  gStatusOid.oid_number = OID_AUTO;
  gStatusOid.oid_kind = int(CTLTYPE_STRING | CTLFLAG_RD | CTLFLAG_LOCKED | CTLFLAG_OID2);
  gStatusOid.oid_name = "dodge_touch";
  gStatusOid.oid_handler = statusSysctl;
  gStatusOid.oid_fmt = "A";
  gStatusOid.oid_descr = "Touch controller status";
  gStatusOid.oid_version = SYSCTL_OID_VERSION;
  sysctl_register_oid(&gStatusOid);
}
}  // namespace

void DodgeTouch::status(char *out, size_t size) const
{
  const auto &app = chip.app;
  Line line{out, size};
  line.add("step=%s chip=%s build=%u mode=%u line=%u", step ? step : "up", chip.identity.part, chip.identity.build, chip.identity.mode,
           board.attentionPin.high());
  line.hex("head", chip.head, sizeof chip.head);
  line.add(" app=%u max=%ux%u objects=%u electrodes=%ux%u rate=%#x enable=%#x", app.status, app.maxX, app.maxY, app.objects, app.rows,
           app.columns, chip.rateReply, chip.enableReply);
  line.hex("config", chip.config.bytes, chip.config.length < 64 ? chip.config.length : 64);
  line.hex("avdd_found", board.padFound, sizeof board.padFound);
  line.hex("avdd", board.padNow, sizeof board.padNow);
  line.add(" avdd_apid=%d/%u vdd=%#x/%d irq=%u foreign=%u gen=%u", board.avddPad.apid.apid, board.avddPad.apid.owner, board.supply.address,
           board.supply.result, board.irq.live(), board.irq.ok ? board.irq.s->foreign : 0, board.irq.gen());
  line.add(" reports=%u malformed=%u bad=%u idle=%u read_max_us=%u raw_max=%ux%u", reports, malformed, badFrames, idleReads, readMaxUs,
           rawMaxX, rawMaxY);
  line.add(" screen=%u uuid=%s uuid_on_service=%d event_driver=%s integrated=%d collection=%d usage=%#x/%#x", screen.device != nullptr,
           screen.uuid.uuid[0] ? screen.uuid.uuid : "none", screen.uuidOnService, screen.eventDriver, screen.displayIntegrated,
           screen.collection, screen.usagePage, screen.usage);
  line.add(" sent=%u errors=%u dropped=%u downs=%u ups=%u palms=%u fingers=%u", screen.sent, screen.errors, screen.dropped,
           screen.router.downs, screen.router.ups, screen.router.palms, screen.router.maxFingers);
  line.add(" asleep=%u wakes=%u bringups=%u failures=%u", wake.asleep(), wake.wakes, wake.reloads, wake.reloadFailures);
}

bool DodgeTouch::bringUp()
{
  const char *failed = powered ? nullptr : s3910::powerOn(board);
  if (!failed) {
    s3910::reset(board);
    failed = chip.bringUp();
  }
  up = powered = !failed;
  badInRow = 0;
  if (failed != step) {
    step = failed;
    char line[1024];
    status(line, sizeof line);
    IOLog("DodgeTouch: %s\n", line);
  }
  return up;
}

// False: the controller needs a reset.
bool DodgeTouch::readFrame()
{
  const uint64_t before = mach_absolute_time();
  const bool whole = chip.next();
  if (!whole) {
    ++(chip.idle() ? idleReads : badFrames);
    if (++badInRow < touchcom::kReceiveTries) return true;
    screen.cancel();
    return false;
  }
  badInRow = 0;
  if (chip.code == touchcom::kIdentifyReport) {   // it has reset itself, and reports nothing until it is set up again
    screen.cancel();
    return false;
  }
  if (chip.code != touchcom::kTouchReport) return true;
  uint64_t ns = 0;
  absolutetime_to_nanoseconds(mach_absolute_time() - before, &ns);
  const uint32_t us = uint32_t(ns / 1000);
  if (us > readMaxUs) readMaxUs = us;
  ++reports;

  touchcom::Touch touch;
  if (!chip.config.decode(chip.payload(), chip.length, chip.app.objects, touch)) {
    ++malformed;
    return true;
  }
  if (touch.count) {
    sm8750_cpu_input_boost();
    sm8750_gpu_input_boost();
  }
  NativeContact contacts[touchcom::kMaxObjects];
  for (unsigned i = 0; i < touch.count; ++i) {
    const touchcom::Contact &c = touch.contact[i];
    contacts[i] = {c.index, c.kind == touchcom::kPalm, int32_t(c.x), int32_t(c.y)};
    if (c.x > rawMaxX) rawMaxX = c.x;
    if (c.y > rawMaxY) rawMaxY = c.y;
  }
  // The controller's own range, not the panel's pixels: HID scales either way, and this keeps its full resolution.
  screen.update(contacts, touch.count, chip.app.maxX + 1, chip.app.maxY + 1);
  return true;
}

uint32_t DodgeTouch::serve()
{
  screen.sync(this);
  struct Ops {
    DodgeTouch &t;
    void onSleep()
    {
      if (t.up) {
        t.screen.cancel();
        t.chip.command(touchcom::kEnterDeepSleep);
        t.up = false;
      }
      t.board.irq.mask();
      t.ackSleep();
    }
    void syncPen() {}
    bool checkFirmwareAlive() { return false; }
    bool reloadFirmware() { return t.bringUp(); }
    // A level interrupt: the line itself says whether a message waits.
    bool irqLatched() { return t.board.called(); }
    void maskAndClearIrq() { t.board.irq.mask(); }
    void armIrq() { t.board.listen(); }
    bool readFrame() { return t.readFrame(); }
  } ops{*this};
  const bool sleep = __atomic_load_n(&displayDark, __ATOMIC_ACQUIRE) || __atomic_load_n(&systemAsleep, __ATOMIC_ACQUIRE);
  return wake.step(ops, sleep, board.irq.live());
}

// The shared interrupt handler masks the pin and wakes this thread, which alone talks to the controller.
void DodgeTouch::worker(void *context, wait_result_t)
{
  auto *self = static_cast<DodgeTouch *>(context);
  while (!__atomic_load_n(&self->stopping, __ATOMIC_ACQUIRE)) {
    const uint32_t seen = self->board.irq.gen();
    const uint32_t ms = self->serve();
    self->board.irq.wait(seen, ms);
  }
  self->screen.cancel();
  self->ackSleep();
  __atomic_store_n(&self->running, 0u, __ATOMIC_RELEASE);
  thread_terminate(current_thread());
}

bool DodgeTouch::servicePublished(void *target, void *, IOService *service, IONotifier *)
{
  static_cast<DodgeTouch *>(target)->screen.adopt(service);
  return true;
}

void DodgeTouch::displayPower(void *context, int state)
{
  auto *self = static_cast<DodgeTouch *>(context);
  const uint32_t dark = state == sm8750display::kOff;
  if (__atomic_exchange_n(&self->displayDark, dark, __ATOMIC_ACQ_REL) != dark) self->kick();
}

void DodgeTouch::displayPublished(void *context, IOService *service)
{
  auto *self = static_cast<DodgeTouch *>(context);
  if (self->screen.displayed(service)) self->kick();
}

IOReturn DodgeTouch::sleepWake(void *target, void *, UInt32 type, IOService *, void *argument, vm_size_t)
{
  auto *self = static_cast<DodgeTouch *>(target);
  auto *note = static_cast<IOPowerStateChangeNotification *>(argument);
  if (type == kIOMessageSystemWillSleep) {
    IOLockLock(self->screen.lock);
    self->pendingSleep = note->powerRef;
    IOLockUnlock(self->screen.lock);
    note->returnValue = 5000000;           // us; the worker acknowledges once the controller sleeps
    __atomic_store_n(&self->systemAsleep, 1u, __ATOMIC_RELEASE);
  } else if (type == kIOMessageSystemWillNotSleep || type == kIOMessageSystemHasPoweredOn) {
    __atomic_store_n(&self->systemAsleep, 0u, __ATOMIC_RELEASE);
  } else {
    return kIOReturnSuccess;
  }
  self->kick();
  return kIOReturnSuccess;
}

void DodgeTouch::ackSleep()
{
  IOLockLock(screen.lock);
  void *ref = pendingSleep;
  pendingSleep = nullptr;
  IOLockUnlock(screen.lock);
  if (ref) acknowledgeSleepWakeNotification(ref);
}

bool DodgeTouch::start(IOService *provider)
{
  char why[160] = "no memory";
  if (!screen.open(servicePublished, this) || !board.open(why, sizeof why)) {
    IOLog("DodgeTouch: not started: %s\n", why);
    release();
    return false;
  }
  if (!IOService::start(provider)) {
    release();
    return false;
  }
  sleepNotifier = registerSleepWakeInterest(sleepWake, this);
  wake.requestRecovery();                  // the first pass powers the controller on
  thread_t thread = nullptr;
  running = 1;
  if (!sleepNotifier || !display.start(displayPower, this, displayPublished) ||
      kernel_thread_start(worker, this, &thread) != KERN_SUCCESS) {
    running = 0;
    release();
    IOService::stop(provider);
    return false;
  }
  thread_deallocate(thread);
  setName(SM8750_TOUCH_SERVICE);
  publishStatus(this);
  registerService();
  return true;
}

void DodgeTouch::release()
{
  if (__atomic_exchange_n(&gTouch, nullptr, __ATOMIC_ACQ_REL)) sysctl_unregister_oid(&gStatusOid);
  display.stop();
  if (sleepNotifier) sleepNotifier->remove();
  sleepNotifier = nullptr;
  if (board.irq.ok) {
    __atomic_store_n(&stopping, 1u, __ATOMIC_RELEASE);
    kick();
    while (__atomic_load_n(&running, __ATOMIC_ACQUIRE)) IOSleep(1);
  }
  screen.close();
  board.close();
}

void DodgeTouch::stop(IOService *provider)
{
  release();
  IOService::stop(provider);
}
