// SPDX-License-Identifier: GPL-3.0-only
#include "date_label.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace esphome::ecowitt_rf;
int main() {
    DateLabels labels;
    assert(labels.phase(123456) == 0 && labels.count == 0);
    assert(labels.add("wild") && labels.add("HERE"));
    // Five-second phases: WILD, HERE, then weekday + day, repeating.
    assert(labels.phase(0) == 0 && labels.phase(4999) == 0);
    assert(labels.phase(5000) == 1 && labels.phase(10000) == 2 && labels.phase(15000) == 0);
    char big[4];
    uint8_t small[2];
    labels.cells(0, big, small);
    assert(std::strcmp(big, "WIL") == 0 && small[0] == 13 && small[1] == 0x1a);  // d, blank
    labels.cells(1, big, small);
    assert(std::strcmp(big, "HER") == 0 && small[0] == 14 && small[1] == 0x1a);  // E, blank
    // Three letters only: both small cells blank; five letters fill both.
    DateLabels other;
    assert(other.add("FOR") && other.add("AbC12") && other.add("x"));
    other.cells(0, big, small);
    assert(std::strcmp(big, "FOR") == 0 && small[0] == 0x1a && small[1] == 0x1a);
    other.cells(1, big, small);
    assert(std::strcmp(big, "ABC") == 0 && small[0] == 1 && small[1] == 2);
    other.cells(2, big, small);
    assert(std::strcmp(big, "X  ") == 0);
    // Limits: count, length, empty and non-printable strings are refused unchanged.
    assert(!other.add("MORE") && other.count == 3);
    DateLabels bad;
    assert(!bad.add("TOOLONG") && !bad.add("") && !bad.add(nullptr) && !bad.add("A\tB"));
    assert(bad.count == 0);
    // Small cells fold case to what seven segments can draw; others go blank.
    assert(date_label_small_code('e') == 14 && date_label_small_code('D') == 13);
    assert(date_label_small_code('n') == 19 && date_label_small_code('-') == 25);
    assert(date_label_small_code('W') == 0x1a && date_label_small_code('R') == 0x1a);
    labels.clear();
    assert(labels.count == 0 && labels.phase(5000) == 0);
    std::puts("DATE-row labels: phases, big/small split, case folding and limits passed");
}
