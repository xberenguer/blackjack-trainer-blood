#ifndef BJ_DEVICE_H
#define BJ_DEVICE_H
#include <stdint.h>
#include <stddef.h>

enum { DEVICE_TICK=0, DEVICE_BLUE='b', DEVICE_GREY='g', DEVICE_GREY_HOLD='m',
       DEVICE_BLUE_HOLD='h', DEVICE_BOTH='x', DEVICE_STATE_LEN=21504,
       DEVICE_WIDTH=240, DEVICE_HEIGHT=135 };
extern int32_t device_state[DEVICE_STATE_LEN];
extern uint16_t device_pixels[DEVICE_WIDTH * DEVICE_HEIGHT];
extern const uint8_t device_bank[], device_bank_end[];
extern uint64_t device_seed; /* Explicit serial seeds are 31-bit. Never in status. */
uint32_t device_random(void);
uint32_t device_millis(void);
void device_feed(void);
/* First called by CPU0 before board_init. 524288 exclusive, initially zero
 * int32_t slots for study results, or NULL if initialization failed. */
int32_t *study_memory(void);
void device_brightness(uint8_t level); /* raw 0..255 */
void device_flip(int on);
void device_puts(const char *s);
void device_int(int32_t n);
void device_audio_policy(int enabled, int percent, int categories);
void device_audio(int cue, int audition); /* enqueue a bank clip, index 0..13 */
int device_audio_feeding(void); /* still filling this clip, as distinct from draining */
int device_audio_busy(void); /* includes clip frames queued to GDMA */
void device_consume_release_tails(void);

void app_init(void);
int app_step(int event, uint32_t ms);
int app_split_reveal(void); /* The player's own queued split draw. */
void app_presented(void);
void app_render(void);
void app_status(void); /* Call device_puts/device_int. No newline. */
int app_hold_ms(int button); /* Optional. 0 blue, 1 grey. Default 850. */
int app_combo(void); /* Optional. Enable simultaneous press => 'x'. */
#endif
