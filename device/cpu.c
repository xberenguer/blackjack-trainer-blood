/* ESP32-S3 CPU0. Match ESP-IDF v5.4.2 clk_tree_ll.h + rtc_clk.c for
 * the 80 -> 160 MHz step only. This preset keeps the loader's normal
 * bias, 480 MHz PLL, USB clock, APB, external memory and RF unchanged. */
#include "hw.h"

void cpu_start(void) {
    uint32_t current=SYS(0x10);
    if (((SYS(0x60)>>10)&3)!=1 || (current&7)!=4) return;
    /* Five regulator legs for 160 MHz. Change just the CPU divider,
     * then update the supported ROM time base before any further delay. */
    uint32_t power=REG(0x600081fc);
    REG(0x600081fc)=(power & ~(63u<<13)) | BIT(13);
    SYS(0x10)=current|1;
    SYS(0x60)&=~1023u;
    ((void (*)(uint32_t))0x40001a4cu)(80u*(1+(SYS(0x10)&3)));
}
