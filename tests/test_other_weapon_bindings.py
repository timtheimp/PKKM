"""Offline verification of the live-observed review bindings, not live re-fetching."""
import hashlib
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LINK_HASHES = {
    4: '2daccdeda620fd2735bf2a6c168b4e5f7b06bcf30502f23eee9e3a18ed6d11de',
    5: 'd17a3abe8a9ca67a2107ce96b03f8b8a55fdcfe3dbff7e43f2e461d240d0f48d',
    6: 'ea0a056d07cadd3eeba69c83026c54d29454e1fa1cbcdaf7b8ed97a0c86ec27f',
    7: 'b8b7da055c7e2a20e64471590ed74ded184831b7a3c7488b384de527759ee4dd',
    8: '86f0c4065b67dda0cd9a872a9180912135a9fff1860053f0fd04ccb6aa030ff3',
    20: '15fd6728c20a15041ab397665697fe73f0e5b8624f54b63e4264691bda9af045',
    21: '81f060093f91000834c99d2aec6b41df46896dbdca39e02945cd86447dcb86cd',
    22: '6f19e629b7f267b26d4cb84cf372dd1ffcbdbf3361d4315aef79e24e673d0519',
    23: 'cfe493466d65ceab45445a8435b651d8a5254b7b5a2259e1636aba7daa5d3b99',
    24: '5ae1f0c550dbe158b21bc8ff752902c788625723c1a0a6c1eb076c01b66aef07',
}


def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()


class OtherWeaponBindings(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        cls.inventory = json.loads(raw)
        cls.review = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        cls.raw_hash = hashlib.sha256(raw).hexdigest()
        cls.page = cls.inventory['pages'][12]

    def test_identity_and_bindings(self):
        self.assertEqual(self.raw_hash, '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66')
        self.assertEqual(self.review['inventory_file_sha256'], self.raw_hash)
        self.assertEqual(self.review['inventory_page_index'], 12)
        self.assertEqual(self.page['url'], self.review['source_url'])
        self.assertEqual(self.page['sha256'], self.review['inventory_page_response_sha256'])
        self.assertEqual(self.inventory['captured_at_utc'], self.review['inventory_captured_at_utc'])
        pairs = self.review['pairs']
        expected = [('greater minor', 4, 20), ('lesser medium', 5, 21), ('greater medium', 6, 22), ('lesser major', 7, 23), ('greater major', 8, 24)]
        self.assertEqual([(p['tier'], p['parent']['inventory_table_index'], p['specific']['inventory_table_index']) for p in pairs], expected)
        for p in pairs:
            tier = p['tier'].title()
            parent, specific = p['parent'], p['specific']
            self.assertEqual(parent['caption'], tier + ' Magic Weapons')
            self.assertEqual(specific['caption'], tier + ' Specific Magic Weapons')
            self.assertEqual(specific['anchor_name'], 'table-' + p['tier'].replace(' ', '-') + '-specific-weapons')
            self.assertEqual(p['parent_specific_href'], '#' + specific['anchor_name'])
            for binding in (parent, specific):
                idx = binding['inventory_table_index']
                self.assertEqual(binding['rendered_document_table_index'], idx)
                rows = self.page['tables'][idx]['rows']
                self.assertEqual(len(rows), binding['row_count'])
                self.assertEqual(digest([[c['text'] for c in r['cells']] for r in rows]), binding['row_text_sha256'])
                links = [[[[l['text'], l['href']] for l in c['links']] for c in r['cells']] for r in rows]
                self.assertEqual(digest(links), LINK_HASHES[idx])
            last = self.page['tables'][parent['inventory_table_index']]['rows'][-1]['cells']
            self.assertEqual(last[0]['text'], '81—100')
            self.assertEqual(last[1]['links'][0]['href'], p['parent_specific_href'])

    def test_all_rolls_and_unrolled_rows(self):
        for idx in LINK_HASHES:
            rows = self.page['tables'][idx]['rows'][1:]
            coverage = [0] * 101
            unrolled = []
            for row in rows:
                cells = row['cells']
                label = cells[0]['text']
                if label == '–':
                    unrolled.append([c['text'] for c in cells])
                    self.assertEqual(cells[1]['links'], [])
                    continue
                match = re.fullmatch(r'(\d+)—(\d+)', label)
                self.assertIsNotNone(match, (idx, label))
                lo, hi = map(int, match.groups())
                self.assertTrue(1 <= lo <= hi <= 100)
                for n in range(lo, hi + 1):
                    coverage[n] += 1
            self.assertEqual([n for n in range(1, 101) if coverage[n] == 0], list(range(40, 45)) if idx == 21 else [])
            self.assertFalse(any(n > 1 for n in coverage))
            expected = [['–', 'Shard of Cocytus', '16,302 gp', 'PRG:PA'], ['–', 'Erratic blade', '22,315 gp', 'PRG:PA']] if idx == 22 else []
            self.assertEqual(unrolled, expected)


if __name__ == '__main__':
    unittest.main()
