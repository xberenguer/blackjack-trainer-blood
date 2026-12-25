/* In-memory USB endpoints, clock and simulated app for the actual poll loop. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BIT(n) (1u<<(n))
#define REG(a) (*reg_at(a))
#define SYS(off) REG(0x600c0000u+(off))
enum { DEVICE_WIDTH=240, DEVICE_HEIGHT=135, DEVICE_STATE_LEN=21504, DEVICE_TICK=0,
       DEVICE_BLUE='b', DEVICE_GREY='g', DEVICE_BLUE_HOLD='h', DEVICE_GREY_HOLD='m',
       DEVICE_BOTH='x' };
static uint32_t *reg_at(unsigned addr);
static uint32_t timestamp, down, muted, resets, holds, combo, split, recalls, refills;
static int32_t ram[524288];
static int ready;
static int32_t *study_memory(void) { return ready ? ram:NULL; }
static uint32_t cycles(void) { return timestamp*1000u; }
static void wait_us(unsigned n) { (void)n; }
static uint32_t board_buttons(void) { return down; }
static void audio_refill(void) { ++refills; }
static void audio_test_mute(void) { muted=1; }
static void audio_reset(void) { ++resets; }
static void app_init(void) {}
static int app_combo(void) { return combo; }
static int app_split_reveal(void) { return split; }
static int app_hold_ms(int button) { return !button && holds ? 3000:850; }
static int app_step(int event,uint32_t ms);
static void app_status(void);
static void board_early(void) {}
static void board_init(void) {}
static void board_present(void) {}
static void board_status(void) {}
static void audio_init(void) {}
static void audio_status(void) {}
static void audio_interrupt(void) {}
static void audio_service(void) {}
static void audio_dispatch(void) {}
static void cpu_start(void) {}
static void pm_checkpoint(unsigned n) { (void)n; }
static void app_render(void) {}
static void app_presented(void) {}

#include "platform.inc"

static int app_step(int event,uint32_t ms) {
    assert(ms==timestamp);
    if (!event && split) {
        device_consume_release_tails();
        split=0;
        return 1;
    }
    recalls++;
    return 0;
}
static void app_status(void) { device_puts("error=0 psram=1"); }
static uint32_t ctrl, outword, inword, pending, available, stalled, dummy;
static uint8_t out[435000];
static unsigned length;
static void commit(void) {
    if (pending) {
        assert(length<sizeof(out) && outword<256);
        out[length++]=(uint8_t)outword;
        pending=0;
    }
}
static uint32_t *reg_at(unsigned addr) {
    commit();
    if (addr==0x60038004u) {
        ctrl=(stalled ? 0:BIT(1))|(available ? BIT(2):0);
        return &ctrl;
    }
    if (addr==0x60038000u) {
        if (available) { available=0; return &inword; }
        pending=1;
        return &outword;
    }
    dummy=0;
    return &dummy;
}
static int send_key(char key) {
    assert(!available);
    inword=(uint8_t)key;
    available=1;
    int rc=serial_input();
    assert(!available);
    return rc;
}
static void drain(void) {
    for (unsigned i=0;tx_off<tx_end;i++) {
        assert(i<8000);
        unsigned before=tx_off;
        usb_service();
        assert(tx_off-before<=63);
    }
    commit();
    assert(length==tx_end && length<sizeof(out));
    out[length]=0;
}
static void sample_at(unsigned ms,unsigned mask) {
    timestamp=ms;
    down=mask;
    round_poll_buttons();
}
static void edge_at(unsigned ms,unsigned mask) {
    sample_at(ms,mask);
    sample_at(ms+30,mask);
}
static int next_event(void) {
    int redraw=0;
    return poll_controls(&redraw);
}
static void controls(void) {
    sample_at(1,1); sample_at(20,0); sample_at(52,0);
    assert(!next_event());
    /* Two complete taps during one transfer, delivered in order. */
    edge_at(60,1); edge_at(100,0); edge_at(150,2); edge_at(200,0);
    assert(next_event()=='b' && next_event()=='g' && !next_event());
    edge_at(250,2); sample_at(1129,2);
    assert(!next_event());
    sample_at(1130,2); assert(next_event()=='m');
    edge_at(1150,0); assert(!next_event());
    holds=1;
    edge_at(1200,1); sample_at(4229,1); assert(!next_event());
    sample_at(4230,1); assert(next_event()=='h');
    edge_at(4300,0); assert(!next_event());
    combo=1; edge_at(4400,3); edge_at(4450,0);
    assert(next_event()=='x' && !next_event());
    edge_at(4500,1); assert(!next_event());
    split=1; edge_at(4550,0);
    int changed=0;
    assert(!poll_controls(&changed) && changed && !split);
    for (unsigned i=0;i<34;i++) edge_at(4600+i*50,!(i&1));
    assert(edge_overflows==1 && !next_event());
    edge_at(6400,2); edge_at(6480,0); assert(next_event()=='g');
}
static void frame(char key,uint16_t *src,unsigned count,const char *header) {
    length=0;
    for (unsigned i=0;i<count;i++) src[i]=(uint16_t)(i*31u+17);
    send_key(key);
    assert(length>0 && length<=63);
    memset(src,0,count*sizeof(*src)); /* Live pixels can change after the reply starts. */
    drain();
    unsigned start=strlen(header);
    assert(length==start+count*2+11 && !memcmp(out,header,start));
    for (unsigned i=0;i<count;i++) {
        unsigned c=(uint16_t)(i*31u+17);
        assert(out[start+i*2]==(c&255) && out[start+i*2+1]==c/256);
    }
    assert(!memcmp(out+length-11,"\nEND_FRAME\n",11));
}
int main(void) {
    clock_mhz=1;
    map_frames();
    assert(!round_pixels() && !snapshot);
    send_key('s'); drain(); assert(strstr((char *)out,"error=5 psram=0"));
    length=0; send_key('J'); drain(); assert(!strcmp((char *)out,"ERROR no PSRAM\n"));
    send_key('b'); assert(!recalls);
    send_key('q'); assert(muted);
    ready=1;
    map_frames();
    assert(round_pixels()==(uint16_t *)(ram+135168) && snapshot==(uint16_t *)(ram+245760));
    const char *seed="r0000006D\n";
    for (const char *p=seed;*p;p++) send_key(*p);
    assert(device_seed==109 && deterministic && resets==1 && muted);
    controls();
    ram[135167]=1; ram[243746]=2; ram[245759]=3; ram[354338]=4;
    frame('J',canvas,217156,"RGB565 466 466 434312\n");
    frame('f',device_pixels,32400,"RGB565 240 135 64800\n");
    assert(ram[135167]==1 && ram[243746]==2 && ram[245759]==3 && ram[354338]==4);
    assert(refills>=61);
    length=0; send_key('s'); drain();
    assert(strstr((char *)out,"fixed_seed=true") && strstr((char *)out,"error=0 psram=1"));
    stalled=1; length=0; send_key('J');
    assert(!tx_off && tx_end>434312);
    timestamp+=6001; usb_service();
    assert(tx_off==tx_end && !length);
    puts("PASS frozen round and compact frames, PSRAM isolation, mute, queued controls and timeout");
    return 0;
}
