"""Compare the lesser-major staff reference to the captured d20PFSRD rows."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class LesserMajorStaffCaptureTests(unittest.TestCase):
    def test_every_roll_and_row_matches_the_captured_table(self):
        capture = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        pages = [page for page in capture['pages'] if page['url'].rstrip('/') == 'https://www.d20pfsrd.com/magic-items/staves']
        self.assertEqual(len(pages), 1)
        tables = [table for table in pages[0]['tables'] if table['rows'] and any(
            cell['text'] == 'Lesser Major Staff' for cell in table['rows'][0]['cells'])]
        self.assertEqual(len(tables), 1)
        expected = {}
        for row in tables[0]['rows'][1:]:
            cells = [cell['text'] for cell in row['cells']]
            match = re.fullmatch(r'(\d+)\s*[–-]\s*(\d+)', cells[0])
            self.assertIsNotNone(match, cells)
            low, high = map(int, match.groups())
            for roll in range(low, high + 1):
                self.assertNotIn(roll, expected)
                expected[roll] = tuple(cells[1:4])
        self.assertEqual(set(expected), set(range(1, 101)))
        tables_json = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))
        rows = tables_json['tables']['staves']['lesser-major']
        for roll in range(1, 101):
            actual = next((row for row in rows if roll <= row['max_roll']), None)
            self.assertIsNotNone(actual, f'roll {roll} missing')
            self.assertEqual((actual['name'], actual['price_gp'], actual['source']), expected[roll], f'roll {roll}')


if __name__ == '__main__':
    unittest.main()
