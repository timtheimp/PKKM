"""Independently compare C++ and Python results with captured literal rows."""
import json
import re
import subprocess
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_slotless_reference as source

def main(executable):
    actual = [json.loads(line) for line in subprocess.run([executable], check=True, capture_output=True, text=True, encoding='utf-8').stdout.splitlines()]
    inv = json.loads((ROOT / 'references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
    page = next(p for p in inv['pages'] if p['url'] == source.SOURCE)
    manifest = json.loads((ROOT / 'references/magic-item-wondrous-slotless-bindings.json').read_text(encoding='utf-8'))
    expected = []
    for b in manifest['tables']:
        rows = page['tables'][b['inventory_table_index']]['rows'][1:]
        for roll in range(1,101):
            matches = []
            for row in rows:
                parts = re.split('[–—-]', row['cells'][0]['text'])
                lo, hi = int(parts[0]), int(parts[-1])
                if lo <= roll <= hi: matches.append(row)
            want = {'selection':'caller_selected', 'tier':b['tier'], 'roll':roll, 'table_index':b['inventory_table_index'], 'caption':b['caption'], 'anchor':b['anchor_name'], 'group_anchor':manifest['group_anchor'], 'source_url':manifest['source_url'], 'source_response_sha256':manifest['inventory_page_response_sha256'], 'inventory_sha256':manifest['inventory_file_sha256'], 'cell_matrix_sha256':b['row_text_sha256'], 'cell_links_sha256':b['cell_links_sha256'], 'status':'captured_row' if len(matches)==1 else 'pending_source_gap', 'row':matches[0] if len(matches)==1 else None}
            py = source.lookup(b['tier'],roll)
            if py != want: raise AssertionError(f'Python differs at {b["tier"]} {roll}')
            expected.append(want)
    if len(actual) != 600 or len(expected) != 600: raise AssertionError(f'wrong counts: {len(actual)} {len(expected)}')
    for i, (got, want) in enumerate(zip(actual, expected)):
        if got != want: raise AssertionError(f'C++ differs at {i}: {got!r} != {want!r}')
    print('600 Python and C++ outcomes match independent inventory row oracle')
if __name__ == '__main__': main(sys.argv[1])
