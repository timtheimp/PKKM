"""Compare the conditional potion reference with the retained table capture."""
import copy
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
URL = 'https://www.d20pfsrd.com/magic-items/potions/'
HEADING = 'Table: Specific Potions and Oils'


def capture_rows():
    inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
    pages = [p for p in inventory['pages'] if p['url'] == URL]
    if len(pages) != 1:
        raise ValueError('capture page is not unique')
    tables = [t for t in pages[0]['tables'] if t.get('heading') == HEADING and t.get('rows')
              and [c['text'] for c in t['rows'][0]['cells']] ==
              ['Minor', 'Medium', 'Major', 'Potion or Oil', 'Market Price']]
    if len(tables) != 1:
        raise ValueError('capture table is not unique')
    return [[c['text'] for c in row['cells']] for row in tables[0]['rows'][1:]]


def compare_reference(reference, rows):
    if reference.get('source_url') != URL or reference.get('table_heading') != HEADING:
        raise ValueError('wrong table provenance')
    if reference.get('reference_status') != 'conditional_reference_not_generator_routing' or reference.get('source_labels_present') is not False:
        raise ValueError('incorrect reference status or source labels')
    tiers = reference['tiers']
    if len(tiers) != 3 or {t['tier'] for t in tiers} != {'Minor', 'Medium', 'Major'}:
        raise ValueError('missing or duplicate tiers')
    for index, label in enumerate(('Minor', 'Medium', 'Major')):
        expected = []
        for row in rows:
            if len(row) != 5:
                raise ValueError('incorrect captured row width')
            value = row[index].strip()
            if value in ('—', '–', '-'):
                continue
            match = re.fullmatch(r'(\d+)(?:[–—-](\d+))?', value)
            if not match:
                raise ValueError('unsupported captured range')
            expected.append({'first_roll': int(match[1]), 'last_roll': int(match[2] or match[1]),
                             'name': row[3], 'market_price': row[4]})
        actual = next(t['entries'] for t in tiers if t['tier'] == label)
        if actual != expected:
            raise ValueError(f'{label} differs from retained rows')
        previous = 0
        for item in actual:
            if item['first_roll'] != previous + 1 or item['last_roll'] < item['first_roll'] or item['last_roll'] > 100:
                raise ValueError(f'{label} is not a contiguous d100 table')
            previous = item['last_roll']
        if previous != 100:
            raise ValueError(f'{label} is incomplete')


class SpecificPotionsCaptureTests(unittest.TestCase):
    def test_literal_captured_rows_and_every_roll(self):
        rows = capture_rows()
        self.assertEqual(len(rows), 85)
        reference = json.loads((ROOT / 'assets/specific-potions-reference.json').read_text(encoding='utf-8'))
        compare_reference(reference, rows)

    def test_oracle_rejects_mutated_price_name_and_boundary(self):
        rows = capture_rows()
        reference = json.loads((ROOT / 'assets/specific-potions-reference.json').read_text(encoding='utf-8'))
        for field, value in (('market_price', '0 gp'), ('name', 'altered'), ('last_roll', 9)):
            with self.subTest(field=field):
                altered = copy.deepcopy(reference)
                altered['tiers'][0]['entries'][0][field] = value
                with self.assertRaises(ValueError):
                    compare_reference(altered, rows)


if __name__ == '__main__':
    unittest.main()
