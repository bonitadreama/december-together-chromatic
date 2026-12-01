"""Play the exact cartridge, exercise 24 doors, restart, and migrate V1 saves."""
from pathlib import Path
from shutil import copy2
from pyboy import PyBoy
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ROM = ROOT / "release" / "december-together-day1.gbc"
QA = ROOT / "release" / "playtest"
QA.mkdir(parents=True, exist_ok=True)
TEST_ROM = QA / ROM.name
copy2(ROM, TEST_ROM)
SAVE = TEST_ROM.with_suffix(TEST_ROM.suffix + ".ram")
SAVE.unlink(missing_ok=True)


def press(game, button):
    game.button(button, 2)
    game.tick(30)  # Tile-map redraws span several VBlanks on this cartridge.


def capture(game, name):
    game.screen.image.resize((640, 576), Image.Resampling.NEAREST).save(QA / name)


game = PyBoy(str(TEST_ROM), window="null")
game.set_emulation_speed(0)
game.tick(120)
capture(game, "01-house.png")
press(game, "a")       # Reveal door 1 and persist that reveal
press(game, "right")   # Roof/door/path -> path
press(game, "a")       # Hang wreath
capture(game, "02-wreath.png")
game.stop(save=True)

data = SAVE.read_bytes()
assert data[:6] == bytes([0xD2, 0x28, 1, 1, 0, 0]), data[:6]
assert data[6] == 2, data[6]

game = PyBoy(str(TEST_ROM), window="null")
game.set_emulation_speed(0)
game.tick(600)
capture(game, "03-wreath-reloaded.png")
# House text changes on reload, but the wreath itself must remain visible.
assert Image.open(QA / "02-wreath.png").getpixel((320, 408)) == Image.open(
    QA / "03-wreath-reloaded.png"
).getpixel((320, 408))

for day in range(2, 25):
    press(game, "b")       # Calendar
    if day == 2: capture(game, "04-calendar.png")
    press(game, "right")   # Next day
    press(game, "a")       # Visit its house view
    press(game, "a")       # Open, if not already opened
    press(game, "a")       # Hang item in Pine style
    if day in (6, 12, 17):
        press(game, "select")  # Label for AI gift, ornament, or memory
        press(game, "up")      # First letter A
        if day == 6: capture(game, "05-label-editor.png")
        press(game, "start")   # Save and return
    if day != 24:
        press(game, "a")   # Detail -> house
capture(game, "06-finale.png")
game.stop(save=True)

data = SAVE.read_bytes()
assert data[:6] == bytes([0xD2, 0x28, 1, 255, 255, 255]), data[:6]
assert data[6] == 2
assert data[7:30] == bytes(23), data[7:30]
for slot in range(3):
    assert data[30 + slot * 24] == ord("A")
    assert data[31 + slot * 24:54 + slot * 24] == b" " * 23
checksum = 0x5A
for value in data[3:102]:
    checksum ^= value
assert data[102] == checksum

again = PyBoy(str(TEST_ROM), window="null")
again.set_emulation_speed(0)
again.tick(600)
capture(again, "07-all-reloaded.png")
again.stop(save=True)

# Original preview save: opened and hung the wreath by the path.
legacy_rom = QA / "legacy.gbc"
copy2(ROM, legacy_rom)
legacy_save = legacy_rom.with_suffix(".gbc.ram")
legacy_save.write_bytes(bytes([0xD2, 0x26, 1, 1, 2, 0x58]) + bytes(8192 - 6))
legacy = PyBoy(str(legacy_rom), window="null")
legacy.set_emulation_speed(0)
legacy.tick(600)
capture(legacy, "08-legacy-migrated.png")
legacy.stop(save=True)
assert legacy_save.read_bytes()[:7] == bytes([0xD2, 0x28, 1, 1, 0, 0, 2])

v2_rom = QA / "v2.gbc"
copy2(ROM, v2_rom)
v2_save = v2_rom.with_suffix(".gbc.ram")
old = bytearray([0xD2, 0x27, 1, 1, 0, 0, 2] + [255] * 23)
old_checksum = 0x5A
for value in old[3:30]:
    old_checksum ^= value
old.append(old_checksum)
v2_save.write_bytes(old + bytes(8192 - len(old)))
v2 = PyBoy(str(v2_rom), window="null")
v2.set_emulation_speed(0)
v2.tick(600)
v2.stop(save=True)
assert v2_save.read_bytes()[:7] == bytes([0xD2, 0x28, 1, 1, 0, 0, 2])
print("24 doors opened, three labels saved, all decorations reloaded, V1/V2 saves migrated.")
