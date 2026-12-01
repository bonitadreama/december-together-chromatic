# December Together: Chromatic day-one preview

A tiny, original Game Boy Color gingerbread house made for a person and their AI. This **day-one preview** is playable in a GBC emulator and produces a valid `.gbc` cartridge ROM. It has not been tested on a physical Chromatic.

![The wreath saved by the path](screenshots/wreath-by-path.png)

## Play

Load [`release/december-together-day1.gbc`](release/december-together-day1.gbc) in a Game Boy Color emulator. On the title screen, press **A** to open day one and reveal the peppermint wreath. Ask your AI, “Where should our wreath go: on the roof, by the door, or by the path?” Use **Left/Right** to choose its answer and **A** to hang it. Press **B** to move it later. The choice survives a restart when your emulator supports battery saves.

The first press of A saves the reveal before placement. Reopening the game shows the same wreath rather than creating a second surprise.

## What this preview includes

- Original four-color gingerbread house and wreath pixel art.
- Day-one reveal, three wreath placements, and battery-backed save data.
- A simple way to play with an AI: the AI chooses a placement in chat; the person selects it in the game.

The remaining 23 doors, real date checks, personalized ornaments, gift notes, and automatic synchronization with the website are **not in this ROM yet**. The existing [December Together website](https://december-together-2026.bonitadreama.chatgpt.site/play/) is the full Advent experience. This cartridge preview saves locally to emulator or compatible cartridge RAM; it does not access anyone's ChatGPT account.

## Build from source

The main source is [`game/main.c`](game/main.c). Generated tiles and maps are committed in `game/art.c` and `game/art.h`, so building does not need Python. Install [GBDK 2020](https://gbdk.org/), then on Windows set `GBDK_HOME` to its directory and run:

```powershell
./build.ps1
```

To regenerate the original pixel art from [`game/make_assets.py`](game/make_assets.py), install Pillow and run `./build.ps1 -RegenerateArt`. The build produces `release/december-together-day1.gbc` with a GBC-only, MBC5 + battery-backed 8 KiB RAM cartridge header. A flash cartridge must support that mapper and save RAM; hardware behavior still needs a volunteer tester.

For an automated emulator check, install PyBoy and Pillow, then run `python game/playtest.py`. It opens day one, places the wreath, restarts the game, and verifies that the saved screen matches.

## Sharing and rights

This preview was made for sharing with friends and testers. The game source and art are original; GBDK and PyBoy are build and test tools, not bundled here. A public source license should be chosen before publishing a repository intended for reuse or modification.
