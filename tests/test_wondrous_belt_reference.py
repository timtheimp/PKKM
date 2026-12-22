import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location('belt', ROOT / 'tools/wondrous_belt_reference.py')
belt = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(belt)

class BeltReferenceTest(unittest.TestCase):
    def test_all_rolls_against_inventory(self):
        inv = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf8'))
        page = next(p for p in inv['pages'] if p['url'] == belt.SOURCE)
        for variant, index in [('lesser-minor', 3), ('greater-minor', 4), ('lesser-medium', 5), ('greater-medium', 6), ('lesser-major', 7), ('greater-major', 8)]:
            table = page['tables'][index]
            for roll in range(1, 101):
                result = belt.lookup(variant, roll)
                self.assertEqual(result['table_index'], index)
                self.assertEqual(result['anchor'], 'table-belt-slot-' + variant)
                self.assertIn(result['row'], table['rows'][1:])
                label = result['row']['cells'][0]['text'].replace('–', '-').replace('—', '-')
                parts = label.split('-')
                self.assertLessEqual(int(parts[0]), roll)
                self.assertGreaterEqual(int(parts[-1]), roll)

    def test_invalid_input_and_capture_tampering(self):
        for variant, roll in [('least-minor', 1), ('lesser-minor', 0), ('lesser-minor', 101), ('lesser-minor', True), ('lesser-minor', None)]:
            with self.assertRaises(ValueError): belt.lookup(variant, roll)
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        with self.assertRaises(ValueError): belt.validate_capture(raw + b' ')

if __name__ == '__main__': unittest.main()
