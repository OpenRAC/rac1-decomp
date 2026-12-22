import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import format as fmt  # noqa: E402


class FormatCheckTest(unittest.TestCase):
    def test_squeeze_ignores_whitespace_outside_strings_only(self):
        self.assertEqual(fmt.squeeze("int  a ;\n"), fmt.squeeze("int a;"))
        self.assertNotEqual(fmt.squeeze('char *s = "a b";'), fmt.squeeze('char *s = "ab";'))

    def test_line_continuations_may_move(self):
        self.assertEqual(fmt.squeeze("#define A \\\n  1\n"), fmt.squeeze("#define A 1\n"))

    def test_markers_must_start_the_line(self):
        self.assertEqual(fmt.tool_problems('\nINCLUDE_ASM("x", y);\n'), [])
        self.assertEqual(len(fmt.tool_problems('    ASM_FUNC("x", y);\n')), 1)

    def test_return_type_stays_with_the_name(self):
        self.assertEqual(fmt.tool_problems("void f(int a,\n       int b) {\n"), [])
        self.assertEqual(len(fmt.tool_problems("void\nf(int a) {\n")), 1)

    def test_wrapped_prototype_needs_extern(self):
        self.assertEqual(len(fmt.tool_problems("void f(int a,\n       int b);\n")), 1)
        self.assertEqual(fmt.tool_problems("extern void f(int a,\n       int b);\n"), [])
        self.assertEqual(fmt.tool_problems("void f(int a, int b);\n"), [])
        self.assertEqual(fmt.tool_problems("void f(int a,\n       int b) {\n}\n"), [])

    def test_old_style_definition_stays_on_two_lines(self):
        self.assertEqual(len(fmt.tool_problems("void f(p) char *p;\n{\n}\n")), 1)
        self.assertEqual(fmt.tool_problems("void f(p)\n    char *p;\n{\n}\n"), [])

    BODY = 'void f(void) {\n#define HERO_LEVEL 5\n#include "body.inc"\n#undef HERO_LEVEL\n}\n'

    def test_line_after_a_body_of_directives_gets_a_blank_line(self):
        for after in ("extern int x;\n", "typedef int T;\n", "/* About g. */\nvoid g(void);\n"):
            self.assertEqual(fmt.separate_directive_bodies(self.BODY + after), self.BODY + "\n" + after)
        for same in (self.BODY, self.BODY + "\nextern int x;\n", self.BODY + "#define A 1\n",
                     "void f(void) {\n#if A\n    g();\n#endif\n}\nextern int x;\n"):
            self.assertEqual(fmt.separate_directive_bodies(same), same)

    def test_pulled_up_line_is_a_problem(self):
        self.assertEqual(len(fmt.tool_problems(self.BODY[:-1] + " extern int x;\n")), 1)
        self.assertEqual(len(fmt.tool_problems(self.BODY[:-1] + " /* About g. */\n")), 1)
        self.assertEqual(fmt.tool_problems(self.BODY + "\nextern int x;\n"), [])
        self.assertEqual(fmt.tool_problems("struct S {\n    int a;\n#if A\n    int b;\n#endif\n} s;\n"), [])

    def test_clang_format_does_not_pull_the_next_line_up(self):
        try:
            tool = fmt.clang_format()
        except SystemExit:
            self.skipTest("clang-format is not installed")
        for after in ("extern int x;\n", "typedef int T;\n", "/* About g,\n   in two lines. */\nextern void g(void);\n"):
            once = fmt.run_format(tool, "src/test.c", self.BODY + after)
            self.assertEqual(once, self.BODY.replace(") {", "){") + "\n" + after)  # how it writes an empty body
            self.assertEqual(fmt.run_format(tool, "src/test.c", once), once)


if __name__ == "__main__":
    unittest.main()
