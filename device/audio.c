/* StickS3 only. I2S0 TX and GDMA channel 0. Use the supplied SPCM clips
 * directly from DROM. No microphone, filesystem or generated sounds. */
#include "hw.h"
#define I2S(off) REG(0x6000f000u+(off))
#define DMA(off) REG(0x6003f000u+(off))
enum { PAGES=16, LEAD=8, FRAMES=256, PAGE_SIZE=FRAMES*4,
       CLIP_BASE=402392+1130120, CLIP_BYTES=841872 };
struct desc {
    volatile uint32_t flags;
    uint32_t *buffer;
    struct desc *next;
};
_Static_assert(sizeof(struct desc)==12,"GDMA requires 3-word descriptors");
static struct desc ring[PAGES] __attribute__((aligned(16)));
static uint32_t stereo[PAGES][FRAMES] __attribute__((aligned(16)));
static int codec,amp_output,amp_on,active,last_cue=-1;
static uint8_t amp_mode,amp_drive,amp_function,amp_level;
static int wanted,master,mask,level,playing=-1,end_pending;
static uint32_t checked,amp_errors,muted_until,ready_at;
static uint32_t buffered,completed,dropped,interrupted;
static uint16_t page_samples[PAGES];
static uint8_t page_end[PAGES];
static unsigned submitted,starts,fifo_errors,hung,max_gap,last_service;
static int test_mute; /* BSS only. A serial seed must not clear this latch. */
/* SoundQueue in the supplied game has 16 slots with one empty sentinel. */
struct entry { uint8_t cue, audition; };
static struct entry queue[16];
static unsigned head,tail;
static uint32_t page,packets,samples,underruns,progress,remaining;
static const uint8_t *pcm;
static float gain;

