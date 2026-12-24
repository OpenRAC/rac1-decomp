"""tools/find_discs.py and tools/linux_program.py, without a disc or a container."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import find_discs
import linux_program
import versions


class FindDiscs(unittest.TestCase):
    def test_image_gets_the_name_of_its_version(self):
        us = versions.get("us")
        with tempfile.TemporaryDirectory() as folder, patch.object(find_discs, "BASEROM", Path(folder)), \
                patch.object(find_discs, "boot_file", return_value=(us, b"")), patch("builtins.print"):
            (Path(folder) / "My disc.ISO").write_bytes(b"")
            try:
                find_discs.main()
            except SystemExit:
                pass  # no primary disc here
            self.assertEqual([p.name for p in Path(folder).iterdir()], [us.iso])

    def test_file_that_is_no_disc(self):
        with tempfile.TemporaryDirectory() as folder, patch("builtins.print"):
            iso = Path(folder) / "x.iso"
            iso.write_bytes(bytes(100))
            self.assertIsNone(find_discs.boot_file(iso))


class LinuxProgram(unittest.TestCase):
    def test_linux_runs_directly(self):
        with patch.object(sys, "platform", "linux"):
            self.assertEqual(linux_program.prefix(), [])

    def test_other_systems_use_the_container(self):
        with patch.object(sys, "platform", "darwin"), \
                patch.dict("os.environ", {"CONTAINER_CLI": "docker", "RAC1_BUILD_IMAGE": "image"}):
            command = linux_program.prefix()
        self.assertEqual((command[0], command[-1]), ("docker", "image"))

    def test_same_image_as_run_sh(self):
        self.assertIn(linux_program.PUBLISHED_IMAGE, (linux_program.ROOT / "tools/docker/run.sh").read_text())


if __name__ == "__main__":
    unittest.main()
