// SPDX-License-Identifier: BSD-2-Clause-Patent
// The sensor as its datasheet describes it (10.4, 10.7.1), a slider moved over it, and what the line then says.
#include <cassert>
#include <cstdio>
#include <vector>
#include "Ak09973.h"

namespace {
struct Chip {
  int x = 0, y = 0, z = 0;
  uint8_t mode = 0xff, control[2] = {}, device = ak09973::kDevice;
  int operate = 0, back = 0;
  bool measured = false, above = false, absent = false;

  void measure()
  {
    if (mode != ak09973::kLowPower10Hz) return;
    measured = true;
    if (operate <= back) return;
    if (x > operate) above = true;
    if (x < back) above = false;
  }
  int write(uint8_t address, const uint8_t *b, unsigned n)
  {
    if (absent || address != 0x10) return -6;
    if (b[0] == 0x30 && n == 2 && b[1] == 1) *this = Chip{x, y, z, 0, {}, device};
    else if (b[0] == 0x21 && n == 2) mode = b[1];
    else if (b[0] == 0x20 && n == 3) control[0] = b[1], control[1] = b[2];
    else if (b[0] == 0x22 && n == 5) operate = int16_t(b[1] << 8 | b[2]), back = int16_t(b[3] << 8 | b[4]);
    else assert(!"a register the driver has no business with");
    return 0;
  }
  int read(uint8_t address, uint8_t reg, uint8_t *out, unsigned n)
  {
    if (absent || address != 0x10) return -6;
    std::vector<uint8_t> all;
    if (reg == 0) all = {0x48, device};
    else if (reg == 0x17) all = {uint8_t(measured), uint8_t(z >> 8), uint8_t(z), uint8_t(y >> 8), uint8_t(y), uint8_t(x >> 8), uint8_t(x)};
    assert(all.size() == n);
    for (unsigned i = 0; i < n; ++i) out[i] = all[i];
    return 0;
  }
  void sleepMs(unsigned ms) { if (ms >= 100) measure(); }
  // Open drain with a pull-up: low is an event.
  bool high() const { return !(control[1] & 2) || above == bool(control[0] & 1); }
  void slide(int nx, int ny) { x = nx, y = ny; measure(); }
};
}  // namespace

int main()
{
  for (int sign : {1, -1}) {
    for (int start = 0; start < 3; ++start) {
      const int field[3][2] = {{7600 * sign, 13000 * sign}, {100 * sign, 19000 * sign}, {-7600 * sign, 13000 * sign}};   // top, middle, bottom
      Chip chip;
      chip.x = field[start][0], chip.y = field[start][1], chip.z = -2000;
      ak09973::Field found{};
      assert(!ak09973::switchAtTop(chip, found));
      assert(found.x == chip.x && found.y == chip.y && found.z == -2000);
      assert(chip.high() == (start != 0));
      for (int to : {1, 0, 1, 2, 1, 0, 2, 0}) {
        chip.slide(field[to][0], field[to][1]);
        assert(chip.high() == (to != 0));
      }
      chip.slide(3500 * sign, 16000 * sign);   // between the detents nothing changes
      assert(!chip.high());
    }
  }
  ak09973::Field found{};
  Chip none;
  none.absent = true;
  assert(ak09973::switchAtTop(none, found));
  Chip other;
  other.device = 0xc0;
  assert(ak09973::switchAtTop(other, found));
  puts("the line is low exactly while the slider is at the top");
}
