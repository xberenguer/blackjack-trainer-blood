/* Single-core poll loop. On boot, retain the loader's flash, PLL,
 * watchdog and USB PHY settings. No NVS or peripheral persistence. */
#include "hw.h"
#define WEAK __attribute__((weak))
#define RTC(off) REG(0x60008000u+(off))
#define USB_DATA REG(0x60038000u)
#define USB_CTRL REG(0x60038004u)
#define ALIGNED __attribute__((aligned(16)))
int32_t device_state[DEVICE_STATE_LEN] ALIGNED;
uint16_t device_pixels[DEVICE_WIDTH*DEVICE_HEIGHT] ALIGNED;
uint64_t device_seed;
static uint16_t snapshot[DEVICE_WIDTH*DEVICE_HEIGHT] ALIGNED;
static uint32_t clock_mhz, prev_cycles, partial, elapsed_ms;
static uint32_t frames, render_ms, transfer_ms, inputs, prng;
static int deterministic;

WEAK void *memset(void *out,int v,size_t n) {
    uint8_t *dst=out;
    while (n--) *dst++=(uint8_t)v;
    return out;
}
WEAK void *memcpy(void *out,const void *in,size_t n) {
    uint8_t *dst=out;
    const uint8_t *src=in;
    while (n--) *dst++=*src++;
    return out;
}
WEAK void *memmove(void *out,const void *in,size_t n) {
    uint8_t *dst=out;
    const uint8_t *src=in;
    if ((uintptr_t)out <= (uintptr_t)in) return memcpy(out,in,n);
    while (n) { --n; dst[n]=src[n]; }
    return out;
}
WEAK int memcmp(const void *a,const void *b,size_t n) {
    const uint8_t *s=a, *t=b;
    while (n--) {
        int d=*s++-*t++;
        if (d) return d;
    }
    return 0;
}
WEAK int app_hold_ms(int button) { (void)button; return 850; }
WEAK void app_presented(void) {}
WEAK int app_combo(void) { return 1; }

void device_feed(void) {
    if (RTC(0x98) & BIT(31)) {
        RTC(0xb0)=0x50d83aa1;
        RTC(0xac)=BIT(31);
        RTC(0xb0)=0;
    }
    if (!(RTC(0xb4) & (BIT(31)|BIT(30)))) {
        RTC(0xb8)=0x8f1d312a;
        RTC(0xb4)|=BIT(29);
        RTC(0xb8)=0;
    }
    uint32_t active=SYS(0x18)&~SYS(0x20);
    for (unsigned i=0;i<2;i++) {
        uint32_t base=0x6001f000u + i*0x1000u;
        if ((active & BIT(13+i*2)) && (REG(base+0x48)&BIT(31))) {
            REG(base+0x64)=0x50d83aa1;
            REG(base+0x60)=1;
            REG(base+0x64)=0;
        }
    }
}

uint32_t device_millis(void) {
    uint32_t now=cycles();
    partial+=now-prev_cycles;
    prev_cycles=now;
    uint32_t ticks=clock_mhz*1000u;
    if (partial>=ticks) {
        elapsed_ms+=partial/ticks;
        partial%=ticks;
    }
    return elapsed_ms;
}
/* This is a game seed. Radio-off WDEV output is not a security RNG. */
uint32_t device_random(void) {
    if (!deterministic) {
        wait_us(100);
        prng^=REG(0x6003507cu)^cycles();
    }
    if (!prng) prng=1;
    prng^=prng<<13;
    prng^=prng>>17;
    prng^=prng<<5;
    return prng;
}

/* USB responses are frozen at request time. Every service call sends at
 * most one short packet, and abandons a stalled reader after six seconds. */
static char text[2048];
static unsigned written, tx_off, tx_end;
static uint32_t tx_progress;
static const char trailer[]="\nEND_FRAME\n";
void device_puts(const char *s) {
    while (*s && written<sizeof(text)-1) text[written++]=*s++;
}
static void decimal(uint32_t u) {
    char digits[11];
    unsigned k=sizeof(digits);
    digits[--k]=0;
    do { digits[--k]='0'+(u%10); u/=10; } while (u);
    device_puts(digits+k);
}
void device_int(int32_t n) {
    if (n<0) { device_puts("-"); decimal(0u-(uint32_t)n); }
    else decimal(n);
}
void usb_service(void) {
    if (tx_off>=tx_end) return;
    uint32_t now=device_millis();
    if (now-tx_progress>6000u) { tx_off=tx_end; return; }
    unsigned n=0;
    while (n<63 && tx_off<tx_end && (USB_CTRL&BIT(1))) {
        unsigned k=tx_off++;
        if (k<written) USB_DATA=(uint8_t)text[k];
        else if (k-written<sizeof(snapshot)) USB_DATA=((uint8_t*)snapshot)[k-written];
        else USB_DATA=(uint8_t)trailer[k-written-sizeof(snapshot)];
        n++;
    }
    if (n) { USB_CTRL=1; tx_progress=now; }
}
static void reply(int frame) {
    written=tx_off=0;
    if (frame) {
        memcpy(snapshot,device_pixels,sizeof(snapshot));
        device_puts("RGB565 240 135 64800\n");
        tx_end=written+sizeof(snapshot)+sizeof(trailer)-1;
    } else {
        device_puts("BLOOD v1 ms="); decimal(device_millis());
        device_puts(" frame="); decimal(frames);
        device_puts(" inputs="); decimal(inputs);
        device_puts(" cpu_mhz="); decimal(clock_mhz);
        device_puts(" render_ms="); decimal(render_ms);
        device_puts(" lcd_ms="); decimal(transfer_ms);
        device_puts(" buttons="); decimal(board_buttons());
        device_puts(" fixed_seed="); device_puts(deterministic?"true":"false");
        board_status(); audio_status(); device_puts(" "); app_status();
        text[written++]='\n';
        tx_end=written;
    }
    tx_progress=device_millis();
    usb_service();
}

