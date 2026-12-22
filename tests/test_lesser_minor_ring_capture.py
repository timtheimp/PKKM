"""Compare lesser-minor ring lookups with uniquely selected retained capture."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LesserMinorRingCaptureTests(unittest.TestCase):
    def test_every_roll_matches_retained_capture(self):
        inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        pages = [page for page in inventory['pages'] if page['url'] == 'https://www.d20pfsrd.com/magic-items/rings/']
        self.assertEqual(len(pages), 1)
        tables = [table for table in pages[0]['tables'] if table['heading'] == 'Rings'
                  and table['rows'] and [cell['text'] for cell in table['rows'][0]['cells']]
                  == ['d%', 'Ring', 'Price (gp)', 'Source']]
        self.assertEqual(len(tables), 6)
        # The retained page presents tables in lesser-minor through greater-major order.
        expected = {}
        for row in tables[0]['rows'][1:]:
            cells = [cell['text'] for cell in row['cells']]
            if cells[0] == '–':
                continue
            match = re.fullmatch(r'(\d+)(?:\s*[–-]\s*(\d+))?', cells[0])
            self.assertIsNotNone(match, cells)
            low, high = int(match.group(1)), int(match.group(2) or match.group(1))
            for roll in range(low, high + 1):
                self.assertNotIn(roll, expected)
                expected[roll] = tuple(cells[1:4])
        self.assertEqual(set(expected), set(range(1, 101)))
        data = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))
        for roll in range(1, 101):
            entry = next((row for row in data['tables']['rings']['lesser-minor'] if roll <= row['max_roll']), None)
            self.assertIsNotNone(entry, f'roll {roll} missing')
            self.assertEqual((entry['name'], entry['price_gp'], entry['source']), expected[roll], f'roll {roll}')


if __name__ == '__main__':
    unittest.main()
