"""tools/tidy/via_base.py: a base with an offset gets the name of the global it reaches, and nothing else changes."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/tidy"))
import via_base as vb  # noqa: E402

BASES = {"hero_globals_base": 0x13E633, "D_0013E633": 0x13E633}
TARGETS = {0x13F450: "g_hero", 0x13F4D0: "hero_pos"}


class ViaBase(unittest.TestCase):
    def rewrite(self, text, known=None):
        return vb.rewrite(text, BASES, TARGETS, {} if known is None else known)

    def test_names_the_global(self):
        self.assertEqual(self.rewrite("g = (Hero *)(hero_globals_base + 0xE1D);"), "g = (Hero *)VIA_BASE(g_hero);")

    def test_leaves_a_kept_line(self):
        text = "/* KEPT: retail adds here. */\np = hero_globals_base + 0xE1D;"
        self.assertEqual(self.rewrite(text), text)

    def test_keeps_a_second_offset(self):
        self.assertEqual(self.rewrite("p = hero_globals_base + 0xE1D + 0x20D4;"), "p = VIA_BASE(g_hero) + 0x20D4;")

    def test_drops_the_address_of_the_array(self):
        self.assertEqual(self.rewrite("g = (char *)&hero_globals_base + 0xE1D;"), "g = (char *)VIA_BASE(g_hero);")

    def test_leaves_unknown_addresses_comments_and_scaled_offsets(self):
        for text in ("p = hero_globals_base + 0x13FD;", "/* hero_globals_base + 0xE1D */", "p = hero_globals_base + 0xE1D * i;"):
            self.assertEqual(self.rewrite(text), text)

    def test_expand_is_the_opposite(self):
        text, known = "f(hero_globals_base + 0xE9D, hero_globals_base + 0xE1D);", {}
        self.assertEqual(vb.expand(self.rewrite(text, known), known), text)

    def test_header_rows_are_the_real_addresses(self):
        bases, targets = vb.fb.symbols()
        self.assertEqual(vb.wrong_rows(vb.rows(vb.HEADER.read_text()), bases, targets), [])


if __name__ == "__main__":
    unittest.main()
