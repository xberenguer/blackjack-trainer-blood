/* ESP32-S3-PICO-1, 8 MiB octal PSRAM on CS1. One early call on CPU0,
 * before DMA, interrupts or the second CPU. Only volatile configuration.
 * Hardware references: esp-hal 1.2.2 src/psram/esp32s3.rs (octal_spi_impl),
 * esp32s3 0.36.0 SPI0/SPI1 PAC, ESP-IDF esp32s3.rom.ld and ext_mem_defs.h.
 * All code running while changing the shared MSPI clock or suspending
 * the data cache uses ROM, IRAM literals/code and the internal stack. */
#include "hw.h"
#define IRAM __attribute__((section(".iram.psram"),noinline))
#define SPI0(off) REG(0x60003000u+(off))
#define SPI1(off) REG(0x60002000u+(off))
#define MMU(i) REG(0x600c5000u+4u*(i))
#define DBUS 0x3c000000u
#define INVALID BIT(14)
#define SPIRAM BIT(15)
enum { PAGE_BYTES=65536, PAGES=32, PAGE_WORDS=PAGE_BYTES/4, MMU_LAST=511 };

/* Only mode-register operations, 16-bit command and 32-bit address.
 * CS mask 2 selects the RAM. Never issue flash commands on CS0. */
typedef void (*opi_cmd)(uint32_t,uint8_t,uint32_t,uint32_t,uint32_t,uint32_t,
                        uint32_t,const uint8_t *,uint32_t,uint8_t *,uint32_t,
                        uint32_t,_Bool);
#define OPI ((opi_cmd)0x400008b8u)
static IRAM uint32_t mode_read(unsigned address) {
    uint32_t value=0;
    OPI(1,7,0x4040,16,address,32,18,NULL,0,(uint8_t *)&value,16,2,0);
    return value & 0xffffu;
}

/* The supplied OPI configuration requires a 160 MHz MSPI core. Keep the
 * loader's effective clock on each flash interface. If the core starts at
 * 80 MHz, double each divider. Otherwise leave the 160 MHz dividers alone. */
static IRAM uint32_t flash_divider(uint32_t core,uint32_t clock) {
    if (core==2) return clock;
    if (core!=0) return 0;
    uint32_t n=(clock&BIT(31)) ? 1:1+((clock>>16)&255);
    if (n>128) return 0;
    return ((2*n-1)<<16)|((n-1)<<8)|(2*n-1);
}
static IRAM int configure_ram(void) {
    uint32_t core=SPI0(0xec), clk0=SPI0(0x14), clk1=SPI1(0x14), ram=SPI0(0x50);
    uint32_t high0=flash_divider(core&3,clk0), high1=flash_divider(core&3,clk1);
    if (!high0 || !high1 || (SPI0(0xe0)&1) || (SPI0(0xdc)&BIT(16))) return 0;
    uint32_t ctrl=SPI1(8), ddr=SPI1(0xe0), misc=SPI1(0x34);
    uint32_t user=SPI1(0x18), user1=SPI1(0x1c), user2=SPI1(0x20);

    ((void (*)(void))0x40000894u)(); /* esp_rom_opiflash_pin_config */
    SPI0(0x3fc)|=31; /* clock drivers */
    for (unsigned i=27;i<=37;i++) {
        if (i!=29 && i!=30) MUX(i)|=3u<<10;
    }
    MUX(26)=(MUX(26)&~(7u<<12))|(3u<<10); /* SPICS1 */
    SPI0(0xdc)=(SPI0(0xdc)&~((63u<<25)|4095u))|(2u<<25)|(3u<<7)|(3u<<2)|3u;

    /* Both flash clocks and the RAM clock are temporarily 80/4 MHz. */
    SPI0(0xec)=core&~3u;
    SPI0(0x14)=0x30103;
    SPI1(0x14)=0x30103;
    SPI0(0x50)=0x30103;
    SPI1(0xe0)=ddr|BIT(1);
    ((void (*)(uint32_t,_Bool,_Bool))0x4000093cu)(1,0,0); /* DTR, no swapping */
    uint32_t mr01=mode_read(0), mr23=mode_read(2);
    int ok=((mr01>>8)&31)==0x0d && (mr23&7)==3; /* AP, 64 Mbit */
    if (ok) {
        /* Fixed latency, read latency code 2 and drive strength code 0. */
        uint32_t mode=(mr01&~63u)|0x28;
        OPI(1,7,0xc0c0,16,0,32,0,(const uint8_t *)&mode,16,NULL,0,2,0);
        ok=mode_read(0)==mode && mode_read(2)==mr23;
    }
    SPI1(0x18)=user;
    SPI1(0x1c)=user1;
    SPI1(0x20)=user2;
    SPI1(8)=ctrl;
    SPI1(0x34)=misc;
    SPI1(0xe0)=ddr;
    SPI0(0xec)=ok ? (core&~3u)|2u:core;
    SPI0(0x14)=ok ? high0:clk0;
    SPI1(0x14)=ok ? high1:clk1;
    SPI0(0x50)=ok ? 0x10001:ram;
    if (ok) {
        /* Octal DDR read/write, 16-bit commands, 32-bit addresses,
         * 18 read and 8 write dummy bits. Leave flash protocol unchanged. */
        SPI0(0x4c)=(SPI0(0x4c)&0x0fff0000u)|0xf0008080u;
        SPI0(0x48)=(SPI0(0x48)&0x0fff0000u)|0xf0000000u;
        SPI0(0xe4)=(SPI0(0xe4)&~15u)|3u;
        SPI0(0x44)|=31u<<18;
        SPI0(0x40)=(SPI0(0x40)&~((63u<<22)|(63u<<14)|(63u<<6)))|
                    (7u<<22)|BIT(21)|BIT(20)|(31u<<14)|(17u<<6)|
                    BIT(5)|BIT(4)|BIT(3)|BIT(0);
    }
    __asm__ volatile("memw; isync" ::: "memory");
    return ok;
}

