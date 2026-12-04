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
    // Default timing: 5 s per label, then 10 s of local date; repeating every 20 s.
    assert(labels.phase(0) == 0 && labels.phase(4999) == 0);
    assert(labels.phase(5000) == 1 && labels.phase(10000) == 2 && labels.phase(19999) == 2);
    assert(labels.phase(20000) == 0);
    // A 10 s local phase shows month/day, then weekday, every cycle.
    assert(!labels.local_weekday(10000) && !labels.local_weekday(14999) && labels.local_weekday(15000));
    assert(!labels.local_weekday(30000) && labels.local_weekday(35000));
    // Adjustable: 8 s labels, 4 s local; a short local phase alternates per cycle.
    labels.set_timing(8000, 4000);
    assert(labels.cycle_ms() == 20000 && labels.phase(7999) == 0 && labels.phase(8000) == 1);
    assert(labels.phase(16000) == 2 && labels.phase(20000) == 0);
    assert(labels.local_weekday(16000) != labels.local_weekday(36000));
    // Clamped to 2..120 s; clearing the labels keeps the timing.
    labels.set_timing(100, 999999);
    assert(labels.label_ms == DATE_PHASE_MIN_MS && labels.local_ms == DATE_PHASE_MAX_MS);
    labels.set_timing(DATE_LABEL_PHASE_MS, DATE_LOCAL_PHASE_MS);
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
    labels.set_timing(3000, 7000);
    labels.clear();
    assert(labels.count == 0 && labels.phase(5000) == 0 && labels.label_ms == 3000);
    std::puts("DATE-row labels: phases, big/small split, case folding and limits passed");
}
