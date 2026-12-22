"""Source-bound read-only Head lookup contract."""
import sys
import subprocess
import unittest
from unittest.mock import patch
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_head_reference as head

class HeadReferenceTests(unittest.TestCase):
    def test_literal_caption_and_selection(self):
        result = head.lookup('greater-major', 1)
        self.assertEqual(result['caption'], 'Greater Major Head Item')
        self.assertEqual(result['anchor'], 'table-head-slot-greater-major')
        self.assertEqual(result['selection'], 'caller_selected')

    def test_uncovered_and_overlapping_rows_remain_pending(self):
        for hits in ([], [{'cells': []}, {'cells': []}]):
            coverage = [[] for _ in range(101)]
            coverage[1] = hits
            with self.subTest(hits=hits), patch.object(head, '_capture', return_value={'lesser-minor': coverage}):
                result = head.lookup('lesser-minor', 1)
                self.assertEqual(result['status'], 'pending_source_gap')
                self.assertIsNone(result['row'])

    def test_tampered_inventory_rejected(self):
        with self.assertRaises(ValueError):
            head.validate_capture(b'{}')

    def test_generator_reproducibility(self):
        target = ROOT / 'include/pkkm/wondrous_head_data.inc'
        before = target.read_bytes()
        subprocess.run([sys.executable, str(ROOT / 'tools/generate_wondrous_head_cpp.py')], check=True, capture_output=True)
        self.assertEqual(target.read_bytes(), before)

    def test_invalid_inputs(self):
        for tier, roll in [('invalid', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', 1.0)]:
            with self.subTest(tier=tier, roll=roll), self.assertRaises(ValueError):
                head.lookup(tier, roll)

if __name__ == '__main__':
    unittest.main()
