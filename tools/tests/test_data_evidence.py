import sys
import unittest
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import data_evidence as ev  # noqa: E402


def words(*values):
    return b"".join(value.to_bytes(4, "little") for value in values)


class DeclarationTest(unittest.TestCase):
    def test_names_labels_and_pointers(self):
        text = """
extern f32 fog[]; /* a comment */
extern Moby *hero_moby MACRO_ADDR;
extern const struct MenuPage *pages[4];
extern s16 seen __asm__("D_L02_001B0010") MACRO_ADDR;
extern int not_known;
extern int a_function(int x);
"""
        names = {"fog": "D_00165580", "hero_moby": "D_00141530", "pages": "D_L00_001B0000"}
        self.assertEqual(ev.declared_in(text, names),
                         [("D_00165580", "float", True), ("D_00141530", "Moby *", False),
                          ("D_L00_001B0000", "struct MenuPage *", True), ("D_L02_001B0010", "short", False)])


class AgreedTest(unittest.TestCase):
    def test_one_type(self):
        self.assertEqual(ev.agreed(Counter({("float", True): 3})), ("float", True))

    def test_bytes_say_nothing(self):
        self.assertEqual(ev.agreed(Counter({("char", True): 5, ("Camera", False): 1})), ("Camera", False))
        self.assertIsNone(ev.agreed(Counter({("char", True): 5, ("u32", False): 1})))

    def test_two_views_disagree(self):
        self.assertIsNone(ev.agreed(Counter({("float", True): 1, ("Camera", False): 1})))
        self.assertIsNone(ev.agreed(Counter({("int", False): 1, ("Moby *", False): 1})))
        self.assertIsNone(ev.agreed(Counter({("Hero *", False): 1, ("Moby *", False): 1})))

    def test_a_real_pointer_goes_before_char(self):
        self.assertEqual(ev.agreed(Counter({("char *", False): 4, ("Moby *", False): 1})), ("Moby *", False))
        self.assertEqual(ev.agreed(Counter({("char *", False): 1, ("u8 *", False): 1})), ("void *", False))

    def test_struct_and_typedef_are_one_type(self):
        self.assertEqual(ev.agreed(Counter({("struct Moby *", False): 1, ("Moby *", False): 1})), ("Moby *", False))


class InstructionTest(unittest.TestCase):
    def test_what_the_instructions_say(self):
        self.assertEqual(ev.from_instructions({"lwc1", "swc1"}), "float")
        self.assertEqual(ev.from_instructions({"lh", "sh"}), "short")
        self.assertIsNone(ev.from_instructions({"lwc1", "addiu"}))
        self.assertIsNone(ev.from_instructions({"lwc1", "offset"}))
        self.assertIsNone(ev.from_instructions({"sh"}))
        self.assertIsNone(ev.from_instructions({"lw"}))
        self.assertIsNone(ev.from_instructions(set()))


class CopyTest(unittest.TestCase):
    ASM = """
    /* 000000 00200000 1B00023C */  lui        $2, %hi(D_L00_001B8010)
    /* 000004 00200004 1080438C */  lw         $3, %lo(D_L00_001B8010)($2)
    /* 000008 00200008 0800E003 */  jr         $31
"""

    def test_the_address_in_a_copy(self):
        found = ev.relocations(self.ASM)
        self.assertEqual(found, [(0, 4, "D_L00_001B8010", 0, "lw", 0x8C438010)])
        copy = words(0x3C02001C, 0x8C439020, 0x03E00008)  # the low half is signed
        self.assertEqual(ev.addresses_in_copy(found, copy), {"D_L00_001B8010": 0x001B9020})

    def test_another_instruction_is_no_copy(self):
        copy = words(0x3C02001C, 0xAC439020, 0x03E00008)
        self.assertEqual(ev.addresses_in_copy(ev.relocations(self.ASM), copy), {})

    def test_two_variables_under_one_label(self):
        found = ev.relocations(self.ASM + self.ASM.replace("00200000", "0020000C").replace("00200004", "00200010"))
        copy = words(0x3C02001C, 0x8C430020, 0, 0x3C02001C, 0x8C430040)
        self.assertEqual(ev.addresses_in_copy(found, copy), {})


