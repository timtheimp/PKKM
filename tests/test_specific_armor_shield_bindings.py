import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class SpecificArmorShieldBindingsTests(unittest.TestCase):
    def test_binding_fingerprints_match_captured_inventory(self):
        inventory_bytes = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        inventory = json.loads(inventory_bytes)
        bindings = json.loads((ROOT / 'references/magic-item-specific-armor-shield-bindings.json').read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(inventory_bytes).hexdigest(), bindings['inventory_file_sha256'])
        page = inventory['pages'][bindings['inventory_page_index']]
        self.assertEqual(page['url'], bindings['source_url'])
        self.assertEqual({b['inventory_table_index'] for b in bindings['bindings']}, set(range(15, 21)) | set(range(26, 32)))
        self.assertEqual(len(bindings['bindings']), 12)
        for binding in bindings['bindings']:
            with self.subTest(caption=binding['caption']):
                rows = page['tables'][binding['inventory_table_index']]['rows']
                values = [[cell['text'] for cell in row['cells']] for row in rows]
                encoded = json.dumps(values, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
                self.assertEqual(len(rows), binding['row_count'])
                self.assertEqual(hashlib.sha256(encoded).hexdigest(), binding['row_text_sha256'])


if __name__ == '__main__':
    unittest.main()
