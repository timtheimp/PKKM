"""Offline checks of a review-only live-observed Body binding manifest."""
import hashlib
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INVENTORY_HASH = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
EXPECTED = [
    ('lesser-minor', 9, 7, 'a5473d1990afa505f5520ea75baf8df0c4b3027195bde9e876b4e194738250e5', '67c0b3723c53e3eea7b577eff39756573f402cb89c503548c90c7d9d70742add'),
    ('greater-minor', 10, 7, '4d509483b0d4619a5f47a59c570c8e165b2cc8ecec63c7d1daf266eebccefa99', '66c448071b7ff2843263694413d3c569775a0b3ed8f4cca865c13ffbc112748b'),
    ('lesser-medium', 11, 8, '8d0faae640f955e2e76e48c691d89481e250e2b31891b60b9b0afc42ae06da24', '2c60f8d36be56fa798761aaf1aeefdc7587f597b707abb1eff05fd7e50dd89cc'),
    ('greater-medium', 12, 5, 'c92dc2d924526b79f63a6af2471c78e256eca2f97610d76fa1a6d8a41f9ee31e', '60407c8c0ccf22b5984d562c89b2bf354c60e1a5016bdd17660e27f7de6af67d'),
    ('lesser-major', 13, 4, 'dcccdaeacd490a9902120803e04e43802f8b390b8a4969856e63fcaf3d1e21b3', '90b179f00491cf81a0ad20dd3e69b7d2fafed2ad408b12db6390f58f27363193'),
    ('greater-major', 14, 10, 'aca70be4e05bd2d88dcdfc0e225bd00efcdb74950b5a1cfb7a43b6585ea9ab83', 'fb772c5118a13086aab25995b53d2346dc207942331885fc743fc0aa037c9e4a'),
]

def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()

class BodyBindings(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        cls.inventory = json.loads(raw)
        cls.inventory_hash = hashlib.sha256(raw).hexdigest()
        cls.page = cls.inventory['pages'][7]
        cls.manifest = json.loads((ROOT / 'references/magic-item-wondrous-body-bindings.json').read_text(encoding='utf-8'))

    def test_provenance_and_independently_observed_table_bindings(self):
        m = self.manifest
        self.assertEqual(self.inventory_hash, INVENTORY_HASH)
        self.assertEqual(m['inventory_file_sha256'], INVENTORY_HASH)
        self.assertEqual(m['inventory_captured_at_utc'], self.inventory['captured_at_utc'])
        self.assertEqual(m['inventory_page_index'], 7)
        self.assertEqual(m['source_url'], self.page['url'])
        self.assertEqual(m['inventory_page_response_sha256'], self.page['sha256'])
        self.assertEqual(len(m['tables']), 6)
        for binding, (tier, index, count, row_hash, link_hash) in zip(m['tables'], EXPECTED):
            with self.subTest(tier=tier):
                self.assertEqual(binding, {'tier': tier, 'inventory_table_index': index, 'rendered_document_table_index': index, 'caption': tier.replace('-', ' ').title() + ' Body', 'anchor_name': 'table-body-slot-' + tier, 'row_count': count, 'row_text_sha256': row_hash, 'cell_links_sha256': link_hash})
                table = self.page['tables'][index]
                self.assertEqual(table['heading'], 'Table: Body Slot Wondrous Items')
                rows = table['rows']
                self.assertEqual(len(rows), count)
                self.assertEqual(digest([[c['text'] for c in r['cells']] for r in rows]), row_hash)
                self.assertEqual(digest([[[[l['text'], l['href']] for l in c['links']] for c in r['cells']] for r in rows]), link_hash)

    def test_navigation_and_type_links_are_literal_not_probabilities(self):
        nav = [c for r in self.page['tables'][0]['rows'] for c in r['cells'] if c['text'].startswith('Body Slot Items ')]
        self.assertEqual(len(nav), 1)
        links = nav[0]['links']
        self.assertEqual([(x['text'], x['href'], x['status']) for x in links], [('Body Slot Items', '#table-body-slot-wondrous-items', 'verified_fragment')] + [(tier.replace('-', ' ').title(), '#table-body-slot-' + tier, 'verified_fragment') for tier, *_ in EXPECTED])
        cells = self.page['tables'][2]['rows'][2]['cells']
        self.assertEqual([c['text'] for c in cells], ['07–12', 'Body'])
        self.assertEqual(cells[1]['links'][0]['href'], '#table-body-slot-wondrous-items')
        self.assertEqual(cells[1]['links'][0]['status'], 'verified_fragment')

    def test_all_d100_values_are_covered_once(self):
        for tier, index, *_ in EXPECTED:
            with self.subTest(tier=tier):
                rows = self.page['tables'][index]['rows']
                self.assertEqual([c['text'] for c in rows[0]['cells']], ['d%', 'Item', 'Price'])
                counts = [0] * 101
                for row in rows[1:]:
                    match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', row['cells'][0]['text'])
                    self.assertIsNotNone(match)
                    lo, hi = int(match[1]), int(match[2] or match[1])
                    self.assertTrue(1 <= lo <= hi <= 100)
                    for roll in range(lo, hi + 1):
                        counts[roll] += 1
                self.assertEqual(counts[1:], [1] * 100)

if __name__ == '__main__':
    unittest.main()
