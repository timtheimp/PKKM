"""Review-only manual table bindings; the type-table fragments remain broken."""
import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TIERS = ('lesser-minor', 'greater-minor', 'lesser-medium', 'greater-medium', 'lesser-major', 'greater-major')

def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode()).hexdigest()

class ManualBindings(unittest.TestCase):
    def test_bindings_and_literal_broken_routes(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        inventory = json.loads(raw)
        page = inventory['pages'][7]
        for slot, start, label, broken in [('hand', 33, 'Hands', '#table-hands-slot-wondrous-items'), ('wrists', 63, 'Wrists', '#table-wrist-slot-wondrous-items')]:
            with self.subTest(slot=slot):
                m = json.loads((ROOT / f'references/magic-item-wondrous-{slot}-bindings.json').read_text(encoding='utf-8'))
                self.assertEqual(m['inventory_file_sha256'], hashlib.sha256(raw).hexdigest())
                self.assertEqual(m['inventory_page_response_sha256'], page['sha256'])
                self.assertEqual(m['inventory_captured_at_utc'], inventory['captured_at_utc'])
                self.assertEqual(m['source_url'], page['url'])
                self.assertEqual(m['inventory_page_index'], 7)
                self.assertEqual(m['type_route_href'], broken)
                self.assertEqual(m['type_route_status'], 'broken_fragment')
                self.assertEqual(m['selection'], 'GM-selected manual reference; not a type-table route')
                type_links = [link for row in page['tables'][2]['rows'] for cell in row['cells'] for link in cell['links'] if link['text'] == label]
                self.assertEqual([(x['href'], x['status']) for x in type_links], [(broken, 'broken_fragment')])
                self.assertNotIn(broken[1:], page['anchors'])
                self.assertEqual(len(m['bindings']), 6)
                for tier, index, b in zip(TIERS, range(start, start+6), m['bindings']):
                    name = f'table-{slot}-slot-{tier}'
                    self.assertEqual((b['tier'], b['inventory_table_index'], b['rendered_document_table_index']), (tier, index, index))
                    self.assertEqual(b['caption'], tier.replace('-', ' ').title() + ' ' + slot.title())
                    self.assertEqual((b['anchor_name'], b['navigation_href'], b['navigation_text']), (name, '#'+name, tier.replace('-', ' ').title()))
                    self.assertEqual(b['anchor_adjacency'], 'named anchor in paragraph immediately before table')
                    self.assertIn(name, page['anchors'])
                    nav = [a for row in page['tables'][0]['rows'] for cell in row['cells'] for a in cell['links'] if a['href'] == '#'+name]
                    self.assertEqual([(a['text'], a['status']) for a in nav], [(b['navigation_text'], 'verified_fragment')])
                    rows = page['tables'][index]['rows']
                    self.assertEqual(b['row_count'], len(rows))
                    self.assertEqual(b['row_text_sha256'], digest([[c['text'] for c in r['cells']] for r in rows]))
                    self.assertEqual(b['cell_links_sha256'], digest([[[[a['text'], a['href']] for a in c['links']] for c in r['cells']] for r in rows]))

if __name__ == '__main__':
    unittest.main()
