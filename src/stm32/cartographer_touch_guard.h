// Independent travel-time and detector-health guard for touch moves.
//
// This file may be distributed under the terms of the GNU GPLv3 license.

#ifndef __STM32_CARTOGRAPHER_TOUCH_GUARD_H
#define __STM32_CARTOGRAPHER_TOUCH_GUARD_H

#include <stdint.h>
#include "cartographer_touch.h"

// The host fills a pending guard before every touch move. Starting the move
// consumes it into the active guard, which nothing can change afterwards.
struct carto_touch_guard {
    uint32_t start_clock;   // Planned start of the approach
    uint32_t end_clock;     // Latest time contact may be confirmed
    uint32_t settle_ticks;  // Ignore detector health this long after start
    uint8_t armed;
    uint8_t blind_count;    // Consecutive samples unable to open a candidate
};

void carto_touch_guard_set(struct carto_touch_guard *g, uint32_t start_clock
                           , uint32_t end_clock, uint32_t settle_ticks);

// Consume `pending` into `g` for a touch move starting at `now`. Returns 0 if
// ready, else a CARTO_FAULT_ code.
uint8_t carto_touch_guard_begin(struct carto_touch_guard *g
                                , struct carto_touch_guard *pending
                                , uint32_t now, uint32_t max_ticks);

// Returns 1 once the approach has started. The detector is not fed before that.
int carto_touch_guard_started(const struct carto_touch_guard *g, uint32_t now);

// Time limit. Must be called on every poll, with or without sensor data.
uint8_t carto_touch_guard_time(const struct carto_touch_guard *g, uint32_t now);

// Detector health. Call after each processed tick, with the number of
// conversions that tick represents (1 + lost conversions).
uint8_t carto_touch_guard_health(struct carto_touch_guard *g
                                 , const struct carto_touch *d, uint32_t now
                                 , uint8_t conversions);

#endif // __STM32_CARTOGRAPHER_TOUCH_GUARD_H
