/* Host bindings only. Blood runs the game and writes the entire framebuffer. */
#include "device/device.h"
#include "trainer.h"
#define S device_state
#define STATE S, DEVICE_STATE_LEN
static unsigned cues;
static uint32_t epoch;
static int last_level, last_flip, failed;
static void synchronize(void) {
    device_audio_policy(S[4109],S[4108],S[4110]);
    if(S[4111]!=last_level) device_brightness(last_level=S[4111]);
    if(S[4112]!=last_flip) device_flip(last_flip=S[4112]);
}
void app_init(void) {
    int pair;
    do { pair=bj_colors(device_random()); } while(pair<0);
    epoch=device_millis();
    failed=bj_boot(STATE,(int32_t)device_seed,(int32_t)(device_seed>>32),pair)!=1;
    last_level=last_flip=-1;
    cues=0;
    synchronize();
}
int app_hold_ms(int button) {
    return button==0 && S[4096]==83 && S[4097]<2 ? 3000:850;
}
int app_combo(void) { return S[4096]==41; }
int app_split_reveal(void) {
    return S[4096]==28 && S[4170]!=0 && S[15]>1 && S[4187]==0;
}
int app_step(int event,uint32_t ms) {
    if(failed) return 0;
    int reveal=S[4168];
    int split=app_split_reveal();
    int dirty=bj_step(STATE,event,(int32_t)(ms-epoch));
    if(dirty<0) { failed=2; return 0; }
    /* Advance one cooperative Blood work slice while the sound source is idle. */
    if (event==DEVICE_TICK && S[20498]==1 && !device_audio_feeding()) {
        int32_t *work=study_memory();
        int32_t fallback=0;
        int result=bj_study(STATE,work ? work:&fallback,work ? 135168:1,64);
        if (result<0) { failed=4; return 0; }
        dirty|=result;
    }
    if (split && (reveal!=S[4168] || !S[4170])) device_consume_release_tails();
    if (dirty) synchronize();
    for (int i=0;i<S[4181] && i<16;i++) {
        int cue=S[4190+i];
        cues++;
        device_audio(cue,(S[4179]>>i)&1);
    }
    return dirty;
}
void app_presented(void) { if(!failed) bj_step(STATE,-1,(int32_t)(device_millis()-epoch)); }
void app_render(void) {
    if (bj_draw(STATE,device_pixels,DEVICE_WIDTH*DEVICE_HEIGHT,device_bank,
            (size_t)(device_bank_end-device_bank))!=1) failed=3;
}
#define FIELD(name,value) do { device_puts(name "="); device_int(value); device_puts(" "); } while(0)
void app_status(void) {
    FIELD("error",failed); FIELD("view",S[4096]); FIELD("focus",bj_focus(STATE));
    FIELD("page",S[4098]); FIELD("mode",S[4102]); FIELD("phase",S[0]);
    FIELD("busy",S[4119]||S[4170]||S[0]==4||S[0]==7);
    FIELD("pair",S[4106]*5+S[4107]); FIELD("chips",S[1]); FIELD("bet",S[4]);
    FIELD("net",S[8]); FIELD("rounds",S[9]); FIELD("shoe",S[17]); FIELD("decks",S[31]);
    FIELD("volume",S[4108]); FIELD("sound",S[4109]); FIELD("mask",S[4110]);
    FIELD("brightness",S[4111]); FIELD("flip",S[4112]); FIELD("fast",S[4113]);
    FIELD("correct",S[4126]); FIELD("errors",S[4127]); FIELD("assisted",S[4128]);
    FIELD("psram",study_memory()!=NULL); FIELD("study_full",S[20519]);
    FIELD("study_progress",S[20498]); FIELD("study_done",S[20499]); FIELD("published",S[20517]);
    FIELD("graded",S[4125]); FIELD("cues",cues); FIELD("hands",S[15]);
}
