/* Only memory-backed registers. Synthetic lengths and one sample sentinel. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#define BIT(n) (1u<<(n))
static uint32_t i2s[256], dma[256], sys[256], ms;
#define SYS(n) sys[(n)/4]
#define REG(n) (((n)>=0x6003f000u ? dma:i2s)[((n)&1023u)/4])
static int stuck;
static int mock_latched(void) {
    /* Apply the driver's write-one-to-clear before it polls GDMA again. */
    dma[0x68/4]&=~dma[0x74/4];
    dma[0x74/4]=0;
    return !stuck;
}
static void wait_us(uint32_t t) { ms+=t/1000; }
static uint32_t device_millis(void) { return ms; }
static void device_puts(const char *s) { (void)s; }
static void device_int(int32_t n) { (void)n; }
static void prepare_pin(int i,int j,int k) { (void)i; (void)j; (void)k; }
static unsigned pins[49];
static void route_pin(int i,int j) { pins[i]=j; }

static int pmic_ok=1, nack;
static uint8_t pm[256];
static void pm_checkpoint(unsigned n) { (void)n; }
static int pm_read(unsigned addr,uint8_t reg,uint8_t *p,unsigned n) {
    assert(n==1 && addr==0x6e);
    if (nack) { --nack; return 0; }
    *p=pm[reg];
    return 1;
}
static int pm_write(unsigned addr,uint8_t reg,uint8_t value) {
    assert(addr==0x6e || addr==0x18);
    if (addr==0x6e) pm[reg]=value;
    return 1;
}
static int pm_update(uint8_t reg,uint8_t mask,uint8_t value) {
    pm[reg]=(pm[reg]&~mask)|(value&mask);
    return 1;
}

static uint8_t device_bank[2547997];
#define device_bank_end (device_bank+sizeof(device_bank))
#include "audio.inc"

static const unsigned lengths[]={
    1,255,256,257,511,8191,8193,512,513,8192,65536,1024,1025,2047
};
static void store32(uint8_t *p,unsigned n) {
    for (unsigned k=0;k<4;k++) p[k]=(uint8_t)(n>>(8*k));
}
static void fixture(void) {
    uint8_t *b=device_bank+CLIP_BASE;
    store32(b,0x4d435053);
    store32(b+4,0x000e0001);
    unsigned off=64;
    for (unsigned k=0;k<14;k++) {
        assert(off+8+2*lengths[k]<=CLIP_BYTES);
        store32(b+8+k*4,off);
        store32(b+off,22050);
        store32(b+off+4,lengths[k]);
        off+=8+2*lengths[k];
    }
}
static void check_clock(void) {
    assert(pins[18]==23 && pins[17]==22 && pins[15]==24 && pins[14]==25);
    assert(I2S(0x30)==0x3400001c && I2S(0x34)==0x3400001c);
    assert(I2S(0x38)==I2S(0x3c));
    uint32_t n=I2S(0x34)&255, div=I2S(0x3c);
    uint32_t x=(div>>18)&511, y=(div>>9)&511, z=div&511;
    assert(!(div&BIT(27)) && z);
    uint32_t denominator=(x+1)*z+y;
    assert(160000000ULL*denominator==22050ULL*256*(n*denominator+z));
    assert(I2S(0x24)==0x8b244 && I2S(0x2c)==0x6f3de38f && I2S(0x54)==0x10003);
    assert(DMA(0x60)==28 && DMA(0x64)==BIT(12) && DMA(0xa8)==3);
}
static void check_ring(void) {
    assert(submitted==8 && submitted==LEAD);
    unsigned data=0;
    for (unsigned i=0;i<PAGES;i++) {
        unsigned n=(page+i)%PAGES;
        assert(!!(ring[n].flags&BIT(31))==(i<submitted));
        assert(ring[n].next==&ring[(n+1)%PAGES] && ring[n].buffer==stereo[n]);
        if (i<submitted) {
            assert((ring[n].flags&0xffffff)==((PAGE_SIZE<<12)|PAGE_SIZE));
            data+=page_samples[n];
            if (test_mute) for (unsigned j=0;j<FRAMES;j++) assert(!stereo[n][j]);
        }
    }
    assert(data==buffered);
}
/* Hardware relinquishes one 256-frame page roughly every 11.6 ms. */
static void pump(void) {
    ms+=12;
    assert(ring[page].flags&BIT(31));
    ring[page].flags&=~BIT(31);
    audio_service();
    check_ring();
}
static void drain(void) {
    for (unsigned n=0;device_audio_busy();n++) {
        assert(n<300);
        pump();
    }
    assert(playing==-1 && !buffered && !remaining);
}
/* A lost transfer discards the submitted pages. Only the source samples
 * after them can be resumed, and the newly started ring must be silent. */
