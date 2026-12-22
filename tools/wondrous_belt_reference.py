"""Offline, caller-selected reference to six independently bound belt tables.

No route from a parent roll, random choice, stock mutation or source equivalence is implied.
"""
import argparse
import copy
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256 = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256 = '1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS = {
    'lesser-minor': (3, 'Lesser Minor Belt', '315798a34db168cb8911aa7fce4f9631833cdb46f077299d883d0cd4326c4ac4'),
    'greater-minor': (4, 'Greater Minor Belt', 'c0342dcee7b955857b7ea01738c8069310d7f025b08397f418028e3b1cd96010'),
    'lesser-medium': (5, 'Lesser Medium Belt', 'e3f31c84f00179c2abb484c4f2382a7cf1ee44605b8cc0e7759ce417fffa61fe'),
    'greater-medium': (6, 'Greater Medium Belt Item', '7e483ee10199d875badd793f33c220f6d1b49a4c90080d65174c1c2e25676f61'),
    'lesser-major': (7, 'Lesser Major Belt', 'b57409b6f7a606c60813b4ffbb157bcec86f31b3dda8f993270f90967b856799'),
    'greater-major': (8, 'Greater Major Belt', '1706def446850d41abc7e28fa9624b5d5db6c85e3c53102194a0b46b833338e3'),
}

def validate_capture(raw):
    if hashlib.sha256(raw).hexdigest() != INVENTORY_SHA256:
        raise ValueError('inventory fingerprint mismatch')
    inventory = json.loads(raw)
    pages = [p for p in inventory['pages'] if p['url'] == SOURCE]
    if len(pages) != 1 or pages[0]['sha256'] != RESPONSE_SHA256:
        raise ValueError('source provenance mismatch')
    page = pages[0]
    tables = {}
    for variant, (index, caption, expected) in BINDINGS.items():
        table = page['tables'][index]
        matrix = [[c['text'] for c in row['cells']] for row in table['rows']]
        encoded = json.dumps(matrix, ensure_ascii=False, separators=(',', ':')).encode('utf8')
        if table['heading'] != 'Table: Belt Slot Wondrous Items' or hashlib.sha256(encoded).hexdigest() != expected:
            raise ValueError('belt table binding mismatch')
        if matrix[0] != ['d%', 'Item', 'Price']:
            raise ValueError('belt table header mismatch')
        coverage = [[] for _ in range(101)]
        for row in table['rows'][1:]:
            label = row['cells'][0]['text']
            m = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', label)
            if not m:
                raise ValueError('unrecognized belt roll range')
            lo, hi = int(m[1]), int(m[2] or m[1])
            if not 1 <= lo <= hi <= 100:
                raise ValueError('invalid belt roll range')
            for n in range(lo, hi + 1): coverage[n].append(row)
        if any(len(rows) != 1 for rows in coverage[1:]):
            raise ValueError('belt table has missing or overlapping rolls')
        tables[variant] = coverage
    return tables

@lru_cache(maxsize=1)
def _capture():
    return validate_capture((ROOT / 'references/magic-item-link-inventory.json').read_bytes())

def lookup(variant, roll):
    if variant not in BINDINGS or type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('select a supported belt variant and integer d100 result')
    index, caption, fingerprint = BINDINGS[variant]
    return {'selection': 'caller_selected', 'status': 'captured_row', 'roll': roll,
            'variant': variant, 'table_index': index, 'caption': caption,
            'anchor': 'table-belt-slot-' + variant, 'source_url': SOURCE,
            'source_response_sha256': RESPONSE_SHA256, 'inventory_sha256': INVENTORY_SHA256,
            'cell_matrix_sha256': fingerprint, 'row': copy.deepcopy(_capture()[variant][roll][0])}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('variant', choices=BINDINGS)
    parser.add_argument('roll', type=int)
    args = parser.parse_args()
    try:
        print(json.dumps(lookup(args.variant, args.roll), ensure_ascii=False, indent=2))
    except ValueError as exc:
        parser.error(str(exc))

if __name__ == '__main__': main()
