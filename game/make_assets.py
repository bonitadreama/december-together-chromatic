"""Generate the four-color Chromatic scene and shared tile maps."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
W, H = 160, 144
COLORS = [(17, 43, 57), (163, 83, 48), (255, 236, 197), (246, 188, 91)]
FONT = ImageFont.load_default(size=8)
FONT_CHARS = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:<>?!"


def base_scene():
    image = Image.new("P", (W, H), 0)
    image.putpalette([component for rgb in COLORS for component in rgb] + [0] * (768 - 12))
    d = ImageDraw.Draw(image)
    # A small winter sky and a pair of icing-covered trees.
    for x, y in [(9, 11), (23, 30), (45, 17), (117, 14), (137, 28), (151, 12), (7, 66), (154, 73)]:
        d.point((x, y), fill=2)
        d.line((x-2, y, x+2, y), fill=2)
        d.line((x, y-2, x, y+2), fill=2)
    for x in (15, 145):
        d.polygon([(x, 36), (x-11, 85), (x+11, 85)], fill=1)
        d.line([(x, 36), (x-11, 85), (x+11, 85), (x, 36)], fill=2, width=2)
        d.line((x-7, 59, x+7, 59), fill=2, width=2)
        d.line((x-10, 75, x+10, 75), fill=2, width=2)
    d.rectangle((0, 105, 159, 111), fill=2)
    for x in range(0, W, 16):
        d.ellipse((x-5, 101, x+12, 110), fill=2)

    # Cookie house, snowy roof, warm windows, and an open space by the door.
    d.rectangle((37, 48, 123, 106), fill=1, outline=2, width=2)
    d.polygon([(27, 51), (80, 9), (133, 51)], fill=1)
    d.line([(27, 51), (80, 9), (133, 51)], fill=2, width=5)
    d.line((34, 55, 126, 55), fill=2, width=3)
    d.ellipse((72, 26, 88, 44), fill=3, outline=2, width=2)
    for x in (50, 103):
        d.rectangle((x-9, 66, x+9, 86), fill=3, outline=2, width=2)
        d.line((x, 67, x, 85), fill=1, width=2)
        d.line((x-8, 76, x+8, 76), fill=1, width=2)
    d.rounded_rectangle((68, 76, 92, 106), radius=10, fill=0, outline=2, width=2)
    d.ellipse((84, 92, 86, 94), fill=3)
    for x in (41, 119):
        d.line((x, 55, x, 100), fill=2, width=2)
    d.line((63, 108, 97, 108), fill=3, width=3)
    d.rectangle((0, 112, 159, 143), fill=0)
    d.line((0, 112, 159, 112), fill=3)
    return image


def tile_bytes(image, left, top):
    pixels = image.load()
    result = []
    for y in range(top, top + 8):
        lo = hi = 0
        for x in range(left, left + 8):
            value = pixels[x, y]
            lo = (lo << 1) | (value & 1)
            hi = (hi << 1) | ((value >> 1) & 1)
        result.extend((lo, hi))
    return bytes(result)


tile_index = {bytes(16): 0}
tiles = [bytes(16)]
mapping = []
scene = base_scene()
for y in range(0, H, 8):
    for x in range(0, W, 8):
        tile = tile_bytes(scene, x, y)
        if tile not in tile_index:
            tile_index[tile] = len(tiles)
            tiles.append(tile)
        mapping.append(tile_index[tile])

font_start = len(tiles)
for char in FONT_CHARS:
    glyph = Image.new("P", (8, 8), 0)
    ImageDraw.Draw(glyph).text((0, -1), char, font=FONT, fill=2)
    tiles.append(tile_bytes(glyph, 0, 0))

if len(tiles) > 255:
    raise SystemExit(f"Too many unique background tiles: {len(tiles)}")

wreath = Image.new("P", (16, 16), 0)
wd = ImageDraw.Draw(wreath)
wd.ellipse((1, 1, 14, 14), fill=1)
wd.ellipse((4, 4, 11, 11), fill=0)
for x, y in [(3, 4), (10, 2), (13, 8), (9, 13), (2, 11)]:
    wd.ellipse((x, y, x+2, y+2), fill=2)
wd.polygon([(6, 12), (10, 12), (8, 15)], fill=3)
wreath_tiles = [tile_bytes(wreath, x, y) for y in (0, 8) for x in (0, 8)]

# Small, transparent decorations for the other 23 doors. Each occupies its own
# sprite, so revealed days can stay on the house together without erasing art.
def decoration(day):
    icon = Image.new("P", (8, 8), 0)
    p = ImageDraw.Draw(icon)
    kinds = (
        0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 0, 1,
        6, 2, 3, 4, 5, 8, 7, 0, 1, 2, 3, 4, 0
    )
    kind = kinds[day]
    if kind == 0:  # star
        p.polygon([(4, 0), (5, 3), (7, 3), (6, 5), (7, 7),
                   (4, 6), (1, 7), (2, 5), (0, 3), (3, 3)], fill=3)
    elif kind == 1:  # candy cane
        p.arc((1, 0, 6, 5), 180, 360, fill=2, width=2)
        p.line((6, 3, 6, 7), fill=2, width=2)
        p.point((6, 5), fill=3)
    elif kind == 2:  # candle
        p.rectangle((2, 3, 5, 7), fill=2)
        p.polygon([(4, 0), (2, 3), (5, 3)], fill=3)
    elif kind == 3:  # bow
        p.polygon([(0, 1), (3, 3), (0, 5)], fill=2)
        p.polygon([(7, 1), (4, 3), (7, 5)], fill=2)
        p.rectangle((3, 2, 4, 4), fill=3)
        p.line((3, 5, 2, 7), fill=3)
        p.line((4, 5, 5, 7), fill=3)
    elif kind == 4:  # gift
        p.rectangle((1, 3, 6, 7), fill=2)
        p.line((0, 3, 7, 3), fill=3)
        p.line((4, 2, 4, 7), fill=3)
        p.arc((0, 0, 4, 3), 0, 180, fill=3)
        p.arc((3, 0, 7, 3), 0, 180, fill=3)
    elif kind == 5:  # snowflake
        p.line((4, 0, 4, 7), fill=3)
        p.line((0, 4, 7, 4), fill=3)
        p.line((1, 1, 6, 6), fill=2)
        p.line((6, 1, 1, 6), fill=2)
    elif kind == 6:  # ornament
        p.ellipse((1, 2, 6, 7), fill=2)
        p.rectangle((3, 0, 4, 2), fill=3)
        p.point((3, 4), fill=3)
    elif kind == 7:  # heart
        p.polygon([(0, 2), (2, 1), (4, 3), (6, 1),
                   (7, 2), (7, 4), (4, 7), (0, 4)], fill=2)
        p.point((2, 3), fill=3)
    else:  # memory gift tag
        p.polygon([(1, 1), (5, 1), (7, 3), (7, 7), (1, 7)], fill=3)
        p.point((5, 2), fill=2)
        p.line((2, 5, 6, 5), fill=2)
    return tile_bytes(icon, 0, 0)

decoration_tiles = b"".join(decoration(day) for day in range(2, 25))


def array(name, data, row=16):
    values = list(data)
    lines = [", ".join(str(v) for v in values[i:i+row]) for i in range(0, len(values), row)]
    return f"const uint8_t {name}[] = {{\n  " + ",\n  ".join(lines) + "\n};\n"


header = f"""#ifndef DECEMBER_ART_H
#define DECEMBER_ART_H
#include <stdint.h>
#define BG_TILE_COUNT {len(tiles)}
#define FONT_START {font_start}
extern const uint8_t bg_tiles[];
extern const uint8_t bg_map[360];
extern const char font_chars[];
extern const uint8_t wreath_tiles[];
extern const uint8_t decoration_tiles[];
#endif
"""
body = '#include "art.h"\n' + array("bg_tiles", b"".join(tiles))
body += array("bg_map", mapping, 20)
body += 'const char font_chars[] = "' + FONT_CHARS + '";\n'
body += array("wreath_tiles", b"".join(wreath_tiles))
body += array("decoration_tiles", decoration_tiles)
(HERE / "art.h").write_text(header)
(HERE / "art.c").write_text(body)
scene.convert("RGB").resize((640, 576), Image.Resampling.NEAREST).save(HERE / "preview.png")
print(f"Generated {len(tiles)} tiles ({font_start} art, {len(FONT_CHARS)} glyphs)")
