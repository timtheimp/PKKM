"""Audit remaining uniquely identifiable rod/staff tiers against retained capture."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKIP = {('rods', 'lesser-medium'), ('rods', 'greater-major'), ('staves', 'lesser-major')}
SPECS = {
    ('rods', 'greater-medium'): ('https://www.d20pfsrd.com/magic-items/rods/', 'Greater Medium Rod'),
    ('rods', 'lesser-major'): ('https://www.d20pfsrd.com/magic-items/rods/', 'Lesser Major Rod'),
    ('staves', 'lesser-medium'): ('https://www.d20pfsrd.com/magic-items/staves/', 'Lesser Medium Staff'),
    ('staves', 'greater-medium'): ('https://www.d20pfsrd.com/magic-items/staves/', 'Greater Medium Staff'),
    ('staves', 'lesser-major'): ('https://www.d20pfsrd.com/magic-items/staves/', 'Lesser Major Staff'),
    ('staves', 'greater-major'): ('https://www.d20pfsrd.com/magic-items/staves/', 'Greater Major Staff'),
}
RANGE = re.compile(r'\s*(\d+)(?:\s*[–-]\s*(\d+))?\s*\Z')


def inventory_rows():
    inv = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
    tables = json.loads((ROOT / 'assets/magic-item-tables.json').read_text(encoding='utf-8'))['tables']
    findings = {}
    for (kind, tier), (url, column) in SPECS.items():
        pages = [p for p in inv['pages'] if p['url'].rstrip('/') == url.rstrip('/')]
        if len(pages) != 1:
            raise AssertionError(f'{url}: expected exactly one retained page, found {len(pages)}')
        selected = []
        for table in pages[0]['tables']:
            rows = table.get('rows', [])
            headers = [c['text'] for c in rows[0]['cells']] if rows else []
            if column in headers and headers == ['d%', column, 'Price (gp)', 'Source']:
                selected.append(table)
        if len(selected) != 1:
            raise AssertionError(f'{column}: expected one uniquely headed/headered capture, found {len(selected)}')
        expected, unsafe, unrolled = {}, [], []
        for row in selected[0]['rows'][1:]:
            cells = [c['text'] for c in row['cells']]
            m = RANGE.fullmatch(cells[0])
            if not m:
                if cells[0] in ('–', '—', '-'):
                    unrolled.append(tuple(cells))
                else:
                    unsafe.append(tuple(cells))
                continue
            lo, hi = int(m.group(1)), int(m.group(2) or m.group(1))
            for roll in range(lo, hi + 1):
                if roll in expected:
                    unsafe.append(('overlap', roll, expected[roll], tuple(cells[1:4])))
                expected[roll] = tuple(cells[1:4])
        actual = tables[kind][tier]
        actual_by_roll = {r: next(((e['name'], e['price_gp'], e['source']) for e in actual if r <= e['max_roll']), None) for r in range(1, 101)}
        mismatches = [(r, expected.get(r), actual_by_roll[r]) for r in range(1, 101) if expected.get(r) != actual_by_roll[r]]
        findings[(kind, tier)] = (expected, unsafe, mismatches, unrolled)
    return findings


class RemainingRodStaffCaptureTests(unittest.TestCase):
    def test_uniquely_identified_captured_tiers(self):
        findings = inventory_rows()
        for (kind, tier), (expected, unsafe, mismatches, unrolled) in findings.items():
            missing = sorted(set(range(1, 101)) - set(expected))
            print(f'AUDIT {kind}/{tier}: captured={len(expected)} rolls; gaps={missing}; unsafe={unsafe}; unrolled={unrolled}; mismatches={mismatches}', flush=True)
            with self.subTest(table=f'{kind}/{tier}'):
                self.assertFalse(missing, f'capture gaps: {missing}')
                self.assertFalse(unsafe, f'unrepresentable source rows: {unsafe}')
                self.assertFalse(mismatches, f'differs: {mismatches}')
                self.assertEqual(len(unrolled), 7 if (kind, tier) == ('rods', 'lesser-major') else 0)


if __name__ == '__main__':
    unittest.main(verbosity=2)
