import sys
import unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

class SlotlessReferenceTests(unittest.TestCase):
    def test_explicit_lesser_minor_preserves_nested_instruction(self):
        import wondrous_slotless_reference as source
        result = source.lookup('lesser-minor', 1)
        self.assertEqual(result['caption'], 'Lesser Minor Slotless')
        self.assertEqual(result['anchor'], 'table-slotless-lesser-minor')
        self.assertEqual(result['group_anchor'], 'table-slotless-wondrous-items')
        self.assertEqual(result['row']['cells'][1]['text'], 'Roll on the Least Minor table')
        self.assertEqual(result['status'], 'captured_row')

    def test_captured_greater_minor_overlap_is_pending(self):
        import wondrous_slotless_reference as source
        result = source.lookup('greater-minor', 79)
        self.assertEqual(result['status'], 'pending_source_gap')
        self.assertIsNone(result['row'])

    def test_missing_and_overlapping_rolls_are_pending(self):
        from unittest.mock import patch
        import wondrous_slotless_reference as source
        binding, coverage = source._capture()['lesser-minor']
        for hits in ([], [{'cells': []}, {'cells': []}]):
            modified = list(coverage)
            modified[1] = hits
            with self.subTest(hits=hits), patch.object(source, '_capture', return_value={'lesser-minor': (binding, modified)}):
                result = source.lookup('lesser-minor', 1)
                self.assertEqual(result['status'], 'pending_source_gap')
                self.assertIsNone(result['row'])

    def test_tampered_capture_and_binding_rejected(self):
        import json
        import copy
        import wondrous_slotless_reference as source
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        manifest = json.loads((ROOT / 'references/magic-item-wondrous-slotless-bindings.json').read_text(encoding='utf-8'))
        with self.assertRaises(ValueError): source.validate_capture(b'{}', manifest)
        altered = copy.deepcopy(manifest)
        altered['tables'][0]['cell_links_sha256'] = '0' * 64
        with self.assertRaises(ValueError): source.validate_capture(raw, altered)

    def test_generator_is_reproducible_and_chunked(self):
        import subprocess
        target = ROOT / 'include/pkkm/wondrous_slotless_data.inc'
        before = target.read_bytes()
        subprocess.run([sys.executable, str(ROOT / 'tools/generate_wondrous_slotless_cpp.py')], check=True, capture_output=True)
        self.assertEqual(before, target.read_bytes())
        self.assertGreater(before.count(b'R"SLOTLESS('), 1)
        self.assertLess(max(len(line) for line in before.splitlines()), 8000)

    def test_invalid_inputs_rejected(self):
        import wondrous_slotless_reference as source
        for tier, roll in [('least-minor', 1), ('invalid', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', 1.0)]:
            with self.subTest(tier=tier, roll=roll), self.assertRaises(ValueError):
                source.lookup(tier, roll)

if __name__ == '__main__': unittest.main()
