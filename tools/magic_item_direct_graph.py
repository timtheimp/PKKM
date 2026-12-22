"""Experimental direct-table reader; no upstream routing or source-rights claims.

Reads one captured inventory page, not the generator's normalized catalog. The
caller must review whether the captured publication is an authoritative source.
"""
import argparse
import json
import re
from pathlib import Path


def build_node(page):
    matches = []
    for index, table in enumerate(page['tables']):
        rows = table['rows']
        if rows and [c['text'] for c in rows[0]['cells']] == [
            'd%', 'Greater Major Staff', 'Price (gp)', 'Source'
        ]:
            matches.append((index, table))
    if len(matches) != 1:
        raise ValueError('expected exactly one greater major staff table')
    index, table = matches[0]
    edges = []
    coverage = [0] * 101
    for row_index, row in enumerate(table['rows'][1:], 1):
        cells = row['cells']
        if len(cells) != 4 or any(not c['text'].strip() for c in cells):
            raise ValueError('unexpected row shape or empty field')
        match = re.fullmatch(r'(\d{2,3})(?:[–-](\d{2,3}))?', cells[0]['text'])
        if not match:
            raise ValueError('unsupported range or footnote')
        lo = int(match[1]); hi = int(match[2] or match[1])
        if not 1 <= lo <= hi <= 100:
            raise ValueError('range outside d100')
        for roll in range(lo, hi + 1):
            coverage[roll] += 1
        edges.append({'min': lo, 'max': hi, 'name': cells[1]['text'],
                      'source_row': row_index, 'source_book_label': cells[3]['text']})
    if coverage[1:] != [1] * 100:
        raise ValueError('ranges must cover each d100 value exactly once')
    return {'id': 'greater-major-staff', 'source': {'url': page['url'],
            'sha256': page['sha256'], 'table_index': index, 'heading': table['heading']},
            'edges': edges}


def resolve(node, roll):
    if type(roll) is not int or not 1 <= roll <= 100:
        raise ValueError('roll must be an integer from 1 to 100')
    matches = [edge for edge in node['edges'] if edge['min'] <= roll <= edge['max']]
    if len(matches) != 1:
        raise ValueError('invalid node coverage')
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory', type=Path)
    parser.add_argument('roll', type=int)
    args = parser.parse_args()
    inventory = json.loads(args.inventory.read_text(encoding='utf-8'))
    pages = [p for p in inventory['pages'] if p['url'] == 'https://www.d20pfsrd.com/magic-items/staves/']
    if len(pages) != 1:
        raise ValueError('expected exactly one captured staves page')
    node = build_node(pages[0])
    print(json.dumps({'node': node['id'], 'source': node['source'], 'roll': args.roll,
                      'result': resolve(node, args.roll)}, ensure_ascii=False))


if __name__ == '__main__':
    main()
