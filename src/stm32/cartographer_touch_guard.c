// Independent travel-time and detector-health guard for touch moves.
//
// This file may be distributed under the terms of the GNU GPLv3 license.
//
// The detector can miss a contact (very compliant contact, heavy ripple). This
// guard halts the move without relying on the detector deciding anything. All
// clock comparisons are wrap-safe for spans below 2^31 ticks.

#include "cartographer_touch_guard.h"

// Conversions without a usable approach slope before halting (~53 ms on V4).
#define GUARD_BLIND_SAMPLES 32u

static inline int
is_before(uint32_t a, uint32_t b)
{
    return (int32_t)(a - b) < 0;
}

void
carto_touch_guard_set(struct carto_touch_guard *g, uint32_t start_clock
                      , uint32_t end_clock, uint32_t settle_ticks)
{
    g->start_clock = start_clock;
    g->end_clock = end_clock;
    g->settle_ticks = settle_ticks;
    g->blind_count = 0;
    g->armed = 1;
}

uint8_t
carto_touch_guard_begin(struct carto_touch_guard *g
                        , struct carto_touch_guard *pending, uint32_t now
                        , uint32_t max_ticks)
{
    *g = *pending;
    pending->armed = 0;
    if (!g->armed)
        return CARTO_FAULT_NO_GUARD;
    // Reject stale, inverted and implausibly long windows
    if (!is_before(now, g->end_clock) || !is_before(g->start_clock, g->end_clock)
        || g->end_clock - now > max_ticks)
        return CARTO_FAULT_NO_GUARD;
    return 0;
}

int
carto_touch_guard_started(const struct carto_touch_guard *g, uint32_t now)
{
    return !is_before(now, g->start_clock);
}

uint8_t
carto_touch_guard_time(const struct carto_touch_guard *g, uint32_t now)
{
    return is_before(now, g->end_clock) ? 0 : CARTO_FAULT_TIME_LIMIT;
}

uint8_t
carto_touch_guard_health(struct carto_touch_guard *g
                         , const struct carto_touch *d, uint32_t now
                         , uint8_t conversions)
{
    if (is_before(now, g->start_clock + g->settle_ticks))
        return 0;
    if (d->cand_expired)
        return CARTO_FAULT_EXPIRED;
    if (!carto_touch_is_blind(d)) {
        g->blind_count = 0;
        return 0;
    }
    uint32_t count = (uint32_t)g->blind_count + conversions;
    g->blind_count = count > 255u ? 255u : count;
    return count >= GUARD_BLIND_SAMPLES ? CARTO_FAULT_BLIND : 0;
}
