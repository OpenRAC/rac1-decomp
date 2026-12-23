"""The game's texts from the disc: help desk messages, offers of the levels and menus, in every language of the disc.

A level's gameplay file has one list of texts per language (GameplayFile.help_texts and HelpText in include/structs/).
Most texts are in every level; the lists of all levels together are the texts of the game.
"""

import csv
from pathlib import Path
import re

from formats import FormatError, span, unpack
from level import decoded

NAMES = Path(__file__).resolve().parents[2] / "include/enums/text_id.h"
HELP_TEXTS = 0x10  # GameplayFile.help_texts
# By slot of help_texts. The others are empty on this disc.
LANGUAGES = {0: "english", 2: "french", 3: "german", 4: "spanish", 5: "italian"}

BUTTONS = ("Cross", "Circle", "Triangle", "Square", "L1", "R1", "L2", "R2", "right stick", "left stick")  # from 0x10
# The font's letters from 0x80: each vowel with an acute, grave, circumflex and diaeresis, then single letters.
LETTERS = "ÁÀÂÄáàâäÉÈÊËéèêëÍÌÎÏíìîïÓÒÔÖóòôöÚÙÛÜúùûüÑñÇçß…¡¿œ"


def readable(raw: bytes) -> str:
    """A text without its colours (0x08 to 0x0F), with [Cross] for a button and a line feed for 0x01."""
    out = []
    for byte in raw:
        if byte == 1:
            out.append("\n")
        elif 0x10 <= byte < 0x10 + len(BUTTONS):
            out.append(f"[{BUTTONS[byte - 0x10]}]")
        elif 0x20 <= byte < 0x7F:
            out.append(chr(byte))
        elif 0x80 <= byte < 0x80 + len(LETTERS):
            out.append(LETTERS[byte - 0x80])
        elif not 0x08 <= byte < 0x10:
            out.append(f"<{byte:02X}>")
    return "".join(out)


def level_texts(gameplay: bytes, language: int) -> dict[int, tuple[int, str]]:
    """The texts of one level in one language: id to (voice, text). The voice is -1 for a text that nobody speaks."""
    start, = unpack("<i", gameplay, HELP_TEXTS + language * 4)
    if not start:
        return {}
    count, size = unpack("<ii", gameplay, start)
    part = span(gameplay, start, size)
    texts = {}
    for i in range(count):
        at, text_id, voice, _ = unpack("<4i", part, 8 + i * 16)
        end = part.find(b"\0", at)
        if at < 0 or end < 0:
            raise FormatError(f"text {text_id} is outside its list")
        texts[text_id] = (voice, readable(part[at:end]))
    return texts


def text_names() -> dict[int, str]:
    """The names of include/enums/text_id.h, by the id in PAL v2.00."""
    rows = re.findall(r"^\s+(\w+) = (?:TEXT_ID\()?(\d+)", NAMES.read_text(), re.M)
    return {int(text_id): name for name, text_id in rows}


def write_texts(disc, survey: dict, out: Path) -> None:
    """One table for each language: id, name in the code, voice stream and text."""
    found = {language: {} for language in LANGUAGES}
    for info in survey["levels"]:
        place = info["ranges"]["gameplay_pal"]
        gameplay = decoded(disc.sectors(place["lba"], place["sectors"]))
        for language, texts in found.items():
            texts.update(level_texts(gameplay, language))
    names = text_names()
    for language, texts in found.items():
        for name, voiced in ((f"help_desk_{LANGUAGES[language]}.tsv", True), (f"all_{LANGUAGES[language]}.tsv", False)):
            with (out / name).open("w", newline="", encoding="utf-8") as file:
                table = csv.writer(file, delimiter="\t", lineterminator="\n")
                table.writerow(("id", "name", "voice", "text"))
                for text_id, (voice, text) in sorted(texts.items()):
                    if voice >= 0 or not voiced:
                        table.writerow((text_id, names.get(text_id, ""), voice if voice >= 0 else "", text.replace("\n", " / ")))
