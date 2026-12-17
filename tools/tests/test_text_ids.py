"""Tests for tools/tidy/text_ids.py: which numbers are text ids."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import text_ids as ti  # noqa: E402

KNOWN = {0x524F: "TEXT_A", 0x5250: "TEXT_B", 1004: "HELP_C", 0x5000: "TEXT_BAD"}


class TextIds(unittest.TestCase):
    def check(self, before, after):
        self.assertEqual(ti.rewrite(before, KNOWN)[0], after)

    def test_arguments(self):
        self.check("msg_string_r(a ? 0x524F : 0x5250);", "msg_string_r(a ? TEXT_A : TEXT_B);")
        self.check("help_request(1004, 1004);", "help_request(HELP_C, 1004);")
        self.check("try_set_help_message(1, 0x524F);", "try_set_help_message(1, TEXT_A);")

    def test_menu_ids_anywhere(self):
        self.check("left = 0x524F;", "left = TEXT_A;")

    def test_other_numbers_stay(self):
        for code in ("x = 1004;", "flags |= 0x5000;", "/* 0x524F */", "x = 0x524FF;"):
            self.check(code, code)

    def test_header_has_no_double(self):
        found = ti.names()
        self.assertGreater(len(found), 250)
        self.assertEqual(len(found), len(set(found.values())))

    def test_each_version_has_its_numbers(self):
        self.assertEqual([next(n for n, name in ti.names(v).items() if name == "TEXT_MONO") for v in ti.VERSIONS],
                         [21018, 21013, 21013, 21099])


if __name__ == "__main__":
    unittest.main()
