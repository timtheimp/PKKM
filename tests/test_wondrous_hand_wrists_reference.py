"""Manual-only source lookup regression tests."""
import importlib
import subprocess
import sys
import unittest
from pathlib import Path
from unittest.mock import patch
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

class ManualReferenceTests(unittest.TestCase):
    def test_contract(self):
        for slot in ('hand', 'wrists'):
            with self.subTest(slot=slot):
                module = importlib.import_module('wondrous_' + slot + '_reference')
                result = module.lookup('greater-major', 1)
                self.assertEqual(result['caption'], 'Greater Major ' + slot.title())
                self.assertEqual(result['selection'], 'caller_selected')
                for tier, roll in [('invalid', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', 1.0)]:
                    with self.assertRaises(ValueError): module.lookup(tier, roll)
                for hits in ([], [{'cells': []}, {'cells': []}]):
                    coverage = [[] for _ in range(101)]; coverage[1] = hits
                    with patch.object(module, '_capture', return_value={'lesser-minor': coverage}):
                        pending = module.lookup('lesser-minor', 1)
                        self.assertEqual(pending['status'], 'pending_source_gap')
                        self.assertIsNone(pending['row'])
                with self.assertRaises(ValueError): module.validate_capture(b'{}')
                target = ROOT / f'include/pkkm/wondrous_{slot}_data.inc'
                before = target.read_bytes()
                subprocess.run([sys.executable, str(ROOT / f'tools/generate_wondrous_{slot}_cpp.py')], check=True, capture_output=True)
                self.assertEqual(before, target.read_bytes())

if __name__ == '__main__': unittest.main()
