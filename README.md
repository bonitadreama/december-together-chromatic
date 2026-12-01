# December Together: Chromatic calendar

A tiny Game Boy Color gingerbread house for a person and their AI to decorate together. The [cartridge ROM](release/december-together-day1.gbc) runs in a GBC emulator and is intended for the ModRetro Chromatic. Physical hardware has not been tested yet.

![The completed gingerbread house](screenshots/completed-house.png)

## Play together

1. Load the ROM in a Game Boy Color emulator. Ask your AI which door to visit, or choose the current December day.
2. On the house, press **A** to open that door. Opening is saved immediately, so a restart will not reveal it twice.
3. Follow that day's little invitation with your AI: name a star, make a wish, invent a snow story, or choose the wreath's location. On later days, your AI can also choose a **Pine**, **Berry**, or **Frost** style. Use **Left/Right** to select and **A** to hang it.
4. Press **B** on the house to see the 24-door calendar. Use the D-pad to choose a day, then **A** to visit it. A **!** marks an opened door; a **?** marks one still waiting.
5. Revisit an opened decoration with **A**. Press **B** on its detail view to change its style.

Day 6 is a gift for your AI, day 12 is an ornament designed by your AI for you, and day 17 is a Christmas memory. After hanging one of these, press **Select** on its detail view to write a 24-character label. In the label editor, use **Up/Down** to change a character, **Left/Right** or **A** to move, **B** to erase, and **Start** to save and return. Ask your AI for the words you want to keep. Day 24 opens a completed-house reveal.

The cartridge has no reliable calendar clock or ChatGPT connection. It lets the person choose any door, including earlier days, and the AI participates through conversation. The [December Together website](https://december-together-2026.bonitadreama.chatgpt.site/play/) is the richer connected experience; its state is separate from this cartridge.

## Save and export your keepsake

The ROM uses battery-backed cartridge RAM. Use an emulator with save support, and keep its accompanying `.sav` or `.ram` file. The original day-one preview save is migrated automatically when the save remains beside the updated ROM under the same filename.

Export a readable record of all opened doors, styles, and your three labels:

```powershell
python game/export_keepsake.py path/to/your-save.sav
```

The command writes `your-save-keepsake.txt` beside the save. You can also choose a path with `--out keepsake.txt`. It reads the save without changing it. Screenshots can be saved from your emulator. Longer memories can be kept in the connected website or in your chat; the cartridge labels are limited to 24 characters each.

## Build and check

The cartridge is a standalone [GBDK 2020](https://gbdk.org/) C project. Generated tiles are committed, so Python is not needed for an ordinary build. On Windows, set `GBDK_HOME` to your GBDK installation if it is not on the default ModRetro toolchain path, then run:

```powershell
./build.ps1
```

To regenerate the original pixel art, install Pillow and run `./build.ps1 -RegenerateArt`. The build produces the GBC-only ROM with an MBC5 mapper and 8 KiB of battery-backed RAM. For an automated emulator playthrough, install PyBoy and Pillow, then run `python game/playtest.py`. The playthrough opens all 24 doors, writes the three labels, reloads the save, and checks migration from the first preview.

The ROM has been built and played in PyBoy. A Chromatic or flash cartridge still needs a hardware test. It must support MBC5 and battery save RAM.

## Sharing and rights

This game and its pixel art are original. GBDK and PyBoy are build and test tools and are not bundled. There is not yet a public source license; choose one before inviting others to modify or redistribute the source.
