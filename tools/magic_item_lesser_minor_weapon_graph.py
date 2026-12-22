"""Review-only deterministic lookup of the captured lesser-minor weapon path.

No dice, link repair, item generation, or interpretation of unrolled rows.
"""
import argparse
import hashlib
import json
from pathlib import Path

if __package__:
    from .magic_item_armor_graph import condition
else:
    from magic_item_armor_graph import condition

URL = 'https://www.d20pfsrd.com/magic-items/magic-weapons/'
INVENTORY_HASH = '001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
PAGE_HASH = 'ec8d85453484ed98e96d7cb3f3b38ef087eaf9df35014f13d6788b1c6e65dd95'
SPECS = (
    ('parent', 3, 'Lesser Minor Magic Weapons', 3, '2a93a41cd7b3a5e2190d0ace572d58a6b386aefa905818b2162cf12b65813de0'),
    ('specific', 19, 'Lesser Minor Specific Magic Weapons', 18, 'eb2e79b1c66139854fb3838fa9a4c2ab417fbb0691c8746a59a65d0eefef8300'),
)
HREF = '#table-lesser-minor-specific-weapons'
LINK_HASHES = ('f804b3c6d22dcda09bf047a9c0660ebd7e5b9dd93550d1ed60474adebb49f3d4',
               '7560af8185f5bda6ead67f36905842c3d67e32c9a7eff0657cd6ea451e81574b')


