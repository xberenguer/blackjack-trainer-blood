/* Synthetic GPIO, bit-level I2C slave, SPI2 and GDMA. No physical I/O. */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BIT(n) (1u<<(n))
#define PINBIT(n) BIT((n)&31)
#define RAW(a) regs[((a)-0x60000000u)/4]
#define G(off) RAW(0x60004000u+(off))
#define L(off) RAW(0x60024000u+(off))
#define M(off) RAW(0x6003f000u+(off))
#define I(off) RAW(0x6000f000u+(off))
#define REG(a) (*reg_at(a))
#define GPIO(off) REG(0x60004000u+(off))
#define SYS(off) REG(0x600c0000u+(off))
#define MUX(n) REG(0x60009004u+4u*(n))
#define CASE(x) (!strcmp(test_case,x))
static const char *test_case;
static uint32_t regs[0xc6100/4], us, feeds, polls, usb;
static uint8_t device_bank[2547997];
#define device_bank_end (device_bank+sizeof(device_bank))
static uint32_t *reg_at(unsigned addr);
static void advance(void);
static void wait_us(uint32_t n) { us+=n; advance(); }
static uint32_t device_millis(void) { return us/1000; }
static void device_feed(void) { ++feeds; }
static void device_puts(const char *s) { (void)s; }
static void device_int(int32_t n) { (void)n; }
static void usb_service(void) { ++usb; }
static void low(unsigned n) { GPIO(n<32 ? 0x0c:0x18)=PINBIT(n); }
static void high(unsigned n) { GPIO(n<32 ? 0x08:0x14)=PINBIT(n); }
static void route_pin(unsigned n,unsigned sig) { GPIO(0x554+4*n)=sig|BIT(10); }
void audio_service(void);

#include "board.inc"
#include "audio.inc"

static uint16_t canvas[466*466];
static int have_pixels;
const uint16_t *round_pixels(void) { return have_pixels ? canvas:NULL; }
void round_poll_buttons(void) { ++polls; }

static unsigned pm_id_reads, mic_writes, imu_writes, codec_writes, codec_at[21];
static uint8_t sensor[128][256];
static void write_reg(unsigned addr,unsigned reg,unsigned data) {
    assert(addr!=0x34);
    if (addr==0x6b) {
        assert(reg==8 || reg==2);
        ++imu_writes;
    } else if (addr==0x40) {
        assert((reg>=0x47 && reg<=0x4c && data==255) || (reg==1 && data==127)
               || (reg==6 && data==7));
        ++mic_writes;
    } else {
        static const uint8_t expected[][2]={
            {0,31},{0,0},{0,128},{1,63},{2,0},{3,16},{4,16},{5,0},{6,3},
            {7,0},{8,255},{9,12},{10,12},{13,1},{14,2},{18,0},{19,16},
            {28,106},{55,8},{50,255},{0,128}
        };
        assert(addr==0x18 && codec_writes<21);
        assert(reg==expected[codec_writes][0] && data==expected[codec_writes][1]);
        assert(!(G(0x10)&PINBIT(46)));
        codec_at[codec_writes++]=us;
    }
    sensor[addr][reg]=data;
}
/* Process the actual open-drain waveforms. Allow only the four peripherals
 * used by power_round, including the one-byte read of AXP2101 register 3. */
