#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include "art.h"
#include "music.h"

/* Battery SRAM: V2 accepts the original six-byte day-one save. */
#define SAVE ((volatile uint8_t *)0xA000)
#define MODE_HOUSE 0
#define MODE_CHOOSE 1
#define MODE_DETAIL 2
#define MODE_CALENDAR 3
#define MODE_HELP 4
#define MODE_FINALE 5
#define MODE_NOTE 6
#define MODE_SETTINGS 7

static const palette_color_t house_palette[4] = {
    RGB8(17,43,57), RGB8(163,83,48), RGB8(255,236,197), RGB8(246,188,91)
};
static const palette_color_t item_palettes[3][4] = {
    {RGB8(17,43,57), RGB8(35,111,70), RGB8(197,52,58), RGB8(255,236,197)},
    {RGB8(17,43,57), RGB8(197,52,58), RGB8(246,188,91), RGB8(255,236,197)},
    {RGB8(17,43,57), RGB8(63,106,164), RGB8(255,236,197), RGB8(246,188,91)}
};
static const uint8_t item_x[24] = {
    0,39,56,98,112,13,137,26,126,48,68,85,
    103,42,115,4,146,56,97,23,132,63,91,77
};
static const uint8_t item_y[24] = {
    0,31,19,19,33,47,48,64,65,56,50,50,
    55,89,88,84,85,93,94,102,102,101,101,101
};
static const char * const item_names[24] = {
    "PEPPERMINT WREATH","ROOFTOP STAR","CANDY CANE","COZY CANDLE",
    "RIBBON BOW","GIFT FOR YOUR AI","SNOWFLAKE","SHINY ORNAMENT",
    "COOKIE HEART","WINDOW STAR","SWEET CANE","YOUR ORNAMENT",
    "WINTER CANDLE","FESTIVE BOW","LITTLE GIFT","FROSTY FLAKE",
    "CHRISTMAS MEMORY","GINGER HEART","GLOWING STAR","CANDY PATH",
    "CANDLE LIGHT","HOLIDAY RIBBON","SURPRISE GIFT","CHRISTMAS EVE"
};
static const char * const item_prompts[24] = {
    "ASK AI: WHERE?", "AI: NAME OUR STAR", "AI: A SWEET WISH",
    "AI: A COZY WISH", "AI: PICK A BOW", "GIVE AI A GIFT IDEA",
    "AI: A SNOW STORY", "AI: PICK A GEM", "AI: SWEET MEMORY",
    "AI: A STAR WISH", "AI: A SWEET IDEA", "ASK AI: DESIGN IT",
    "AI: A WARM WISH", "AI: NAME OUR BOW", "AI: A GIFT IDEA",
    "AI: NAME THE SNOW", "TELL AI A MEMORY", "AI: A HEART WISH",
    "AI: A NIGHT WISH", "AI: A SWEET NAME", "AI: A LIGHT WISH",
    "AI: NAME A RIBBON", "AI: SURPRISE ME", "OUR FINAL WISH"
};
static uint8_t opened[3];
static uint8_t choices[24]; /* 255: revealed, still waiting to be hung. */
static char notes[3][24]; /* AI gift, user ornament, memory tag. */
static uint8_t selected, pending, game_mode, last_keys, row_buffer[20];
static uint8_t note_cursor;
static uint8_t music_enabled = 1;

static uint8_t note_slot(void) {
    return selected==5 ? 0 : selected==11 ? 1 : selected==16 ? 2 : 255;
}

