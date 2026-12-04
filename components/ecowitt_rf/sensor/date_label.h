// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Short text labels for the bottom-left DATE row (for example "WILD", "HERE").
// The row has three fourteen-segment letters followed by two seven-segment day
// digits, so a label is up to five characters: three big, then two small. The small
// cells only have the stock small-font alphabet; other characters render blank.
// When labels are set, DATE rotates every five seconds through each label and then
// weekday + day of month. With no labels the row keeps its normal behaviour.
#include <cctype>
#include <cstdint>
#include <cstring>

namespace esphome { namespace ecowitt_rf {

constexpr uint8_t DATE_LABEL_MAX = 3;
constexpr uint8_t DATE_LABEL_LEN = 5;
constexpr uint32_t DATE_LABEL_PHASE_MS = 5000;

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

    void clear() { std::memset(text, 0, sizeof(text)); count = 0; }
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
        return count ? uint8_t((now_ms / DATE_LABEL_PHASE_MS) % (count + 1u)) : 0;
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
