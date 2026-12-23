"""tools/tidy/real_names.py: calls through a second name become calls by the real name."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tidy"))
import real_names as rn  # noqa: E402


def call(text, source, target, name="f_v"):
    return rn.rewrite_calls(text, name, "f", source, target)


class Calls(unittest.TestCase):
    def test_order_between_kinds_is_free(self):
        self.assertEqual(call("f_v(a, 1.0f);", ("void", ["int", "float"]), ("void", ["float", "int"])), "f(1.0f, a);")

    def test_order_within_a_kind_stays(self):
        source, target = ("void", ["float", "void *", "float", "Moby *"]), ("void", ["void *", "void *", "float", "float"])
        self.assertEqual(call("f_v(x, p, g(1, 2), m);", source, target), "f(p, m, x, g(1, 2));")

    def test_different_counts_do_not_fit(self):
        self.assertIsNone(call("f_v(a);", ("void", ["int"]), ("void", ["int", "int"])))
        self.assertIsNone(call("f_v(a);", ("void", ["int"]), ("void", ["float"])))

    def test_nested_calls(self):
        kinds = ("int", ["int", "float"]), ("int", ["float", "int"])
        self.assertEqual(call("x = f_v(f_v(1, a), b);", *kinds), "x = f(b, f(a, 1));")

    def test_value_casts(self):
        self.assertEqual(call("f_v(n, p, 3);", ("void", ["int", "void *", "int"]), ("void", ["void *", "int", "int"])),
                         "f((void *)n, (int)p, 3);")
        self.assertEqual(call("f_v(a + b);", ("void", ["short"]), ("void", ["int"])), "f((short)(a + b));")

    def test_result_cast_only_where_it_is_used(self):
        kinds = ("s64", ["int"]), ("int", ["int"])
        self.assertEqual(call("{ f_v(1); }", *kinds), "{ f(1); }")
        self.assertEqual(call("x = f_v(1);", *kinds), "x = (s64)f(1);")
        self.assertEqual(call("f_v(1)->x = 0;", ("Moby *", ["int"]), ("void *", ["int"])), "((Moby *)f(1))->x = 0;")

    def test_variadic(self):
        kinds = ("int", ["char *", "char *", "float"]), ("int", ["void *", "void *", "..."])
        self.assertEqual(call("f_v(a, b, c);", *kinds), "f(a, b, c);")

    def test_comments_members_and_other_names_stay(self):
        kinds = ("void", ["int"]), ("void", ["int"])
        self.assertEqual(call("/* f_v(1) */ x.f_v = f_v2(1); f_v(2);", *kinds), "/* f_v(1) */ x.f_v = f_v2(1); f(2);")


class Declarations(unittest.TestCase):
    def test_finds_aliases_also_inside_functions(self):
        text = ('extern void f_v(int, float) __asm__("func_L00_00211F80");\n'
                'void g(void) {\n    extern int h_r(void) __asm__("func_001F4868");\n}\n'
                'extern int d __asm__("D_0015EE6C");\n')
        rows = [(row[2], row[3]) for row in rn.aliases_in(text)]
        self.assertEqual(rows, [("f_v", "func_L00_00211F80"), ("h_r", "func_001F4868")])

    def test_a_removed_line_leaves_nothing(self):
        text = "a;\nextern int x; /* old */\nb;\n"
        self.assertEqual(rn.remove_span(text, 3, 16), "a;\nb;\n")


class Assembly(unittest.TestCase):
    def test_label_numbers_do_not_count(self):
        body = "\t.ent\tf\nf:\n\tbne\t$2,$0,$L{0}\n$L{0}:\n\t.end\tf\n"
        self.assertEqual(rn.parts_of(body.format(3)), rn.parts_of(body.format(9)))

    def test_assembly_lines_keep_the_symbol(self):
        text = 'ASM_FUNC("asm/x", func_00118E70);\nint a = func_00118E70(1);\n'
        one = "extern int f(int);"
        self.assertEqual(rn.rewrite_calls(text, "func_00118E70", "sce_sif_get_reg", rn.shape(one), rn.shape(one)),
                         'ASM_FUNC("asm/x", func_00118E70);\nint a = sce_sif_get_reg(1);\n')

    def test_small_data_size_counts(self):
        self.assertNotEqual(rn.parts_of("\t.extern\tD_1, 2\n"), rn.parts_of("\t.extern\tD_1, 4\n"))
        self.assertEqual(rn.parts_of("\t.extern\tD_1, 8\n"), rn.parts_of("\t.extern\tD_1, 4\n"))
        # The assembler takes the last line of a symbol that has two.
        self.assertNotEqual(rn.parts_of("\t.extern\tD_1, 1\n\t.extern\tD_1, 4\n"), rn.parts_of("\t.extern\tD_1, 1\n"))


if __name__ == "__main__":
    unittest.main()
