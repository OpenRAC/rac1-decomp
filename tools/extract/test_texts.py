"""The game's texts: the font's own characters, and the lists of a level."""

import struct
import unittest

from formats import FormatError
from texts import HELP_TEXTS, level_texts, readable, text_names


def gameplay(texts, language=0):
    """A gameplay file with only a list of (id, voice, raw text) in one language."""
    rows, body = b"", b""
    at = 8 + len(texts) * 16
    for text_id, voice, raw in texts:
        rows += struct.pack("<4i", at + len(body), text_id, voice, 0)
        body += raw + b"\0"
    head = bytearray(HELP_TEXTS + 8 * 4)
    struct.pack_into("<i", head, HELP_TEXTS + language * 4, len(head))
    return bytes(head) + struct.pack("<ii", len(texts), at + len(body)) + rows + body


class TextTests(unittest.TestCase):
    def test_buttons_colours_and_letters(self):
        self.assertEqual(readable(b"Use \x0cGlide\x08: \x10\x01caf\x8c\xad"), "Use Glide: [Cross]\ncafé…")
        self.assertEqual(readable(b"\x19 \xff"), "[left stick] <FF>")

    def test_lists(self):
        data = gameplay([(7, 3, b"one"), (9, -1, b"two")], language=2)
        self.assertEqual(level_texts(data, 2), {7: (3, "one"), 9: (-1, "two")})
        self.assertEqual(level_texts(data, 0), {})

    def test_a_text_outside_its_list(self):
        data = bytearray(gameplay([(7, 3, b"one")]))
        struct.pack_into("<i", data, HELP_TEXTS + 8 * 4 + 8, 9999)
        with self.assertRaises(FormatError):
            level_texts(bytes(data), 0)

    def test_names(self):
        self.assertEqual(text_names()[3], "HELP_WELCOME")


if __name__ == "__main__":
    unittest.main()
