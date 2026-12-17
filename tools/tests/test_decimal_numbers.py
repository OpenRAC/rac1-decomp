"""Tests for tools/tidy/decimal_numbers.py: which numbers become decimal, and which stay in hex."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import decimal_numbers as dn  # noqa: E402


class DecimalNumbers(unittest.TestCase):
    def check(self, before, after, only_sizes=False):
        self.assertEqual(dn.rewrite(before, only_sizes)[0], after)

    def test_counts_sizes_and_ids(self):
        self.check("t = scale_ticks(0x3C);", "t = scale_ticks(60);")
        self.check("u8 pad[0x10];", "u8 pad[16];")
        self.check("f32 m[4][0x1000];", "f32 m[4][4096];")
        self.check("if (m->oclass == 0x5E8) a = 0x1EU;", "if (m->oclass == 1512) a = 30U;")
        self.check("x = y << 0xB;", "x = y << 11;")
        self.check("f(&a) ; b = 0x12;", "f(&a) ; b = 18;")

    def test_masks_stay(self):
        for code in ("x = y & 0x40;", "x |= 0x10;", "if ((x & 0xC0) == 0x40) ;", "m->flags = 0x20;", "f(a, 0x400);",
                     "x = 0x1 << n;", "coll_line_fix(a, b, 0x22, 0, 0);", "x = ~0x20;"):
            self.check(code, code)

    def test_offsets_and_big_values_stay(self):
        for code in ("*(int *)(p + 0x24);", "STRUCT_OFFSET(p, 0x24, int);", "x = moby[0x20];", "return b[0x21];",
                     "#define A 0x24", "p = 0x70000000;",
                     "x = 0x80808080;", "/* 0x24 */", 's = "0x24";'):
            self.check(code, code)

    def test_core_changes_only_sizes(self):
        self.check("u8 a[0x20]; send(0x20);", "u8 a[32]; send(0x20);", only_sizes=True)


if __name__ == "__main__":
    unittest.main()
