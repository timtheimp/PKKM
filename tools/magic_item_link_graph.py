"""Derive an occurrence-level, non-executable link report from a bounded inventory."""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit


def build_report(inventory: dict) -> dict:
    links = []
    for page_index, page in enumerate(inventory['pages']):
        for table_index, table in enumerate(page['tables']):
            for row_index, row in enumerate(table['rows']):
                cells = row['cells']
                for cell_index, cell in enumerate(cells):
                    for link_index, link in enumerate(cell['links']):
                        fragment = unquote(urlsplit(link['url']).fragment)
                        candidate = bool(re.search(r'\btable\b', link['text'], re.I) or
                                         re.match(r'(?:TOC-)?Table[-_:]', fragment, re.I))
                        links.append({
                            'source': {'page_index': page_index, 'page_url': page['url'],
                                       'page_sha256': page['sha256'],
                                       'table_index': table_index, 'table_id': table['id'],
                                       'table_heading': table['heading'], 'row_index': row_index,
                                       'cell_index': cell_index, 'link_index': link_index,
                                       'row_cells': [c['text'] for c in cells],
                                       'cell_kind': cell['kind']},
                            'target': {'href': link['href'], 'url': link['url'],
                                       'text': link['text'], 'inventory_status': link['status'],
                                       'inventory_role': link['role']},
                            'classification': 'table_reference_candidate' if candidate else 'other_link_unclassified',
                            'resolution': 'unresolved',
                        })
    return {'schema_version': 1,
            'scope': 'Observed links in captured HTML tables only; candidate labels are not verified routing edges.',
            'index_convention': 'Zero-based indices into inventory pages, tables, rows, cells and links.',
            'classification_rule': 'Candidate if link text contains the word table or target fragment begins Table-/Table_/Table: (optionally TOC-); all other roles unclassified.',
            'limitations': list(inventory['limitations']) + [
                'A verified fragment verifies an HTML anchor, not a table, destination row, or routing rule.',
                'Candidates can be navigation or other references; nonmatching links can still route. No edge is asserted.',
                'Captured headings can be approximate and table IDs absent; index and page hash identify the captured occurrence.',
                'Roll ranges, conditions, footnotes, destination semantics and completeness require independent review.' ],
            'inventory_fetch_failures': inventory['fetch_failures'],
            'counts': {'links': len(links), 'classifications': dict(sorted(Counter(x['classification'] for x in links).items())),
                       'inventory_statuses': dict(sorted(Counter(x['target']['inventory_status'] for x in links).items()))},
            'links': links}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    raw = args.inventory.read_bytes()
    report = build_report(json.loads(raw))
    report['inventory_sha256'] = hashlib.sha256(raw).hexdigest()
    args.output.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    main()
