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
    struct carto_touch_guard g = {0};
    carto_touch_init(&d, 1000);
    carto_touch_guard_set(&g, base, base + (uint32_t)limit * CONV, SETTLE);
    assert(carto_touch_guard_begin(&g, base - 1000, MAX_TICKS) == 0);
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
        f = carto_touch_guard_health(&g, &d, now);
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
    // Contact hidden inside heavy noise is halted by the blind check
    fill(s, 0, 300, 100); fill(s, 300, 1600, 0);
    r = run(s, 1600, 400, 1500, &at);
    assert(r != 0 && r != CARTO_FAULT_TIME_LIMIT && at < 360);
    // Very soft contact: something must stop it no later than the limit
    fill(s, 0, 300, 2000); fill(s, 300, 1600, 1600);
    r = run(s, 1600, 0, 900, &at);
    assert(r != 0 && at <= 900);
    // Standing still before the approach is not reported as blind
    struct carto_touch d;
    struct carto_touch_guard g = {0};
    carto_touch_init(&d, 1000);
    carto_touch_guard_set(&g, base, base + 1000u * CONV, SETTLE);
    for (int i = 0; i < 200; i++) {
        carto_touch_tick(&d, 33000000 + (i & 1), 1, 0);
        assert(!carto_touch_guard_health(&g, &d, base - (200u - i) * CONV));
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
        struct carto_touch_guard g = {0};
        // Fail closed: missing, expired, inverted and oversized windows
        assert(carto_touch_guard_begin(&g, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&g, base, base + 100, SETTLE);
        assert(carto_touch_guard_begin(&g, base + 100, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&g, base + 200, base + 100, SETTLE);
        assert(carto_touch_guard_begin(&g, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
        carto_touch_guard_set(&g, base, base + MAX_TICKS + 1, SETTLE);
        assert(carto_touch_guard_begin(&g, base, MAX_TICKS)
               == CARTO_FAULT_NO_GUARD);
    }
    printf("touch guard: all tests passed\n");
    return 0;
}
