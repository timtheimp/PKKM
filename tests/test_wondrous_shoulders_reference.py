"""Source-bound read-only Shoulders lookup contract."""
import sys
import subprocess
import unittest
from unittest.mock import patch
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_shoulders_reference as shoulders

class ShouldersReferenceTests(unittest.TestCase):
    def test_literal_caption_and_selection(self):
        result = shoulders.lookup('greater-major', 1)
        self.assertEqual(result['caption'], 'Greater Major Shoulders')
        self.assertEqual(result['anchor'], 'table-shoulders-slot-greater-major')
        self.assertEqual(result['selection'], 'caller_selected')

    def test_uncovered_and_overlapping_rows_remain_pending(self):
        for hits in ([], [{'cells': []}, {'cells': []}]):
            coverage = [[] for _ in range(101)]
            coverage[1] = hits
            with self.subTest(hits=hits), patch.object(shoulders, '_capture', return_value={'lesser-minor': coverage}):
                result = shoulders.lookup('lesser-minor', 1)
                self.assertEqual(result['status'], 'pending_source_gap')
                self.assertIsNone(result['row'])

    def test_literal_suspicious_link_is_preserved(self):
        result = shoulders.lookup('greater-minor', 27)
        cell = result['row']['cells'][1]
        self.assertEqual(cell['text'], 'Cloak of the scuttling rat')
        self.assertEqual(cell['links'][0]['href'], 'https://www.d20pfsrd.com/magic-items/wondrous-items/wondrous-items/c-d/cap-of-the-scuttling-rat')
        self.assertEqual(cell['links'][0]['status'], 'unverified_target')

    def test_tampered_inventory_rejected(self):
        with self.assertRaises(ValueError):
            shoulders.validate_capture(b'{}')

    def test_generator_reproducibility(self):
        target = ROOT / 'include/pkkm/wondrous_shoulders_data.inc'
        before = target.read_bytes()
        subprocess.run([sys.executable, str(ROOT / 'tools/generate_wondrous_shoulders_cpp.py')], check=True, capture_output=True)
        self.assertEqual(target.read_bytes(), before)

    def test_invalid_inputs(self):
        for tier, roll in [('invalid', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', 1.0)]:
            with self.subTest(tier=tier, roll=roll), self.assertRaises(ValueError):
                shoulders.lookup(tier, roll)

if __name__ == '__main__':
    unittest.main()
