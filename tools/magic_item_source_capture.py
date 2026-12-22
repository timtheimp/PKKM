"""Capture a bounded, review-only inventory of live d20PFSRD table links.

Run: python tools/magic_item_source_capture.py --output references/magic-item-link-inventory.json
Not a resolver: table text and link roles require human source and license review.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
from html.parser import HTMLParser
from urllib.error import HTTPError, URLError
from urllib.parse import unquote, urldefrag, urljoin
from urllib.request import Request, urlopen

SEEDS = [
    'https://www.d20pfsrd.com/magic-items/',
    *['https://www.d20pfsrd.com/magic-items/' + name + '/' for name in
      ('potions', 'rings', 'rods', 'scrolls', 'staves', 'wands', 'wondrous-items')],
    'https://www.d20pfsrd.com/magic-items/magic-armor/',
    'https://www.d20pfsrd.com/magic-items/magic-armor/magic-armor-and-shield-special-abilities/',
    'https://www.d20pfsrd.com/magic-items/magic-armor/specific-magic-armor/',
    'https://www.d20pfsrd.com/magic-items/magic-armor/specific-magic-shields/',
    'https://www.d20pfsrd.com/magic-items/magic-weapons/',
    'https://www.d20pfsrd.com/magic-items/magic-weapons/magic-weapon-special-abilities/',
    'https://www.d20pfsrd.com/magic-items/magic-weapons/specific-magic-weapons/',
]


def clean(parts):
    return ' '.join(''.join(parts).split())


class TableParser(HTMLParser):
    def __init__(self, url):
        super().__init__(convert_charrefs=True)
        self.url = url
        self.anchors = set()
        self.tables = []
        self.stack = []
        self.heading = ''
        self.heading_parts = None
        self.title_parts = None
        self.title = ''
        self.link = None

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        for name in ('id', 'name'):
            if attrs.get(name):
                self.anchors.add(attrs[name])
        if tag == 'title':
            self.title_parts = []
        if tag in ('h1', 'h2', 'h3', 'h4', 'h5', 'h6'):
            self.heading_parts = []
        if tag == 'table':
            table = {'id': attrs.get('id'), 'heading': self.heading, 'rows': []}
            self.tables.append(table)
            self.stack.append({'table': table, 'row': None, 'cell': None})
        elif self.stack and tag == 'tr':
            row = {'cells': []}
            self.stack[-1]['table']['rows'].append(row)
            self.stack[-1]['row'] = row
        elif self.stack and tag in ('td', 'th') and self.stack[-1]['row'] is not None:
            cell = {'kind': tag, 'text': [], 'links': [], 'colspan': attrs.get('colspan'), 'rowspan': attrs.get('rowspan')}
            self.stack[-1]['row']['cells'].append(cell)
            self.stack[-1]['cell'] = cell
        elif tag == 'a' and self.stack and self.stack[-1]['cell'] is not None and 'href' in attrs:
            self.link = {'href': attrs['href'], 'url': urljoin(self.url, attrs['href']), 'text': []}
            self.stack[-1]['cell']['links'].append(self.link)
        elif tag == 'br' and self.stack and self.stack[-1]['cell']:
            self.stack[-1]['cell']['text'].append(' ')

    def handle_data(self, data):
        if self.title_parts is not None:
            self.title_parts.append(data)
        if self.heading_parts is not None:
            self.heading_parts.append(data)
        if self.stack and self.stack[-1]['cell'] is not None:
            self.stack[-1]['cell']['text'].append(data)
        if self.link is not None:
            self.link['text'].append(data)

    def handle_endtag(self, tag):
        if tag == 'title' and self.title_parts is not None:
            self.title = clean(self.title_parts)
            self.title_parts = None
        if tag in ('h1', 'h2', 'h3', 'h4', 'h5', 'h6') and self.heading_parts is not None:
            self.heading = clean(self.heading_parts)
            self.heading_parts = None
        if tag == 'a' and self.link is not None:
            self.link['text'] = clean(self.link['text'])
            self.link = None
        if self.stack and tag in ('td', 'th') and self.stack[-1]['cell'] is not None:
            cell = self.stack[-1]['cell']
            cell['text'] = clean(cell['text'])
            self.stack[-1]['cell'] = None
        if self.stack and tag == 'table':
            self.stack.pop()


def capture_document(url, raw):
    parser = TableParser(url)
    parser.feed(raw.decode('utf-8', errors='replace'))
    return {'url': url, 'title': parser.title, 'sha256': hashlib.sha256(raw).hexdigest(),
            'anchors': sorted(parser.anchors), 'tables': parser.tables}


def assess_links(url, pages):
    base, fragment = urldefrag(url)
    if base not in pages:
        return 'unverified_target'
    if not fragment:
        return 'fetched_page'
    return 'verified_fragment' if unquote(fragment) in pages[base]['anchors'] else 'broken_fragment'


def capture(seeds=SEEDS):
    pages = {}
    failures = []
    for url in seeds:
        try:
            with urlopen(Request(url, headers={'User-Agent': 'PKKM source inventory (research; contact site owner for rights)'}), timeout=30) as response:
                raw = response.read()
                final_url = response.geturl()
            page = capture_document(final_url, raw)
            page['requested_url'] = url
            pages[final_url] = page
        except (HTTPError, URLError, TimeoutError, OSError) as error:
            failures.append({'url': url, 'error': str(error), 'status': getattr(error, 'code', None)})
    counts = {}
    for page in pages.values():
        for table in page['tables']:
            for row in table['rows']:
                for cell in row['cells']:
                    for link in cell['links']:
                        link['status'] = assess_links(link['url'], pages)
                        link['role'] = 'unclassified'
                        counts[link['status']] = counts.get(link['status'], 0) + 1
    return {'schema_version': 1, 'captured_at_utc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'scope': 'Bounded seed pages only; HTML tables only; not a complete graph or executable rules.',
            'attribution': 'd20PFSRD; underlying publishers/books and redistribution rights require separate review.',
            'limitations': ['No recursive crawl; unfetched targets are not broken.', 'Fragment checks use fetched HTML IDs and names, not browser-generated anchors.', 'Table titles, roles, conditions, footnotes and original book attribution require review.', 'No PDF/snapshot reconciliation or source licensing review.', 'Source HTML bytes are not stored; hashes identify responses but cannot reconstruct them.'],
            'seeds': list(seeds), 'fetch_failures': failures, 'link_status_counts': counts,
            'pages': list(pages.values())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True)
    args = parser.parse_args()
    result = capture()
    with open(args.output, 'w', encoding='utf-8', newline='\n') as output:
        json.dump(result, output, ensure_ascii=False, indent=2)
        output.write('\n')
    print(json.dumps({'pages': len(result['pages']), 'failures': result['fetch_failures'], 'links': result['link_status_counts']}))


if __name__ == '__main__':
    main()
