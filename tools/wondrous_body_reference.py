"""Read-only lookup in explicitly caller-selected captured body-slot tables."""
import copy
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256 = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256 = '1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS = {
    'lesser-minor': (9, 'Lesser Minor Body', 'a5473d1990afa505f5520ea75baf8df0c4b3027195bde9e876b4e194738250e5'),
    'greater-minor': (10, 'Greater Minor Body', '4d509483b0d4619a5f47a59c570c8e165b2cc8ecec63c7d1daf266eebccefa99'),
    'lesser-medium': (11, 'Lesser Medium Body', '8d0faae640f955e2e76e48c691d89481e250e2b31891b60b9b0afc42ae06da24'),
    'greater-medium': (12, 'Greater Medium Body', 'c92dc2d924526b79f63a6af2471c78e256eca2f97610d76fa1a6d8a41f9ee31e'),
    'lesser-major': (13, 'Lesser Major Body', 'dcccdaeacd490a9902120803e04e43802f8b390b8a4969856e63fcaf3d1e21b3'),
    'greater-major': (14, 'Greater Major Body', 'aca70be4e05bd2d88dcdfc0e225bd00efcdb74950b5a1cfb7a43b6585ea9ab83'),
}

def _digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()

def validate_capture(raw):
    if hashlib.sha256(raw).hexdigest() != INVENTORY_SHA256:
        raise ValueError('inventory fingerprint mismatch')
    inventory = json.loads(raw)
    page = next((p for p in inventory['pages'] if p['url'] == SOURCE), None)
    if page is None or page['sha256'] != RESPONSE_SHA256:
        raise ValueError('source provenance mismatch')
    manifest = json.loads((ROOT / 'references/magic-item-wondrous-body-bindings.json').read_text(encoding='utf-8'))
    tables = {}
    for tier, (index, caption, expected) in BINDINGS.items():
        binding = next((b for b in manifest['tables'] if b['tier'] == tier), None)
        if not binding or binding['inventory_table_index'] != index or binding['caption'] != caption or binding['row_text_sha256'] != expected:
            raise ValueError('body table anchor/caption binding mismatch')
        table = page['tables'][index]
        matrix = [[c['text'] for c in r['cells']] for r in table['rows']]
        if table['heading'] != 'Table: Body Slot Wondrous Items' or _digest(matrix) != expected:
            raise ValueError('body table row fingerprint mismatch')
        if matrix[0] != ['d%', 'Item', 'Price']:
            raise ValueError('body table header mismatch')
        coverage = [[] for _ in range(101)]
        for row in table['rows'][1:]:
            match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', row['cells'][0]['text'])
            if not match:
                raise ValueError('unrecognized body roll range')
            lo, hi = int(match[1]), int(match[2] or match[1])
            if not 1 <= lo <= hi <= 100:
                raise ValueError('invalid body roll range')
            for roll in range(lo, hi + 1):
                coverage[roll].append(row)
        if any(len(rows) != 1 for rows in coverage[1:]):
            raise ValueError('body table has missing or ambiguous rolls')
        tables[tier] = coverage
    return tables

def lookup(tier, roll):
    if tier not in BINDINGS or type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('select a supported body tier and integer d100 result')
    index, caption, fingerprint = BINDINGS[tier]
    rows = _capture()[tier][roll]
    return {'selection': 'caller_selected', 'status': 'captured_row', 'roll': roll, 'tier': tier,
            'table_index': index, 'caption': caption, 'anchor': 'table-body-slot-' + tier,
            'source_url': SOURCE, 'source_response_sha256': RESPONSE_SHA256,
            'inventory_sha256': INVENTORY_SHA256, 'cell_matrix_sha256': fingerprint,
            'row': copy.deepcopy(rows[0])}

from functools import lru_cache
@lru_cache(maxsize=1)
def _capture():
    return validate_capture((ROOT / 'references/magic-item-link-inventory.json').read_bytes())
