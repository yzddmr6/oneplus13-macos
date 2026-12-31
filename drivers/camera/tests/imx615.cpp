// SPDX-License-Identifier: BSD-2-Clause-Patent
// The front camera's sensor and its place on the board, against a model of its registers.
#include "CameraHw.h"
#include "isp_frame.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
using namespace erhaicamera;

struct Model {
  std::map<unsigned, uint8_t> regs;
  std::string events;
  bool supply(Supply s, bool on) { events += (on ? '+' : '-') + std::to_string(unsigned(s)); return true; }
  bool reset(bool released) { events += released ? " release" : " reset "; return true; }
  bool clock(bool on) { events += on ? " clock+" : "clock-"; return true; }
  bool read(unsigned, unsigned, uint32_t &value) { value = 0x0615; return true; }
  bool write(unsigned address, unsigned bytes, unsigned value)
  {
    while (bytes--) regs[address++] = uint8_t(value >> 8 * bytes);
    return true;
  }
  void delay(unsigned) {}
  unsigned word(unsigned address) { return regs[address] << 8 | regs[address + 1]; }
};

int main()
{
  static_assert(sm8750camera::kSensorCount == 1 && sm8750camera::kSensors[0].chip == &IMX615);
  constexpr const sm8750camera::Sensor &front = sm8750camera::kSensors[0];
  // Upright, turned a quarter clockwise, upside down, turned a quarter counterclockwise.
  static_assert(sm8750camera::uprightTurn(front, 0) == 3 && sm8750camera::uprightTurn(front, 1) == 2 &&
                sm8750camera::uprightTurn(front, 2) == 1 && sm8750camera::uprightTurn(front, 3) == 0);

  Model m;
  SensorDevice<Model> s(m, IMX615);
  assert(s.powerOn() && s.identify());
  assert(m.events == " reset +2+0+1 clock+ release");
  assert(s.configure());
  assert(m.word(0x034c) == IMX615.width && m.word(0x034e) == IMX615.height && m.word(0x0340) == IMX615.lines);
  // The output PLL over its divider is a lane's bit rate, twice the link's clock.
  assert(IMX615.mclkHz / m.regs[0x030d] * m.word(0x030e) / m.regs[0x030b] == 2 * IMX615.linkHz);
  assert(m.word(0x0202) == kFirstExposure && m.word(0x0204) == 0 && m.regs[0x0104] == 0);
  assert(s.controls(4164, 2 * kGainOne) && m.word(0x0202) == 4164 && m.word(0x0204) == 512);
  assert(s.controls(1, IMX615.gainMax) && m.word(0x0204) == 1008);
  assert(!s.controls(4165, kGainOne) && !s.controls(0, kGainOne) && !s.controls(1, IMX615.gainMax + 1));
  m.events.clear();
  assert(s.start() && m.regs[0x0100] == 1 && s.powerOff() && m.regs[0x0100] == 0);
  assert(m.events == "clock- reset -1-0-2");

  // An evenly lit wall comes out of the lens shading and the matrix as an even grey, upright and lying.
  constexpr uint32_t w = 1640, h = 1232, stride = w / 4 * 5;
  static uint8_t raw[stride * h], bgra[1232 * 1640 * 4];
  static uint16_t lin[w * h];
  const auto lens = [](uint32_t c, uint32_t x, uint32_t y) {   // the table's gain at a site, between its nearest nodes
    const double u = (x + 0.5) * 16 / w, v = (y + 0.5) * 12 / h;
    const uint32_t i = uint32_t(u), j = uint32_t(v);
    const auto row = [&](uint32_t r) { return kShadingFront[c][r][i] * (i + 1 - u) + kShadingFront[c][r][i + 1] * (u - i); };
    return row(j) * (j + 1 - v) + row(j + 1) * (v - j);
  };
  for (uint32_t y = 0; y < h; ++y)
    for (uint32_t x = 0; x < w; ++x) {
      const uint32_t site = sm8750BayerPhase(IMX615.bayer, y, x);
      const uint32_t v = 64 + uint32_t((site == 0 || site == 3 ? 400 : 600) / lens(site, x, y) + 0.5);
      uint8_t *group = raw + y * stride + x / 4 * 5;
      group[x % 4] = uint8_t(v >> 2);
      group[4] = uint8_t(group[4] | (v & 3) << 2 * (x % 4));
    }
  for (uint32_t turn : {3u, 2u}) {
    const uint32_t ow = turn & 1 ? h / 2 : w / 2, oh = turn & 1 ? w / 2 : h / 2;
    Sm8750CameraLiveFrame f = testFrame(kSm8750CameraFront, sizeof raw, w, h, stride, IMX615.bayer, turn, 1.0f, 500);
    f.lineNs = 1000000000 / (30 * IMX615.lines);
    ErhaiIspAwbState awb{};
    assert(!erhaiIspRender(&f, raw, sizeof raw, lin, w * h, &awb, nullptr, 0, bgra, ow * 4, nullptr, 0, ow, oh));
    int low = 255, high = 0;
    for (uint32_t i = 0; i < ow * oh; ++i)
      for (uint32_t c = 0; c < 3; ++c) low = std::min<int>(low, bgra[4 * i + c]), high = std::max<int>(high, bgra[4 * i + c]);
    printf("turn %u: even grey from %d to %d\n", turn, low, high);
    assert(low > 60 && high < 250 && high - low < 16);
  }
}
