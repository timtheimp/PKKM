"""Build a bounded, review-only graph from the captured magic-armor inventory.

The conditional resolver requires an explicit armor/shield choice; it does not
choose, repair links, interpret footnotes, or roll dice.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

URL = 'https://www.d20pfsrd.com/magic-items/magic-armor/'


def condition(text):
    match = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', text)
    if match:
        lo, hi = int(match[1]), int(match[2] or match[1])
        if not 1 <= lo <= hi <= 100:
            raise ValueError('invalid d100 range')
        return {'type': 'd100', 'min': lo, 'max': hi, 'literal': text}
    return {'type': 'unrolled' if text == '–' else 'instruction_or_footnote', 'literal': text}


def build_report(inventory, inventory_hash):
    pages = [p for p in inventory['pages'] if p['url'] == URL]
    if len(pages) != 1:
        raise ValueError('expected one armor page')
    page = pages[0]
    nodes = []
    for index, node_id in [(8, 'greater-major-armor-or-shield'), (20, 'greater-major-specific-armor')]:
        table = page['tables'][index]
        expected = ['d%', 'Armor or Shield'] if index == 8 else ['d%', 'Armor', 'Price (gp)', 'Source']
        if [c['text'] for c in table['rows'][0]['cells']] != expected:
            raise ValueError('unexpected table header')
        rows = []
        for row_index, row in enumerate(table['rows'][1:], 1):
            cells = row['cells']
            cond = condition(cells[0]['text'])
            targets, flags = [], []
            if index == 8 and len(cells) > 1:
                for link_index, link in enumerate(cells[1]['links']):
                    typ = 'armor_table' if link_index == 0 else 'shield_table'
                    targets.append({'type': typ, 'cell_index': 1, 'link_index': link_index,
                                    'literal_link': link, 'status': 'anchor_only_not_table_binding'})
                if cells[0]['text'] == '81—100':
                    targets[0]['candidate_node'] = 'greater-major-specific-armor'
                    targets[0]['binding'] = 'independently_observed_live_dom_not_proven_for_captured_bytes'
                if cells[0]['text'] == '72—74':
                    flags.append('shield-labeled link points to armor fragment; literal link retained')
            elif index == 20:
                for cell_index in (1, 3):
                    for link_index, link in enumerate(cells[cell_index]['links']):
                        targets.append({'type': 'item_or_related_definition' if cell_index == 1 else 'source_reference',
                                        'cell_index': cell_index, 'link_index': link_index,
                                        'literal_link': link, 'status': link['status']})
                if len(cells[1]['links']) > 1:
                    flags.append('multiple item-cell links; individual semantics not verified')
            rows.append({'row_index': row_index, 'source_row': row, 'condition': cond,
                         'targets': targets, 'flags': flags})
        coverage = [0] * 101
        for row in rows:
            c = row['condition']
            if c['type'] == 'd100':
                for roll in range(c['min'], c['max'] + 1): coverage[roll] += 1
        nodes.append({'id': node_id, 'source': {'url': URL, 'page_sha256': page['sha256'],
                      'table_index': index, 'captured_heading': table['heading'], 'header': table['rows'][0]},
                      'coverage': {'gaps': [i for i in range(1,101) if coverage[i] == 0],
                                   'overlaps': [i for i in range(1,101) if coverage[i] > 1]}, 'rows': rows})
    if any(n['coverage']['gaps'] or n['coverage']['overlaps'] for n in nodes):
        raise ValueError('captured d100 coverage is not unique and complete')
    return {'schema_version': 1, 'inventory_sha256': inventory_hash,
            'captured_at_utc': inventory['captured_at_utc'],
            'scope': 'Review-only bounded greater-major armor-to-specific-armor path; not a generation engine.',
            'independent_validation': 'Live browser DOM inspection on 2026-10-27 found named anchors immediately followed by tables captioned Greater Major Magic Armor or Shield and Greater Major Specific Magic Armor. This is independent of the captured inventory but does not authenticate historical HTML bytes or original-book parity.',
            'limitations': ['Armor versus shield selection and its probability are not supplied; explicit caller choice required.',
                            'Literal links and statuses are preserved, not repaired; anchor existence alone does not establish target semantics.',
                            'The live DOM inspection is not a hash of the captured page. Source rights and book parity are unreviewed.',
                            'Unrolled rows and footnotes are preserved, not assigned a probability.',
                            'All non-specific-armor branches, upstream routing and item-definition validation remain out of scope.'],
            'nodes': nodes}


def resolve(report, parent_roll, choice=None, item_roll=None):
    def valid(value):
        return type(value) is int and 1 <= value <= 100
    if not valid(parent_roll):
        raise ValueError('parent roll must be an integer from 1 to 100')
    if choice not in (None, 'armor', 'shield'):
        raise ValueError('choice must be armor or shield')
    if item_roll is not None and not valid(item_roll):
        raise ValueError('item roll must be an integer from 1 to 100')
    def match(node, roll):
        hits = [r for r in node['rows'] if r['condition']['type'] == 'd100' and r['condition']['min'] <= roll <= r['condition']['max']]
        if len(hits) != 1:
            raise ValueError('nonunique d100 outcome')
        return hits[0]
    parent = match(report['nodes'][0], parent_roll)
    if parent_roll < 81 or choice == 'shield':
        return {'status': 'outside_bounded_path', 'parent': parent}
    if choice is None:
        return {'status': 'manual_armor_or_shield', 'parent': parent}
    if item_roll is None:
        return {'status': 'requires_specific_armor_roll', 'parent': parent}
    return {'status': 'conditional_result', 'parent': parent, 'item': match(report['nodes'][1], item_roll)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    raw = args.inventory.read_bytes()
    report = build_report(json.loads(raw), hashlib.sha256(raw).hexdigest())
    args.output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
