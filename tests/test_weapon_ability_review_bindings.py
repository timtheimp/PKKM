"""Offline checks of independently observed weapon ability-table bindings; no web fetch."""
import hashlib
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()


class WeaponAbilityReviewBindings(unittest.TestCase):
    def test_observed_bindings_and_inventory_fingerprints(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        inv = json.loads(raw)
        review = json.loads((ROOT / 'references/magic-item-weapon-ability-bindings.json').read_text(encoding='utf-8'))
        self.assertEqual(hashlib.sha256(raw).hexdigest(), '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66')
        self.assertEqual(review['inventory_file_sha256'], hashlib.sha256(raw).hexdigest())
        self.assertEqual(review['inventory_page_index'], 12)
        page = inv['pages'][12]
        self.assertEqual(page['url'], review['source_url'])
        self.assertEqual(page['sha256'], review['inventory_page_response_sha256'])
        expected = [('+1 Weapon Special Abilities', 'table-plus1-weapon-abilities'), ('+2 Weapon Special Abilities', 'table-plus2-weapon-abilities'), ('+3 Weapon Special Abilities', 'table-plus3-weapon-abilities'), ('+4 or +5 Weapon Special Abilities', 'table-plus4-5-weapon-abilities'), ('+1 Ranged Weapon Special Abilities', 'table-plus1-ranged-weapon-abilities'), ('+2 Ranged Weapon Special Abilities', 'table-plus2-ranged-weapon-abilities'), ('+3 or +4 Ranged Weapon Special Abilities', 'table-plus3-4-ranged-weapon-abilities'), ('+1 Ammunition Special Abilities', 'table-plus1-ammunition-abilities'), ('+2 Ammunition Special Abilities', 'table-plus2-ammunition-abilities'), ('+4 Ammunition Special Abilities', 'table-plus4-ammunition-abilities')]
        self.assertEqual([(b['caption'], b['anchor_name']) for b in review['tables']], expected)
        self.assertEqual([b['inventory_table_index'] for b in review['tables']], list(range(9, 19)))
        for binding in review['tables']:
            i = binding['inventory_table_index']
            rows = page['tables'][i]['rows']
            self.assertEqual(binding['rendered_document_table_index'], i)
            self.assertEqual(binding['row_count'], len(rows))
            self.assertEqual(binding['row_text_sha256'], digest([[c['text'] for c in r['cells']] for r in rows]))
            self.assertEqual(binding['link_text_href_sha256'], digest([[[[l['text'], l['href']] for l in c['links']] for c in r['cells']] for r in rows]))
            counts = [0] * 101
            unrolled = []
            for row in rows[1:]:
                label = row['cells'][0]['text']
                m = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', label)
                if not m:
                    unrolled.append(label)
                    continue
                lo, hi = int(m[1]), int(m[2] or m[1])
                if not 1 <= lo <= hi <= 100:
                    unrolled.append(label)
                    continue
                for n in range(lo, hi + 1):
                    counts[n] += 1
            self.assertEqual([n for n in range(1, 101) if counts[n] == 0], list(range(67, 101)) if i == 18 else [])
            self.assertFalse(any(n > 1 for n in counts))
            self.assertEqual(unrolled, ['–'] if i in (9, 10) else (['67—00'] if i == 18 else []))


if __name__ == '__main__':
    unittest.main()
