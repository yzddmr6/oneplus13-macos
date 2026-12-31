// SPDX-License-Identifier: BSD-2-Clause-Patent
// The front camera's sensor, a Sony IMX615, in its 4 x 4 binned mode. The figures are the stock sensor module's (Imx615Tables.h).
#pragma once
#include "Imx615Tables.h"
#include "Sm8750CameraABI.h"
namespace erhaicamera {
constexpr SensorChip IMX615 = {
    .name = "IMX615", .idRegister = 0x0016, .id = 0x0615, .mclkHz = 19200000,
    .powerOn = {{Supply::avdd, 0}, {Supply::dovdd, 3000}, {Supply::dvdd, 0}},
    .width = 1640, .height = 1232, .lines = 4212, .linkHz = 355200000, .bayer = kSm8750CameraRGGB,
    .exposure = {.minimum = 1, .margin = 48, .step = 1}, .gainMax = 64 * kGainOne,
    .configure = [](const RegisterBus &bus) { return bus.table(imx615_init) && bus.table(imx615_1640x1232); },
    // The gain register holds 1024 - 1024 / gain. 0x0104 holds the new values back until both are in, so that they take one frame.
    .controls = [](const RegisterBus &bus, unsigned exposure, unsigned gain) {
        return bus.write(0x0104, 1, 1) && bus.write(0x0202, 2, exposure) &&
               bus.write(0x0204, 2, 1024 - 1024 * kGainOne / gain) && bus.write(0x0104, 1, 0);
    },
};
}