static void recover(int cue,unsigned fault) {
    unsigned prior=starts, errors=underruns, done=samples;
    device_audio(cue,0);
    audio_dispatch();
    assert(playing==cue && remaining==lengths[cue]);
    for (unsigned k=0;k<LEAD && !buffered;k++) pump();
    assert(buffered==FRAMES && remaining==lengths[cue]-FRAMES);
    const uint8_t *cursor=pcm;
    if (fault) DMA(0x68)=fault;
    else ms+=451;
    audio_refill(); /* A draw must defer recovery to the main service. */
    assert(starts==prior && underruns==errors && buffered==FRAMES && pcm==cursor);
    audio_service();
    assert(active && starts==prior+1 && underruns==errors+1);
    assert(!amp_on && pm[0x11]==4 && submitted==LEAD && !buffered);
    assert(device_audio_busy() && playing==cue && remaining==lengths[cue]-FRAMES);
    assert(pcm==cursor && samples==done+FRAMES);
    check_ring();
    for (unsigned i=0;i<submitted;i++) {
        assert(!page_end[i] && !page_samples[i]);
        for (unsigned j=0;j<FRAMES;j++) assert(!stereo[i][j]);
    }
}
static void recovery(void) {
    unsigned before=samples, finished=completed;
    /* A single nonzero value marks the first unread frame. */
    uint8_t *bank=device_bank+CLIP_BASE;
    uint8_t *next=bank+read32(bank+8+4*5)+8+2*FRAMES;
    next[0]=0xff; next[1]=0x7f;
    recover(5,BIT(2));
    assert(pcm==next);
    pump();
    assert(buffered==FRAMES && submitted==LEAD);
    assert(stereo[(page+submitted-1)%PAGES][0]);
    drain();
    assert(amp_on && samples==before+lengths[5] && completed==finished+1);
    recover(6,0);
    audio_interrupt();
    assert(!device_audio_busy() && playing==-1 && interrupted==3);
    for (unsigned k=0;k<16;k++) pump();
    assert(amp_on && !buffered);
}
/* Simulate asynchronous page returns, including bursts during redrawing.
 * The firmware must never modify a page still in the transfer queue. */
static void stress(void) {
    uint32_t state=31, expected=packets;
    unsigned initial=starts, errors=underruns;
    for (unsigned i=0;i<3000;i++) {
        state=state*1664525u+1013904223u;
        if ((state&15)==0) device_audio((state>>4)%14,0);
        audio_dispatch();
        if (i%7==0) audio_refill();
        unsigned n=(state>>16)%(submitted-1);
        unsigned old=page, keep=submitted;
        uint16_t before[PAGES];
        for (unsigned k=n;k<keep;k++) before[k]=page_samples[(old+k)%PAGES];
        for (unsigned k=0;k<n;k++) ring[(page+k)%PAGES].flags&=~BIT(31);
        ms+=(n*256000u+11025u)/22050u;
        expected+=n;
        if (i%2) audio_service(); else audio_refill();
        check_ring();
        for (unsigned k=n;k<keep;k++) assert(page_samples[(old+k)%PAGES]==before[k]);
        assert(test_mute && !amp_on && underruns==errors && active && starts==initial);
    }
    assert(packets==expected);
}
/* Model a render longer than the entire queue, with one refill every
 * four or five pages. No callback may start the next cue, change power
 * policy or extend the eight-page delay. */
static void delayed_draw(void) {
    unsigned prior=packets, cursor=head, check=checked=ms-1001;
    unsigned last=starts;
    audio_refill();
    assert(submitted==LEAD && buffered==512 && remaining==256);
    for (unsigned part=0;part<2;part++) {
        for (unsigned k=0;k<4+part;k++) ring[(page+k)%PAGES].flags&=~BIT(31);
        ms+=part ? 58:46;
        audio_refill();
        check_ring();
        assert(!remaining && playing==7 && starts==last && cursor==head);
        assert(checked==check && amp_on && !underruns);
    }
    assert(packets==prior+9 && !buffered);
    audio_service();
    assert(checked!=check);
}
/* Compare page boundaries with a one-frame-at-a-time reference reader.
 * It stops at the first missing sample, including when several pages
 * become writable in the same service call. */