static IRAM int map_ram(unsigned first) {
    typedef int (*map_fn)(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t,uint32_t);
    ((void (*)(void))0x400018b4u)(); /* Cache_Suspend_DCache */
    int rc=((map_fn)0x400019b0u)(SPIRAM,DBUS+first*PAGE_BYTES,0,64,PAGES,0);
    if (!rc) REG(0x600c4004u)&=~3u; /* EXTMEM_DCACHE_CTRL1 */
    ((void (*)(uint32_t))0x400018c0u)(0);
    __asm__ volatile("memw; isync" ::: "memory");
    if (rc) return 0;
    for (unsigned i=0;i<PAGES;i++)
        if ((MMU(first+i)&0xffffu)!=(SPIRAM|i)) return 0;
    return 1;
}

/* Ensure the test reaches the physical device, even on cache hits. */
static IRAM void flush(uint32_t address) {
    uint32_t autoload=((uint32_t (*)(void))0x40001734u)();
    ((void (*)(uint32_t,uint32_t))0x400016c8u)(address,PAGE_BYTES);
    ((void (*)(uint32_t))0x40001740u)(autoload);
    ((void (*)(uint32_t,uint32_t))0x400016b0u)(address,PAGE_BYTES);
}
static int memory_test(volatile uint32_t *base) {
    /* Unique word per address across the entire allocation. Complete
     * each write pass before reading, to catch mirrored pages too. */
    for (unsigned pass=0;pass<2;pass++) {
        uint32_t mask=pass ? UINT32_MAX:0;
        for (unsigned p=0;p<PAGES;p++) {
            device_feed();
            unsigned start=p*PAGE_WORDS;
            for (unsigned i=start;i<start+PAGE_WORDS;i++)
                base[i]=((i+1)*0x9e3779b9u)^mask;
            flush((uintptr_t)&base[start]);
        }
        for (unsigned p=0;p<PAGES;p++) {
            device_feed();
            unsigned start=p*PAGE_WORDS;
            for (unsigned i=start;i<start+PAGE_WORDS;i++)
                if (base[i]!=(((i+1)*0x9e3779b9u)^mask)) return 0;
        }
    }
    for (unsigned p=0;p<PAGES;p++) {
        device_feed();
        for (unsigned i=0;i<PAGE_WORDS;i++) base[p*PAGE_WORDS+i]=0;
    }
    return 1;
}

int32_t *study_memory(void) {
    static int attempted;
    static int32_t *memory;
    if (attempted) return memory;
    attempted=1;
    /* Read-only package and PSRAM capacity fields, as in esptool. */
    if (((REG(0x60007050u)>>21)&7)!=1 || ((REG(0x60007054u)>>3)&3)!=1 ||
        (REG(0x60007058u)&BIT(19))) return NULL;

    /* IROM and DROM share one MMU. Avoid all 6 MiB allowed by sticks3.ld
     * and all live pages, even after holes. The loader owns the last slot.
     * Reject pre-existing PSRAM mappings rather than aliasing physical RAM. */
    unsigned first=96;
    for (unsigned i=0;i<=MMU_LAST;i++) {
        uint32_t entry=MMU(i);
        if (entry&INVALID) continue;
        if (entry&SPIRAM) return NULL;
        if (i>=first && i<MMU_LAST) first=i+1;
    }
    if (first+PAGES>MMU_LAST || !configure_ram() || !map_ram(first)) return NULL;
    uintptr_t address=DBUS+first*PAGE_BYTES;
    if (memory_test((volatile uint32_t *)address)) memory=(int32_t *)address;
    return memory;
}
