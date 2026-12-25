#ifndef BJ_HW_H
#define BJ_HW_H
#include "device.h"
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define BIT(n) (1u << (n))
#define SYS(off) REG(0x600c0000u+(off))
#define GPIO(off) REG(0x60004000u+(off))
#define PINBIT(n) BIT((n)&31u)
#define MUX(n) REG(0x60009004u+4u*(n))
static inline void wait_us(uint32_t us) {
    ((void (*)(uint32_t))(uintptr_t)0x40000600u)(us);
}
static inline uint32_t cycles(void) {
    uint32_t t;
    __asm__ volatile("rsr.ccount %0" : "=a"(t));
    return t;
}
static inline void high(unsigned n) { GPIO(n < 32 ? 0x08u : 0x14u) = PINBIT(n); }
static inline void low(unsigned n)  { GPIO(n < 32 ? 0x0cu : 0x18u) = PINBIT(n); }
static inline void route_pin(unsigned n, unsigned sig) {
    GPIO(0x554u + 4u*n) = sig | BIT(10); /* output enabled through GPIO_ENABLE */
}
void prepare_pin(unsigned n, int output, int initial);
void pm_checkpoint(unsigned stage);
int pm_read(unsigned addr, uint8_t reg, uint8_t *p, unsigned count);
int pm_write(unsigned addr, uint8_t reg, uint8_t value);
int pm_update(uint8_t reg, uint8_t mask, uint8_t value);
void cpu_start(void);
void board_init(void);
void board_present(void);
uint32_t board_buttons(void);
void board_status(void);
void usb_service(void);
void audio_init(void);
void audio_test_mute(void);
void audio_before_render(void);
void audio_status(void);
void audio_service(void);
void audio_interrupt(void);
void audio_dispatch(void);
void audio_reset(void);
extern int pmic_ok;
#endif
