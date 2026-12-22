import copy
import json
import unittest
from pathlib import Path

from tools.commission_reference import build_catalog, select_exact

ROOT = Path(__file__).resolve().parents[1]


class CommissionReferenceTests(unittest.TestCase):
    def setUp(self):
        self.inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        self.review = json.loads((ROOT / 'references/commission-item-review.json').read_text(encoding='utf-8'))

    def test_reviewed_captured_row_is_exact_selection_reference(self):
        catalog = build_catalog(self.inventory, self.review)
        self.assertEqual(len(catalog), 5)
        self.assertEqual({item['name'] for item in catalog}, {
            'Staff of illumination', 'Staff of blessed relief', 'Staff of fire', 'Staff of acid', 'Ring of protection +1'})
        ring = select_exact(catalog, 'Ring of protection +1')
        self.assertEqual(ring['price_gp'], 2000)
        self.assertEqual(ring['definition_heading'], 'Ring of Protection')
        self.assertEqual(ring['source']['table_index'], 2)
        self.assertEqual(ring['source']['row_index'], 4)
        self.assertEqual(ring['source']['heading'], 'Rings')
        self.assertEqual(ring['source']['column'], 'Ring')
        self.assertEqual(ring['source']['book_label'], 'PRG:UE')
        self.assertEqual(ring['source']['sha256'], 'f1b89997882c9d2d1a9ac39342d61aa8383e4849823063bc769a9fb992f9777f')
        self.assertIsNone(select_exact(catalog, 'Ring of protection +2'))
        item = select_exact(catalog, 'Staff of illumination')
        self.assertEqual(item['name'], 'Staff of illumination')
        self.assertEqual(item['price_gp'], 51500)
        self.assertEqual(item['definition_url'], 'https://www.d20pfsrd.com/magic-items/staves/staff-of-illumination')
        self.assertEqual(item['source']['table_index'], 5)
        self.assertEqual(item['source']['row_index'], 1)
        self.assertEqual(item['source']['book_label'], 'PRG:UE')
        self.assertIsNone(select_exact(catalog, 'staff of illumination'))
        self.assertIsNone(select_exact(catalog, 'Staff of obstacles'))

    def test_mismatched_definition_heading_is_rejected(self):
        review = copy.deepcopy(self.review)
        review['entries'][0]['definition_heading'] = 'Staff of Fire'
        with self.assertRaisesRegex(ValueError, 'definition heading'):
            build_catalog(self.inventory, review)

    def test_placeholder_name_is_rejected(self):
        review = copy.deepcopy(self.review)
        inventory = copy.deepcopy(self.inventory)
        entry = review['entries'][0]
        page = next(p for p in inventory['pages'] if p['url'] == entry['page_url'])
        cell = page['tables'][entry['table_index']]['rows'][entry['row_index']]['cells'][1]
        entry['name'] = entry['definition_heading'] = 'Roll again'
        cell['text'] = cell['links'][0]['text'] = 'Roll again'
        with self.assertRaisesRegex(ValueError, 'placeholder'):
            build_catalog(inventory, review)

    def test_capture_mismatch_fails_closed(self):
        altered = copy.deepcopy(self.inventory)
        page = next(p for p in altered['pages'] if p['url'] == self.review['entries'][0]['page_url'])
        page['tables'][5]['rows'][1]['cells'][1]['links'][0]['href'] = 'https://example.invalid/'
        with self.assertRaises(ValueError):
            build_catalog(altered, self.review)

    def test_unknown_price_remains_unknown(self):
        altered = copy.deepcopy(self.inventory)
        review = copy.deepcopy(self.review)
        page = next(p for p in altered['pages'] if p['url'] == review['entries'][0]['page_url'])
        page['tables'][5]['rows'][1]['cells'][2]['text'] = '—'
        review['entries'][0]['price_text'] = '—'
        review['entries'][0]['price_gp'] = None
        self.assertIsNone(build_catalog(altered, review)[0]['price_gp'])

if __name__ == '__main__':
    unittest.main()
