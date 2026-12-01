# December Together: Chromatic calendar

A tiny Game Boy Color gingerbread house for a person and their AI to decorate together. The [cartridge ROM](release/december-together-day1.gbc) runs in a GBC emulator and is intended for the ModRetro Chromatic. Physical hardware has not been tested yet.

![The completed gingerbread house](screenshots/completed-house.png)

## Play with your AI in chat

Keep your AI chat open beside the emulator or Chromatic. **You operate the cartridge; your AI joins through the conversation.** The game cannot read your chat, and the AI cannot see the game screen unless you describe it or share a screenshot.

1. Load the ROM. On the house, press **B** for the 24-door calendar. Use the D-pad to choose a day and **A** to visit it. A **!** means opened; a **?** means waiting.
2. Tell your AI which day you chose. Press **A** on the house to reveal its decoration. The reveal saves immediately, so you cannot accidentally open that door twice.
3. Read the little invitation on the game screen to your AI, or send a screenshot. Ask it to invent a name, wish, story, or design and to choose one of the choices shown on screen.
4. Bring its answer back to the game: use **Left/Right** to choose the wreath's **Roof/Door/Path** position on day 1, or the **Pine/Berry/Frost** style on other days. Press **A** to hang the decoration. Tell your AI what the finished house looks like!
5. On day 6, give your AI a gift idea; on day 12, let it design your ornament; on day 17, share a Christmas memory. After hanging one of these, press **Select** on its detail screen to copy a short phrase into the cartridge's 24-character label. The full story can stay in your chat. Day 24 reveals the completed house.

You can start a chat with: “I'm playing December Together on a Game Boy Color emulator. I'll tell you what each door reveals. Help me name things, make little wishes and stories, and choose among the options I read from the game. I'll press the buttons and tell you what happens.”

The conversation is the bridge between the AI and this offline cartridge. The ROM does not log into ChatGPT, send screenshots, or sync progress with the [December Together website](https://december-together-2026.bonitadreama.chatgpt.site/play/). Its save file belongs to this cartridge.

## Play solo

All 24 doors work without an AI or an account. Choose a day, open its decoration, make up your own answer to the prompt, and pick a location or style. You can revisit an opened decoration with **A** and restyle it with **B** on its detail screen. The cartridge has no reliable date clock, so you may choose any day, including earlier days.

## Controls and music

On the house, **B** opens the calendar and **Start** opens Settings. In Settings, press **A** to switch the original looping jingle on or off; your choice is saved. Press **Select** there for the in-game help, or **B** to return to the house.

In a label editor, use **Up/Down** to change a character, **Left/Right** or **A** to move, **B** to erase, and **Start** to save and return. The jingle starts on by default; your emulator or device volume also controls what you hear.

[Listen to a short recording of the jingle](release/winter-jingle-preview.wav). It was captured from the cartridge in an emulator; the ROM plays the tune itself.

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

To regenerate the original pixel art, install Pillow and run `./build.ps1 -RegenerateArt`. The build produces the GBC-only ROM with an MBC5 mapper and 8 KiB of battery-backed RAM. For an automated emulator playthrough, install PyBoy and Pillow, then run `python game/playtest.py`. The playthrough opens all 24 doors, writes the three labels, reloads the save, and checks migration from the first preview. Run `python game/music_test.py` to check audible audio, mute, saved settings, and re-enabling.

The ROM has been built and played in PyBoy. A Chromatic or flash cartridge still needs a hardware test. It must support MBC5 and battery save RAM.

## Sharing and rights

This game and its pixel art are original. GBDK and PyBoy are build and test tools and are not bundled. There is not yet a public source license; choose one before inviting others to modify or redistribute the source.
