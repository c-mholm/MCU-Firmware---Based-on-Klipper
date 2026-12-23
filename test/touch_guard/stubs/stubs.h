// Minimal host stand-ins for the MCU headers used by cartograpgher_G431.c
#ifndef TEST_STUBS_H
#define TEST_STUBS_H
#include <stddef.h>
#include <stdint.h>
#define DECL_CONSTANT(n, v)
#define DECL_COMMAND(f, m)
#define DECL_TASK(f)
#define DECL_INIT(f)
#define DECL_SHUTDOWN(f)
#define CONFIG_CANSERIAL 1
#define GPIO(p, n) (((p) - 'A') * 16 + (n))
enum { SF_DONE, SF_RESCHEDULE };
struct timer { uint_fast8_t (*func)(struct timer *); uint32_t waketime; };
struct task_wake { uint8_t wake; };
struct gpio_adc { int x; };
struct gpio_out { int x; };
struct gpio_pwm { int x; };
struct trsync { int x; };
struct i2cdev_s { int i2c_hw; uint8_t flags; };
extern uint32_t now;
uint32_t timer_read_time(void);
static inline uint32_t timer_from_us(uint32_t us) { return us * 170u; }
static inline uint8_t timer_is_before(uint32_t a, uint32_t b)
{ return (int32_t)(a - b) < 0; }
void irq_disable(void);
void irq_enable(void);
int sched_is_shutdown(void);
void sched_wake_task(struct task_wake *w);
int sched_check_wake(struct task_wake *w);
void sched_del_timer(struct timer *t);
void sched_add_timer(struct timer *t);
struct trsync *trsync_oid_lookup(uint8_t oid);
void trsync_do_trigger(struct trsync *ts, uint8_t reason);
void test_sendf(const char *fmt, ...);
#define sendf test_sendf
int i2c_dev_read(struct i2cdev_s *d, uint8_t rl, uint8_t *reg, uint8_t n
                 , uint8_t *out);
static inline int i2c_dev_write(struct i2cdev_s *d, uint8_t n, uint8_t *b)
{ (void)d; (void)n; (void)b; return 0; }
static inline void i2c_shutdown_on_err(int r) { (void)r; }
static inline int i2c_setup(int b, int r, int a)
{ (void)b; (void)r; (void)a; return 0; }
static inline void *alloc_chunk(size_t n)
{ static uint64_t mem[8]; (void)n; return mem; }
static inline struct gpio_out gpio_out_setup(int p, int v)
{ (void)p; (void)v; now += 200; return (struct gpio_out){0}; }
static inline void gpio_out_write(struct gpio_out g, int v) { (void)g; (void)v; }
static inline struct gpio_pwm gpio_pwm_setup(int p, int c, int v)
{ (void)p; (void)c; (void)v; now += 60000 * 170; return (struct gpio_pwm){0}; }
static inline struct gpio_adc gpio_adc_setup(int p)
{ (void)p; return (struct gpio_adc){0}; }
static inline uint32_t gpio_adc_sample(struct gpio_adc g) { (void)g; return 0; }
static inline uint16_t gpio_adc_read(struct gpio_adc g) { (void)g; return 2000; }
static inline void gpio_adc_cancel_sample(struct gpio_adc g) { (void)g; }
#endif