class PointerTest(unittest.TestCase):
    STARTS = {0x00180000: "D_L00_00180000", 0x00180040: "D_L00_00180040"}

    def test_pointee(self):
        self.assertEqual(ev.pointee("Moby *"), "Moby")
        self.assertEqual(ev.pointee("f32 *"), "float")
        self.assertEqual(ev.pointee("Moby **"), "Moby *")
        for typ in ("Moby", "char *", "void *", "s32 (*)(struct MenuScreen *)"):
            self.assertIsNone(ev.pointee(typ))

    def test_a_table(self):
        self.assertEqual(ev.targets(words(0x00180000, 0, 0x00180040), self.STARTS, 12), ["D_L00_00180000", "D_L00_00180040"])
        self.assertEqual(ev.targets(words(0x00180000, 0, 7), self.STARTS, 8), ["D_L00_00180000"])
        self.assertIsNone(ev.targets(words(0x00180000, 7), self.STARTS, 8))

    def test_the_fields_of_records(self):
        raw = words(1, 0x00180000, 2, 0x00180040)
        self.assertEqual(ev.field_targets(raw, 8, {4: "struct MenuPage *"}, self.STARTS),
                         [("D_L00_00180000", "struct MenuPage"), ("D_L00_00180040", "struct MenuPage")])

    def test_only_an_entry_that_opens_a_page_points_at_one(self):
        raw = words(3 << 16 | 0x100, 0x00180000, 0, 4 << 16 | 0x100, 0x00180040, 0)
        self.assertEqual(ev.opened_pages(raw, self.STARTS), [("D_L00_00180000", "MenuPage")])


class ScreenTest(unittest.TestCase):
    FUNCTIONS = {0x00200000: "draw_menu_label", 0x00200100: "Menu_CheckPageInput"}

    def test_the_draw_function_and_the_size_say_the_kind(self):
        raw = words(0x00200100, 0x00200000, 0, 0) + bytes(72)
        self.assertEqual(ev.screen_type(raw, self.FUNCTIONS), "MenuLabelScreen")
        self.assertIsNone(ev.screen_type(raw + bytes(8), self.FUNCTIONS))
        self.assertIsNone(ev.screen_type(words(7, 0x00200000, 0, 0) + bytes(72), self.FUNCTIONS))


class FitTest(unittest.TestCase):
    def test_whole_records(self):
        at = 0x00180000
        self.assertTrue(ev.is_whole(at, bytes(24), 12, True))
        self.assertFalse(ev.is_whole(at, bytes(24), 12, False))
        self.assertTrue(ev.is_whole(at, bytes(40), 12, True))                 # 36 bytes and 4 of alignment
        self.assertFalse(ev.is_whole(at, bytes(36) + b"\1\0\0\0", 12, True))
        self.assertFalse(ev.is_whole(at, bytes(12), 4, False))                # one int is not 12 bytes

    def test_alignment_and_inner_variables(self):
        long = ("", 8, [(0, "i", 8)])
        self.assertIsNone(ev.problem_with("D_00180000", bytes(8), "long", long, False, False))
        self.assertIn("alignment", ev.problem_with("D_00180004", bytes(8), "long", long, False, False))
        self.assertIn("inside", ev.problem_with("D_00180000", bytes(16), "long", long, True, True))


class HeaderTest(unittest.TestCase):
    def test_a_header_is_found_by_either_spelling(self):
        headers = {"a.h": "typedef struct { int x; } Thing;", "b.h": "struct Other { int y; };"}
        self.assertEqual(ev.header_of("Thing", headers), "a.h")
        self.assertEqual(ev.header_of("struct Other", headers), "b.h")
        self.assertIsNone(ev.header_of("Missing", headers))

    def test_the_typedef_is_the_shorter_name(self):
        headers = {"a.h": "struct Page {\n    int x;\n};\ntypedef struct Page Page;\nstruct Lone {\n    int x;\n};\n"}
        self.assertEqual(ev.short_name("struct Page", headers), "Page")
        self.assertEqual(ev.short_name("struct Page *", headers), "Page *")
        self.assertEqual(ev.short_name("struct Lone", headers), "struct Lone")


if __name__ == "__main__":
    unittest.main()
