/* Waveshare ESP32-S3-Touch-AMOLED-1.75C, CO5300 466x466.
 * Board configuration follows the supplied v0.12.24 round firmware.
 * ESP32-S3 SPI2 + GDMA TX0 only. PSRAM is never a DMA endpoint. */
#include "hw.h"
#include "round_board.h"

enum {
    BLUE=3, GREY=0, TOUCH_RESET=2, AMP=46, SCL=14, SDA=15,
    RESET=1, CS=12, CLK=38, D0=4, D1=5, D2=6, D3=7,
    PMIC=0x34, IMU=0x6b, MIC=0x40, CODEC=0x18, WIDTH=466, ROWS=8
};
int pmic_ok;
static uint8_t brightness=255, flip, panel_ok, panel_on, early;
static unsigned io_errors, bus_stuck, spi_errors, spi_fault, pushes, pm_stage;

void prepare_pin(unsigned pin,int output,int initial) {
    GPIO(pin < 32 ? 0x28u:0x34u)=PINBIT(pin);
    if (initial) high(pin); else low(pin);
    GPIO(0x74u+4u*pin)&=~BIT(2);
    route_pin(pin,256);
    uint32_t pad=MUX(pin)&~((7u<<12)|(7u<<7)|BIT(1));
    MUX(pin)=pad|BIT(12)|(output ? 0:BIT(9));
    if (output) GPIO(pin < 32 ? 0x24u:0x30u)=PINBIT(pin);
}

void board_early(void) {
    if (early) return;
    prepare_pin(TOUCH_RESET,1,0);
    prepare_pin(AMP,1,0);
    prepare_pin(BLUE,0,0); /* external bias, large left key, active high */
    prepare_pin(GREY,0,0);
    MUX(GREY)|=BIT(8); /* small right key, active low */
    early=1;
}

uint32_t board_buttons(void) {
    uint32_t sample=GPIO(0x3c);
    return ((sample>>BLUE)&1u)|((!(sample&BIT(GREY)))<<1);
}

/* GPIO14/15 are in the low GPIO bank. Latches stay low throughout.
 * Output disable releases each line, with stretch and bus recovery bounded. */
static void line(unsigned pin,int release) {
    GPIO(release ? 0x28u:0x24u)=BIT(pin);
    wait_us(5);
}
static int up(unsigned pin) { return (GPIO(0x3c)&BIT(pin))!=0; }
static int raise_clock(void) {
    line(SCL,1);
    for (unsigned k=0;k<400;k++) {
        if (up(SCL)) return 1;
        wait_us(3);
    }
    return 0;
}
static void stop_bus(void) { line(SDA,0); (void)raise_clock(); line(SDA,1); }
static int start_bus(void) {
    line(SDA,1);
    if (!raise_clock() || !up(SDA)) return 0;
    line(SDA,0); line(SCL,0);
    return 1;
}
static int idle_bus(void) {
    line(SDA,1);
    if (!raise_clock()) return 0;
    if (up(SDA)) return 1;
    for (unsigned k=0;k<9 && !up(SDA);k++) {
        line(SCL,0);
        if (!raise_clock()) return 0;
    }
    line(SCL,0);
    stop_bus();
    return up(SCL) && up(SDA);
}
static int pulse(unsigned bit) {
    line(SDA,bit);
    int b=raise_clock() ? up(SDA):-1;
    line(SCL,0);
    return b;
}
static int send8(unsigned v) {
    for (unsigned b=128;b;b>>=1) if (pulse(v&b)<0) return 0;
    return pulse(1)==0;
}
static int read_byte(unsigned addr,uint8_t reg,uint8_t *value) {
    unsigned v=0;
    int ok=start_bus() && send8(addr<<1) && send8(reg) && start_bus() && send8((addr<<1)|1);
    for (unsigned i=0;i<8 && ok;i++) {
        int bit=pulse(1);
        if (bit<0) ok=0;
        else v=(v<<1)|(unsigned)bit;
    }
    if (ok) ok=pulse(1)>=0; /* NACK ends a single-byte read */
    stop_bus();
    if (ok) *value=(uint8_t)v;
    return ok;
}
int pm_write(unsigned addr,uint8_t reg,uint8_t value) {
    /* Never write the AXP2101, M5PM1 or touch controller. */
    if (!pmic_ok || (addr!=CODEC && !(addr==IMU && (reg==2 || reg==8)) &&
        !(addr==MIC && ((reg>=0x47 && reg<=0x4c) || reg==1 || reg==6)))) return 0;
    int ok=start_bus() && send8(addr<<1) && send8(reg) && send8(value);
    stop_bus();
    if (!ok) ++io_errors;
    return ok;
}
static void power_init(void) {
    prepare_pin(SDA,0,0); MUX(SDA)|=BIT(8);
    prepare_pin(SCL,0,0); MUX(SCL)|=BIT(8);
    wait_us(5000);
    uint8_t id;
    if (!idle_bus()) { ++bus_stuck; return; }
    pmic_ok=read_byte(PMIC,3,&id);
    if (!pmic_ok) { ++io_errors; return; }
    /* Preserve all rails, power-key, charger and LED settings. Put the
     * unused inertial sensor and microphone front end to sleep if present. */
    if (read_byte(IMU,0,&id) && id==5) {
        if (read_byte(IMU,8,&id)) (void)pm_write(IMU,8,id&~3u);
        if (read_byte(IMU,2,&id)) (void)pm_write(IMU,2,id|2);
    }
    if (read_byte(MIC,1,&id)) {
        for (unsigned i=0x47;i<=0x4c;i++) (void)pm_write(MIC,i,0xff);
        (void)pm_write(MIC,1,0x7f);
        (void)pm_write(MIC,6,7);
    }
}
void pm_checkpoint(unsigned stage) { pm_stage=stage; }

