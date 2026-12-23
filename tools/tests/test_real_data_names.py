"""tools/tidy/real_data_names.py: uses of one declaration of a datum, written as uses of another."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import real_data_names as rd  # noqa: E402


def view(statement):
    return rd.View("a.c", 0, len(statement), rd.pe.declared_names(statement)[0], statement)


def use(text, alias, chosen):
    return rd.rewrite(text, view(alias), view(chosen), "x")


class Uses(unittest.TestCase):
    def test_same_type_is_a_rename(self):
        self.assertEqual(use("a = x_r + 1;", 'extern f32 x_r __asm__("D_1") MACRO_ADDR;', "extern float x MACRO_ADDR;"),
                         ("a = x + 1;", 0))

    def test_first_element_of_an_array(self):
        self.assertEqual(use("x_r[0] = 1;", 'extern int x_r[] __asm__("D_1");', "extern int x;"), ("x = 1;", 0))

    def test_array_seen_as_a_struct(self):
        self.assertEqual(use("f(x_r); y = x_r[2];", 'extern u8 x_r[] __asm__("D_1");', "extern Hero x;"),
                         ("f(&x); y = ((u8 *)&x)[2];", 1))

    def test_struct_seen_as_an_array(self):
        self.assertEqual(use("x_r.hp = 1; f(&x_r);", 'extern Hero x_r __asm__("D_1");', "extern char x[];"),
                         ("((Hero *)x)->hp = 1; f(x);", 1))

    def test_pointer_of_another_type(self):
        self.assertEqual(use("x_r->pos;", 'extern Moby *x_r __asm__("D_1");', "extern char *x;"), ("((Moby *)x)->pos;", 1))

    def test_casts_that_say_nothing_go(self):
        hero, pointer = view("extern Hero x;"), view("extern Moby *x;")
        self.assertEqual(rd.simplify("((Hero *)&x)->hp; (char *)&*(int *)&x; /* (Hero *)&x */", hero, "x"),
                         "x.hp; (char *)&x; /* (Hero *)&x */")
        self.assertEqual(rd.simplify("((Moby *)x)->pos; (int)x;", pointer, "x"), "x->pos; (int)x;")

    def test_reading_through_another_type_costs_more(self):
        self.assertEqual(rd.cast_count({"a": "(int)x + *(float *)&x + x"}, {"x"}), 3)

    def test_declaration_keeps_its_attribute(self):
        self.assertEqual(view('extern Moby *x_r[2] __asm__("D_1") MACRO_ADDR;').declaration("x"), "extern Moby *x[2] MACRO_ADDR;")


if __name__ == "__main__":
    unittest.main()
