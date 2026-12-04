// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Short text labels for the bottom-left DATE row (for example "WILD", "HERE").
// The row has three fourteen-segment letters followed by two seven-segment day
// digits, so a label is up to five characters: three big, then two small. The small
// cells only have the stock small-font alphabet; other characters render blank.
// When labels are set, DATE shows each label for label_ms and then the local date for
// local_ms (default 5 s and 10 s; both adjustable, see set_timing). During a local phase
// of 10 s or more the date and weekday take turns every five seconds; a shorter one
// alternates them on successive cycles. With no labels the row keeps its normal behaviour.
#include <cctype>
#include <cstdint>
#include <cstring>

namespace esphome { namespace ecowitt_rf {

constexpr uint8_t DATE_LABEL_MAX = 3;
constexpr uint8_t DATE_LABEL_LEN = 5;
constexpr uint32_t DATE_LABEL_PHASE_MS = 5000;        // default per-label phase
constexpr uint32_t DATE_LOCAL_PHASE_MS = 10000;       // default local (date) phase
constexpr uint32_t DATE_PHASE_MIN_MS = 2000;
constexpr uint32_t DATE_PHASE_MAX_MS = 120000;

// Small-font code for a character, matching small_glyph(): digits 0..9, then
// A b C d E F H I L n O P U, o, minus; 0x1a is blank. Case is folded to whichever
// form the seven-segment cell can draw.
inline uint8_t date_label_small_code(char c) {
    if (c >= '0' && c <= '9') return uint8_t(c - '0');
    switch (std::toupper(static_cast<unsigned char>(c))) {
        case 'A': return 10; case 'B': return 11; case 'C': return 12; case 'D': return 13;
        case 'E': return 14; case 'F': return 15; case 'H': return 16; case 'I': return 17;
        case 'L': return 18; case 'N': return 19; case 'O': return 20; case 'P': return 21;
        case 'U': return 22; case '-': return 25;
        default: return 0x1a;
    }
}

struct DateLabels {
    char text[DATE_LABEL_MAX][DATE_LABEL_LEN + 1] = {};
    uint8_t count = 0;
    uint32_t label_ms = DATE_LABEL_PHASE_MS;
    uint32_t local_ms = DATE_LOCAL_PHASE_MS;

    // Clears the labels; the timing is a setting and stays.
    void clear() { std::memset(text, 0, sizeof(text)); count = 0; }
    // Phase lengths in milliseconds, clamped to 2..120 s.
    void set_timing(uint32_t label, uint32_t local) {
        auto clamp = [](uint32_t x) {
            return x < DATE_PHASE_MIN_MS ? DATE_PHASE_MIN_MS : x > DATE_PHASE_MAX_MS ? DATE_PHASE_MAX_MS : x;
        };
        label_ms = clamp(label);
        local_ms = clamp(local);
    }
    uint32_t cycle_ms() const { return count * label_ms + local_ms; }
    // Printable ASCII only, upper-cased, at most five characters; false leaves it unchanged.
    bool add(const char *s) {
        if (s == nullptr || count >= DATE_LABEL_MAX) return false;
        const size_t n = std::strlen(s);
        if (n == 0 || n > DATE_LABEL_LEN) return false;
        for (size_t i = 0; i < n; ++i)
            if (s[i] < 32 || s[i] > 126) return false;
        for (size_t i = 0; i < n; ++i)
            text[count][i] = char(std::toupper(static_cast<unsigned char>(s[i])));
        text[count][n] = '\0';
        ++count;
        return true;
    }
    // Phase 0..count-1 shows that label; phase == count shows weekday + day.
    uint8_t phase(uint32_t now_ms) const {
        if (!count) return 0;
        const uint32_t pos = now_ms % cycle_ms();
        return pos < count * label_ms ? uint8_t(pos / label_ms) : count;
    }
    // In the local phase: show the weekday (true) or month/day (false).
    bool local_weekday(uint32_t now_ms) const {
        if (!count) return false;
        const uint32_t cyc = cycle_ms();
        const uint32_t pos = now_ms % cyc;
        const uint32_t into = pos > count * label_ms ? pos - count * label_ms : 0;
        const uint32_t step = into / 5000u + (local_ms < 10000u ? now_ms / cyc : 0u);
        return (step & 1u) != 0;
    }
    // Split a label into the three big characters and two small-cell codes
    // (left small cell first). Missing characters are blank.
    void cells(uint8_t index, char big[4], uint8_t small[2]) const {
        const char *s = index < count ? text[index] : "";
        const size_t n = std::strlen(s);
        for (uint8_t i = 0; i < 3; ++i) big[i] = i < n ? s[i] : ' ';
        big[3] = '\0';
        small[0] = n > 3 ? date_label_small_code(s[3]) : 0x1a;
        small[1] = n > 4 ? date_label_small_code(s[4]) : 0x1a;
    }
};

}}  // namespace esphome::ecowitt_rf
