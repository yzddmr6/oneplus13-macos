// SPDX-License-Identifier: BSD-2-Clause-Patent
// The alert slider as the phone's cover: at the top it is closed. The shared policy (drivers/common/policy) gives that a Mac's meaning:
// on external power with an external display the phone's own panel goes off, else the phone sleeps, and sliding down opens it again.
#include <IOKit/IOLib.h>
#include <IOKit/IOMessage.h>
#include <IOKit/IOService.h>
#include <kern/thread.h>
#include <Sm8750BoardServices.h>
#include <Sm8750TlmmIrq.h>
#include <Sm8750TlmmPins.h>
#include "../common/Ldo.h"
#include "Ak09973.h"

namespace {
// magnachip@10 of the stock overlay: qupv3_hub_i2c9 on GPIO 80 and 81, dhall,irq-gpio 97 with its pull-up, vcc_1v8-supply L1B.
constexpr unsigned kBusPins[2] = {80, 81}, kLine = 97;
constexpr char kCover[] = "erhai-keyboard-hall";   // 0 closed, 1 open, a message for each change

struct Bus : sm8750tlmm::I2cBus {
  void sleepMs(unsigned ms) const { IOSleep(ms); }
};
}  // namespace

class DodgeSlider : public IOService {
  OSDeclareDefaultStructors(DodgeSlider)
public:
  bool start(IOService *provider) override;

private:
  sm8750tlmm::Gpio line{};
  sm8750tlmm::Pin irq{};
  static void worker(void *context, wait_result_t);
  const char *prepare(char *why, size_t size);
  void follow();
};
OSDefineMetaClassAndStructors(DodgeSlider, IOService)

const char *DodgeSlider::prepare(char *why, size_t size)
{
  Ldo supply;
  if (!supply.on("ldob1", 1800, Ldo::kLowPower)) return "supply";
  IOSleep(1);
  Bus bus{};
  ak09973::Field field{};
  const char *failed = "the bus does not map";
  if (bus.map(sm8750irq::tlmm::kBase, kBusPins)) {
    bus.take(sm8750tlmm::i2cTiming(sm8750i2c::kFastModeNs));
    failed = ak09973::switchAtTop(bus, field);
  }
  bus.close();
  if (failed) return failed;
  char text[48];
  snprintf(text, sizeof text, "%d %d %d", field.x, field.y, field.z);
  setProperty("Field", text);
  if (!line.open(sm8750irq::tlmm::kBase, kLine)) return "the line does not map";
  line.snapshot();
  line.write(0, sm8750tlmm::released(line.ctl));
  return irq.open("DodgeSlider", kLine, uintptr_t(line.regs), sm8750irq::tlmm::Trigger::both, why, size) ? nullptr : why;
}

// A slider that rests at the top closes nothing: a phone that starts that way would stay dark. Only one that moves there does.
void DodgeSlider::follow()
{
  for (int last = 0;;) {
    const uint32_t seen = irq.gen();
    irq.clear();
    irq.arm();
    const int open = line.high();
    if (open != last) {
      last = open;
      setProperty(kCover, uint64_t(open), 32);
      messageClients(kIOMessageServicePropertyChange, const_cast<char *>(kCover));
    }
    irq.wait(seen, UINT32_MAX);
  }
}

void DodgeSlider::worker(void *context, wait_result_t)
{
  auto *self = static_cast<DodgeSlider *>(context);
  char why[160] = "";
  if (const char *failed = self->prepare(why, sizeof why)) {
    IOLog("DodgeSlider: not followed: %s\n", failed);
    self->setProperty("Failed", failed);
    thread_terminate(current_thread());
    return;
  }
  self->setName(SM8750_KEYBOARD_SERVICE);
  self->registerService();
  self->follow();
}

// The driver of a fixed part stays for the life of the system.
bool DodgeSlider::start(IOService *provider)
{
  if (!IOService::start(provider)) return false;
  thread_t thread = nullptr;
  if (kernel_thread_start(worker, this, &thread) != KERN_SUCCESS) {
    IOService::stop(provider);
    return false;
  }
  thread_deallocate(thread);
  return true;
}
