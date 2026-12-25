/* Tests use a synthetic clock and in-memory endpoint. No OS I/O calls. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "device.h"

#define BIT(i) (1u<<(i))
int32_t device_state[DEVICE_STATE_LEN];
uint16_t device_pixels[DEVICE_WIDTH*DEVICE_HEIGHT];
uint64_t device_seed;
static int deterministic,advance,interrupts;
static uint32_t prng,inputs,random_words,last_seed[2],starts;
static uint32_t tx_off,tx_end,USB_DATA,USB_CTRL=BIT(2);
static unsigned command,mutes;
static void reply(int frame) { (void)frame; }
static void audio_reset(void) {}
static void audio_test_mute(void) { ++mutes; }
static void audio_interrupt(void) { ++interrupts; }
uint32_t device_random(void) { return ++random_words*0xabcde123u; }
uint32_t device_millis(void) { return 0; }
void device_brightness(uint8_t x) { (void)x; }
void device_flip(int n) { (void)n; }
void device_audio_policy(int a,int b,int c) { (void)a; (void)b; (void)c; }
void device_audio(int a,int b) { (void)a; (void)b; }
static int bj_colors(unsigned n) { (void)n; return 7; }
static int bj_boot(int32_t *s,int n,int32_t lo,int32_t hi,int pair) {
    assert(s==device_state && n==DEVICE_STATE_LEN && pair==7);
    last_seed[0]=lo;
    last_seed[1]=hi;
    starts++;
    return 1;
}
static int bj_step(int32_t *s,int n,int event,int ms) {
    assert(n==DEVICE_STATE_LEN && ms>=0);
    command=event;
    if (advance==1) s[4168]++;
    if (advance==2) s[4170]=0;
    return 1;
}
#include "controls.inc"

static void receive(const char *str) {
    while (*str) {
        USB_DATA=(unsigned char)*str++;
        (void)serial_input();
    }
}
static void seeds(void) {
    start(0);
    assert(!deterministic && last_seed[0]==0xabcde123u && last_seed[1]==0xabcde123u*2u);
    receive("r0000002A\n");
    assert(deterministic && prng==42 && last_seed[0]==42 && !last_seed[1]);
    receive("r0\nr00000000\nr123456789\nr80000000\nr1234+678\n");
    assert(starts==2 && last_seed[0]==42);
    receive("r7fffffff\r\n");
    assert(starts==3 && last_seed[0]==0x7fffffffu && !last_seed[1]);
    for (const char *key="bghmx";*key;key++) {
        USB_DATA=*key;
        assert(serial_input() && command==(unsigned)*key);
    }
    assert(interrupts==5 && inputs==5);
    uint64_t old=device_seed;
    receive("q");
    assert(mutes==1 && interrupts==5 && inputs==5 && old==device_seed);
    receive("r12q"); /* force mute even following a partial test seed */
    assert(mutes==2 && starts==3 && old==device_seed);
}
static void split(int key,int transition,int controlled) {
    start(44);
    S[4096]=28;
    S[4170]=2;
    S[15]=2;
    S[4187]=!controlled;
    advance=transition;
    assert(!poll_keys(key,10));
    assert(!poll_keys(key,39));
    assert(!poll_keys(key,40));
    app_step(0,45);
    assert(!poll_keys(0,90));
    int tap=key==1 ? 'b':'g';
    assert(poll_keys(0,120)==(controlled && transition ? 0:tap));
    /* Only the old press should be consumed. */
    assert(!poll_keys(key,150));
    assert(!poll_keys(key,180));
    assert(!poll_keys(0,210));
    assert(poll_keys(0,240)==tap);
}
/* At 900 ms a split advances on the very poll that would otherwise
 * register a tap or an 850 ms hold. Simulate both keys and both edges. */
static void split_boundary(int key,int transition,int held) {
    start(10);
    S[4096]=28;
    S[4170]=2;
    S[15]=2;
    S[4187]=0;
    advance=0;
    int redraw=0;
    unsigned press=held ? 20:570;
    assert(!poll_controls(key,press,&redraw));
    assert(!poll_controls(key,press+30,&redraw));
    if (!held) assert(!poll_controls(0,870,&redraw));
    advance=transition;
    redraw=0;
    command=123;
    assert(!poll_controls(held ? key:0,900,&redraw));
    assert(redraw && command==DEVICE_TICK);
    assert(transition==1 ? S[4168]==1:S[4170]==0);
    advance=0;
    assert(!poll_controls(0,920,&redraw));
    assert(!poll_controls(0,950,&redraw));
    assert(!poll_controls(key,980,&redraw));
    assert(!poll_controls(key,1010,&redraw));
    assert(!poll_controls(0,1060,&redraw));
    assert(poll_controls(0,1090,&redraw)==(key==1 ? 'b':'g'));
}
static void holds(void) {
    start(111);
    S[4096]=41;
    assert(!poll_keys(3,0));
    assert(poll_keys(3,30)=='x');
    assert(!poll_keys(0,60));
    assert(!poll_keys(0,90));
    for (unsigned key=1;key<=2;key++) {
        start(123);
        assert(!poll_keys(key,0));
        assert(!poll_keys(key,30));
        assert(!poll_keys(key,879));
        assert(poll_keys(key,880)==(key==1 ? 'h':'m'));
        assert(!poll_keys(0,900));
        assert(!poll_keys(0,930));
    }
    start(123);
    S[4096]=83;
    assert(!poll_keys(1,0));
    assert(!poll_keys(1,30));
    assert(!poll_keys(1,3029));
    assert(poll_keys(1,3030)=='h');
}
int main(void) {
    seeds();
    for (int k=1;k<=2;k++)
        for (int t=0;t<3;t++)
            for (int player=0;player<=1;player++) split(k,t,player);
    for (int k=1;k<=2;k++)
        for (int t=1;t<=2;t++)
            for (int held=0;held<=1;held++) split_boundary(k,t,held);
    holds();
    puts("PASS 12 split transitions, 8 same-poll boundaries, hold timing, chord, button commands and seed parsing");
}
