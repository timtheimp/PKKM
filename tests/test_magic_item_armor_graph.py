import hashlib
import json
import unittest
from pathlib import Path

from tools.magic_item_armor_graph import build_report, resolve

ROOT = Path(__file__).resolve().parents[1]
INVENTORY = ROOT / 'references/magic-item-link-inventory.json'

class ArmorGraphTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = INVENTORY.read_bytes()
        cls.inventory = json.loads(cls.raw)
        cls.report = build_report(cls.inventory, hashlib.sha256(cls.raw).hexdigest())

    def test_literal_rows_and_hash(self):
        page = next(p for p in self.inventory['pages'] if p['url'].endswith('/magic-armor/'))
        self.assertEqual(self.report['inventory_sha256'], hashlib.sha256(self.raw).hexdigest())
        for node, index in zip(self.report['nodes'], (8, 20)):
            self.assertEqual([r['source_row'] for r in node['rows']], page['tables'][index]['rows'][1:])

    def test_branch_is_manual_and_items_are_exact(self):
        result = resolve(self.report, 81, 'armor', 1)
        self.assertEqual(result['item']['source_row']['cells'][1]['text'], 'Breastplate of command')
        self.assertEqual(resolve(self.report, 81, None, None)['status'], 'manual_armor_or_shield')
        self.assertEqual(resolve(self.report, 80, 'armor', 1)['status'], 'outside_bounded_path')
        self.assertEqual(resolve(self.report, 100, 'shield', None)['status'], 'outside_bounded_path')
        with self.assertRaises(ValueError): resolve(self.report, True, 'armor', 1)

    def test_independent_coverage_and_flagged_links(self):
        import re
        for node in self.report['nodes']:
            counts = [0] * 101
            for entry in node['rows']:
                text = entry['source_row']['cells'][0]['text']
                m = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', text)
                if m:
                    for x in range(int(m[1]), int(m[2] or m[1]) + 1): counts[x] += 1
            self.assertEqual(counts[1:], [1] * 100)
        parent = self.report['nodes'][0]['rows']
        bad = next(r for r in parent if r['source_row']['cells'][0]['text'] == '72—74')
        self.assertEqual([x['href'] for x in bad['source_row']['cells'][1]['links']], ['#plus2-Armor-Special-Abilities'] * 2)
        self.assertTrue(bad['flags'])
        self.assertEqual(len([r for r in self.report['nodes'][1]['rows'] if r['condition']['type'] == 'unrolled']), 3)

    def test_checked_in_review_is_reproducible(self):
        actual = json.loads((ROOT / 'references/magic-item-armor-review.json').read_text(encoding='utf-8'))
        self.assertEqual(actual, self.report)

if __name__ == '__main__': unittest.main()
