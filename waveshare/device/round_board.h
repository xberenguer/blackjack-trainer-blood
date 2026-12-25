#ifndef BJ_ROUND_BOARD_H
#define BJ_ROUND_BOARD_H
#include <stdint.h>

/* Call once before PSRAM, then board_init() and audio_init() in that order. */
void board_early(void);
/* The application owns an immutable logical 466x466 canvas during each push. */
const uint16_t *round_pixels(void);
/* Sample/debounce only. Do not render, dispatch events or re-enter SPI here. */
void round_poll_buttons(void);

#endif
