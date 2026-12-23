// Runs the real V4 command and polling code against a simulated LDC1612, clock
// and trsync. Build and run: see test/touch_guard/run.sh
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stubs.h"
#include "cartograpgher_G431.c" // copied by run.sh so the stub headers win

#define CONV LDC_CONV_TICKS
#define MS (170000u)

uint32_t now;                   // Simulated MCU clock
// Like src/trsync.c: a trigger only counts while armed, and only once
static struct trsync ts[3];
static int ts_armed[3], ts_reason[3];
static int trig_reason;
static uint32_t trig_clock;
static struct timer *armed;
static int woken, i2c_reads, sensor_dead, sensor_err;
static uint32_t conv_start, last_read_conv, motion_start, contact_at;
static uint32_t sent_data;
static double after;            // Slope kept after contact

// Reading the clock costs time, so busy-wait loops make progress
uint32_t timer_read_time(void) { return now += 20; }
void irq_disable(void) {}
void irq_enable(void) {}
int sched_is_shutdown(void) { return 0; }
void sched_wake_task(struct task_wake *w) { (void)w; woken = 1; }
int sched_check_wake(struct task_wake *w)
{ (void)w; int r = woken; woken = 0; return r; }
void sched_del_timer(struct timer *t) { if (armed == t) armed = NULL; }
void sched_add_timer(struct timer *t) { armed = t; }
struct trsync *trsync_oid_lookup(uint8_t oid) { return &ts[oid]; }
void trsync_do_trigger(struct trsync *t, uint8_t reason)
{
    int i = t - ts;
    if (!ts_armed[i])
        return;
    ts_armed[i] = 0;
    ts_reason[i] = reason;
    if (!trig_reason) {
        trig_reason = reason;
        trig_clock = now;
    }
}
void test_sendf(const char *fmt, ...)
{
    if (strncmp(fmt, "cartographer_data", 17))
        return;
    va_list a;
    va_start(a, fmt);
    (void)va_arg(a, uint32_t);
    sent_data = va_arg(a, uint32_t);
    va_end(a);
}

static uint32_t
sensor_value(uint32_t conv)
{
    int32_t t = (int32_t)(conv_start + conv * CONV - motion_start);
    double steps = t > 0 ? (double)t / CONV : 0;
    double c = (double)(int32_t)(contact_at - motion_start) / CONV;
    if (steps > c)
        steps = c + (steps - c) * after;
    return 33000000u + (uint32_t)(steps * 2000.0);
}

int
i2c_dev_read(struct i2cdev_s *d, uint8_t rl, uint8_t *reg, uint8_t n
             , uint8_t *out)
{
    (void)d; (void)rl; (void)n;
    i2c_reads++;
    now += 60 * 170;
    uint32_t conv = (now - conv_start) / CONV;
    uint32_t v = sensor_value(conv);
    uint16_t r = 0;
    if (*reg == LDC_REG_STATUS)
        r = (!sensor_dead && conv != last_read_conv ? LDC_STATUS_UNREAD0 : 0)
            | (sensor_err ? 0x2000 : 0);
    else if (*reg == 0)
        r = v >> 16, last_read_conv = conv;
    else
        r = v;
    out[0] = r >> 8;
    out[1] = r;
    return 0;
}

static void
run_until(uint32_t end)
{
    while ((int32_t)(end - now) > 0 && !trig_reason) {
        if (!woken) {
            if (!armed)
                return;
            if ((int32_t)(armed->waketime - now) > 0)
                now = armed->waketime;
            struct timer *t = armed;
            armed = NULL;
            t->func(t);
        }
        idm_poll_task();
    }
}

static void
reset(uint32_t start)
{
    now = start;
    command_idm_stop_home(NULL);
    memset(ts_reason, 0, sizeof(ts_reason));
    trig_reason = i2c_reads = sensor_dead = sensor_err = 0;
    conv_start = start;
    last_read_conv = 0;
    motion_start = start + 250 * MS;
    contact_at = motion_start + 1000 * MS;
    after = 0.4;
}

static void
guard(uint32_t from, uint32_t to)
{
    uint32_t a[] = {from, to};
    command_cartographer_touch_guard(a);
}

