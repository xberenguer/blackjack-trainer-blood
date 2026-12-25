/* M5Stack StickS3 (K150) only. IDF 5.4.2 esp32s3 register map.
 * M5PM1 and ST7789 parameters match the user-provided StickS3 source.
 * All transfers are bounded. No flash/SPI0, NVS, radio or eFuse driver. */
#include "hw.h"
enum { BLUE=11, GREY=12, RST=21, BL=38, MOSI=39, SCK=40, CS=41, DC=45,
       SDA=47, SCL=48, PM1=0x6e };
int pmic_ok;
static int lcd_power, power_reset, led_off, spi_ok, initialized;
static uint8_t flip, mounted_flip, brightness=255;
static unsigned spi_errors,pm_attempts,pm_failed,pm_stuck;
static unsigned pm_phase,pm_stage,pm_failstep,pm_recover,pm_od;

void prepare_pin(unsigned n, int output, int initial) {
    GPIO(n < 32 ? 0x28u : 0x34u) = PINBIT(n);
    if (initial) high(n); else low(n);
    GPIO(0x74u + 4u*n) &= ~BIT(2);
    route_pin(n, 256);
    uint32_t pad = MUX(n) & ~((7u<<12) | (7u<<7) | BIT(1));
    MUX(n) = pad | BIT(12) | (output ? 0 : BIT(9) | BIT(8));
    if (output) GPIO(n < 32 ? 0x24u : 0x30u) = PINBIT(n);
}

uint32_t board_buttons(void) { return (~GPIO(0x3c) >> BLUE) & 3u; }

/* Open drain with output latch always low. Disconnect output to release. */
static void line(unsigned pin, int release) {
    if (pm_od) {
        if (release) high(pin); else low(pin);
    } else GPIO(release ? 0x34u : 0x30u) = PINBIT(pin);
    wait_us(5);
}
static int up(unsigned pin) { return (GPIO(0x40) & PINBIT(pin)) != 0; }
static int raise_scl(void) {
    line(SCL,1);
    for (unsigned i=0; i<400; ++i) {
        if (up(SCL)) { wait_us(2); return 1; }
        wait_us(3);
    }
    return 0;
}
static int start_bus(void) {
    line(SDA,1);
    if (!raise_scl() || !up(SDA)) return 0;
    line(SDA,0); line(SCL,0);
    return 1;
}
static void stop_bus(void) {
    line(SDA,0); (void)raise_scl(); line(SDA,1);
}
/* A reset can interrupt a PM1 or codec read with SDA held low. Release
 * SDA, issue at most nine SCL clocks, and terminate with STOP. */
static int idle_bus(void) {
    line(SDA,1);
    if (!raise_scl()) return 0;
    if (up(SDA)) return 1;
    for (unsigned k=0;k<9 && !up(SDA);k++) {
        line(SCL,0);
        if (!raise_scl()) return 0;
    }
    line(SCL,0);
    stop_bus();
    return up(SDA) && up(SCL);
}
/* A second mode uses the pad's native open-drain driver, leaving its
 * input buffer and output enable active for the whole transaction. */
