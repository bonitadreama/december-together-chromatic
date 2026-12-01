"""Turn an emulator's battery save into a readable December Together keepsake."""
import argparse
from pathlib import Path

ITEMS = (
    "Peppermint wreath", "Rooftop star", "Candy cane", "Cozy candle",
    "Ribbon bow", "Gift for your AI", "Snowflake", "Shiny ornament",
    "Cookie heart", "Window star", "Sweet cane", "Your ornament",
    "Winter candle", "Festive bow", "Little gift", "Frosty flake",
    "Christmas memory", "Ginger heart", "Glowing star", "Candy path",
    "Candle light", "Holiday ribbon", "Surprise gift", "Christmas Eve",
)
NOTE_NAMES = ("Gift for your AI", "Your ornament", "Christmas memory")


def read_keepsake(path: Path) -> str:
    data = path.read_bytes()
    if len(data) < 103 or data[:3] != bytes((0xD2, 0x28, 1)):
        raise ValueError("This is not a December Together calendar save.")
    checksum = 0x5A
    for byte in data[3:102]:
        checksum ^= byte
    if data[102] != checksum:
        raise ValueError("The calendar save failed its checksum.")
    lines = ["DECEMBER TOGETHER", "Our Chromatic keepsake", ""]
    for day, name in enumerate(ITEMS):
        if not data[3 + day // 8] & (1 << (day % 8)):
            lines.append(f"Day {day + 1:02}: waiting")
            continue
        choice = data[6 + day]
        if choice == 255:
            lines.append(f"Day {day + 1:02}: {name} revealed, waiting to be hung")
            continue
        if choice > 2:
            raise ValueError(f"Invalid decoration choice for day {day + 1}.")
        style = ("roof", "door", "path")[choice] if day == 0 else (
            "pine", "berry", "frost"
        )[choice]
        lines.append(f"Day {day + 1:02}: {name} — {style}")
    lines.extend(["", "Our words"])
    for slot, title in enumerate(NOTE_NAMES):
        note = data[30 + slot * 24:54 + slot * 24].decode("ascii").strip()
        lines.append(f"{title}: {note or '(blank)'}")
    lines.append("")
    return "\n".join(lines)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path, help="Emulator .sav or .ram file")
    parser.add_argument("--out", type=Path, help="Output text file")
    args = parser.parse_args()
    output = args.out or args.save.with_name(args.save.stem + "-keepsake.txt")
    output.write_text(read_keepsake(args.save), encoding="utf-8")
    print(output)


if __name__ == "__main__":
    main()