#define SPI(off) REG(0x60024000u+(off))
#define TX0(off) REG(0x6003f000u+(off))
struct tx_link {
    volatile uint32_t flags;
    const void *data;
    struct tx_link *next;
};
_Static_assert(sizeof(struct tx_link)==12,"ESP32-S3 descriptor format");
static struct tx_link links[2] __attribute__((aligned(16)));
static uint16_t stripe[ROWS][WIDTH] __attribute__((aligned(16)));
_Static_assert(sizeof(stripe)==7456,"Eight rows fit in two GDMA descriptors");

static void poll(void) {
    round_poll_buttons();
    audio_service();
    usb_service();
}
static int stop_panel(unsigned fault) {
    /* Abort this channel only. Never disturb the independent I2S stream. */
    high(CS); route_pin(CS,256);
    TX0(0x80)|=BIT(20);
    TX0(0x60)=BIT(0);
    SPI(0x30)=0;
    low(RESET);
    panel_ok=panel_on=0;
    spi_fault=fault;
    ++spi_errors;
    return 0;
}
static int wait_clear(uint32_t bit,int service) {
    for (unsigned i=0;i<50000;i++) {
        if (!(SPI(0)&bit)) return 1;
        if (service && !(i&127)) poll();
    }
    return 0;
}
static void sio(unsigned pin,unsigned signal) {
    /* The SPI peripheral owns output enable on each bidirectional line.
     * Unused lanes stay released during the single-line command phases. */
    prepare_pin(pin,0,0);
    GPIO(0x154+4*signal)=BIT(7)|pin;
    GPIO(0x554+4*pin)=signal;
}
static void panel_pins(void) {
    prepare_pin(RESET,1,1);
    prepare_pin(CS,1,1);
    prepare_pin(CLK,1,0);
    SYS(0x18)|=BIT(6);
    SYS(0x20)|=BIT(6); SYS(0x20)&=~BIT(6);
    /* One global GDMA reset at boot, before either channel is in use. */
    SYS(0x1c)|=BIT(6);
    SYS(0x24)|=BIT(6); SYS(0x24)&=~BIT(6);
    TX0(0x3c8)|=BIT(0); TX0(0x3c8)&=~BIT(0); TX0(0x3c8)|=BIT(4);
    SPI(0xe8)=7;
    SPI(0xe0)=0;
    SPI(0x0c)=0x1001; /* 80 MHz source / 2, 50% duty */
    SPI(0x20)=0x3e; /* hardware CS0 active low, SPI mode 0 */
    SPI(0x34)=0;
    route_pin(CLK,101);
    sio(D0,103); sio(D1,102);
    sio(D2,105); sio(D3,104); /* SIO2 = WP, SIO3 = HD */
    route_pin(CS,110);
    panel_ok=1;
}

/* Each CO5300 packet has a single-line command and a single-line
 * address [0, register, 0]. Only the pixel payload uses four lines. */