static void clip_endings(void) {
    for (int cue=0;cue<14;cue++) {
        for (unsigned span=1;span<=4;span++) {
            unsigned written=0, reads=0, first=samples;
            device_audio(cue,0);
            device_audio(0,0);
            audio_dispatch();
            do {
                assert(playing==cue && head!=tail);
                for (unsigned j=0;j<span;j++) ring[(page+j)%PAGES].flags&=~BIT(31);
                ms+=12*span;
                audio_service();
                check_ring();
                for (unsigned i=0;i<span*FRAMES && reads<=lengths[cue];i++) {
                    if (reads<lengths[cue]) written++;
                    reads++;
                }
                assert(samples==first+written);
                assert(!!(remaining || end_pending)==(reads<=lengths[cue]));
                audio_dispatch();
                assert((head==tail)==(reads>lengths[cue]));
            } while (reads<=lengths[cue]);
            assert(playing==0);
            drain();
            assert(samples==first+lengths[cue]+1);
        }
    }
}
int main(void) {
    fixture();
    assert(!clip(-1) && !clip(14));
    pm[0x11]=4; /* LCD power must survive all amplifier transitions. */
    nack=1;
    audio_init();
    check_clock();
    check_ring();
    audio_reset();
    device_audio_policy(1,20,7);
    for (int i=0;i<16;i++) pump();
    assert(amp_on && pm[0x11]==12 && amp_errors==1 && codec && active && packets==16);
    for (int i=0;i<14;i++) device_audio(i,0);
    assert(playing==-1); /* dispatch is deferred until presentation */
    for (int i=0;i<14;i++) {
        uint32_t initial=samples;
        audio_dispatch();
        assert(playing==i && device_audio_busy());
        if (i!=5 && i!=6) audio_interrupt();
        audio_dispatch();
        assert(playing==i);
        drain();
        assert(samples-initial==lengths[i]);
    }
    assert(head==tail && !underruns && completed==14 && starts==1);
    /* An exactly full last page needs one more write before the next cue. */
    unsigned before=samples;
    device_audio(2,0);
    device_audio(7,0);
    audio_dispatch();
    pump();
    assert(!remaining && end_pending && buffered==256 && submitted==LEAD);
    audio_dispatch();
    assert(playing==2 && head!=tail);
    pump();
    assert(!end_pending && !page_samples[(page+submitted-1)%PAGES]);
    audio_dispatch();
    assert(playing==7 && head==tail);
    pump();
    assert(remaining==256 && buffered==512);
    delayed_draw();
    drain();
    assert(completed==16 && samples-before==768 && starts==1 && !underruns);
    for (int i=5;i<=6;i++) {
        device_audio(i,0);
        audio_dispatch();
        while (remaining) pump();
        assert(buffered);
        audio_interrupt();
        assert(!device_audio_busy() && playing==-1);
    }
    assert(interrupted==2);
    device_audio(4,0);
    audio_dispatch();
    assert(playing==4);
    device_audio_policy(1,20,2);
    assert(playing==-1);
    device_audio(0,0);
    device_audio(1,1); /* audition bypasses a disabled category */
    audio_dispatch();
    assert(playing==1);
    drain();
    device_audio(3,0);
    device_audio_policy(1,0,7);
    assert(!amp_on && head==tail && pm[0x11]==4);
    device_audio_policy(1,20,7);
    for (int i=0;i<16;i++) pump();
    for (int i=0;i<30;i++) device_audio(i%14,0);
    assert(dropped==15);
    for (int i=15;i<30;i++) {
        audio_dispatch();
        assert(playing==i%14);
        drain();
    }
    assert(!underruns && completed==32);
    clip_endings();
    recovery();
    /* A single numeric sentinel checks stereo packing in memory. Nothing
     * is written to a host audio device or exported to an audio file. */
    device_bank[CLIP_BASE+72]=0xff;
    device_bank[CLIP_BASE+73]=0x7f;
    device_audio(0,0);
    audio_dispatch();
    pump();
    uint32_t data=stereo[(page+submitted-1)%PAGES][0];
    assert(data && (data>>16)==(data&0xffff));
    audio_test_mute();
    assert(wanted && test_mute && !amp_on && pm[0x11]==4);
    check_ring();
    unsigned played=samples, errors=underruns;
    for (int seed=0;seed<3;seed++) {
        audio_reset();
        device_audio_policy(1,20,7);
        device_audio(0,0);
        audio_dispatch();
        drain();
        assert(test_mute && !amp_on && pm[0x11]==4 && underruns==errors);
    }
    assert(samples==played+3);
    pm[0x11]|=8;
    for (int k=0;k<90;k++) pump();
    assert(!amp_on && pm[0x11]==4);

    stress();
    device_audio(1,1);
    device_audio_policy(0,20,7);
    assert(head==tail && !amp_on && pm[0x11]==4);
    device_audio_policy(1,20,7);
    recover(5,BIT(3));
    for (unsigned k=0;k<16;k++) pump();
    assert(test_mute && !amp_on && buffered && remaining);
    /* Failed transfer restart must silence output and finish in bounded time. */
    stuck=1;
    ms+=500;
    audio_service();
    assert(!active && underruns==errors+2 && !amp_on);
    assert(!device_audio_busy() && playing==-1 && (DMA(0x80)&BIT(20)));
    puts("PASS I2S clock, eight-page DMA across 104 ms render, 56 clip boundaries, queue, test mute, interruption and fault recovery");
}
