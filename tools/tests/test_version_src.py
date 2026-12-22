import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import version_check as vc  # noqa: E402
import version_src as vs  # noqa: E402
import versions  # noqa: E402


class VersionSourceTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.old = vs.ROOT, versions.ROOT
        vs.ROOT = versions.ROOT = self.root
        for name, text in {
            "include/ids.h": "#if defined(VERSION_US)\n#define ID 1\n#else\n#define ID 2\n#endif\n",
            "include/plain.h": "int x; /* VERSION_US */\n",
            "src/game/a.c": '#include "ids.h"\nint a(void) { return ID; }\n',
            "src/game/b.c": '#include "plain.h"\nint b(void) { return 1; }\n',
            "src/game/c.c": '#include "plain.h"\nint c(void) { return 1; }\n',
            "src/versions/us_pal_v1/game/b/func_1.c": "int b(void) { return 2; }\n",
            "src/versions/jp/game/c/func_2.c": "int c(void) { return 3; }\n",
        }.items():
            path = self.root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        vs.asks_version.cache_clear()

    def tearDown(self):
        vs.ROOT, versions.ROOT = self.old
        vs.asks_version.cache_clear()
        self.tmp.cleanup()

    def files(self, key):
        return {src: list(funcs) for src, funcs in vs.version_files(versions.get(key)).items()}

    def test_files_that_ask_or_have_definitions(self):
        self.assertEqual(self.files("us"), {"src/game/a.c": [], "src/game/b.c": ["func_1"]})
        self.assertEqual(self.files("pal_v1"), self.files("us"))
        self.assertEqual(self.files("jp"), {"src/game/a.c": [], "src/game/c.c": ["func_2"]})
        self.assertEqual(self.files("pal"), {})

    def test_one_definition_for_each_version(self):
        path = self.root / "src/versions/us/game/b/func_1.c"
        path.parent.mkdir(parents=True)
        path.write_text("int b(void) { return 2; }\n")
        with self.assertRaises(SystemExit):
            vs.overrides(versions.get("us"))

    def test_plain_ignores_comments_and_space(self):
        self.assertEqual(vc.plain("/* US */ int  a;\n"), vc.plain("int a; // x\n"))


if __name__ == "__main__":
    unittest.main()
