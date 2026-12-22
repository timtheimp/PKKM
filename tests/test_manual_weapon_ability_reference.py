"""Manual weapon ability reference; no automatic selection or stock mutation."""
import importlib.util
import json
import os
import unittest
import shutil
import subprocess
import sys
import tempfile
from unittest.mock import patch
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('weapon_reference', ROOT / 'tools/manual_weapon_ability_reference.py')
ref = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ref)

class ManualWeaponAbilityReferenceTests(unittest.TestCase):
    def test_all_rolls_match_literal_capture(self):
        page = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))['pages'][12]
        for index in range(9, 19):
            for roll in range(1, 101):
                result = ref.lookup(index, roll)
                self.assertEqual(result['table_index'], index)
                self.assertEqual(result['roll'], roll)
                self.assertEqual(result['selection'], 'gm_interpretation')
                if index == 18 and roll >= 67:
                    self.assertEqual(result['status'], 'captured_source_gap')
                    self.assertIsNone(result['row'])
                else:
                    self.assertEqual(result['status'], 'captured_row')
                    self.assertIn(result['row'], page['tables'][index]['rows'])
                    import re
                    label = result['row']['cells'][0]['text']
                    match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', label)
                    self.assertIsNotNone(match)
                    self.assertLessEqual(int(match[1]), roll)
                    self.assertGreaterEqual(int(match[2] or match[1]), roll)
                self.assertEqual(result['source_url'], page['url'])
    def test_results_do_not_mutate_cached_capture(self):
        result = ref.lookup(9, 1)
        result['row']['cells'][0]['text'] = 'modified'
        result['binding']['caption'] = 'modified'
        fresh = ref.lookup(9, 1)
        self.assertNotEqual(fresh['row']['cells'][0]['text'], 'modified')
        self.assertNotEqual(fresh['binding']['caption'], 'modified')
    def test_direct_generator_reproduces_capture_in_isolation(self):
        with tempfile.TemporaryDirectory(dir=os.environ.get('TMPDIR')) as tmp:
            root = Path(tmp)
            for name in ('tools/generate_weapon_ability_cpp.py', 'tools/manual_weapon_ability_reference.py',
                         'references/magic-item-link-inventory.json', 'references/magic-item-weapon-ability-bindings.json'):
                target = root / name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT / name, target)
            (root / 'src').mkdir()
            result = subprocess.run([sys.executable, str(root / 'tools/generate_weapon_ability_cpp.py')],
                                    cwd=root, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            for name in ('weapon_ability_data.inc', 'weapon_plus2_ability_data.inc', 'weapon_plus3_ability_data.inc'):
                self.assertEqual((root / 'src' / name).read_bytes(), (ROOT / 'src' / name).read_bytes())

    def test_synthetic_gap_and_overlap_fail_closed(self):
        page, bindings = ref._capture()
        import copy
        page = copy.deepcopy(page)
        rows = page['tables'][9]['rows']
        rows[1]['cells'][0]['text'] = '1'
        rows[2]['cells'][0]['text'] = '1'
        with patch.object(ref, '_capture', return_value=(page, bindings)):
            with self.assertRaisesRegex(ValueError, 'overlapping'):
                ref.lookup(9, 1)
            self.assertEqual(ref.lookup(9, 2)['status'], 'captured_source_gap')
            self.assertIsNone(ref.lookup(9, 2)['row'])

    def test_reject_invalid_inputs(self):
        for index, roll in [(8, 1), (19, 1), (9, 0), (9, 101), (True, 1), (9, True), ('9', 1)]:
            with self.assertRaises(ValueError):
                ref.lookup(index, roll)

if __name__ == '__main__':
    unittest.main()
