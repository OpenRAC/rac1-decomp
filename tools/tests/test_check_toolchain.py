"""tools/check_toolchain.py: the list of the compilers' checksums."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import check_toolchain as ct  # noqa: E402


class Toolchain(unittest.TestCase):
    def test_line_ends_count_only_in_programs(self):
        self.assertEqual(ct.digest(b"a\r\nb"), ct.digest(b"a\nb"))
        self.assertNotEqual(ct.digest(b"\0a\r\nb"), ct.digest(b"\0a\nb"))

    def test_missing_and_different(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp) / ct.FOLDERS[-1]
            folder.mkdir(parents=True)
            (folder / "as.bin").write_bytes(b"\0one")
            (folder / "new").write_bytes(b"not in the list")
            have = ct.measure(Path(temp))
        name = ct.FOLDERS[-1] + "/as.bin"
        self.assertEqual(ct.problems({name: ct.digest(b"\0one")}, have), [])
        self.assertEqual(ct.problems({name: "0", "gone": "1"}, have), [f"different: {name}", "missing: gone"])

    def test_the_list(self):
        rows = ct.read_list(ct.LIST.read_text())
        self.assertTrue(all(len(value) == 64 for value in rows.values()))
        for folder in ct.FOLDERS:
            self.assertTrue(any(path.startswith(folder + "/") for path in rows), folder)


if __name__ == "__main__":
    unittest.main()
