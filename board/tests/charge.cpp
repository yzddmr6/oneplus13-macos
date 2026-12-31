// SPDX-License-Identifier: BSD-2-Clause-Patent
// Charging with the phone's numbers at the edges of its stock table (board.toml [power], [power.cell], [power.wired]):
// what the shared model writes to the charger firmware. Regions 0 to 8 lie between the eight temperature bounds.
#include "WiredSim.h"
#include <initializer_list>
using namespace erhaipower;

static const int bounds[] = {-100, 0, 50, 120, 160, 350, 450, 530};
static int lowest(int region) { return region ? bounds[region - 1] : -101; }
static int highest(int region) { return region < 8 ? bounds[region] - 1 : 530; }

// Two cells in series: the firmware gets twice a cell's float voltage.
static void floatVoltage() {
    static const uint32_t mv[] = {9000, 9000, 9000, 9000, 9000, 9000, 8950, 8260, 8260};
    for (int region = 0; region < 9; ++region)
        for (int temp : {lowest(region), highest(region)}) {
            WiredSim s(7, temp, 4000);
            assert(s.is(Fv, mv[region]) && s.is(ChgEn, region > 0 && region < 8));
        }
    // An aged battery, and one that fails authentication.
    const struct { int cycles; uint32_t mv; } aged[] = {{399, 9000}, {400, 8960}, {799, 8960}, {800, 8920}, {1300, 8920}};
    for (const auto &a : aged) {
        WiredSim s(7, 250, 4000);
        s.f.battery.cycles = a.cycles; s.samples(1);
        assert(s.is(Fv, a.mv));
    }
    WiredSim s(7, 250, 3600);
    s.f.battery.qualified = false; s.samples(1);
    assert(s.is(Fv, 7960) && s.is(Fcc, 500000));
}

// The battery current by charger, battery voltage and region, at 5 V.
static void batteryCurrent() {
    const struct { uint32_t type; int low[9], high[9]; } chargers[] = {
        {2, {0, 252, 1100, 1100, 1100, 1100, 1100, 1100, 0}, {0, 244, 488, 757, 1100, 1100, 1100, 1100, 0}},
        {1, {0, 252, 800, 800, 800, 800, 800, 800, 0}, {0, 244, 488, 757, 800, 800, 800, 800, 0}},
        {3, {0, 252, 800, 800, 800, 800, 800, 800, 0}, {0, 244, 488, 757, 800, 800, 800, 800, 0}},
        {7, {0, 252, 1220, 1951, 2200, 2200, 2200, 1491, 0}, {0, 244, 488, 757, 1220, 2200, 2200, 1491, 0}},
    };
    static const int leave[] = {3780, 3780, 3780, 3880, 3880, 4000, 4000, 4000, 4000};
    for (int region = 0; region < 9; ++region) {
        for (const auto &c : chargers)
            for (int temp : {lowest(region), highest(region)}) {
                WiredSim low(c.type, temp, 4179), high(c.type, temp, 4180);
                const int a = c.low[region], b = c.high[region];
                assert(a ? low.is(Fcc, uint32_t(a) * 1000) : !low.m.fccTouched);
                assert(b ? high.is(Fcc, uint32_t(b) * 1000) : !high.m.fccTouched);
            }
        WiredSim s(7, lowest(region), 4180);
        s.f.battery.mv = leave[region]; s.samples(1);
        assert(s.m.limit.gear == BatteryLimit::High);
        s.f.battery.mv = leave[region] - 1; s.samples(1);
        assert(s.m.limit.gear == BatteryLimit::Low);
    }
}

// A 9 V, 3 A source: all of it at the input, and the battery limit of a PD charger whatever BC1.2 named.
static void nineVolts() {
    WiredSim s(0, 250, 4000);
    assert(s.is(Fcc, 1100000));
    s.pd(3000); s.samples(1);
    assert(s.is(Pdo, 9000) && s.is(Icl, 3000000) && s.is(Fcc, 2200000) && s.is(ChgEn, 1));
    // Never outside the temperature range.
    s.f.battery.temp = 530; s.samples(1);
    assert(s.is(ChgEn, 0) && s.is(Pdo, 5000));
    WiredSim weak(0, 250, 4000);
    weak.pd(1500); weak.samples(1);
    assert(weak.is(Icl, 1500000));
}