static void i2c(void) {
    static unsigned old_scl=1, old_sda=1, selected, count, value, n, addr, reg, read, pull;
    unsigned scl=!(G(0x20)&BIT(14)) && !CASE("clock-held");
    unsigned sda=!(G(0x20)&BIT(15));
    assert(!(G(4)&(BIT(14)|BIT(15))));
    if (scl && old_scl && old_sda!=sda) {
        selected=!sda; count=value=n=read=pull=0;
    }
    if (!scl) pull=0;
    if (selected && !old_scl && scl) {
        if (count<8) {
            if (read) {
                assert(sda);
                pull=!(sensor[addr][reg]&BIT(7-count));
            } else value=(value<<1)|sda;
            ++count;
        } else {
            if (read) {
                assert(sda); /* NACK */
                read=0;
            } else {
                assert(sda);
                pull=1;
                if (!n) {
                    addr=value>>1;
                    read=value&1;
                    assert(addr==0x34 || addr==0x6b || addr==0x40 || addr==0x18);
                    if ((addr==0x34 && CASE("absent-pmic")) ||
                        (addr==0x18 && CASE("absent-codec")) ||
                        ((addr==0x6b || addr==0x40) && CASE("optional-absent"))) pull=0;
                    if (addr==0x34 && read) { assert(reg==3); ++pm_id_reads; }
                } else if (n==1) reg=value;
                else { assert(n==2); write_reg(addr,reg,value); }
                ++n;
            }
            count=value=0;
        }
    }
    old_sda=sda; old_scl=scl;
    G(0x3c)=(G(0x3c)&~(BIT(14)|BIT(15)))|(scl ? BIT(14):0)|((sda&&!pull) ? BIT(15):0);
}
static unsigned init_index, bands, bytes_checked, panel_enabled, last_brightness, expect_flip;
static unsigned phase;
static void spi_packet(void) {
    uint32_t u=L(0x10), data=L(0x98), reg=L(4)>>16;
    unsigned count=(u&BIT(27)) ? (L(0x1c)+1)/8:0;
    assert(L(4)==(reg<<16) && reg<=255 && L(0x0c)==0x1001 && L(0x20)==0x3e);
    assert(L(0x14)==(23u<<27));
    assert((u&~(BIT(27)|BIT(13)))==(BIT(31)|BIT(30)|BIT(6)));
    assert(L(0x18)==((7u<<28)|(reg==0x3c ? 0x32u:2u)));
    assert((G(4)&BIT(1)) && !(G(4)&BIT(2)));
    if (init_index<11) {
        const uint8_t sequence[]={0x11,0xfe,0xc4,0x3a,0x53,0x63,0x51,0x58,0x36,0x20,0x28};
        const uint8_t parameters[]={0,0,0x80,0x55,0x20,0xff,0,0,0,0,0};
        assert(reg==sequence[init_index] && count==(init_index>0 && init_index<9));
        if (count) assert(data==parameters[init_index]);
        if (!init_index) assert(us>=410000);
        else assert(us>=530000);
        ++init_index;
        return;
    }
    if (reg==0x29) { assert(bands==59 && !count && !panel_enabled); panel_enabled=1; return; }
    if (reg==0x51) { assert(panel_enabled && count==1); last_brightness=data; return; }
    static const uint8_t order[]={0x2a,0x2b,0x2c,0x3c};
    assert(reg==order[phase]);
    phase=(phase+1)%4;
    unsigned first=(bands%59)*8, height=first==464 ? 2:8;
    if (reg==0x2a) { assert(data==0xd7010600u && count==4); return; }
    if (reg==0x2b) {
        assert(count==4 && __builtin_bswap32(data)==((first<<16)|(first+height-1)));
        return;
    }
    if (reg==0x2c) { assert(!count); return; }
    assert(count==height*466*2 && (u&BIT(13)) && L(8)==BIT(15) && L(0x30)==BIT(28));
    assert(M(0xa8)==0 && M(0x60)==28 && M(0x64)==BIT(12));
    assert((M(0x80)&BIT(21)) && (M(0x80)&0xfffff)==((uintptr_t)links&0xfffff));
    unsigned checked_count=0;
    for (struct tx_link *t=links;t;t=t->next) {
        uint32_t len=t->flags&4095;
        assert(len>0 && len<=4092 && len%4==0 && len==((t->flags>>12)&4095));
        assert((t->flags&BIT(31)) && !!(t->flags&BIT(30))==!t->next);
        assert((const uint8_t *)t->data==(const uint8_t *)stripe+checked_count);
        assert(checked_count+len<=count);
        checked_count+=len;
        t->flags&=~BIT(31);
    }
    assert(checked_count==count);
    /* Invert the rotation independently by mapping logical rows to columns. */
    for (unsigned row=0;row<466;row++) {
        unsigned x=expect_flip ? row:465-row;
        for (unsigned k=0;k<height;k++) {
            unsigned col=expect_flip ? 465-first-k:first+k;
            uint16_t c=canvas[466*row+col];
            const uint8_t *wire=(const uint8_t *)&stripe[k][x];
            assert(wire[0]==c/256 && wire[1]==(c&255));
            bytes_checked+=2;
        }
    }
    ++bands;
    M(0x68)=CASE("bad-descriptor") ? BIT(2):CASE("missing-eof") ? BIT(0):BIT(3)|BIT(1)|1;
    if (CASE("fifo")) L(0x3c)|=BIT(1);
}
static void advance(void) {
    for (unsigned off=4;off<=0x2c;off+=(off==0x10 ? 16:12)) {
        G(off)=(G(off)|G(off+4))&~G(off+8);
        G(off+4)=G(off+8)=0;
    }
    if (early) assert((G(0x20)&BIT(2)) && !(G(4)&BIT(2)));
    if (test_mute) assert(!(G(0x10)&PINBIT(46)) || amp_on);
    i2c();
    M(0x68)&=~M(0x74); M(0x74)=0;
    M(0x128)&=~M(0x134); M(0x134)=0;
    L(0x3c)&=~L(0x38); L(0x38)=0;
    if (!CASE("i2s-stall")) I(0x24)&=~BIT(8);
    if (L(0)&BIT(23)) {
        if (!CASE("update-stall")) L(0)=0;
    }
    if (L(0)&BIT(24)) {
        if (CASE("spi-stall") && (L(0x10)&BIT(13))) return;
        spi_packet();
        L(0)=0;
    }
}
static uint32_t *reg_at(unsigned addr) {
    assert(addr>=0x60000000u && addr<0x600c6100u && !(addr&3));
    advance();
    return &RAW(addr);
}
static void put32(uint8_t *p,uint32_t value) {
    for (unsigned n=0;n<4;n++) p[n]=(uint8_t)(value>>(8*n));
}
static void pump(void) {
    us+=12000;
    assert(active && submitted==16 && (ring[page].flags&BIT(31)));
    ring[page].flags&=~BIT(31);
    audio_service();
    assert(active && submitted==16);
}
static void check_audio(void) {
    assert(M(0x168)==3 && M(0x120)==28 && M(0x124)==BIT(12));
    assert(I(0x30)==0x3400001c && I(0x34)==I(0x30) && I(0x3c)==I(0x38));
    assert(I(0x24)==0x8b244 && I(0x2c)==0x6f3de38f && I(0x54)==0x10003);
    uint8_t *bank=device_bank+1532512;
    put32(bank,0x4d435053); put32(bank+4,0xe0001); put32(bank+8+4*5,64);
    put32(bank+64,22050); put32(bank+68,8193);
    bank[72]=0xff; bank[73]=0x7f; /* numeric channel sentinel only */
    audio_reset();
    device_audio_policy(1,20,7);
    pump(); pump();
    assert(amp_on && amp_level==1);
    device_audio(5,0); audio_dispatch(); pump();
    assert(playing==5 && remaining==8193-256 && buffered==256);
    uint32_t sample0=stereo[(page+15)%16][0];
    assert(sample0 && sample0>>16==(sample0&65535));
    audio_interrupt();
    assert(!device_audio_busy() && interrupted==1 && !underruns);
    audio_test_mute();
    assert(!amp_on && !amp_level && test_mute);
    audio_reset(); device_audio_policy(1,20,7);
    device_audio(5,0); audio_dispatch();
    for (unsigned i=0;i<60;i++) {
        pump();
        assert(!amp_on && !amp_level && !(G(0x10)&PINBIT(46)));
        for (unsigned k=0;k<256;k++) assert(!stereo[(page+15)%16][k]);
    }
    assert(completed==1 && !device_audio_busy() && !underruns);
}
int main(int argc,char **argv) {
    assert(argc==2);
    test_case=argv[1];
    sensor[0x34][3]=0x4a; sensor[0x6b][0]=5;
    sensor[0x6b][8]=0xff; sensor[0x6b][2]=0x80;
    board_early(); advance();
    assert((G(0x2c)&PINBIT(46)) && !(G(0x10)&PINBIT(46)));
    assert((MUX(0)&BIT(8)) && !(MUX(3)&(BIT(8)|BIT(7))));
    for (unsigned state=0;state<4;state++) {
        G(0x3c)=(state&1 ? BIT(3):0)|(state&2 ? 0:BIT(0));
        assert(board_buttons()==state);
    }
    board_init();
    assert(!pm_write(0x34,3,1) && !pm_write(0x6e,0x10,8));
    if (CASE("clock-held") || CASE("absent-pmic")) {
        audio_init(); board_present();
        assert(!pmic_ok && !panel_ok && !active && !amp_on && !codec_writes && !pushes);
        return 0;
    }
    assert(pmic_ok && pm_id_reads==1);
    assert(mic_writes==(CASE("optional-absent") ? 0u:8u));
    assert(imu_writes==(CASE("optional-absent") ? 0u:2u));
    if (imu_writes) assert(sensor[0x6b][8]==0xfc && sensor[0x6b][2]==0x82);
    if (CASE("update-stall")) { assert(spi_fault==1 && !panel_ok); return 0; }
    assert(panel_ok && !panel_on && init_index==11 && !io_errors);
    audio_init();
    if (CASE("absent-codec")) { assert(!codec && !amp_on && !active && io_errors); return 0; }
    assert(codec && codec_writes==21);
    for (unsigned i=0;i<3;i++) assert(codec_at[i+1]-codec_at[i]>=5000);
    if (CASE("i2s-stall")) { assert(!active && !amp_on && (M(0x140)&BIT(20))); return 0; }
    assert(active && !amp_on);
    const unsigned expected_pins[][2]={
        {38,101},{4,103},{5,102},{6,105},{7,104},{12,110},
        {16,23},{9,22},{45,24},{8,25}
    };
    for (unsigned i=0;i<sizeof(expected_pins)/sizeof(*expected_pins);i++) {
        unsigned pin=expected_pins[i][0], signal=expected_pins[i][1];
        if (pin>=4 && pin<=7) {
            assert(G(0x554+4*pin)==signal && G(0x154+4*signal)==(BIT(7)|pin));
            assert((MUX(pin)&BIT(9)) && !(G(0x20)&BIT(pin)));
        } else assert(G(0x554+4*pin)==(BIT(10)|signal));
    }
    if (CASE("dma-stall")) M(0x78)=BIT(5);
    board_present(); assert(!pushes && !panel_on);
    for (unsigned i=0;i<466*466;i++) canvas[i]=(uint16_t)(i*47981u^(i>>7));
    have_pixels=1;
    device_brightness(79);
    board_present();
    unsigned expect=CASE("spi-stall") ? 2:CASE("bad-descriptor") ? 3:
                    CASE("missing-eof") ? 4:CASE("fifo") ? 5:CASE("dma-stall") ? 6:0;
    if (expect) {
        advance();
        assert(spi_fault==expect && !panel_on && !panel_ok && !pushes);
        assert((G(4)&BIT(12)) && !(G(4)&BIT(1)) && active && M(0x168)==3);
        return 0;
    }
    assert(panel_enabled && last_brightness==79 && bands==59 && pushes==1);
    device_brightness(231);
    assert(last_brightness==231);
    expect_flip=1; device_flip(1); board_present();
    assert(pushes==2 && bands==118 && bytes_checked==466*466*4 && !spi_errors);
    assert(feeds>=530+118 && polls>=118*9 && polls==usb);
    audio_refill();
    assert(polls==usb+1);
    check_audio();
    board_status(); audio_status();
    return 0;
}
