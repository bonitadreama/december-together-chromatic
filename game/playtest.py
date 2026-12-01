"""Play the exact built ROM in PyBoy and verify opening, placing, and saving."""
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
if SAVE.exists():
    SAVE.unlink()


def capture(game, name):
    game.screen.image.resize((640, 576)).save(QA / name)


game = PyBoy(str(TEST_ROM), window="null")
game.set_emulation_speed(0)
game.tick(120)
capture(game, "01-before.png")
game.button("a", 2)
game.tick(5)
capture(game, "02-opened.png")
game.button("right", 2)
game.tick(5)
game.button("a", 2)
game.tick(5)
capture(game, "03-placed.png")
game.stop(save=True)

data = SAVE.read_bytes()
assert data[:6] == bytes([0xD2, 0x26, 1, 1, 2, 0x58]), data[:6]

again = PyBoy(str(TEST_ROM), window="null")
again.set_emulation_speed(0)
again.tick(600)
capture(again, "04-reloaded.png")
again.stop(save=True)
assert Image.open(QA / "03-placed.png").tobytes() == Image.open(QA / "04-reloaded.png").tobytes()
print("Opened day 1, placed the wreath by the path, and reloaded its battery save.")
