// Independent travel-time and detector-health guard for touch moves.
//
// This file may be distributed under the terms of the GNU GPLv3 license.

#ifndef __STM32_CARTOGRAPHER_TOUCH_GUARD_H
#define __STM32_CARTOGRAPHER_TOUCH_GUARD_H

#include <stdint.h>
#include "cartographer_touch.h"

// Set by the host before every touch move, consumed by that one move.
struct carto_touch_guard {
    uint32_t start_clock;   // Planned start of the approach
    uint32_t end_clock;     // Latest time contact may be confirmed
    uint32_t settle_ticks;  // Ignore detector health this long after start
    uint8_t armed;
    uint8_t blind_count;    // Consecutive samples unable to open a candidate
};

void carto_touch_guard_set(struct carto_touch_guard *g, uint32_t start_clock
                           , uint32_t end_clock, uint32_t settle_ticks);

// Begin a touch move at `now`. Returns 0 if ready, else a CARTO_FAULT_ code.
uint8_t carto_touch_guard_begin(struct carto_touch_guard *g, uint32_t now
                                , uint32_t max_ticks);

// Time limit. Must be called on every poll, with or without sensor data.
uint8_t carto_touch_guard_time(const struct carto_touch_guard *g, uint32_t now);

// Detector health. Call after each processed conversion.
uint8_t carto_touch_guard_health(struct carto_touch_guard *g
                                 , const struct carto_touch *d, uint32_t now);

#endif // __STM32_CARTOGRAPHER_TOUCH_GUARD_H