static int recover_bus(void) {
    ++pm_recover;
    pm_od=1;
    for (unsigned pin=SDA;pin<=SCL;pin++) {
        prepare_pin(pin,0,0);
        GPIO(0x74u+4u*pin)|=BIT(2);
        high(pin);
        GPIO(0x30u)=PINBIT(pin);
    }
    wait_us(1000);
    if (!idle_bus()) { ++pm_stuck; return 0; }
    return 1;
}
static int pulse(unsigned value) {
    line(SDA,value);
    int result = raise_scl() ? up(SDA) : -1;
    line(SCL,0);
    return result;
}
static int write8(unsigned data) {
    for (unsigned bit=128; bit; bit >>= 1)
        if (pulse(data & bit) < 0) return 0;
    return pulse(1) == 0;
}
static int begin_reg(unsigned addr,uint8_t reg) {
    if (!start_bus()) { pm_failstep=1; return 0; }
    if (!write8(addr<<1)) { pm_failstep=2; return 0; }
    if (!write8(reg)) { pm_failstep=3; return 0; }
    return 1;
}
int pm_write(unsigned addr, uint8_t reg, uint8_t value) {
    int ok=begin_reg(addr,reg);
    if (ok && !write8(value)) { pm_failstep=4; ok=0; }
    stop_bus();
    if (!ok) ++pm_failed;
    return ok;
}
static int read_once(unsigned addr, uint8_t reg, uint8_t *p, unsigned count) {
    int ok=begin_reg(addr,reg);
    if (ok && !start_bus()) { pm_failstep=5; ok=0; }
    if (ok && !write8((addr<<1)|1)) { pm_failstep=6; ok=0; }
    while (ok && count) {
        unsigned data=0;
        for (unsigned k=0;k<8;k++) {
            int bit=pulse(1);
            if (bit<0) { pm_failstep=7; ok=0; break; }
            data=2*data+(unsigned)bit;
        }
        if (!ok) break;
        *p++=(uint8_t)data;
        ok=pulse(--count == 0) >= 0;
        if (!ok) pm_failstep=8;
    }
    stop_bus();
    if (!ok) ++pm_failed;
    return ok;
}
int pm_read(unsigned addr, uint8_t reg, uint8_t *p, unsigned count) {
    if (read_once(addr,reg,p,count)) return 1;
    if (!pmic_ok || addr!=PM1 || !recover_bus()) return 0;
    wait_us(2000);
    return read_once(addr,reg,p,count);
}
void pm_checkpoint(unsigned n) {
    if (!pmic_ok) return;
    uint8_t id[2];
    pm_stage=n;
    if (read_once(PM1,0,id,2) && id[0]==0x50 && id[1]==0x20) pm_phase|=BIT(n);
    else if (recover_bus() && read_once(PM1,0,id,2) && id[0]==0x50 && id[1]==0x20)
        pm_phase|=BIT(n+8);
}
int pm_update(uint8_t reg, uint8_t mask, uint8_t value) {
    uint8_t old=0, got=0;
    if (!pmic_ok || !pm_read(PM1,reg,&old,1)) return 0;
    uint8_t next=(old & ~mask) | (value & mask);
    if ((old!=next || reg==0x09) && !pm_write(PM1,reg,next)) return 0;
    return pm_read(PM1,reg,&got,1) && !((got^next)&mask);
}
static void power(void) {
    prepare_pin(SDA,0,0); prepare_pin(SCL,0,0);
    wait_us(5000);
    for (unsigned n=0;n<6;n++) {
        ++pm_attempts;
        if (!idle_bus()) { ++pm_stuck; wait_us(10000); continue; }
        uint8_t id[2];
        if (pm_read(PM1,0,id,2) && id[0]==0x50 && id[1]==0x20) {
            pmic_ok=1;
            if (pm_update(0x09,0x1f,0) && pm_update(0x49,1,0)) {
                power_reset=1; break;
            }
        }
        wait_us(10000);
    }
    if (!pmic_ok) return;
    led_off=pm_update(0x06,0x10,0);
    for (unsigned i=0;i<3 && !lcd_power;++i) {
        /* Clear speaker enable first. Set PM1 GPIO2 high for the LCD. */
        lcd_power=pm_update(0x11,8,0) && pm_update(0x16,0xf0,0) &&
                  pm_update(0x10,0x0c,0x0c) && pm_update(0x13,0x0c,0) &&
                  pm_update(0x11,0x0c,4);
    }
}

