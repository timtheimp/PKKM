"""Review-only weapon graph. No generated inventory or repaired source links."""
import hashlib
import json
from .magic_item_armor_graph import condition

INVENTORY_HASH = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
PAGE_HASH = 'ec8d85453484ed98e96d7cb3f3b38ef087eaf9df35014f13d6788b1c6e65dd95'
URL = 'https://www.d20pfsrd.com/magic-items/magic-weapons/'
EXPECTED = [('greater minor', 4, 20), ('lesser medium', 5, 21),
            ('greater medium', 6, 22), ('lesser major', 7, 23), ('greater major', 8, 24)]


def build_report(raw, bindings):
    if (hashlib.sha256(raw).hexdigest() != INVENTORY_HASH or
            bindings.get('schema_version') != 1 or
            bindings.get('inventory_file_sha256') != INVENTORY_HASH or
            bindings.get('inventory_page_response_sha256') != PAGE_HASH or
            bindings.get('inventory_page_index') != 12 or bindings.get('source_url') != URL):
        raise ValueError('inventory or binding identity mismatch')
    inventory = json.loads(raw)
    page = inventory['pages'][12]
    if page['url'] != URL or page['sha256'] != PAGE_HASH or inventory['captured_at_utc'] != bindings.get('inventory_captured_at_utc'):
        raise ValueError('page identity mismatch')
    pairs = bindings.get('pairs')
    if not isinstance(pairs, list) or len(pairs) != len(EXPECTED):
        raise ValueError('weapon binding count mismatch')
    result = []
    for pair, (tier, parent_index, item_index) in zip(pairs, EXPECTED):
        anchor = 'table-' + tier.replace(' ', '-') + '-specific-weapons'
        if (pair.get('tier') != tier or pair.get('parent_specific_href') != '#' + anchor or
                pair['specific'].get('anchor_name') != anchor):
            raise ValueError('weapon routing binding mismatch')
        nodes = {}
        for role, index, caption in (('parent', parent_index, tier.title() + ' Magic Weapons'),
                                     ('specific', item_index, tier.title() + ' Specific Magic Weapons')):
            bound = pair[role]
            if (bound.get('inventory_table_index') != index or bound.get('rendered_document_table_index') != index or bound.get('caption') != caption):
                raise ValueError('weapon table binding mismatch')
            table = page['tables'][index]
            rows = table['rows']
            matrix = [[cell['text'] for cell in row['cells']] for row in rows]
            digest = hashlib.sha256(json.dumps(matrix, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
            if len(rows) != bound.get('row_count') or digest != bound.get('row_text_sha256'):
                raise ValueError('weapon table fingerprint mismatch')
            entries = [{'row_index': i, 'source_row': row, 'condition': condition(row['cells'][0]['text'])} for i, row in enumerate(rows[1:], 1)]
            coverage = [0] * 101
            for entry in entries:
                c = entry['condition']
                if c['type'] == 'd100':
                    if not 1 <= c['min'] <= c['max'] <= 100:
                        raise ValueError('invalid roll range')
                    for roll in range(c['min'], c['max'] + 1): coverage[roll] += 1
                elif c['type'] != 'unrolled':
                    raise ValueError('unexpected row condition')
            gaps = [n for n in range(1, 101) if coverage[n] == 0]
            if any(n > 1 for n in coverage) or gaps != (list(range(40, 45)) if index == 21 else []):
                raise ValueError('unexpected d100 coverage')
            nodes[role] = {'source': {'url': URL, 'page_sha256': PAGE_HASH, 'table_index': index, 'binding': bound}, 'rows': entries, 'gaps': gaps}
        last = page['tables'][parent_index]['rows'][-1]['cells']
        if last[0]['text'] != '81—100' or last[1]['links'][0]['href'] != '#' + anchor:
            raise ValueError('parent link mismatch')
        result.append({'tier': tier, **nodes})
    return {'scope': 'Review only; no runtime generation.', 'inventory_sha256': INVENTORY_HASH, 'pairs': result}


def resolve(report, tier, parent_roll, item_roll=None):
    def valid(value): return type(value) is int and 1 <= value <= 100
    if not valid(parent_roll) or (item_roll is not None and not valid(item_roll)):
        raise ValueError('roll must be an integer from 1 to 100')
    pair = next((p for p in report['pairs'] if p['tier'] == tier), None)
    if pair is None: raise ValueError('unknown weapon tier')
    def matches(node, roll):
        return [row for row in node['rows'] if row['condition']['type'] == 'd100' and row['condition']['min'] <= roll <= row['condition']['max']]
    rows = matches(pair['parent'], parent_roll)
    if len(rows) != 1: raise ValueError('nonunique parent outcome')
    result = {'parent_source': pair['parent']['source'], 'parent': rows[0]}
    if parent_roll < 81:
        result['status'] = 'pending_unsupported'
    elif item_roll is None:
        result['status'] = 'pending_nested_roll'
    else:
        hits = matches(pair['specific'], item_roll)
        if len(hits) > 1: raise ValueError('ambiguous item outcome')
        if not hits:
            if item_roll not in pair['specific']['gaps']: raise ValueError('unexpected source gap')
            result.update(status='pending_source_gap', item_source=pair['specific']['source'])
        else:
            result.update(status='conditional_result', item_source=pair['specific']['source'], item=hits[0])
    return result
