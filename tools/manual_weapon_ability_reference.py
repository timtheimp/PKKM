"""Offline, GM-selected reference to captured weapon ability table rows.

This does not choose a category, interpret links, repair ranges, or resolve stock.
"""
import argparse
import copy
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]

def _digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()

@lru_cache(maxsize=1)
def _capture():
    raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
    review = json.loads((ROOT / 'references/magic-item-weapon-ability-bindings.json').read_text(encoding='utf-8'))
    if hashlib.sha256(raw).hexdigest() != review['inventory_file_sha256']:
        raise ValueError('weapon ability inventory fingerprint mismatch')
    page = json.loads(raw)['pages'][review['inventory_page_index']]
    if page['url'] != review['source_url'] or page['sha256'] != review['inventory_page_response_sha256']:
        raise ValueError('weapon ability source provenance mismatch')
    bindings = {b['inventory_table_index']: b for b in review['tables']}
    if set(bindings) != set(range(9, 19)):
        raise ValueError('weapon ability bindings incomplete')
    for i, b in bindings.items():
        rows = page['tables'][i]['rows']
        if len(rows) != b['row_count'] or _digest([[c['text'] for c in r['cells']] for r in rows]) != b['row_text_sha256'] or _digest([[[[l['text'], l['href']] for l in c['links']] for c in r['cells']] for r in rows]) != b['link_text_href_sha256']:
            raise ValueError('weapon ability table fingerprint mismatch')
    return page, bindings

def lookup(table_index, roll):
    """Look up a d100 in a table explicitly selected as GM interpretation."""
    if type(table_index) is not int or table_index not in range(9, 19) or type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('table index must be 9-18 and roll must be 1-100')
    page, bindings = _capture()
    binding = bindings[table_index]
    matches = []
    for row in page['tables'][table_index]['rows'][1:]:
        label = row['cells'][0]['text']
        match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', label)
        if match:
            lo, hi = int(match[1]), int(match[2] or match[1])
            if 1 <= lo <= hi <= 100 and lo <= roll <= hi:
                matches.append(row)
    if len(matches) > 1:
        raise ValueError('overlapping captured weapon ability ranges')
    return {'selection': 'gm_interpretation', 'table_index': table_index, 'roll': roll,
            'status': 'captured_row' if matches else 'captured_source_gap',
            'row': copy.deepcopy(matches[0]) if matches else None, 'binding': copy.deepcopy(binding),
            'source_url': page['url'], 'source_response_sha256': page['sha256']}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('table_index', type=int, help='GM-interpreted captured table index 9-18')
    parser.add_argument('roll', type=int, help='caller-supplied d100 result')
    args = parser.parse_args()
    try:
        print(json.dumps(lookup(args.table_index, args.roll), ensure_ascii=False, indent=2))
    except ValueError as exc:
        parser.error(str(exc))

if __name__ == '__main__':
    main()
