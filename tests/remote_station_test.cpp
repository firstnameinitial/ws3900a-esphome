// SPDX-License-Identifier: GPL-3.0-only
#include "remote_station.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace esphome::ecowitt_rf;
int main() {
    RemoteStation r;
    assert(!r.active && !r.fresh(0) && !r.has(RemoteStation::TEMP, 0));
    const float v[RemoteStation::N] = {-1.0f, 99.0f, 0.0f, 0.5f, 288, 204, 0, 0, 0, 0.2f, 0.2f, 564.1f,
                                       -9999.0f, NAN, 1013.2f, -9999.0f, -9999.0f};
    assert(r.update("wild", v, 1000));
    assert(r.active && std::strcmp(r.label, "WILD") == 0);
    assert(r.has(RemoteStation::TEMP, 2000) && r.v[RemoteStation::TEMP] == -1.0f);
    assert(r.has(RemoteStation::RAIN_YEAR, 2000));
    assert(!r.has(RemoteStation::UV, 2000) && !r.has(RemoteStation::SOLAR, 2000));  // sentinel, NaN
    assert(r.has(RemoteStation::PRESS_REL, 2000));
    assert(!r.has(RemoteStation::TEMP_IN, 2000) && !r.has(RemoteStation::HUM_IN, 2000));  // no indoor sensor
    assert(r.age_s(61000) == 60);
    // Stale after thirty minutes: every field missing, the label stays.
    const uint32_t stale = 1000 + RemoteStation::STALE_MS;
    assert(!r.fresh(stale) && !r.has(RemoteStation::TEMP, stale) && r.age_s(stale) == 0xffffffffu);
    assert(r.active && r.label[0] == 'W');
    // millis() wrap keeps working.
    RemoteStation w;
    assert(w.update("WILD", v, 0xfffff000u) && w.has(RemoteStation::TEMP, 0x00000100u));
    // Implausible values are missing; a bad label leaves the snapshot unchanged.
    const float bad[RemoteStation::N] = {80, 101, -1, 200, 361, -5, -1, -1, -1, -1, -1, -1, 25, 3000,
                                         600, 90, 120};
    assert(r.update("WILD", bad, 5000) && r.seen == 0);
    assert(!r.update("TOOLONG", v, 6000) && r.seen == 0 && r.rx_ms == 5000);
    r.clear();
    assert(!r.active && r.label[0] == '\0');
    std::puts("remote station: plausibility, sentinel/NaN, staleness, wrap, label and clear passed");
}
