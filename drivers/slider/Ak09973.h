// SPDX-License-Identifier: BSD-2-Clause-Patent
// The magnetic sensor under the alert slider, an AK09973D, set up as the switch of a cover: its open-drain line is low while the
// slider is at the top and high elsewhere. Registers and the switch function: the datasheet, 200900045-E-00, 10.4, 10.7 and 12.3.
#pragma once
#include <stdint.h>

namespace ak09973 {
constexpr uint8_t kAddress = 0x10, kId = 0x00, kField = 0x17, kInterrupt = 0x20, kMode = 0x21, kThresholdX = 0x22, kReset = 0x30;
constexpr uint8_t kCompany = 0x48, kDevice = 0xc1, kReady = 1, kSwitchX = 1 << 1, kInvertX = 1 << 0;
constexpr uint8_t kLowPower10Hz = 0x24;                 // 3.5 uA
constexpr unsigned kResetMs = 5, kMeasuredMs = 120;     // one period of 10 Hz and its tolerance
// The stock device tree's default_position_xtolen: X is about 7600 at the top, 0 in the middle and -7600 at the bottom. A magnet the
// other way round (Y below 0) turns the signs of both, as in the stock driver (threeaxis_reboot_get_position).
constexpr int kTop = 4000, kLeft = 3000;

struct Field {
  int x, y, z;
};

// Bus: write(address, bytes, n) and read(address, register, bytes, n) answer 0 or an error; sleepMs(ms).
// Returns what failed, or null.
template <class Bus>
const char *switchAtTop(Bus &bus, Field &field)
{
  const auto set = [&](const auto &bytes) { return !bus.write(kAddress, bytes, sizeof bytes); };
  const auto word = [](const uint8_t *p) { return int(int16_t(p[0] << 8 | p[1])); };
  uint8_t id[2] = {}, data[7] = {};
  const uint8_t reset[] = {kReset, 1}, mode[] = {kMode, kLowPower10Hz};
  if (!set(reset)) return "no answer";
  bus.sleepMs(kResetMs);
  if (bus.read(kAddress, kId, id, 2) || id[0] != kCompany || id[1] != kDevice) return "another chip";
  if (!set(mode)) return "mode";
  bus.sleepMs(kMeasuredMs);
  if (bus.read(kAddress, kField, data, sizeof data) || !(data[0] & kReady)) return "no measurement";
  field = {word(data + 5), word(data + 3), word(data + 1)};
  const bool turned = field.y < 0;
  const int operate = turned ? -kLeft : kTop, back = turned ? -kTop : kLeft;
  const uint8_t thresholds[] = {kThresholdX, uint8_t(operate >> 8), uint8_t(operate), uint8_t(back >> 8), uint8_t(back)};
  const uint8_t output[] = {kInterrupt, uint8_t(turned ? kInvertX : 0), kSwitchX};
  if (!set(thresholds)) return "thresholds";
  if (!set(output)) return "switch";
  bus.sleepMs(kMeasuredMs);                             // the line follows from the next measurement
  return nullptr;
}
}  // namespace ak09973