static uint8_t is_open(uint8_t day) {
    return (opened[day >> 3] & (1u << (day & 7))) != 0;
}
static void mark_open(uint8_t day) { opened[day >> 3] |= 1u << (day & 7); }
static void save_write(void) {
    uint8_t i, sum = 0x5A;
    ENABLE_RAM;
    SAVE[0]=0xD2; SAVE[1]=0x28; SAVE[2]=1;
    for (i=0;i!=3;++i) { SAVE[3+i]=opened[i]; sum^=opened[i]; }
    for (i=0;i!=24;++i) { SAVE[6+i]=choices[i]; sum^=choices[i]; }
    for (i=0;i!=72;++i) { SAVE[30+i]=notes[i/24][i%24]; sum^=notes[i/24][i%24]; }
    SAVE[102]=sum;
    SAVE[103]=0x4D; /* Separate setting extension preserves V3 checksum. */
    SAVE[104]=music_enabled;
    DISABLE_RAM;
}
static void save_read(void) {
    uint8_t i, sum=0x5A, valid=1, migrate=0;
    ENABLE_RAM;
    music_enabled = (SAVE[103]==0x4D && SAVE[104]<=1) ? SAVE[104] : 1;
    for (i=0;i!=72;++i) notes[i/24][i%24]=' ';
    if (SAVE[0]==0xD2 && (SAVE[1]==0x28 || SAVE[1]==0x27) && SAVE[2]==1) {
        for (i=0;i!=3;++i) { opened[i]=SAVE[3+i]; sum^=opened[i]; }
        for (i=0;i!=24;++i) {
            choices[i]=SAVE[6+i]; sum^=choices[i];
            if (choices[i]!=255 && choices[i]>2) valid=0;
        }
        if (SAVE[1]==0x28) {
            for (i=0;i!=72;++i) {
                notes[i/24][i%24]=SAVE[30+i];
                sum^=notes[i/24][i%24];
                if (notes[i/24][i%24]<' ' || notes[i/24][i%24]>'Z') valid=0;
            }
            if (sum!=SAVE[102]) valid=0;
        } else {
            if (sum!=SAVE[30]) valid=0;
            migrate=1;
        }
    } else valid=0;
    if (!valid) {
        for (i=0;i!=3;++i) opened[i]=0;
        for (i=0;i!=24;++i) choices[i]=255;
        for (i=0;i!=72;++i) notes[i/24][i%24]=' ';
        if (SAVE[0]==0xD2 && SAVE[1]==0x26 &&
            SAVE[2]<=1 && SAVE[3]<=1 && SAVE[4]<=2 &&
            SAVE[5]==(uint8_t)(SAVE[2]^SAVE[3]^SAVE[4]^0x5A)) {
            if (SAVE[2]) mark_open(0);
            if (SAVE[3]) choices[0]=SAVE[4];
        }
    }
    DISABLE_RAM;
    if (!valid || migrate) save_write();
    selected=0; game_mode=MODE_HOUSE;
}
static uint8_t glyph_for(char value) {
    uint8_t i=0;
    while (font_chars[i] && font_chars[i]!=value) ++i;
    return font_chars[i] ? FONT_START+i : FONT_START;
}
static void draw_line(uint8_t row, const char *value) {
    uint8_t length=0, offset, i;
    while (value[length] && length<20) ++length;
    offset=(20-length)>>1;
    for (i=0;i!=20;++i) row_buffer[i]=FONT_START;
    for (i=0;i!=length;++i) row_buffer[offset+i]=glyph_for(value[i]);
    set_bkg_tiles(0,row,20,1,row_buffer);
}
static void day_heading(void) {
    char text[7]={'D','A','Y',' ','0','0',0};
    text[4]='0'+(selected+1)/10;
    text[5]='0'+(selected+1)%10;
    draw_line(0,text);
}
static void show_items(void) {
    uint8_t day, sprite=0, x,y,i,choice;
    for (day=0;day!=24;++day) {
        if (!is_open(day)) continue;
        if (day==0) {
            choice=choices[0]==255 ? pending : choices[0];
            x=72; y=choice==0 ? 29 : choice==1 ? 70 : 96;
            for (i=0;i!=4;++i) {
                set_sprite_tile(sprite,i);
                set_sprite_prop(sprite,0);
                move_sprite(sprite++,x+(i&1)*8+8,y+(i>>1)*8+16);
            }
        } else {
            choice=choices[day]==255 ? 0 : choices[day];
            set_sprite_tile(sprite,day+3);
            set_sprite_prop(sprite,choice);
            move_sprite(sprite++,item_x[day]+8,item_y[day]+16);
        }
    }
    while (sprite<40) hide_sprite(sprite++);
}
static void draw_calendar(void) {
    uint8_t row,col,day,offset;
    draw_line(0,"DECEMBER TOGETHER");
    draw_line(1,"CHOOSE A DOOR");
    for (row=0;row!=6;++row) {
        for (col=0;col!=20;++col) row_buffer[col]=FONT_START;
        for (col=0;col!=4;++col) {
            day=row*4+col; offset=col*5;
            row_buffer[offset]=glyph_for(day==selected ? '>' : ' ');
            row_buffer[offset+1]=glyph_for('0'+(day+1)/10);
            row_buffer[offset+2]=glyph_for('0'+(day+1)%10);
            row_buffer[offset+3]=glyph_for(is_open(day) ? '!' : '?');
        }
        set_bkg_tiles(0,row+3,20,1,row_buffer);
    }
    draw_line(11,"! OPENED ? WAITING");
    draw_line(14,"A VISIT THIS DAY");
    draw_line(16,"B BACK TO HOUSE");
}
static void draw_note(void) {
    uint8_t i, slot=note_slot(), line;
    draw_line(2,item_names[selected]);
    for (line=0;line!=2;++line) {
        for (i=0;i!=20;++i) row_buffer[i]=FONT_START;
        for (i=0;i!=12;++i) row_buffer[i+4]=glyph_for(
            notes[slot][line*12+i]==' ' ? '?' : notes[slot][line*12+i]);
        set_bkg_tiles(0,5+line*2,20,1,row_buffer);
        for (i=0;i!=20;++i) row_buffer[i]=FONT_START;
        if (note_cursor/12==line) row_buffer[4+note_cursor%12]=glyph_for('>');
        set_bkg_tiles(0,6+line*2,20,1,row_buffer);
    }
    draw_line(10,"UP DOWN CHANGE");
    draw_line(12,"LEFT RIGHT MOVE");
    draw_line(14,"A NEXT B ERASE");
    draw_line(16,"START SAVE AND BACK");
}
static void render(void) {
    uint8_t i;
    if (game_mode==MODE_CALENDAR || game_mode==MODE_HELP ||
        game_mode==MODE_NOTE || game_mode==MODE_SETTINGS) {
        for (i=0;i!=40;++i) hide_sprite(i);
        for (i=0;i!=18;++i) draw_line(i,"");
        if (game_mode==MODE_CALENDAR) draw_calendar();
        else if (game_mode==MODE_NOTE) draw_note();
        else if (game_mode==MODE_SETTINGS) {
            draw_line(2,"COZY SETTINGS");
            draw_line(5,music_enabled ? "MUSIC ON" : "MUSIC OFF");
            draw_line(8,"A TOGGLE MUSIC");
            draw_line(11,"SELECT HOW TO PLAY");
            draw_line(16,"B BACK TO HOUSE");
        }
        else {
            draw_line(2,"BUILD WITH YOUR AI");
            draw_line(5,"B OPENS THE CALENDAR");
            draw_line(7,"A REVEALS A DAY");
            draw_line(9,"AI CHOOSES A STYLE");
            draw_line(11,"YOU SET IT IN GAME");
            draw_line(14,"NO DATE CLOCK INSIDE");
            draw_line(16,"A OR B BACK TO MENU");
        }
        return;
    }
    set_bkg_tiles(0,0,20,18,bg_map);
    day_heading();
    if (game_mode==MODE_HOUSE) {
        draw_line(14,is_open(selected) ? item_names[selected] : "A OPEN THIS DOOR");
        draw_line(16,"B CALENDAR START MENU");
    } else if (game_mode==MODE_CHOOSE) {
        draw_line(14,item_prompts[selected]);
        draw_line(16,selected==0 ?
            (pending==0 ? "< ROOF > A HANG" : pending==1 ? "< DOOR > A HANG" : "< PATH > A HANG") :
            (pending==0 ? "< PINE > A HANG" : pending==1 ? "< BERRY > A HANG" : "< FROST > A HANG"));
    } else if (game_mode==MODE_DETAIL) {
        draw_line(14,item_names[selected]);
        draw_line(16,selected==23 ? "A FINALE B RESTYLE" :
            note_slot()!=255 ? "SELECT NOTE B RESTYLE" : "A BACK B RESTYLE");
    } else {
        draw_line(14,"MADE THIS TOGETHER");
        draw_line(16,"A BACK B CALENDAR");
    }
    show_items();
}
void main(void) {
    uint8_t keys,pressed,changed;
    DISPLAY_OFF; SPRITES_8x8;
    set_bkg_palette(0,1,house_palette);
    set_sprite_palette(0,3,item_palettes[0]);
    set_bkg_data(0,BG_TILE_COUNT,bg_tiles);
    set_bkg_tiles(0,0,20,18,bg_map);
    set_sprite_data(0,4,wreath_tiles);
    set_sprite_data(4,23,decoration_tiles);
    save_read();
    music_init(music_enabled);
    add_VBL(music_tick);
    render();
    SHOW_BKG; SHOW_SPRITES; DISPLAY_ON;
    while (1) {
        wait_vbl_done();
        keys=joypad();
        pressed=keys & (uint8_t)~last_keys;
        last_keys=keys; changed=0;
        if (game_mode==MODE_HOUSE) {
            if (pressed & J_A) {
                if (!is_open(selected)) { mark_open(selected); save_write(); }
                pending=choices[selected]==255 ? (selected==0 ? 1 : 0) : choices[selected];
                game_mode=choices[selected]==255 ? MODE_CHOOSE : MODE_DETAIL;
                changed=1;
            } else if (pressed & J_B) { game_mode=MODE_CALENDAR; changed=1; }
            else if (pressed & J_START) { game_mode=MODE_SETTINGS; changed=1; }
        } else if (game_mode==MODE_CALENDAR) {
            if (pressed & J_LEFT) { selected=(selected+23)%24; changed=1; }
            else if (pressed & J_RIGHT) { selected=(selected+1)%24; changed=1; }
            else if (pressed & J_UP) { selected=(selected+20)%24; changed=1; }
            else if (pressed & J_DOWN) { selected=(selected+4)%24; changed=1; }
            else if (pressed & (J_A|J_B)) { game_mode=MODE_HOUSE; changed=1; }
        } else if (game_mode==MODE_CHOOSE) {
            if (pressed & J_LEFT) { pending=(pending+2)%3; changed=1; }
            else if (pressed & J_RIGHT) { pending=(pending+1)%3; changed=1; }
            else if (pressed & J_A) {
                choices[selected]=pending; save_write();
                game_mode=selected==23 ? MODE_FINALE : MODE_DETAIL; changed=1;
            } else if (pressed & J_B) { game_mode=MODE_HOUSE; changed=1; }
        } else if (game_mode==MODE_DETAIL) {
            if (pressed & J_A) { game_mode=selected==23 ? MODE_FINALE : MODE_HOUSE; changed=1; }
            else if (pressed & J_B) { pending=choices[selected]; game_mode=MODE_CHOOSE; changed=1; }
            else if ((pressed & J_SELECT) && note_slot()!=255) {
                note_cursor=0; game_mode=MODE_NOTE; changed=1;
            }
        } else if (game_mode==MODE_FINALE) {
            if (pressed & J_A) { game_mode=MODE_HOUSE; changed=1; }
            else if (pressed & J_B) { game_mode=MODE_CALENDAR; changed=1; }
        } else if (game_mode==MODE_NOTE) {
            uint8_t slot=note_slot();
            char value=notes[slot][note_cursor];
            if (pressed & J_LEFT) { note_cursor=(note_cursor+23)%24; changed=1; }
            else if (pressed & J_RIGHT) { note_cursor=(note_cursor+1)%24; changed=1; }
            else if (pressed & J_UP) {
                notes[slot][note_cursor]=value==' ' ? 'A' : value=='Z' ? '0' :
                    value=='9' ? ' ' : value+1;
                save_write(); changed=1;
            } else if (pressed & J_DOWN) {
                notes[slot][note_cursor]=value==' ' ? '9' : value=='0' ? 'Z' :
                    value=='A' ? ' ' : value-1;
                save_write(); changed=1;
            } else if (pressed & J_A) { note_cursor=(note_cursor+1)%24; changed=1; }
            else if (pressed & J_B) {
                notes[slot][note_cursor]=' '; save_write(); changed=1;
            } else if (pressed & J_START) { game_mode=MODE_DETAIL; changed=1; }
        } else if (game_mode==MODE_SETTINGS) {
            if (pressed & J_A) {
                music_enabled=!music_enabled;
                music_set_enabled(music_enabled);
                save_write(); changed=1;
            } else if (pressed & J_B) { game_mode=MODE_HOUSE; changed=1; }
            else if (pressed & J_SELECT) { game_mode=MODE_HELP; changed=1; }
        } else if (pressed & (J_A|J_B)) { game_mode=MODE_SETTINGS; changed=1; }
        if (changed) render();
    }
}
