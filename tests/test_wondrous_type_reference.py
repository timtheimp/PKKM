import json
import os
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_type_reference as ref

class WondrousTypeReferenceTest(unittest.TestCase):
    def test_all_rolls_and_literal_links(self):
        rows = [(1,6,'Belts','belt'), (7,12,'Body','body'), (13,17,'Chest','chest'), (18,22,'Eyes','eyes'), (23,28,'Feet','feet'), (29,34,'Hands','hands'), (35,41,'Head','head'), (42,47,'Headband','headband'), (48,54,'Neck','neck'), (55,61,'Shoulders','shoulders'), (62,67,'Wrists','wrist'), (68,100,'Slotless','slotless')]
        for lo, hi, name, fragment in rows:
            for roll in range(lo, hi + 1):
                result = ref.lookup(roll)
                self.assertEqual(result['row']['cells'][1]['text'], name)
                link = result['row']['cells'][1]['links'][0]
                self.assertEqual(link['href'], '#table-' + fragment + ('-wondrous-items' if fragment == 'slotless' else '-slot-wondrous-items'))
                self.assertEqual(link['status'], 'broken_fragment' if name in ('Hands','Wrists') else 'verified_fragment')
                self.assertEqual(result['table_index'], 2)
                self.assertEqual(result['source_url'], 'https://www.d20pfsrd.com/magic-items/wondrous-items/')
                self.assertEqual(result['source_response_sha256'], '1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5')
    def test_invalid_and_copy_isolation(self):
        for value in (None, 0, 101, True, 1.5, '1'):
            with self.assertRaises(ValueError): ref.lookup(value)
        first = ref.lookup(29)
        first['row']['cells'][1]['text'] = 'changed'
        self.assertEqual(ref.lookup(29)['row']['cells'][1]['text'], 'Hands')
    def test_corrupted_inventory_fails_closed(self):
        from unittest.mock import patch
        ref._capture.cache_clear()
        try:
            with patch.object(ref, 'INVENTORY_SHA256', '0' * 64):
                with self.assertRaisesRegex(ValueError, 'fingerprint mismatch'):
                    ref.lookup(1)
        finally:
            ref._capture.cache_clear()

    def test_domain_oracle_is_safe_to_import_during_unittest_discovery(self):
        script = "import runpy; runpy.run_path('tests/test_wondrous_type_domain_oracle.py', run_name='discovery')"
        result = subprocess.run([sys.executable, '-c', script], cwd=ROOT, capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_cli(self):
        p = subprocess.run([sys.executable, str(ROOT/'tools/wondrous_type_reference.py'), '29'], capture_output=True, text=True, encoding='utf-8')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertEqual(json.loads(p.stdout)['row']['cells'][1]['text'], 'Hands')
        self.assertNotEqual(subprocess.run([sys.executable, str(ROOT/'tools/wondrous_type_reference.py')], capture_output=True).returncode, 0)

    def test_cli_json_is_portable_with_legacy_windows_stdout(self):
        env = dict(os.environ, PYTHONIOENCODING='cp1252', PYTHONUTF8='0')
        result = subprocess.run([sys.executable, str(ROOT / 'tools/wondrous_type_reference.py'), '29'],
                                capture_output=True, env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(json.loads(result.stdout.decode('utf-8')), ref.lookup(29))

if __name__ == '__main__': unittest.main()
