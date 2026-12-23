"""Tests for tools/check_sections.py: the contents lists of the big files."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import check_sections as cs  # noqa: E402

BODY = """#include "common.h"
extern void other(int x);
static int table[2] = {1, 2};

/* ---- Water ---- */

#define STOP(x) \\
    if (x) {    \\
    }           \\
    call(x);

/* Not this one: before(void) { */
void water_update(Moby *m) {
    if (m) {
        call(m);
    }
out:
    if (call(m)) {
    }
}

/* ---- Only types ---- */
typedef struct { int (*hook)(int); } Hooks;

/* ---- Doors: the big ones ----
   Text about them. */
static float *
door_update(Moby *m, int long_name,
            int more)
{
}
INCLUDE_ASM("asm/overlays", func_L01_00200000);
"""
HEAD = """/* Two things.

   In this file, in order:
     Water: water_update
     Doors: the big ones: door_update */
"""


class Sections(unittest.TestCase):
    def test_functions(self):
        self.assertEqual([name for _, name in cs.functions(BODY)],
                         ["water_update", "door_update", "func_L01_00200000"])

    def test_good_list(self):
        self.assertEqual(cs.problems(HEAD + BODY, {}), [])

    def test_missing_list(self):
        self.assertTrue(cs.problems("/* Two things. */\n" + BODY, {}))
        self.assertEqual(cs.problems("/* Two things. */\n" + BODY, {}, need_list=False), [])

    def test_renamed_function(self):
        self.assertEqual(len(cs.problems(HEAD + BODY.replace("water_update", "sea_update"), {})), 2)

    def test_wrong_order(self):
        rows = HEAD.split("\n")
        rows[3], rows[4] = rows[4].replace(" */", ""), rows[3] + " */"
        self.assertEqual(cs.problems("\n".join(rows) + BODY, {}), ["the list is not in the order of the file"])

    def test_function_before_the_first_divider(self):
        self.assertEqual(len(cs.problems(HEAD + "int first(void) {\n}\n" + BODY, {})), 1)

    def test_divider_without_end(self):
        self.assertEqual(len(cs.problems(HEAD + BODY + "/* ---- Lamps */\n", {})), 1)

    def test_write(self):
        self.assertEqual(cs.write("/* Two things. */\n" + BODY, {}), HEAD + BODY)
        self.assertEqual(cs.write(HEAD + BODY, {}), HEAD + BODY)
        renamed = BODY.replace("water_update", "sea_update")
        self.assertEqual(cs.write(HEAD + renamed, {}), HEAD.replace("water_update", "sea_update") + renamed)

    def test_write_with_stars(self):
        text = cs.write("/*\n * Two things.\n */\n" + BODY, {})
        self.assertEqual(cs.problems(text, {}), [])
        self.assertIn("\n *   Water: water_update\n", text)
        self.assertEqual(cs.write(text, {}), text)

    def test_write_keeps_what_follows(self):
        text = cs.write(HEAD.replace("Water: water_update\n     Doors: the big ones: door_update */",
                                     "Old: old\n\n   The end. */") + BODY, {})
        self.assertEqual(cs.problems(text, {}), [])
        self.assertIn("door_update\n\n   The end. */", text)

    def test_readable_name(self):
        text = "/* ---- A ---- */\nint func_00100000_r(void) {\n}\n"
        self.assertEqual(cs.groups(text, {"func_00100000": "good_name"})[0], [("A", "good_name")])


if __name__ == "__main__":
    unittest.main()
