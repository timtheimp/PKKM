import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TIERS = ('lesser-minor', 'greater-minor', 'lesser-medium', 'greater-medium', 'lesser-major', 'greater-major')


def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()


class WondrousBindingsTests(unittest.TestCase):
    def test_bindings_match_recorded_inventory(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        inventory = json.loads(raw)
        page = inventory['pages'][7]
        for slot, expected_indices in (('neck', dict(zip(TIERS, range(51, 57)))), ('shoulders', dict(zip(TIERS, range(57, 63))))):
            with self.subTest(slot=slot):
                manifest = json.loads((ROOT / f'references/magic-item-wondrous-{slot}-bindings.json').read_text(encoding='utf-8'))
                self.assertEqual(manifest['inventory_file_sha256'], hashlib.sha256(raw).hexdigest())
                self.assertEqual(manifest['inventory_captured_at_utc'], inventory['captured_at_utc'])
                self.assertEqual(manifest['inventory_page_index'], 7)
                self.assertEqual(manifest['source_url'], page['url'])
                self.assertEqual(manifest['inventory_page_response_sha256'], page['sha256'])
                bindings = manifest['bindings']
                self.assertEqual({b['tier'] for b in bindings}, set(TIERS))
                self.assertEqual(len(bindings), 6)
                self.assertEqual({b['tier']: b['inventory_table_index'] for b in bindings}, expected_indices)
                for b in bindings:
                    tier = b['tier']
                    self.assertEqual(b['anchor_name'], f'table-{slot}-slot-{tier}')
                    self.assertEqual(b['navigation_href'], '#' + b['anchor_name'])
                    self.assertEqual(b['navigation_text'], tier.replace('-', ' ').title())
                    self.assertEqual(b['caption'], tier.replace('-', ' ').title() + ' ' + slot.title())
                    self.assertEqual(b['anchor_adjacency'], 'named anchor in paragraph immediately before table')
                    table = page['tables'][b['inventory_table_index']]
                    self.assertEqual(table['heading'], f'Table: {slot.title()} Slot Wondrous Items')
                    rows = table['rows']
                    self.assertEqual(b['row_count'], len(rows))
                    self.assertEqual(b['row_text_sha256'], digest([[c['text'] for c in r['cells']] for r in rows]))
                    self.assertEqual(b['cell_links_sha256'], digest([[[[a['text'], a['href']] for a in c['links']] for c in r['cells']] for r in rows]))


if __name__ == '__main__':
    unittest.main()
