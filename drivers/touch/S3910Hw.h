// SPDX-License-Identifier: BSD-2-Clause-Patent
// How the OnePlus 13 wires and powers its touch controller. Unless a line says otherwise it is the phone's own device tree, node
// synaptics_tcm_hbp@0 of dodge-oplus-tp-23821.dtsi, and the order is that node's driver, synaptics_hbp/syna_tcm2_platform_spi.c
// (OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8750 at d50b305f7da9).
#pragma once
#include <stdint.h>

namespace s3910 {

constexpr unsigned kReset = 161, kAttention = 162;
constexpr unsigned kSpiMaxHz = 19000000;

// pinctrl drive-strength, in mA. The bus in TouchSpi.h's order: MISO, MOSI, clock, select.
struct SpiPin {
  unsigned gpio, ma;
};
constexpr SpiPin kSpiPins[4] = {{48, 6}, {49, 4}, {50, 6}, {51, 4}};
constexpr unsigned kResetMa = 8, kAttentionMa = 8;
constexpr unsigned driveField(unsigned ma) { return ma / 2 - 1; }

// wuxianlin/hakios_devices_dodge a13be6fe2f, which bit-bangs the same pins, holds the select line 2 us before and after a transfer and
// 10 us high between two; TouchSpi.h already waits 2 us after either edge.
constexpr unsigned kSelectHoldUs = 2, kSelectIdleUs = 8;

// avdd-gpio: GPIO3 of pm8550vs_j, SID 9 (pm8550vs.dtsi), base 0x8800 + 2 * 0x100. A type register of 0x10 says GPIO (Linux
// drivers/pinctrl/qcom/pinctrl-spmi-gpio.c). kAvddPad is the pad as Android runs it (wuxianlin, read from its regmap): output, VIN 1,
// no pull, push-pull, low strength.
constexpr uint16_t kAvddPpid = 0x98a;
constexpr uint8_t kPmicType = 0x04, kPmicTypeGpio = 0x10, kPmicPad = 0x40, kPmicOutput = 0x44, kPmicEnable = 0x46, kPmicBit = 0x80;
struct PmicWrite {
  uint8_t reg, value;
};
constexpr PmicWrite kAvddPad[] = {{0x40, 0x02}, {0x41, 0x01}, {0x42, 0x04}, {0x43, 0x00}, {0x45, 0x01}};

// vdd-supply: L4B. 1.8 V and high-power mode from sun-regulators.dtsi (L4B) and the driver's own load of 200 mA, over the 30 mA
// threshold there.
constexpr char kVddResource[] = "ldob4";
constexpr uint32_t kVddMv = 1800;

constexpr unsigned kAvddOffMs = 100;      // wuxianlin: the bootloader leaves the supply on, and only a power cycle restarts reports
constexpr unsigned kPowerMs = 200;        // power-delay-ms
constexpr unsigned kResetMs = 10;         // reset-active-ms
constexpr unsigned kResetReadyMs = 80;    // reset-delay-ms

// Ops: reset(high), avdd(on) and vdd() answer false when the PMIC or the power controller refused; sleepMs(ms).
template <class Ops>
const char *powerOn(Ops &ops)
{
  if (!ops.avdd(false)) return "AVDD off";           // syna_spi_config_psu
  ops.reset(true);                                   // syna_spi_config_gpio
  ops.sleepMs(kAvddOffMs);
  if (!ops.avdd(true)) return "AVDD on";             // syna_spi_power_on
  if (!ops.vdd()) return "VDD";
  ops.sleepMs(kPowerMs);
  return nullptr;
}

template <class Ops>
void reset(Ops &ops)
{
  ops.reset(false);                                  // syna_spi_hw_reset
  ops.sleepMs(kResetMs);
  ops.reset(true);
  ops.sleepMs(kResetReadyMs);
}

}  // namespace s3910
