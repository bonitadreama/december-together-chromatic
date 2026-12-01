#include <gb/gb.h>
#include <gb/hardware.h>
#include <stdint.h>
#include "music.h"

/* Original 24-note winter jingle. GB frequency register = 2048 - 131072 / Hz.
 * One step is twelve VBlanks, except the final held note. */
#define C4 1548u
#define F4 1673u
#define G4 1714u
#define A4 1750u
#define C5 1798u
#define D5 1825u
#define E5 1849u
#define F5 1860u
#define G5 1881u
#define A5 1899u
#define B5 1915u
#define C6 1923u

static const uint16_t melody[24] = {
    C5,E5,G5,E5, D5,F5,A5,F5, E5,G5,C6,G5,
    D5,F5,B5,G5, E5,G5,C6,A5, G5,E5,D5,C5
};
static const uint16_t harmony[6] = { C4,G4,A4,F4,G4,C4 };
static volatile uint8_t playing;
static uint8_t step, frames_left;

void music_set_enabled(uint8_t enabled) {
    playing = enabled ? 1 : 0;
    if (!playing) {
        NR51_REG = 0;
        NR52_REG = 0;
        return;
    }
    NR52_REG = 0x80; /* Master sound on. */
    NR50_REG = 0x44; /* Moderate volume on both sides. */
    NR51_REG = 0x33; /* Channels 1 and 2 to left and right. */
    NR10_REG = 0;
    NR11_REG = 0x80; /* Bell-like 50% pulse lead. */
    NR21_REG = 0x40; /* Softer 25% pulse accompaniment. */
    step = 0;
    frames_left = 0;
}

void music_init(uint8_t enabled) {
    music_set_enabled(enabled);
}

void music_tick(void) {
    uint16_t pitch;
    if (!playing) return;
    if (frames_left) { --frames_left; return; }
    pitch = melody[step];
    NR12_REG = 0xA2;
    NR13_REG = (uint8_t)pitch;
    NR14_REG = 0x80 | (uint8_t)(pitch >> 8);
    if ((step & 3u) == 0) {
        pitch = harmony[step >> 2];
        NR22_REG = 0x72;
        NR23_REG = (uint8_t)pitch;
        NR24_REG = 0x80 | (uint8_t)(pitch >> 8);
    } else NR22_REG = 0;
    frames_left = step == 23 ? 23 : 11;
    step = step == 23 ? 0 : step + 1;
}