static void
home_oid(int oid, int touch)
{
    ts_armed[oid] = 1;
    uint32_t a[] = {oid, 1, 0, 1000, touch};
    command_idm_home(a);
}

static void
home(int touch)
{
    home_oid(1, touch);
}

static void
suite(uint32_t start)
{
    // Contact fires with the endstop reason, shortly after touching
    reset(start);
    guard(motion_start, motion_start + 1300 * MS);
    home(1);
    run_until(start + 3000 * MS);
    assert(trig_reason == 1 && touch_state.fired && !touch_state.fault);
    assert((int32_t)(trig_clock - contact_at) > 0
           && trig_clock - contact_at < 30 * MS);

    // The previous guard is not reused; refusal needs no sensor access
    reset(start);
    home(1);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_NO_GUARD
           && !i2c_reads);

    // A guard left over from an aborted sequence is dropped by stop_home
    reset(start);
    guard(motion_start, motion_start + 1300 * MS);
    command_idm_stop_home(NULL);
    home(1);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_NO_GUARD);

    // Neither does it survive a shutdown
    reset(start);
    guard(motion_start, motion_start + 1300 * MS);
    idm_shutdown();
    home(1);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_NO_GUARD);

    // No contact: stopped at the deadline
    reset(start);
    after = 1.0;
    guard(motion_start, motion_start + 1300 * MS);
    home(1);
    run_until(start + 4000 * MS);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_TIME_LIMIT);
    assert(trig_clock - (motion_start + 1300 * MS) < 2 * MS);

    // A guard sent mid-move cannot extend the active deadline
    reset(start);
    after = 1.0;
    guard(motion_start, motion_start + 1300 * MS);
    home(1);
    run_until(motion_start + 500 * MS);
    guard(motion_start, motion_start + 5000 * MS);
    run_until(start + 8000 * MS);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_TIME_LIMIT);
    assert(trig_clock - (motion_start + 1300 * MS) < 2 * MS);

    // A second home command stops the running move and is itself refused, also
    // when it asks for scan homing or brings a valid guard
    for (int touch = 0; touch < 2; touch++) {
        reset(start);
        guard(motion_start, motion_start + 1300 * MS);
        home(1);
        run_until(motion_start + 500 * MS);
        guard(motion_start, motion_start + 5000 * MS);
        home_oid(2, touch);
        assert(ts_reason[1] == 3 && ts_reason[2] == 3);
        assert(touch_state.fault == CARTO_FAULT_BUSY);
        command_idm_stop_home(NULL);
    }

    // Motion starting 60 ms later than announced is not mistaken for a fault
    reset(start);
    guard(motion_start - 60 * MS, motion_start + 1300 * MS);
    home(1);
    run_until(start + 3000 * MS);
    assert(trig_reason == 1 && (int32_t)(trig_clock - contact_at) > 0);

    // Sensor stops converting mid-move: halted within ~10 ms
    reset(start);
    guard(motion_start, motion_start + 1300 * MS);
    home(1);
    run_until(motion_start + 500 * MS);
    assert(!trig_reason);
    sensor_dead = 1;
    run_until(start + 4000 * MS);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_SENSOR);
    assert(trig_clock - (motion_start + 500 * MS) < 12 * MS);

    // Sensor dead from the start: refused before the approach begins
    reset(start);
    sensor_dead = 1;
    guard(motion_start, motion_start + 1300 * MS);
    home(1);
    run_until(start + 4000 * MS);
    assert(trig_reason == 3 && touch_state.fault == CARTO_FAULT_SENSOR);
    assert((int32_t)(trig_clock - motion_start) < 0);

    // Error-flagged conversions are marked in the host stream
    reset(start);
    uint32_t en[] = {1}, dis[] = {0};
    command_idm_stream(en);
    run_until(start + 20 * MS);
    assert(!(sent_data & DATA_INVALID_FLAG));
    sensor_err = 1;
    run_until(start + 40 * MS);
    assert(sent_data & DATA_INVALID_FLAG);
    command_idm_stream(dis);
}

int
main(void)
{
    uint32_t starts[] = {1000000u, 0x7ff00000u, 0xfffff000u, 0u - 600 * MS};
    now = starts[0];
    idm_init();
    for (int i = 0; i < 4; i++)
        suite(starts[i]);
    printf("touch polling: all tests passed\n");
    return 0;
}
