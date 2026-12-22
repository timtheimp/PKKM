"""Pure lookup into explicitly selected captured slotless tables; no routing."""
import copy
import hashlib
import json
import re
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256 = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256 = '1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
TIERS = ('lesser-minor', 'greater-minor', 'lesser-medium', 'greater-medium', 'lesser-major', 'greater-major')
GROUP_ANCHOR = 'table-slotless-wondrous-items'

def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()

def validate_capture(raw, manifest):
    if hashlib.sha256(raw).hexdigest() != INVENTORY_SHA256:
        raise ValueError('inventory fingerprint mismatch')
    inv = json.loads(raw)
    page = next((p for p in inv['pages'] if p['url'] == SOURCE), None)
    if page is None or page['sha256'] != RESPONSE_SHA256 or manifest['source_url'] != SOURCE or manifest['inventory_file_sha256'] != INVENTORY_SHA256 or manifest['inventory_page_response_sha256'] != RESPONSE_SHA256 or manifest['group_anchor'] != GROUP_ANCHOR:
        raise ValueError('source provenance mismatch')
    bindings = manifest['tables']
    if len(bindings) != 6 or {b['tier'] for b in bindings} != set(TIERS):
        raise ValueError('invalid tier bindings')
    result = {}
    for binding in bindings:
        tier = binding['tier']
        if binding['caption'] != tier.replace('-', ' ').title() + ' Slotless' or binding['anchor_name'] != 'table-slotless-' + tier:
            raise ValueError('tier caption or anchor mismatch')
        table = page['tables'][binding['inventory_table_index']]
        matrix = [[c['text'] for c in row['cells']] for row in table['rows']]
        links = [[[[link['text'], link['href']] for link in c['links']] for c in row['cells']] for row in table['rows']]
        if table['heading'] != 'Table: Slotless Wondrous Items' or matrix[0] != ['d%', 'Item', 'Price'] or len(matrix) != binding['row_count'] or digest(matrix) != binding['row_text_sha256'] or digest(links) != binding['cell_links_sha256']:
            raise ValueError('slotless fingerprint mismatch')
        coverage = [[] for _ in range(101)]
        for row in table['rows'][1:]:
            match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', row['cells'][0]['text'])
            if not match:
                raise ValueError('unrecognized source range')
            lo, hi = int(match[1]), int(match[2] or match[1])
            if not 1 <= lo <= hi <= 100:
                raise ValueError('invalid source range')
            for roll in range(lo, hi + 1): coverage[roll].append(row)
        result[tier] = (binding, coverage)
    return result

@lru_cache(maxsize=1)
def _capture():
    raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
    manifest = json.loads((ROOT / 'references/magic-item-wondrous-slotless-bindings.json').read_text(encoding='utf-8'))
    return validate_capture(raw, manifest)

def lookup(tier, roll):
    if not isinstance(tier, str) or tier not in TIERS or type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('select supported slotless tier and integer d100 result')
    binding, coverage = _capture()[tier]
    rows = coverage[roll]
    return {'selection': 'caller_selected', 'tier': tier, 'roll': roll, 'table_index': binding['inventory_table_index'], 'caption': binding['caption'], 'anchor': binding['anchor_name'], 'group_anchor': GROUP_ANCHOR, 'source_url': SOURCE, 'source_response_sha256': RESPONSE_SHA256, 'inventory_sha256': INVENTORY_SHA256, 'cell_matrix_sha256': binding['row_text_sha256'], 'cell_links_sha256': binding['cell_links_sha256'], 'status': 'captured_row' if len(rows) == 1 else 'pending_source_gap', 'row': copy.deepcopy(rows[0]) if len(rows) == 1 else None}
