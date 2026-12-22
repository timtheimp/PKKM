"""Compare nested metamagic rod d100 rows with the retained d20PFSRD capture."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class MetamagicRodCaptureTests(unittest.TestCase):
    def test_every_nested_roll_matches_literal_retained_capture(self):
        inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        asset = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))
        self.assertIn('metamagic_rod_tables', asset, 'nested metamagic rod tables are absent')
        pages = [p for p in inventory['pages'] if p['url'] == 'https://www.d20pfsrd.com/magic-items/rods/']
        self.assertEqual(len(pages), 1)
        for level in (1, 2, 3):
            with self.subTest(spell_level=level):
                heading = f'Table: Metamagic Rods (+{level} Spell Level)'
                tables = [t for t in pages[0]['tables'] if t['heading'] == heading and t['rows']
                          and [c['text'] for c in t['rows'][0]['cells']] == ['d%', 'Metamagic Rod Type', 'Source']]
                self.assertEqual(len(tables), 1)
                expected = {}
                for row in tables[0]['rows'][1:]:
                    cells = [c['text'] for c in row['cells']]
                    match = re.fullmatch(r'(\d+)(?:\s*[–-]\s*(\d+))?', cells[0])
                    self.assertIsNotNone(match, cells)
                    low, high = int(match[1]), int(match[2] or match[1])
                    for roll in range(low, high + 1):
                        self.assertNotIn(roll, expected)
                        expected[roll] = tuple(cells[1:3])
                self.assertEqual(set(expected), set(range(1, 101)))
                actual_rows = asset['metamagic_rod_tables'][f'+{level}']
                last = 0
                actual = {}
                for row in actual_rows:
                    self.assertEqual(row['low'], last + 1)
                    self.assertLessEqual(row['low'], row['high'])
                    self.assertLessEqual(row['high'], 100)
                    for roll in range(row['low'], row['high'] + 1):
                        actual[roll] = (row['name'], row['source'])
                    last = row['high']
                self.assertEqual(last, 100)
                self.assertEqual(actual, expected)


if __name__ == '__main__':
    unittest.main()
