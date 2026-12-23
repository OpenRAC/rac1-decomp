import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import check_regressions as cr  # noqa: E402

OLD = "# head\nf\ta.c\tmatch\t00:1\t12\t100.00\n"


class MapRegressions(unittest.TestCase):
    def test_a_joined_piece_still_matches(self):
        self.assertEqual(cr.map_regressions(OLD, "f\t-\tjoined\t00:1\t12\t100.00\n"), [])

    def test_differs_and_gone_are_worse(self):
        self.assertEqual(cr.map_regressions(OLD, "f\ta.c\tdiffers\t00:1\t12\t90.00\n"), ["f"])
        self.assertEqual(cr.map_regressions(OLD, "g\ta.c\tmatch\t00:1\t12\t100.00\n"), ["f"])


if __name__ == "__main__":
    unittest.main()
