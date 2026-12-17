"""tools/tidy/item_ids.py: which numbers are item ids, and which are not."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import item_ids as it  # noqa: E402

KNOWN = {2: "ITEM_HELI_PACK", 8: "ITEM_WRENCH", 28: "ITEM_MAGNEBOOTS"}


class ItemIds(unittest.TestCase):
    def check(self, before, after):
        self.assertEqual(it.rewrite(before, KNOWN)[0], after)

    def test_tables_calls_and_compares(self):
        self.check("if (item_available[0x1C]) x;", "if (item_available[ITEM_MAGNEBOOTS]) x;")
        self.check("grant_inventory_item(2, 1);", "grant_inventory_item(ITEM_HELI_PACK, 1);")
        self.check("if (hero_slot_item_id(2) == 2) x;", "if (hero_slot_item_id(2) == ITEM_HELI_PACK) x;")
        self.check("g_hero.pending_item[2] = 2;", "g_hero.pending_item[2] = ITEM_HELI_PACK;")

    def test_switch(self):
        self.check("switch (h->items[0].item_id) { case 8: switch (n) { case 2: } case 2: }",
                   "switch (h->items[0].item_id) { case ITEM_WRENCH: switch (n) { case 2: } case ITEM_HELI_PACK: }")

    def test_local_variable(self):
        self.check("int f(int a) {\n    int v = hero_slot_item_id(a);\n    return v == 2;\n}\n",
                   "int f(int a) {\n    int v = hero_slot_item_id(a);\n    return v == ITEM_HELI_PACK;\n}\n")

    def test_local_with_another_use_stays(self):
        text = "int f(int a) {\n    int v;\n    v = hero_slot_item_id(a);\n    v = g(a);\n    return v == 2;\n}\n"
        self.check(text, text)

    def test_other_numbers_stay(self):
        for text in ("x = 2;", "item_id_table[2];", "a->item_id == 2 * n;", "/* item_available[2] */",
                     "item_available[99];", "hero_slot_item_id(2);",
                     "extern u8 item_available[28];", "u32 item_available[2] = {0};"):
            self.check(text, text)


if __name__ == "__main__":
    unittest.main()