static int transfer(uint8_t reg,uint32_t word,unsigned bytes,int pixels) {
    if (!panel_ok) return 0;
    SPI(8)=pixels ? BIT(15):0;
    SPI(0x10)=BIT(31)|BIT(30)|BIT(6)|(bytes ? BIT(27):0)|(pixels ? BIT(13):0);
    SPI(0x14)=23u<<27;
    SPI(0x18)=(7u<<28)|(pixels ? 0x32u:0x02u);
    SPI(4)=(uint32_t)reg<<16;
    SPI(0x1c)=bytes ? 8*bytes-1:0;
    SPI(0x30)=pixels ? BIT(28):0;
    if (!pixels && bytes) SPI(0x98)=word;
    SPI(0)=BIT(23);
    if (!wait_clear(BIT(23),0)) return stop_panel(1);
    if (pixels) {
        /* The final two rows fit one link. The other stripes use two
         * complete groups of four rows. All start addresses are aligned. */
        unsigned first=bytes>4092 ? sizeof(stripe)/2:bytes;
        unsigned tail=bytes-first;
        links[0].data=stripe;
        links[0].next=tail ? &links[1]:NULL;
        links[0].flags=BIT(31)|(tail ? 0:BIT(30))|(first<<12)|first;
        if (tail) {
            links[1].data=stripe[4];
            links[1].next=NULL;
            links[1].flags=BIT(31)|BIT(30)|(tail<<12)|tail;
        }
        TX0(0x60)=1;
        TX0(0x60)=BIT(4)|BIT(3)|BIT(2);
        TX0(0x64)=BIT(12);
        TX0(0x70)=0;
        TX0(0x74)=0xff;
        TX0(0xa8)=0; /* SPI2 */
        __asm__ volatile("memw" ::: "memory");
        TX0(0x80)=(uintptr_t)links&0xfffffu;
        TX0(0x80)|=BIT(21);
        /* Do not start the SPI transaction with an empty GDMA L3 FIFO. */
        unsigned wait=50000;
        while ((TX0(0x78)&BIT(5)) && !(TX0(0x68)&0x0f)) {
            if (!--wait) return stop_panel(6);
        }
        if (TX0(0x68)&BIT(2)) return stop_panel(3);
        SPI(0x30)=BIT(31)|BIT(30)|BIT(29)|BIT(28);
        SPI(0x30)=BIT(28);
    }
    SPI(0x38)=BIT(12)|BIT(1)|BIT(0);
    SPI(0)=BIT(24);
    if (!wait_clear(BIT(24),pixels)) return stop_panel(2);
    if (pixels) {
        uint32_t flags=TX0(0x68);
        if (flags&(BIT(2)|0xf0u)) return stop_panel(3);
        if (!(flags&BIT(3))) return stop_panel(4);
        if (SPI(0x3c)&BIT(1)) return stop_panel(5);
    }
    return 1;
}
static int reg_byte(uint8_t reg,uint8_t value) { return transfer(reg,value,1,0); }
static int reg_range(uint8_t reg,unsigned start,unsigned end) {
    return transfer(reg,(start>>8)|((start&255)<<8)|((end>>8)<<16)|((end&255u)<<24),4,0);
}
static void delay_ms(unsigned n) {
    while (n--) { wait_us(1000); device_feed(); }
}
void board_init(void) {
    board_early();
    power_init();
    if (!pmic_ok) return;
    panel_pins();
    delay_ms(10); low(RESET);
    delay_ms(200); high(RESET);
    delay_ms(200);
    if (!transfer(0x11,0,0,0)) return;
    delay_ms(120);
    static const uint8_t init[][2]={
        {0xfe,0},{0xc4,0x80},{0x3a,0x55},{0x53,0x20},{0x63,0xff},
        {0x51,0},{0x58,0},{0x36,0}
    };
    for (unsigned k=0;k<sizeof(init)/sizeof(init[0]);k++)
        if (!reg_byte(init[k][0],init[k][1])) return;
    if (!transfer(0x20,0,0,0)) return;
    (void)transfer(0x28,0,0,0);
}
void device_flip(int on) { flip=!!on; }
void device_brightness(uint8_t level) {
    if (brightness==level) return;
    brightness=level;
    if (panel_on) (void)reg_byte(0x51,level);
}
void board_present(void) {
    const uint16_t *fb=round_pixels();
    if (!panel_ok || !fb) return;
    for (unsigned y=0;y<WIDTH;y+=ROWS) {
        unsigned h=WIDTH-y<ROWS ? WIDTH-y:ROWS;
        if (!reg_range(0x2a,6,WIDTH+5) || !reg_range(0x2b,y,y+h-1) ||
            !transfer(0x2c,0,0,0)) return;
        /* Transpose in cache-friendly tiles. Each inner loop reads a
         * contiguous run from the logical framebuffer. The controller
         * receives big-endian 565 with no panel-side mirroring. */
        for (unsigned x=0;x<WIDTH;x++) {
            unsigned start=flip ? x*WIDTH+WIDTH-1-y:(WIDTH-1-x)*WIDTH+y;
            for (unsigned k=0;k<h;k++)
                stripe[k][x]=__builtin_bswap16(fb[flip ? start-k:start+k]);
            if (!(x&63)) poll();
        }
        device_feed();
        if (!transfer(0x3c,0,2*WIDTH*h,1)) return;
        poll();
    }
    if (!panel_on) {
        if (!transfer(0x29,0,0,0) || !reg_byte(0x51,brightness)) return;
        panel_on=1;
    }
    ++pushes;
}
void board_status(void) {
    device_puts(" pmic="); device_puts(pmic_ok ? "true":"false");
    device_puts(" i2c_errors="); device_int(io_errors);
    device_puts(" i2c_stuck="); device_int(bus_stuck);
    device_puts(" i2c_stage="); device_int(pm_stage);
    device_puts(" lcd_power="); device_puts(panel_on ? "true":"false");
    device_puts(" lcd_pushes="); device_int(pushes);
    device_puts(" touch_reset=");
    device_puts((GPIO(0x20)&BIT(TOUCH_RESET)) && !(GPIO(4)&BIT(TOUCH_RESET)) ? "true":"false");
    device_puts(" spi_mhz="); device_int(panel_ok ? 40:0);
    device_puts(" spi_timeouts="); device_int(spi_errors);
    device_puts(" spi_fault="); device_int(spi_fault);
    device_puts(" brightness="); device_int(brightness);
    device_puts(" flipped="); device_puts(flip ? "true":"false");
}