def build_report(raw, bindings):
    if not isinstance(bindings, dict):
        raise ValueError('bindings must be an object')
    if (hashlib.sha256(raw).hexdigest() != INVENTORY_HASH or
        bindings.get('schema_version') != 1 or bindings.get('inventory_file_sha256') != INVENTORY_HASH or
        bindings.get('inventory_page_response_sha256') != PAGE_HASH or
        bindings.get('source_url') != URL or bindings.get('inventory_page_index') != 12 or
        bindings.get('parent_specific_href') != HREF):
        raise ValueError('inventory or binding identity mismatch')
    inventory = json.loads(raw)
    if not isinstance(inventory, dict):
        raise ValueError('inventory must be an object')
    pages = inventory.get('pages')
    if not isinstance(pages, list) or len(pages) <= 12:
        raise ValueError('inventory pages must contain page 12')
    page = pages[12]
    if not isinstance(page, dict):
        raise ValueError('page 12 must be an object')
    if page.get('url') != URL or page.get('sha256') != PAGE_HASH or inventory.get('captured_at_utc') != bindings.get('inventory_captured_at_utc') or not isinstance(inventory.get('captured_at_utc'), str):
        raise ValueError('page identity mismatch')
    tables = page.get('tables')
    if not isinstance(tables, list) or len(tables) <= 19:
        raise ValueError('page tables must contain referenced tables')
    if 'limitations_and_discrepancies' not in bindings:
        raise ValueError('missing binding limitations_and_discrepancies')
    bound = bindings.get('bindings')
    if not isinstance(bound, list) or len(bound) != 2:
        raise ValueError('expected two bindings')
    nodes = []
    for binding, (role, index, caption, count, fingerprint), link_hash in zip(bound, SPECS, LINK_HASHES):
        if not isinstance(binding, dict):
            raise ValueError(f'{role} binding must be an object')
        if (binding.get('role'), binding.get('inventory_table_index'), binding.get('rendered_document_table_index'), binding.get('caption'), binding.get('row_count'), binding.get('row_text_sha256')) != (role, index, index, caption, count, fingerprint):
            raise ValueError('table binding mismatch')
        if role == 'specific' and binding.get('anchor_name') != HREF[1:]:
            raise ValueError('anchor mismatch')
        table = tables[index]
        if not isinstance(table, dict):
            raise ValueError(f'table {index} must be an object')
        if 'heading' not in table:
            raise ValueError(f'table {index} missing heading')
        rows = table.get('rows')
        if not isinstance(rows, list):
            raise ValueError(f'table {index} rows must be an array')
        for row_index, row in enumerate(rows):
            where = f'table {index} row {row_index}'
            if not isinstance(row, dict):
                raise ValueError(f'{where} must be an object')
            cells = row.get('cells')
            if not isinstance(cells, list) or not cells:
                raise ValueError(f'{where} cells must be a nonempty array')
            for cell_index, cell in enumerate(cells):
                location = f'{where} cell {cell_index}'
                if not isinstance(cell, dict):
                    raise ValueError(f'{location} must be an object')
                if not isinstance(cell.get('text'), str):
                    raise ValueError(f'{location} text must be a string')
                if not isinstance(cell.get('links'), list):
                    raise ValueError(f'{location} links must be an array')
                for link_index, link in enumerate(cell['links']):
                    link_location = f'{location} link {link_index}'
                    if not isinstance(link, dict):
                        raise ValueError(f'{link_location} must be an object')
                    for field in ('text', 'href'):
                        if not isinstance(link.get(field), str):
                            raise ValueError(f'{link_location} {field} must be a string')
        matrix = [[cell['text'] for cell in row['cells']] for row in rows]
        digest = hashlib.sha256(json.dumps(matrix, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
        if len(rows) != count or digest != fingerprint:
            raise ValueError('table fingerprint mismatch')
        links = [[[[link['text'], link['href']] for link in cell['links']] for cell in row['cells']] for row in rows]
        digest = hashlib.sha256(json.dumps(links, ensure_ascii=False, separators=(',', ':')).encode('utf-8')).hexdigest()
        if bindings.get('link_text_href_sha256') != list(LINK_HASHES) or digest != link_hash:
            raise ValueError('table link fingerprint mismatch')
        entries = [{'row_index': i, 'source_row': row, 'condition': condition(row['cells'][0]['text'])} for i, row in enumerate(rows[1:], 1)]
        coverage = [0] * 101
        for entry in entries:
            c = entry['condition']
            if c['type'] == 'd100':
                for n in range(c['min'], c['max'] + 1): coverage[n] += 1
            elif c['type'] != 'unrolled':
                raise ValueError('unexpected non-d100 row')
        if coverage[1:] != [1] * 100:
            raise ValueError('table d100 coverage mismatch')
        nodes.append({'id': 'lesser-minor-' + role + '-weapons', 'source': {'url': URL, 'page_sha256': PAGE_HASH, 'table_index': index, 'captured_heading': table['heading'], 'header': rows[0], 'binding': binding}, 'rows': entries})
    if page['tables'][3]['rows'][2]['cells'][1]['links'][0]['href'] != HREF:
        raise ValueError('parent link mismatch')
    return {'schema_version': 1, 'inventory_sha256': INVENTORY_HASH, 'captured_at_utc': inventory['captured_at_utc'], 'scope': 'Review only; no automatic generation.', 'link_text_href_sha256': list(LINK_HASHES), 'limitations': bindings['limitations_and_discrepancies'], 'nodes': nodes}


def resolve(report, parent_roll, item_roll=None):
    def valid(n): return type(n) is int and 1 <= n <= 100
    if not valid(parent_roll) or (item_roll is not None and not valid(item_roll)):
        raise ValueError('roll must be an integer from 1 to 100')
    def match(node, roll):
        hits = [r for r in node['rows'] if r['condition']['type'] == 'd100' and r['condition']['min'] <= roll <= r['condition']['max']]
        if len(hits) != 1: raise ValueError('nonunique d100 outcome')
        return hits[0]
    parent, item = report['nodes']
    row = match(parent, parent_roll)
    result = {'parent_source': parent['source'], 'parent': row}
    if parent_roll < 81:
        if item_roll is not None:
            raise ValueError('specific weapon roll does not apply to this parent branch')
        result['status'] = 'pending_unsupported'
    elif item_roll is None:
        result['status'] = 'pending_nested_roll'
    else:
        result.update(status='conditional_result', item_source=item['source'], item=match(item, item_roll))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory', type=Path)
    parser.add_argument('bindings', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    report = build_report(args.inventory.read_bytes(), json.loads(args.bindings.read_text(encoding='utf-8')))
    args.output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__': main()