static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 |
           (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static int clip(int cue) {
    if (cue<0 || cue>=14 || (uintptr_t)device_bank_end-(uintptr_t)device_bank <
        CLIP_BASE+CLIP_BYTES) return 0;
    const uint8_t *bank=device_bank+CLIP_BASE;
    if (read32(bank)!=0x4d435053 || read32(bank+4)!=0x000e0001) return 0;
    uint32_t off=read32(bank+8+4*cue);
    if (off<64 || off>CLIP_BYTES-8 || read32(bank+off)!=22050) return 0;
    uint32_t n=read32(bank+off+4);
    if (!n || n>(CLIP_BYTES-off-8)/2) return 0;
    pcm=bank+off+8;
    remaining=n;
    return 1;
}
/* Order of the binary32 multiplies and signed Q8 shift follows the supplied
 * audio_gain playback policy. Samples reach both channels at the same level. */
static float coefficient(int percent) {
    unsigned master=((unsigned)percent*255+50)/100;
    float level=((2.0f/5644768.0f)/268435456.0f)*(master*master);
    return level*(255*255);
}
static uint32_t sample(void) {
    int16_t raw=(int16_t)((uint16_t)pcm[0]|((uint16_t)pcm[1]<<8));
    pcm+=2;
    remaining--;
    samples++;
    int32_t q8=(int32_t)(((float)raw*gain)*5644768.0f);
    uint32_t v=(uint16_t)(q8>>8);
    return v | (v<<16);
}
/* PM1 may NACK its first transaction after idle. Set GPIO3 in one
 * masked operation and allow the output to settle before verifying it.
 * Match the supplied power driver's read order. Never touch PM1 GPIO2
 * (LCD supply) when recovering an amplifier state. */
static int amp_verify(void) {
    amp_mode=amp_drive=amp_function=amp_level=0xff;
    int ok=pm_read(0x6e,0x10,&amp_mode,1);
    ok &= pm_read(0x6e,0x13,&amp_drive,1);
    ok &= pm_read(0x6e,0x16,&amp_function,1);
    ok &= pm_read(0x6e,0x11,&amp_level,1);
    amp_output=ok && (amp_mode&8) && !(amp_drive&8) && !(amp_function&0xc0);
    amp_on=amp_output && (amp_level&8);
    checked=device_millis();
    return amp_output;
}
static int amp_level_set(int on) {
    uint8_t v;
    return pm_read(0x6e,0x11,&v,1) && pm_write(0x6e,0x11,(v&~8u)|(on ? 8:0));
}
static int amplifier(int on) {
    if (test_mute) on=0;
    if (!pmic_ok || (on && !codec)) return 0;
    if (amp_output && amp_on==on) return 1;
    for (unsigned i=0;i<3;i++) {
        int ok=amp_output || (amp_level_set(0) && pm_update(0x16,0xc0,0) &&
                             pm_update(0x13,8,0) && pm_update(0x10,8,8));
        if (ok) ok=amp_level_set(on);
        wait_us(2000);
        if (amp_verify() && ok && amp_on==on) {
            if (on) ready_at=device_millis()+10;
            return 1;
        }
        ++amp_errors;
    }
    /* Fail silent, but allow another bounded attempt on a future cue. */
    (void)amp_level_set(0);
    wait_us(2000);
    (void)amp_verify();
    return 0;
}
static void own(unsigned page_id) {
    __asm__ volatile ("memw" ::: "memory");
    ring[page_id].flags=BIT(31)|BIT(30)|(PAGE_SIZE<<12)|PAGE_SIZE;
}
/* Keep eight 256-frame pages in flight (~93 ms) even during long draws.
 * Only CPU-owned slots are ever modified. */
static void submit(void) {
    while (submitted<LEAD) {
        unsigned i=(page+submitted)%PAGES;
        if (ring[i].flags&BIT(31)) break;
        unsigned n=remaining<FRAMES ? remaining:FRAMES;
        page_samples[i]=n;
        page_end[i]=n && n==remaining;
        /* The original discovers EOF on the first sample past the clip.
         * A full final page defers that check until the next free page.
         * Partial pages already contain the first silent sample. */
        end_pending=page_end[i] && n==FRAMES;
        buffered+=n;
        for (unsigned k=0;k<FRAMES;k++) {
            uint32_t data=k<n ? sample():0;
            stereo[i][k]=test_mute ? 0:data;
        }
        own(i);
        submitted++;
    }
}
static int restart(void) {
    /* Only for startup, an explicit flush, or error recovery. Never restart
     * TX to switch between clips. Keep codec master clock running. */
    active=0;
    DMA(0x80)|=BIT(20);
    I2S(0x24)&=~BIT(2);
    DMA(0x60)=1;
    DMA(0x60)=BIT(4)|BIT(3)|BIT(2); /* descriptor burst and writeback */
    DMA(0x64)=BIT(12); /* check ownership, never recycle stale data */
    DMA(0x70)=0;
    DMA(0x74)=0xff;
    DMA(0xa8)=3; /* I2S0 */
    page=buffered=submitted=0;
    for (unsigned i=0;i<PAGES;++i) {
        ring[i].flags=0;
        ring[i].buffer=stereo[i];
        ring[i].next=&ring[(i+1)%PAGES];
    }
    submit();
    const uint32_t mode=BIT(19)|BIT(15)|BIT(13)|BIT(12)|BIT(9)|BIT(6);
    I2S(0x24)=mode|3;
    I2S(0x24)=mode;
    I2S(0x18)=0xf;
    I2S(0x24)=mode|BIT(8);
    for (unsigned i=0;i<50000;i++) {
        if (!(I2S(0x24)&BIT(8))) {
            __asm__ volatile("memw" ::: "memory");
            DMA(0x80)=(uintptr_t)ring & 0xfffffu;
            DMA(0x80)|=BIT(21);
            for (unsigned k=0;k<50000;k++) {
                unsigned pending=DMA(0x68)&15;
                if (pending&(BIT(2)|BIT(3))) break;
                if (!(DMA(0x78)&BIT(5)) || pending) {
                    I2S(0x24)=mode|BIT(2);
                    last_service=progress=device_millis();
                    ++starts;
                    active=1;
                    return 1;
                }
            }
            break;
        }
    }
    DMA(0x80)|=BIT(20);
    return 0;
}
void audio_init(void) {
    if (!pmic_ok) return;
    /* PM1 GPIO3 is the external speaker amplifier enable. Keep it low
     * throughout codec setup and until the silent DMA ring is advancing. */
    if (!amplifier(0)) return;
    static const uint8_t setup[][2]={
        {0,0x80},{1,0xb5},{2,0x18},{0x0d,1},
        {0x12,0},{0x13,0x10},{0x32,0xbf},{0x37,8}
    };
    for (unsigned i=0;i<sizeof(setup)/sizeof(setup[0]);++i) {
        if (!pm_write(0x18,setup[i][0],setup[i][1])) return;
    }
    codec=1;
    pm_checkpoint(0);
    SYS(0x18)|=BIT(4);
    SYS(0x1c)|=BIT(6);
    SYS(0x20)|=BIT(4); SYS(0x20)&=~BIT(4);
    SYS(0x24)|=BIT(6); SYS(0x24)&=~BIT(6);
    DMA(0x3c8)|=BIT(0);
    DMA(0x3c8)&=~BIT(0);
    DMA(0x3c8)|=BIT(4);
    /* MCLK = 160 MHz / (28 + 152/441) = 256 * 22050 Hz.
     * S3 requires a temporary divisor of two before target X/Y/Z. */
    const uint32_t source=BIT(29)|(2u<<27)|BIT(26);
    I2S(0x30)&=~BIT(29);
    I2S(0x34)=source|2;
    I2S(0x3c)=1u<<9;
    I2S(0x3c)=(1u<<9)|152;
    I2S(0x3c)=(137u<<9)|152;
    I2S(0x3c)=(1u<<18)|(137u<<9)|152;
    I2S(0x34)=source|28;
    /* As on the supplied S3, use the identically divided RX clock for the
     * codec's MCLK pin. RX data and microphone capture remain disabled. */
    I2S(0x30)=(source&~BIT(29))|2;
    I2S(0x38)=1u<<9;
    I2S(0x38)=(1u<<9)|152;
    I2S(0x38)=(137u<<9)|152;
    I2S(0x38)=(1u<<18)|(137u<<9)|152;
    I2S(0x30)=source|28;
    /* Philips I2S, 16 bits x 2, WS active low, BCLK = MCLK/8. */
    I2S(0x2c)=BIT(30)|BIT(29)|(15u<<24)|(15u<<18)|(15u<<13)|(7u<<7)|15;
    I2S(0x54)=(1u<<16)|3;
    I2S(0x14)=0;
    prepare_pin(18,1,0); route_pin(18,23);
    prepare_pin(17,1,0); route_pin(17,22);
    prepare_pin(15,1,0); route_pin(15,24);
    prepare_pin(14,1,0); route_pin(14,25);
    (void)restart();
    pm_checkpoint(1);
}
static void cancel(void) {
    playing=-1;
    remaining=end_pending=0;
    if (active && buffered && !restart()) (void)amplifier(0);
    buffered=0;
}
void audio_test_mute(void) {
    /* This command affects the hardware path only. It never changes trainer
     * preferences. The normal gain and sample accounting still run, but no
     * nonzero samples reach DMA and no later path can raise amplifier EN. */
    test_mute=1;
    if (pmic_ok) {
        (void)amp_verify();
        (void)amplifier(0);
    }
    if (active && buffered && !restart()) { playing=-1; remaining=buffered=0; }
}
void audio_reset(void) {
    head=tail=0;
    master=mask=level=wanted=0;
    cancel();
    if (amp_on) (void)amplifier(0);
    ready_at=muted_until=device_millis();
}
void device_audio_policy(int enabled, int percent, int categories) {
    int audible=enabled && percent>0;
    if (enabled!=master || categories!=mask || !audible) cancel();
    master=enabled;
    mask=categories;
    if (percent!=level) {
        level=percent<0 ? 0:percent>100 ? 100:percent;
        gain=coefficient(level);
    }
    if (!audible) {
        head=tail=0;
        if (amp_on) (void)amplifier(0);
        muted_until=device_millis()+100;
    }
    wanted=audible;
}
int device_audio_feeding(void) { return remaining || end_pending; }
int device_audio_busy(void) { return remaining || buffered; }
void audio_interrupt(void) {
    /* Only Win and Blackjack yield to button edges and USB keys. */
    if (playing==5 || playing==6) {
        ++interrupted;
        cancel();
    }
}
static unsigned category(int cue) {
    switch (cue) {
        case 0: case 1: case 4: case 11: return 1;
        case 2: case 3: case 9: return 2;
        default: return 4;
    }
}
void device_audio(int cue,int audition) {
    if (cue<0 || cue>=14 || !wanted || !active) return;
    unsigned next=(tail+1)%16;
    if (next==head) { head=(head+1)%16; ++dropped; }
    queue[tail]=(struct entry){cue,!!audition};
    tail=next;
}
/* Dispatch only after presentation and the end-of-clip probe. The
 * diagnostic busy flag separately tracks buffered samples until playback. */
void audio_dispatch(void) {
    if (head==tail || !wanted || !active || !packets || remaining || end_pending) return;
    if (!test_mute && (!amp_on || (int32_t)(device_millis()-ready_at)<0)) return;
    while (head!=tail) {
        struct entry e=queue[head];
        head=(head+1)%16;
        if (!e.audition && !(category(e.cue)&mask)) continue;
        if (!clip(e.cue)) continue;
        last_cue=playing=e.cue;
        break;
    }
}
static void replenish(uint32_t now) {
    while (submitted && !(ring[page].flags&BIT(31))) {
        buffered-=page_samples[page];
        completed+=page_end[page];
        page=(page+1)%PAGES;
        --submitted;
        ++packets;
        progress=now;
    }
    submit();
}
/* Called at image and text boundaries by the Xtensa renderer. No I2C,
 * restarts, new cues or game callbacks here. Fault handling and amplifier
 * policy belong to audio_service in the main loop and display transfer. */
void audio_refill(void) {
    if (!active || (DMA(0x68)&(BIT(2)|BIT(3)))) return;
    uint32_t now=device_millis();
    if (now-progress>450) return;
    if (now-last_service>max_gap) max_gap=now-last_service;
    last_service=now;
    replenish(now);
}
void audio_service(void) {
    if (!active) return;
    uint32_t now=device_millis();
    if (now-last_service>max_gap) max_gap=now-last_service;
    last_service=now;
    uint32_t flags=DMA(0x68);
    if (flags&0xf0) { fifo_errors|=flags&0xf0; DMA(0x74)=flags&0xf0; }
    if (I2S(0x0c)&BIT(3)) { ++hung; I2S(0x18)=BIT(3); }
    if ((flags&(BIT(2)|BIT(3))) || now-progress>450) {
        ++underruns;
        /* Keep the unread portion when replacing the failed DMA
         * transfer. Prime the restart with silence without advancing pcm. */
        uint32_t unread=remaining;
        remaining=buffered=end_pending=0;
        (void)amplifier(0);
        if (!packets || !restart()) { active=0; DMA(0x80)|=BIT(20); }
        else remaining=unread;
        if (!remaining) playing=-1;
        return;
    }
    replenish(now);
    if (!device_audio_busy()) playing=-1;
    if (!wanted) muted_until=now+100;
    int enable=!test_mute && wanted && packets && (int32_t)(now-muted_until)>=0;
    if (now-checked>=1000) {
        (void)amp_verify();
        (void)amplifier(enable);
    } else if (enable && !amp_on && amp_output && now-checked>=100) {
        (void)amplifier(1);
    }
}
void audio_status(void) {
    device_puts(" test_mute="); device_puts(test_mute?"true":"false");
    device_puts(" audio_starts="); device_int(starts);
    device_puts(" audio_fifo_flags="); device_int(fifo_errors);
    device_puts(" audio_hung="); device_int(hung);
    device_puts(" audio_max_gap_ms="); device_int(max_gap);
    device_puts(" audio_lead="); device_int(submitted);
    device_puts(" codec="); device_puts(codec?"true":"false");
    device_puts(" amp_output="); device_puts(amp_output?"true":"false");
    device_puts(" amp_on="); device_puts(amp_on?"true":"false");
    device_puts(" amp_mode="); device_int(amp_mode);
    device_puts(" amp_drive="); device_int(amp_drive);
    device_puts(" amp_function="); device_int(amp_function);
    device_puts(" amp_level="); device_int(amp_level);
    device_puts(" amp_errors="); device_int(amp_errors);
    device_puts(" audio_ready="); device_puts(active && packets?"true":"false");
    device_puts(" audio_pages="); device_int(packets);
    device_puts(" audio_samples="); device_int(samples);
    device_puts(" audio_underruns="); device_int(underruns);
    device_puts(" audio_queue="); device_int((tail+16-head)%16);
    device_puts(" audio_busy="); device_puts(device_audio_busy()?"true":"false");
    device_puts(" audio_buffered="); device_int(buffered);
    device_puts(" audio_playing="); device_int(playing);
    device_puts(" audio_finished="); device_int(completed);
    device_puts(" audio_interrupted="); device_int(interrupted);
    device_puts(" audio_dropped="); device_int(dropped);
    device_puts(" audio_cue="); device_int(last_cue);
}
