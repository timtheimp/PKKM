"""Offline caller-selected lookup of the captured wondrous item type table.

This is a reference only: it does not route, roll, choose tiers, price, or alter stock.
"""
import argparse
import copy
import hashlib
import json
from functools import lru_cache
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256 = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256 = '1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
TABLE_SHA256 = 'dd0ee14c670734de2c3e3082f9338b09cfb9a9422bd1facbdc2edde3e6caef89'

@lru_cache(maxsize=1)
def _capture():
    raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
    if hashlib.sha256(raw).hexdigest() != INVENTORY_SHA256:
        raise ValueError('wondrous inventory fingerprint mismatch')
    inventory = json.loads(raw)
    pages = [page for page in inventory['pages'] if page['url'] == SOURCE]
    if len(pages) != 1 or pages[0]['sha256'] != RESPONSE_SHA256:
        raise ValueError('wondrous source provenance mismatch')
    page = pages[0]
    matches = [i for i, table in enumerate(page['tables']) if table['heading'] == 'Table: Wondrous Item Types']
    if matches != [2]:
        raise ValueError('wondrous table binding mismatch')
    table = page['tables'][2]
    encoded = json.dumps(table, ensure_ascii=False, separators=(',', ':')).encode('utf-8')
    if hashlib.sha256(encoded).hexdigest() != TABLE_SHA256:
        raise ValueError('wondrous table fingerprint mismatch')
    return table

def lookup(roll):
    if type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('roll must be an integer from 1 to 100')
    matches = []
    for row in _capture()['rows'][1:]:
        label = row['cells'][0]['text']
        match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', label)
        if not match:
            raise ValueError('unrecognized wondrous roll range')
        lo, hi = int(match[1]), int(match[2] or match[1])
        if not 1 <= lo <= hi <= 100:
            raise ValueError('invalid wondrous roll range')
        if lo <= roll <= hi:
            matches.append(row)
    if len(matches) != 1:
        raise ValueError('wondrous roll has missing or overlapping rows')
    return {'selection': 'caller_selected', 'roll': roll, 'status': 'captured_row',
            'table_index': 2, 'table_heading': 'Table: Wondrous Item Types',
            'source_url': SOURCE, 'source_response_sha256': RESPONSE_SHA256,
            'inventory_sha256': INVENTORY_SHA256, 'table_sha256': TABLE_SHA256,
            'row': copy.deepcopy(matches[0])}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('roll', type=int, help='caller-supplied d100 result')
    args = parser.parse_args()
    try:
        # JSON escapes preserve Unicode values across legacy Windows pipe encodings.
        print(json.dumps(lookup(args.roll), ensure_ascii=True, indent=2))
    except ValueError as exc:
        parser.error(str(exc))

if __name__ == '__main__':
    main()
