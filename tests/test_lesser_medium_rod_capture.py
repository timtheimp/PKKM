"""Compare lesser-medium rod lookups with the retained d20PFSRD capture."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LesserMediumRodCaptureTests(unittest.TestCase):
    def test_every_roll_matches_retained_capture(self):
        inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        pages = [page for page in inventory['pages'] if page['url'] == 'https://www.d20pfsrd.com/magic-items/rods/']
        self.assertEqual(len(pages), 1)
        headers = ['d%', 'Lesser Medium Rod', 'Price (gp)', 'Source']
        tables = [table for table in pages[0]['tables'] if table['heading'] == 'Table: Lesser Medium Rods'
                  and table['rows'] and [cell['text'] for cell in table['rows'][0]['cells']] == headers]
        self.assertEqual(len(tables), 1)
        expected = {}
        for row in tables[0]['rows'][1:]:
            cells = [cell['text'] for cell in row['cells']]
            if cells[0] == '–':
                continue  # Source lists these entries without a random roll range.
            match = re.fullmatch(r'(\d+)(?:\s*[–-]\s*(\d+))?', cells[0])
            self.assertIsNotNone(match, cells)
            low = int(match.group(1))
            high = int(match.group(2) or low)
            for roll in range(low, high + 1):
                self.assertNotIn(roll, expected)
                expected[roll] = tuple(cells[1:4])
        self.assertEqual(set(expected), set(range(1, 101)))
        tables_json = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))
        entries = tables_json['tables']['rods']['lesser-medium']
        for roll in range(1, 101):
            actual = next((entry for entry in entries if roll <= entry['max_roll']), None)
            self.assertIsNotNone(actual, f'roll {roll} missing')
            self.assertEqual((actual['name'], actual['price_gp'], actual['source']), expected[roll], f'roll {roll}')


if __name__ == '__main__':
    unittest.main()
