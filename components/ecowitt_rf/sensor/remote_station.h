// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// A second, remote weather station pushed in over the network (for example a
// Home Assistant action relaying a 4G station). While it is set, the DATE row
// alternates between its label (e.g. "WILD") and the normal date; during the
// label phase the outdoor, wind, rain, UV/solar, indoor and pressure zones show the
// remote station; whatever it does not report is dashed, never filled in from the
// console's own sensors. Forecast, clock and moon stay the console's.
//
// Values are metric: degC, %, m/s, degrees, mm/h, mm, UV index, W/m2, and
// relative (sea-level) pressure in hPa. A value
// outside its plausible range (including the -9999 "missing" sentinel and NaN)
// is treated as missing and dashed. A snapshot older than STALE_MS dashes every
// remote field but keeps the label, so the glass never passes old data off as live.
#include <cmath>
#include <cstdint>
#include <cstring>
#include "date_label.h"

namespace esphome { namespace ecowitt_rf {

struct RemoteStation {
    enum : uint8_t {
        TEMP = 0, HUM, WIND, GUST, DIR, DIR_AVG, RAIN_RATE, RAIN_EVENT,
        RAIN_DAY, RAIN_WEEK, RAIN_MONTH, RAIN_YEAR, UV, SOLAR, PRESS_REL, TEMP_IN, HUM_IN, N
    };
    static constexpr uint32_t STALE_MS = 30u * 60u * 1000u;

    float v[N] = {0};
    uint32_t seen = 0;
    uint32_t rx_ms = 0;
    bool active = false;
    char label[DATE_LABEL_LEN + 1] = {};

    static bool plausible(uint8_t i, float x) {
        if (!std::isfinite(x)) return false;
        switch (i) {
            case TEMP: case TEMP_IN: return x >= -60.0f && x <= 70.0f;
            case HUM: case HUM_IN: return x >= 0.0f && x <= 100.0f;
            case PRESS_REL: return x >= 700.0f && x <= 1100.0f;
            case WIND: case GUST: return x >= 0.0f && x <= 100.0f;
            case DIR: case DIR_AVG: return x >= 0.0f && x <= 360.0f;
            case UV: return x >= 0.0f && x <= 20.0f;
            case SOLAR: return x >= 0.0f && x <= 2000.0f;
            default: return x >= 0.0f && x <= 99999.0f;  // rain rate / totals
        }
    }
    // Replace the whole snapshot. The label must be a valid DATE-row label.
    bool update(const char *name, const float (&values)[N], uint32_t now_ms) {
        DateLabels check;
        if (!check.add(name)) return false;
        std::memcpy(label, check.text[0], sizeof(label));
        seen = 0;
        for (uint8_t i = 0; i < N; ++i) {
            v[i] = values[i];
            if (plausible(i, values[i])) seen |= 1u << i;
        }
        rx_ms = now_ms == 0 ? 1 : now_ms;  // zero means "never received"
        active = true;
        return true;
    }
    void clear() { *this = RemoteStation{}; }
    bool fresh(uint32_t now_ms) const { return active && rx_ms != 0 && now_ms - rx_ms < STALE_MS; }
    bool has(uint8_t i, uint32_t now_ms) const { return fresh(now_ms) && (seen & (1u << i)) != 0; }
    // Age in seconds for the link bars; all-ones when stale or never received.
    uint32_t age_s(uint32_t now_ms) const { return fresh(now_ms) ? (now_ms - rx_ms) / 1000u : 0xffffffffu; }
};

}}  // namespace esphome::ecowitt_rf
