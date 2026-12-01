#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "art.h"

/* One battery-backed save belongs to this cartridge. */
#define SAVE ((volatile uint8_t *)0xA000)
#define SAVE_MAGIC_A 0xD2
#define SAVE_MAGIC_B 0x26

static const palette_color_t house_palette[4] = {
    RGB8(17, 43, 57), RGB8(163, 83, 48),
    RGB8(255, 236, 197), RGB8(246, 188, 91)
};
static const palette_color_t wreath_palette[4] = {
    RGB8(17, 43, 57), RGB8(35, 111, 70),
    RGB8(197, 52, 58), RGB8(255, 236, 197)
};

static uint8_t opened;
static uint8_t placed;
static uint8_t spot;   /* 0 roof, 1 door, 2 path */
static uint8_t game_mode;   /* 0 unopened, 1 choosing, 2 placed, 3 detail, 4 help */
static uint8_t last_keys;

static void read_save(void) {
    ENABLE_RAM;
    if (SAVE[0] == SAVE_MAGIC_A && SAVE[1] == SAVE_MAGIC_B &&
        SAVE[2] <= 1 && SAVE[3] <= 1 && SAVE[4] <= 2 &&
        SAVE[5] == (uint8_t)(SAVE[2] ^ SAVE[3] ^ SAVE[4] ^ 0x5A)) {
        opened = SAVE[2];
        placed = SAVE[3];
        spot = SAVE[4];
    } else {
        opened = 0;
        placed = 0;
        spot = 1;
    }
    DISABLE_RAM;
    game_mode = opened ? (placed ? 2 : 1) : 0;
}

static void write_save(void) {
    ENABLE_RAM;
    SAVE[0] = SAVE_MAGIC_A;
    SAVE[1] = SAVE_MAGIC_B;
    SAVE[2] = opened;
    SAVE[3] = placed;
    SAVE[4] = spot;
    SAVE[5] = (uint8_t)(opened ^ placed ^ spot ^ 0x5A);
    DISABLE_RAM;
}

static void show_wreath(void) {
    uint8_t x, y, i;
    if (!opened || game_mode == 4) {
        for (i = 0; i != 4; ++i) hide_sprite(i);
        return;
    }
    x = spot == 0 ? 72 : (spot == 1 ? 73 : 73);
    y = spot == 0 ? 29 : (spot == 1 ? 70 : 96);
    for (i = 0; i != 4; ++i) {
        move_sprite(i, x + (i & 1) * 8 + 8, y + (i >> 1) * 8 + 16);
    }
}

static uint8_t glyph_for(char value) {
    uint8_t index = 0;
    while (font_chars[index] && font_chars[index] != value) ++index;
    return font_chars[index] ? FONT_START + index : FONT_START;
}

static void draw_line(uint8_t row, const char *value) {
    uint8_t cells[20], length = 0, offset, i;
    while (value[length] && length < 20) ++length;
    offset = (20 - length) >> 1;
    for (i = 0; i != 20; ++i) cells[i] = FONT_START;
    for (i = 0; i != length; ++i) cells[offset + i] = glyph_for(value[i]);
    set_bkg_tiles(0, row, 20, 1, cells);
}

static void render(void) {
    if (game_mode == 0) {
        draw_line(14, "DECEMBER TOGETHER");
        draw_line(16, "A OPEN DAY 01 B HELP");
    } else if (game_mode == 1) {
        draw_line(14, "ASK AI: WHERE?");
        draw_line(16, spot == 0 ? "< ROOF > A HANG" : spot == 1 ? "< DOOR > A HANG" : "< PATH > A HANG");
    } else if (game_mode == 2) {
        draw_line(14, spot == 0 ? "WREATH ON THE ROOF" : spot == 1 ? "WREATH BY THE DOOR" : "WREATH BY THE PATH");
        draw_line(16, "A VIEW B MOVE");
    } else if (game_mode == 3) {
        draw_line(14, "PEPPERMINT WREATH");
        draw_line(16, "A BACK B MOVE");
    } else {
        draw_line(14, "BUILD WITH YOUR AI");
        draw_line(16, "A BACK TO DAY 01");
    }
    show_wreath();
}

void main(void) {
    uint8_t keys, pressed, changed;
    DISPLAY_OFF;
    SPRITES_8x8;
    set_bkg_palette(0, 1, house_palette);
    set_sprite_palette(0, 1, wreath_palette);
    set_bkg_data(0, BG_TILE_COUNT, bg_tiles);
    set_bkg_tiles(0, 0, 20, 18, bg_map);
    set_sprite_data(0, 4, wreath_tiles);
    set_sprite_tile(0, 0);
    set_sprite_tile(1, 1);
    set_sprite_tile(2, 2);
    set_sprite_tile(3, 3);
    set_sprite_prop(0, 0);
    set_sprite_prop(1, 0);
    set_sprite_prop(2, 0);
    set_sprite_prop(3, 0);
    read_save();
    render();
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;

    while (1) {
        wait_vbl_done();
        keys = joypad();
        pressed = keys & (uint8_t)~last_keys;
        last_keys = keys;
        changed = 0;
        if (game_mode == 0) {
            if (pressed & J_A) {
                opened = 1;
                placed = 0;
                game_mode = 1;
                write_save();
                changed = 1;
            } else if (pressed & J_B) { game_mode = 4; changed = 1; }
        } else if (game_mode == 1) {
            if (pressed & J_LEFT) { spot = spot == 0 ? 2 : spot - 1; changed = 1; }
            else if (pressed & J_RIGHT) { spot = spot == 2 ? 0 : spot + 1; changed = 1; }
            else if (pressed & J_A) { placed = 1; game_mode = 2; write_save(); changed = 1; }
            else if (pressed & J_B) { game_mode = 3; changed = 1; }
        } else if (game_mode == 2) {
            if (pressed & J_A) { game_mode = 3; changed = 1; }
            else if (pressed & J_B) { game_mode = 1; changed = 1; }
        } else if (game_mode == 3) {
            if (pressed & J_A) { game_mode = placed ? 2 : 1; changed = 1; }
            else if (pressed & J_B) { game_mode = 1; changed = 1; }
        } else if (pressed & (J_A | J_B)) { game_mode = 0; changed = 1; }
        if (changed) render();
    }
}
