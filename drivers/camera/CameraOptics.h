// SPDX-License-Identifier: BSD-2-Clause-Patent
// The phone's camera modules: the front one. The colour matrix is the stock tuning's for daylight.
#pragma once
#include "CameraIsp.h"
#include "CameraShading.h"
#include "Sm8750CameraABI.h"

static const ErhaiIspOptics kCameraOptics[] = {
    {kSm8750CameraFront, {410, -140, -14, -76, 389, -57, -16, -102, 374}, {kShadingFront, kShadingFrontWarm, kShadingFrontLux, 4u, 0.0f}},
};