struct keys {
    uint32_t changed[2], started[2];
    unsigned raw,stable,used,chord;
};
static struct keys keys;
void device_consume_release_tails(void) { keys.used |= keys.stable; }
static int poll_keys(unsigned down,uint32_t now) {
    unsigned prev=keys.stable;
    for (unsigned i=0;i<2;i++) {
        unsigned bit=BIT(i);
        if ((keys.raw^down)&bit) keys.changed[i]=now;
        if (now-keys.changed[i]>=30)
            keys.stable=(keys.stable & ~bit) | (down & bit);
    }
    keys.raw=down;
    if (keys.stable!=prev) audio_interrupt();
    if (keys.stable==3 && !keys.chord) {
        int submit=!(keys.used&prev) && app_combo();
        keys.chord=1; keys.used=3;
        return submit ? DEVICE_BOTH:0;
    }
    if (keys.chord) {
        if (!keys.stable) keys.chord=keys.used=0;
        return 0;
    }
    int event=0;
    for (unsigned i=0;i<2;i++) {
        unsigned bit=BIT(i);
        if (!(prev&bit) && (keys.stable&bit)) {
            keys.started[i]=now; keys.used&=~bit;
        }
        if (!((prev|keys.stable)&bit) || (keys.used&bit)) continue;
        uint32_t duration=now-keys.started[i];
        if (duration >= (uint32_t)app_hold_ms(i)) {
            keys.used|=bit;
            event=i ? DEVICE_GREY_HOLD:DEVICE_BLUE_HOLD;
        } else if (!(keys.stable&bit) && duration<850) {
            event=i ? DEVICE_GREY:DEVICE_BLUE;
        }
    }
    return event;
}
static int poll_controls(unsigned down,uint32_t now,int *redraw) {
    /* Advance a split before classifying a held key or its release. The
     * previous stable press belongs to the hand that was still visible. */
    if (keys.stable && app_split_reveal()) *redraw|=app_step(DEVICE_TICK,now);
    return poll_keys(down,now);
}
static void start(uint32_t seed) {
    deterministic=seed!=0;
    prng=seed;
    device_seed=seed;
    if (!seed) {
        device_seed=device_random();
        device_seed|=(uint64_t)device_random()<<32;
    }
    memset(&keys,0,sizeof(keys));
    memset(device_state,0,sizeof(device_state));
    memset(device_pixels,0,sizeof(device_pixels));
    audio_reset();
    inputs=0;
    app_init();
}
/* Exactly rXXXXXXXX LF sets an explicit 31-bit nonzero seed and resets
 * the in-RAM game. Serial data never writes flash, NVS or arbitrary RAM. */
static int serial_input(void) {
    static uint32_t seed;
    static unsigned digits;
    if (tx_off<tx_end || !(USB_CTRL&BIT(2))) return 0;
    int c=USB_DATA&255;
    if (c=='q') { digits=0; audio_test_mute(); return 0; }
    if (digits) {
        if (c=='\r') return 0;
        if (c=='\n') {
            int valid=digits==9 && seed && seed<=0x7fffffffu;
            digits=0;
            if (valid) { start(seed); return 1; }
            return 0;
        }
        if (digits>8) { digits=10; return 0; }
        if (c>='0' && c<='9') c-='0';
        else if (c>='a' && c<='f') c=c-'a'+10;
        else if (c>='A' && c<='F') c=c-'A'+10;
        else { digits=10; return 0; }
        seed=(seed<<4)|c;
        digits++;
        return 0;
    }
    switch (c) {
        case 's': case 'f': reply(c=='f'); break;
        case 'r': digits=1; seed=0; break;
        case 'b': case 'g': case 'm': case 'h': case 'x':
            audio_interrupt();
            inputs++;
            return app_step(c,device_millis());
    }
    return 0;
}
__attribute__((noreturn)) void device_main(void) {
    device_feed();
    SYS(0x1c)|=BIT(10);
    SYS(0x24)&=~BIT(10);
    /* Bring up all board peripherals at the loader clock. */
    clock_mhz=80;
    prev_cycles=cycles();
    (void)study_memory();
    board_init();
    audio_init();
    device_feed();
    (void)device_millis();
    partial=0;
    cpu_start();
    uint32_t begin=cycles();
    wait_us(2000);
    clock_mhz=(cycles()-begin+1000u)/2000u;
    if (clock_mhz>=235 && clock_mhz<=245) clock_mhz=240;
    else if (clock_mhz>=155 && clock_mhz<=165) clock_mhz=160;
    else if (clock_mhz<1 || clock_mhz>240) clock_mhz=80;
    prev_cycles=cycles();
    pm_checkpoint(2);
    start(0);
    pm_checkpoint(3);
    int redraw=1;
    uint32_t fed=device_millis();
    for (;;) {
        uint32_t now=device_millis();
        if (now-fed>=10) { device_feed(); fed=now; }
        audio_service(); usb_service();
        int event=poll_controls(board_buttons(),now,&redraw);
        if (event) { inputs++; redraw|=app_step(event,now); }
        else if (!redraw) redraw|=serial_input();
        redraw|=app_step(DEVICE_TICK,device_millis());
        if (redraw) {
            audio_service();
            uint32_t t=device_millis();
            app_render();
            audio_refill();
            device_feed();
            render_ms=device_millis()-t;
            t=device_millis();
            board_present();
            transfer_ms=device_millis()-t;
            app_presented();
            frames++;
            redraw=0;
        } else wait_us(150);
        audio_service();
        audio_dispatch();
    }
}