// Full: 13 samples running above the threshold at 150 mA or less, 25 with no current into the battery.
static void fullAndRecharge() {
    static const int full[] = {0, 4450, 4450, 4450, 4450, 4450, 4425, 4080}, again[] = {0, 4200, 4300, 4400, 4400, 4400, 4375, 4030};
    for (int region = 1; region < 8; ++region) {
        WiredSim s(7, lowest(region), full[region] + 1);
        s.f.battery.capacity = 10000;
        s.f.battery.ma = 151; s.samples(30);
        assert(s.m.cell.phase == Cell::Normal);
        s.f.battery.ma = 150; s.f.battery.mv = full[region]; s.samples(30);
        assert(s.m.cell.phase == Cell::Normal && s.is(ChgEn, 1));
        s.f.battery.mv = full[region] + 1; s.samples(12);
        assert(s.m.cell.phase == Cell::Normal);
        s.samples(1);
        assert(s.m.cell.phase == Cell::Full && s.is(ChgEn, 0) && s.m.full());
        s.f.battery.mv = again[region] + 1; s.samples(20);
        assert(s.is(ChgEn, 0));
        s.f.battery.mv = again[region]; s.samples(5);
        assert(s.is(ChgEn, 0));
        s.samples(1);
        assert(s.m.cell.phase == Cell::Normal && s.is(ChgEn, 1));
    }
    WiredSim s(7, 250, 4451);
    s.f.battery.ma = 0; s.samples(24);
    assert(s.m.cell.phase == Cell::Normal);
    s.samples(1);
    assert(s.m.cell.phase == Cell::Full);
    // A battery that fails authentication.
    WiredSim bad(7, 250, 3930);
    bad.f.battery.qualified = false; bad.f.battery.ma = 100; bad.samples(20);
    assert(bad.m.cell.phase == Cell::Normal);
    bad.f.battery.mv = 3931; bad.samples(13);
    assert(bad.m.cell.phase == Cell::Full);
    bad.f.battery.mv = 3681; bad.samples(20);
    assert(bad.m.cell.phase == Cell::Full);
    bad.f.battery.mv = 3680; bad.samples(6);
    assert(bad.m.cell.phase == Cell::Normal);
}

static void overvoltage() {
    WiredSim s(7, 250, 4599);
    assert(s.is(ChgEn, 1));
    s.f.battery.mv = 4600; s.samples(1);
    assert(s.is(ChgEn, 0));
    s.f.battery.mv = 4400; s.samples(3);
    assert(s.is(ChgEn, 0));
    s.f.battery.mv = 4399; s.samples(1);
    assert(s.is(ChgEn, 1));
    // More than 10 mV above the float voltage lowers it by 8 mV a cell.
    WiredSim over(7, 250, 4511);
    over.samples(2);
    assert(over.is(Fv, 8984));
}

static CellSample sample(int mv, int ma, int temp, int soc) { return {mv, ma, temp, soc, 10, true}; }

// The charge after a fast charge. Nothing starts one yet; the numbers are the cell's.
static void ffc() {
    static const int full[2][3] = {{4545, 4515, 4490}, {4515, 4505, 4475}}, lowestTemp[] = {120, 210, 350}, highestTemp[] = {209, 349, 439};
    for (int region = 0; region < 3; ++region)
        for (int temp : {lowestTemp[region], highestTemp[region]}) {
            Cell c;
            uint64_t now = 1000;
            c.start(now); c.pumpDone(now);
            auto run = [&](int mv, int ma, int n) { while (n--) { now += cellPeriodMs; c.update(sample(mv, ma, temp, 90), now); } };
            run(4300, 1000, 3);
            assert(c.phase == Cell::FfcWait && c.disable);
            run(4300, 1000, 1);
            assert(c.phase == Cell::FfcFast && !c.disable && c.fvMv == 4590 && c.fccMa == 550);
            run(full[0][region] - 1, 400, 10);
            assert(c.fccMa == 550);
            run(full[0][region], 400, 4);                 // by voltage
            assert(c.phase == Cell::FfcFast && c.fvMv == 4590 && c.fccMa == 350);
            run(full[1][region] - 1, 200, 10);
            assert(c.phase == Cell::FfcFast);
            run(full[1][region], 200, 4);
            assert(c.phase == Cell::FfcIdle && c.disable);

            c = {}; c.start(now); c.pumpDone(now);
            run(4300, 1000, 4); run(4300, 399, 2);        // by current
            assert(c.phase == Cell::FfcFast && c.fccMa == 350);
            run(4300, 199, 2);
            assert(c.phase == Cell::FfcIdle);
        }
    // Not in the cold or the heat, and not for a battery that is full already.
    const struct { int temp, soc, mv; Cell::Phase phase; } cases[] = {
        {119, 90, 4300, Cell::Normal}, {440, 90, 4100, Cell::Normal}, {250, 100, 4494, Cell::FfcFast}, {250, 100, 4495, Cell::Full},
    };
    for (const auto &k : cases) {
        Cell c;
        c.start(1000); c.pumpDone(1000);
        c.update(sample(k.mv, 1000, k.temp, k.soc), 1000 + Cell::ffcWaitMs);
        assert(c.phase == k.phase);
    }
}

int main() {
    floatVoltage(); batteryCurrent(); nineVolts(); fullAndRecharge(); overvoltage(); ffc();
    static_assert(Cell::maxChargeMs == 22 * 3600 * 1000);
}
