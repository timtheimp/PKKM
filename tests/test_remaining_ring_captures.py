"""Audit the five remaining ring tables against the retained ring capture."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
URL = 'https://www.d20pfsrd.com/magic-items/rings/'
TIERS = ('greater-minor', 'lesser-medium', 'greater-medium', 'lesser-major', 'greater-major')
HEADERS = ['d%', 'Ring', 'Price (gp)', 'Source']


def parse_range(text):
    match = re.fullmatch(r'(\d+)(?:\s*[–—-]\s*(\d+))?', text)
    return (int(match.group(1)), int(match.group(2) or match.group(1))) if match else None


def audit_table(table, actual):
    wanted = {}
    unrepresented = []
    issues = []
    previous_high = 0
    for row in table['rows'][1:]:
        cells = [cell['text'] for cell in row['cells']]
        interval = parse_range(cells[0])
        if interval is None:
            unrepresented.append(tuple(cells))
            continue
        low, high = interval
        if low <= previous_high:
            issues.append(f'overlap/decreasing at {cells[0]} after {previous_high}')
        elif low > previous_high + 1:
            issues.append(f'gap {previous_high + 1}-{low - 1}')
        previous_high = max(previous_high, high)
        for roll in range(low, high + 1):
            if roll in wanted:
                issues.append(f'overlap at roll {roll}')
            wanted[roll] = tuple(cells[1:4])
    gaps = sorted(set(range(1, 101)) - wanted.keys())
    for roll in range(1, 101):
        entry = next((r for r in actual if roll <= r['max_roll']), None)
        observed = None if entry is None else (entry['name'], entry['price_gp'], entry['source'])
        if observed != wanted.get(roll):
            issues.append(f'roll {roll}: source={wanted.get(roll)!r}, data={observed!r}')
    return wanted, gaps, unrepresented, issues


class RemainingRingCaptureTests(unittest.TestCase):
    def test_five_remaining_tables_match_every_d100_outcome(self):
        inventory = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        pages = [p for p in inventory['pages'] if p['url'] == URL]
        self.assertEqual(len(pages), 1)
        candidates = [t for t in pages[0]['tables'] if t['heading'] == 'Rings' and t['rows']
                      and [c['text'] for c in t['rows'][0]['cells']] == HEADERS]
        self.assertEqual(len(candidates), 6)
        # The retained Rings-page navigation row names all six tiers in tier order;
        # the first matching data table is lesser-minor (covered separately).
        data = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))
        results = []
        for tier, table in zip(TIERS, candidates[1:]):
            source, gaps, unrepresented, issues = audit_table(table, data['tables']['rings'][tier])
            results.append((tier, len(table['rows']) - 1, len(source), gaps, unrepresented, issues))
        for result in results:
            tier, rows, represented, gaps, unrepresented, issues = result
            print(f'{tier}: captured_rows={rows}, represented_rolls={represented}, gaps={gaps}, '
                  f'unrepresentable={unrepresented}, issues={issues}')
            self.assertEqual(len(unrepresented), {'greater-minor': 1, 'lesser-medium': 2}.get(tier, 0))
            self.assertTrue(all(row[0] in ('–', '—', '-') for row in unrepresented))
            self.assertFalse(gaps)
        self.assertTrue(all(not r[-1] for r in results), '\n'.join(f'{r[0]}: {r[-1]}' for r in results))


if __name__ == '__main__':
    unittest.main()