#define SPI(off) REG(0x60025000u+(off))
#define LEDC(off) REG(0x60019000u+(off))
static void peripheral_reset(uint32_t bits) {
    SYS(0x18) |= bits;
    SYS(0x20) |= bits;
    SYS(0x20) &= ~bits;
}
static void pwm(void) {
    peripheral_reset(BIT(11));
    LEDC(0xd0)=1; /* APB 80 MHz, 256 Hz, 10-bit duty, Q8 divider */
    LEDC(0xa0)=(78125u<<4)|10u|BIT(25);
    LEDC(4)=0;
    LEDC(8)=0;
    LEDC(0xc)=BIT(31)|BIT(30)|BIT(20)|BIT(10);
    LEDC(0)=BIT(4)|BIT(2);
    route_pin(BL,73);
}
void device_brightness(uint8_t level) {
    if (initialized && brightness==level) return;
    brightness=level;
    if (!initialized) return;
    /* The UI level first becomes an integer percent, then a 10-bit duty. */
    unsigned percent=(unsigned)level*100u/255u;
    if (!percent) percent=1;
    LEDC(8)=(1024u*percent/100u)<<4;
    LEDC(0xc)=BIT(31)|BIT(30)|BIT(20)|BIT(10);
    LEDC(0)=BIT(4)|BIT(2);
}
void device_flip(int on) { flip=!!on; }
static int spi_wait(uint32_t bit) {
    for (unsigned n=0;n<50000;n++) if (!(SPI(0)&bit)) return 1;
    return 0;
}
static void spi_init(void) {
    peripheral_reset(BIT(16));
    SPI(0xe8)=7;   /* enabled, 80 MHz PLL source */
    SPI(0xe0)=0;   /* master */
    SPI(8)=0;
    SPI(0xc)=0x1001; /* divide by two */
    SPI(0x10)=BIT(27);
    SPI(0x14)=0;
    SPI(0x18)=0;
    SPI(0x20)=0x3f; /* all HW CS disabled, mode 0 */
    SPI(0x30)=0;
    route_pin(SCK,66); route_pin(MOSI,68);
    spi_ok=1;
}
static void send_bytes(const uint8_t *data, unsigned n) {
    /* n = 1..64, use the SPI3 CPU FIFO without DMA. */
    if (spi_ok) {
        for (unsigned i=0;i<n;i+=4) {
            uint32_t v=data[i];
            if (i+1<n) v|=(uint32_t)data[i+1]<<8;
            if (i+2<n) v|=(uint32_t)data[i+2]<<16;
            if (i+3<n) v|=(uint32_t)data[i+3]<<24;
            SPI(0x98+i)=v;
        }
        SPI(0x1c)=8*n-1;
        SPI(0)=BIT(23);
        if (spi_wait(BIT(23))) {
            SPI(0)=BIT(24);
            if (spi_wait(BIT(24))) return;
        }
        ++spi_errors;
        spi_ok=0;
        low(SCK); low(MOSI);
        route_pin(SCK,256); route_pin(MOSI,256);
    }
    for (unsigned i=0;i<n;i++) {
        for (unsigned mask=128;mask;mask>>=1) {
            if (data[i]&mask) high(MOSI); else low(MOSI);
            high(SCK); low(SCK);
        }
    }
}
static void command(uint8_t c, const uint8_t *data, unsigned n) {
    low(CS); low(DC); send_bytes(&c,1); high(DC);
    if (n) send_bytes(data,n);
    high(CS);
}
static void rotate(void) {
    uint8_t val=flip ? 0xb8 : 0x6c;
    command(0x36,&val,1); mounted_flip=flip;
}
void board_init(void) {
    prepare_pin(BL,1,0);
    prepare_pin(BLUE,0,0); prepare_pin(GREY,0,0);
    power(); device_feed();
    prepare_pin(CS,1,1); prepare_pin(DC,1,1);
    prepare_pin(SCK,1,0); prepare_pin(MOSI,1,0); prepare_pin(RST,1,0);
    spi_init();
    wait_us(10000); high(RST); wait_us(120000);
    command(0x01,0,0); wait_us(150000); device_feed();
    command(0x11,0,0); wait_us(120000); device_feed();
    /* StickS3 panel electrical, gamma and RGB565 settings. */
    static const uint8_t init[]={
        0xb7,1,0x35, 0xbb,1,0x28, 0xc0,1,0x0c, 0xc2,2,1,0xff,
        0xc3,1,0x10, 0xc4,1,0x20, 0xd0,2,0xa4,0xa1, 0xb0,2,0,0xc0,
        0xe0,14,0xd0,0,2,7,10,0x28,0x32,0x44,0x42,6,14,0x12,0x14,0x17,
        0xe1,14,0xd0,0,2,7,10,0x28,0x31,0x54,0x47,14,0x1c,0x17,0x1b,0x1e,
        0x3a,1,0x55, 0x21,0
    };
    for (unsigned i=0;i<sizeof(init);) {
        unsigned n=init[i+1]; command(init[i],init+i+2,n); i+=n+2;
    }
    rotate(); command(0x13,0,0); command(0x29,0,0); wait_us(20000);
}
void board_present(void) {
    if (flip!=mounted_flip) rotate();
    const uint8_t y=flip ? 52 : 53;
    uint8_t cols[]={0,40,1,23}, rows[]={0,y,0,(uint8_t)(y+134)};
    command(0x2a,cols,4); command(0x2b,rows,4);
    uint8_t cmd=0x2c, fifo[64];
    low(CS); low(DC); send_bytes(&cmd,1); high(DC);
    for (unsigned pos=0;pos<240*135;) {
        unsigned n=240*135-pos; if (n>32) n=32;
        for (unsigned k=0;k<n;k++) {
            uint16_t px=device_pixels[pos++];
            fifo[2*k]=px>>8; fifo[2*k+1]=(uint8_t)px;
        }
        send_bytes(fifo,2*n);
        if (!(pos & 255u)) { audio_service(); usb_service(); }
    }
    high(CS);
    if (!initialized) {
        pwm();
        initialized=1;
        uint8_t level=brightness;
        brightness=0;
        device_brightness(level);
        pm_checkpoint(4);
    }
}
void board_status(void) {
    device_puts(" pmic="); device_puts(pmic_ok ? "true":"false");
    device_puts(" pm_attempts="); device_int(pm_attempts);
    device_puts(" i2c_errors="); device_int(pm_failed);
    device_puts(" i2c_stuck="); device_int(pm_stuck);
    device_puts(" i2c_stage="); device_int(pm_stage);
    device_puts(" i2c_pass="); device_int(pm_phase);
    device_puts(" i2c_step="); device_int(pm_failstep);
    device_puts(" i2c_recover="); device_int(pm_recover);
    device_puts(" i2c_lines="); device_int((GPIO(0x40)>>15)&3);
    device_puts(" lcd_power="); device_puts(lcd_power ? "true":"false");
    device_puts(" power_tap_reset="); device_puts(power_reset ? "true":"false");
    device_puts(" led_off="); device_puts(led_off ? "true":"false");
    device_puts(" spi_mhz="); device_int(spi_ok ? 40:0);
    device_puts(" spi_timeouts="); device_int(spi_errors);
    device_puts(" brightness="); device_int(brightness);
    device_puts(" flipped="); device_puts(flip ? "true":"false");
}
