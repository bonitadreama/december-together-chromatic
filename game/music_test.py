"""Check audible jingle, mute, persistence, and re-enable in the exact ROM."""
from pathlib import Path
from shutil import copy2
from pyboy import PyBoy
import wave
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
QA = ROOT / "release" / "playtest"
QA.mkdir(parents=True, exist_ok=True)
ROM = QA / "music-test.gbc"
copy2(ROOT / "release" / "december-together-day1.gbc", ROM)
SAVE = ROM.with_suffix(".gbc.ram")
SAVE.unlink(missing_ok=True)


def press(game, button):
    game.button(button, 2)
    game.tick(30)


def listen(game, frames, record=False):
    peaks, samples = [], []
    for _ in range(frames):
        game.tick()
        chunk = game.sound.ndarray.copy()
        peaks.append(int(np.max(np.abs(chunk.astype(np.int16)))))
        if record:
            samples.append((chunk.astype("<i2") * 256).tobytes())
    return max(peaks), b"".join(samples)


game = PyBoy(str(ROM), window="null", sound_emulated=True)
game.set_emulation_speed(0)
peak_on, audio = listen(game, 360, record=True)
assert peak_on > 0, f"Jingle was silent: {peak_on}"
with wave.open(str(QA / "winter-jingle-preview.wav"), "wb") as out:
    out.setnchannels(2)
    out.setsampwidth(2)
    out.setframerate(game.sound.sample_rate)
    out.writeframes(audio)
press(game, "start")
game.screen.image.resize((640, 576)).save(QA / "09-settings-on.png")
press(game, "a")
game.screen.image.resize((640, 576)).save(QA / "10-settings-off.png")
peak_off, _ = listen(game, 90)
assert peak_off == 0, f"Mute still produced audio: {peak_off}"
game.stop(save=True)
assert SAVE.read_bytes()[103:105] == bytes((0x4D, 0))

again = PyBoy(str(ROM), window="null", sound_emulated=True)
again.set_emulation_speed(0)
again.tick(600)
peak_reloaded, _ = listen(again, 90)
assert peak_reloaded == 0, f"Music setting was not restored: {peak_reloaded}"
press(again, "start")
press(again, "a")
peak_back, _ = listen(again, 90)
assert peak_back > 0, f"Music did not resume: {peak_back}"
again.stop(save=True)
assert SAVE.read_bytes()[103:105] == bytes((0x4D, 1))
print(f"Jingle audible ({peak_on}), silent when off, restored after restart.")
