import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LesserMinorWeaponBindingsTests(unittest.TestCase):
    def test_captured_fingerprints_and_literal_evidence(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        inventory = json.loads(raw)
        review = json.loads((ROOT / 'references/magic-item-lesser-minor-weapon-bindings.json').read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(raw).hexdigest(), review['inventory_file_sha256'])
        page = inventory['pages'][review['inventory_page_index']]
        self.assertEqual(page['url'], review['source_url'])
        self.assertEqual(page['sha256'], review['inventory_page_response_sha256'])
        self.assertEqual([b['inventory_table_index'] for b in review['bindings']], [3, 19])
        for index, binding in enumerate(review['bindings']):
            rows = page['tables'][binding['inventory_table_index']]['rows']
            values = [[cell['text'] for cell in row['cells']] for row in rows]
            digest = hashlib.sha256(json.dumps(values, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
            self.assertEqual(len(rows), binding['row_count'])
            self.assertEqual(digest, binding['row_text_sha256'])
            links = [[[[link['text'], link['href']] for link in cell['links']] for cell in row['cells']] for row in rows]
            link_digest = hashlib.sha256(json.dumps(links, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
            self.assertEqual(link_digest, review['link_text_href_sha256'][index])
        parent = page['tables'][3]['rows']
        self.assertEqual(parent[2]['cells'][1]['links'][0]['href'], review['parent_specific_href'])
        self.assertEqual(review['parent_specific_href'], '#' + review['bindings'][1]['anchor_name'])
        rows = page['tables'][19]['rows']
        self.assertEqual([c['text'] for c in rows[4]['cells']], ['–', 'Mephit-head arrow', '200 gp', 'PRG:PA'])
        self.assertEqual(rows[4]['cells'][1]['links'], [])
        self.assertEqual(rows[10]['cells'][1]['links'][0]['href'], rows[11]['cells'][1]['links'][0]['href'])


if __name__ == '__main__':
    unittest.main()
