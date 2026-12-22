import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_body_reference as body

class BodyReferenceLookup(unittest.TestCase):
    def test_all_tiers_and_rolls_return_one_source_backed_row(self):
        for tier in body.BINDINGS:
            for roll in range(1, 101):
                result = body.lookup(tier, roll)
                self.assertEqual(result['tier'], tier)
                self.assertEqual(result['roll'], roll)
                self.assertEqual(result['status'], 'captured_row')
                self.assertEqual(len(result['row']['cells']), 3)

    def test_rejects_invalid_tier_and_roll_types_or_bounds(self):
        for tier, roll in [('unknown', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', 1.0)]:
            with self.subTest(tier=tier, roll=roll):
                with self.assertRaises(ValueError):
                    body.lookup(tier, roll)

if __name__ == '__main__':
    unittest.main()
