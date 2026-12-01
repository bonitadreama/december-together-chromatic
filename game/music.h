#ifndef DECEMBER_MUSIC_H
#define DECEMBER_MUSIC_H
#include <stdint.h>

void music_init(uint8_t enabled);
void music_set_enabled(uint8_t enabled);
void music_tick(void);

#endif
