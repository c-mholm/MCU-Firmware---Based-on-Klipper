// Host unit test for the touch guard. Build and run: see test/touch_guard/run.sh
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cartographer_touch_guard.h"

#define MHZ 170u
#define CONV 280096u
#define MAX_TICKS (10000000u * MHZ)
#define SETTLE (200000u * MHZ)

static uint32_t base;

// Feed slopes through detector and guard; returns fault code, 0xff if fired.
static int
run(const int32_t *slope, int n, int32_t noise, int limit, int *at)
{
    struct carto_touch d;
    struct carto_touch_guard g = {0}, p = {0};
    carto_touch_init(&d, 1000);
    carto_touch_guard_set(&p, base, base + (uint32_t)limit * CONV, SETTLE);
    assert(carto_touch_guard_begin(&g, &p, base - 1000, MAX_TICKS) == 0);
    assert(!p.armed);
    int32_t x = 33000000;
    for (int i = 0; i < n; i++) {
        uint32_t now = base + (uint32_t)i * CONV;
        *at = i;
        int f = carto_touch_guard_time(&g, now);
        if (f)
            return f;
        x += slope[i];
        if (carto_touch_tick(&d, x + ((i & 1) ? noise : -noise), 1, 0))
            return 0xff;
        if (d.fault)
            return d.fault;
        f = carto_touch_guard_health(&g, &d, now, 1);
        if (f)
            return f;
    }
    return 0;
}

static void
fill(int32_t *s, int from, int to, int32_t v)
{
    for (int i = from; i < to; i++)
        s[i] = v;
}

static void
suite(void)
{
    int32_t s[1600];
    int at, r;
    // Normal contact still fires promptly
    fill(s, 0, 300, 2000); fill(s, 300, 1600, 700);
    r = run(s, 1600, 0, 1500, &at);
    assert(r == 0xff && at >= 300 && at < 320);
    // Clean approach with no contact stops at the time limit
    fill(s, 0, 1600, 2000);
    r = run(s, 1600, 0, 700, &at);
    assert(r == CARTO_FAULT_TIME_LIMIT && at == 700);
    // Contact hidden inside heavy noise is halted by the blind check, 32
    // conversions after the health check starts
    fill(s, 0, 300, 100); fill(s, 300, 1600, 0);
    r = run(s, 1600, 400, 1500, &at);
    int settled = (SETTLE + CONV - 1) / CONV;
    assert(r == CARTO_FAULT_BLIND && at == settled + 31);
    // Contact that keeps 88% of the slope opens a candidate that never confirms
    fill(s, 0, 300, 2000); fill(s, 300, 1600, 0);
    struct carto_touch d;
    struct carto_touch_guard g = {0}, p = {0};
    for (int gap = 0; gap < 2; gap++) {
        // Force a candidate at its age limit, then let it expire. With gap=1
        // the expiry happens on an interpolated step and must survive the tick
        carto_touch_init(&d, 1000);
        int32_t x = 33000000;
        for (int i = 0; i < 200; i++)
            carto_touch_tick(&d, x += 2000, 1, 0);
        d.cand_age = 112;
        d.cand_slope = 2000;
        d.cand_deficit_need = 1 << 28;
        d.cand_pred_anchor = x + 1000;
        carto_touch_tick(&d, x + 2000 * (1 + gap), 1, gap);
        assert(d.cand_expired && !d.fired);
        carto_touch_guard_set(&p, base, base + 1000u * CONV, SETTLE);
        assert(!carto_touch_guard_begin(&g, &p, base, MAX_TICKS));
        assert(carto_touch_guard_health(&g, &d, base + 200u * CONV, 1 + gap)
               == CARTO_FAULT_EXPIRED);
    }
    // Very soft contact is never reported as sensor loss and always stops
    fill(s, 0, 300, 2000); fill(s, 300, 1600, 1600);
    r = run(s, 1600, 0, 900, &at);
    assert((r == 0xff || r == CARTO_FAULT_EXPIRED
            || r == CARTO_FAULT_TIME_LIMIT) && at >= 300 && at <= 900);
    // Health is not judged before the approach has settled
    carto_touch_init(&d, 1000);
    for (int i = 0; i < 200; i++) {
        assert(!carto_touch_tick(&d, 33000000 + (i & 1), 1, 0));
        assert(!carto_touch_guard_health(&g, &d, base - (200u - i) * CONV, 1));
    }
}

int
main(void)
{
    // Includes a window that crosses the 32-bit clock wrap
    uint32_t bases[] = {1000000u, 0x7fffff00u, 0xfff00000u, 0xffffffffu};
    for (int i = 0; i < 4; i++) {
        base = bases[i];
        suite();
        struct carto_touch_guard g = {0}, p = {0};
        // Fail closed: missing, expired, inverted and oversized windows
        assert(carto_touch_guard_begin(&g, &p, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&p, base, base + 100, SETTLE);
        assert(carto_touch_guard_begin(&g, &p, base + 100, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&p, base + 200, base + 100, SETTLE);
        assert(carto_touch_guard_begin(&g, &p, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&p, base, base + MAX_TICKS + 1, SETTLE);
        assert(carto_touch_guard_begin(&g, &p, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
    }
    printf("touch guard: all tests passed\n");
    return 0;
}
