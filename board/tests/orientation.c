// SPDX-License-Identifier: BSD-2-Clause-Patent
// Which edge of the phone is up, from what the sensor hub reports with board.toml's mount_matrix. The hub's axes are Android's: at
// rest, 9.81 m/s^2 along the axis that points up.
#include "SensorsPolicy.h"
#include <stdio.h>
#include <string.h>

static uint32_t bits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }

int main(void)
{
    static const struct {float x, y, z; int edge;} poses[] = {
        {0, 9.81f, 0, PS_EDGE_TOP}, {-9.81f, 0, 0, PS_EDGE_LEFT}, {0, -9.81f, 0, PS_EDGE_BOTTOM}, {9.81f, 0, 0, PS_EDGE_RIGHT},
        {0.4f, 6.9f, 6.9f, PS_EDGE_TOP},    // in the hand
        {0.2f, 0.3f, 9.8f, PS_EDGE_NONE},   // on a table
    };
    SfxAxes axes, unused = {{0, 1, 2}, {0, 0, 0}};
    if (sfx_axes_parse(PS_ACCEL_AXES, &axes, &unused, &unused)) return 1;
    for (unsigned i = 0; i < sizeof poses / sizeof *poses; ++i) {
        const uint32_t sample[3] = {bits(poses[i].x), bits(poses[i].y), bits(poses[i].z)};
        SnoState state;
        sno_init(&state);
        for (uint64_t ms = 0; ms <= 400; ms += 40) ps_accel_sample(&state, &axes, sample, ms);
        const int edge = ps_edge_of(state.state);
        if (edge != poses[i].edge) {
            fprintf(stderr, "pose %u: %s, not %s\n", i, ps_edge_name(edge), ps_edge_name(poses[i].edge));
            return 1;
        }
    }
    puts("PASS orientation");
}
