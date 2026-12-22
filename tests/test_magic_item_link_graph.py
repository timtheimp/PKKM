import unittest

from tools.magic_item_link_graph import build_report


class LinkGraphTests(unittest.TestCase):
    def test_preserves_occurrence_and_marks_table_link_as_unresolved_candidate(self):
        inventory = {"pages": [{"url": "https://example.test/a", "sha256": "abc", "tables": [
            {"id": None, "heading": "Heading", "rows": [{"cells": [
                {"text": "01-50", "kind": "td", "links": []},
                {"text": "Table: Rings", "kind": "td", "links": [
                    {"href": "#Table-Rings", "url": "https://example.test/a#Table-Rings", "text": "Table: Rings", "status": "verified_fragment", "role": "unclassified"}]}
            ]}]}]}], "fetch_failures": [], "limitations": []}
        report = build_report(inventory)
        link = report['links'][0]
        self.assertEqual(link['classification'], 'table_reference_candidate')
        self.assertEqual(link['resolution'], 'unresolved')
        self.assertEqual(link['source']['table_index'], 0)
        self.assertEqual(link['source']['row_index'], 0)
        self.assertEqual(link['source']['cell_index'], 1)
        self.assertEqual(link['source']['row_cells'], ['01-50', 'Table: Rings'])
        self.assertEqual(link['target']['inventory_status'], 'verified_fragment')
        self.assertEqual(link['target']['href'], '#Table-Rings')
        self.assertEqual(link['source']['page_sha256'], 'abc')

    def test_real_report_preserves_every_occurrence_and_is_reproducible(self):
        import hashlib
        import json
        from pathlib import Path
        raw = Path('references/magic-item-link-inventory.json').read_bytes()
        inventory = json.loads(raw)
        report = json.loads(Path('references/magic-item-link-graph.json').read_text(encoding='utf-8'))
        expected = build_report(inventory)
        expected['inventory_sha256'] = hashlib.sha256(raw).hexdigest()
        self.assertEqual(report, expected)
        occurrences = [(p, t, r, c, l) for p, page in enumerate(inventory['pages'])
                       for t, table in enumerate(page['tables'])
                       for r, row in enumerate(table['rows'])
                       for c, cell in enumerate(row['cells'])
                       for l, link in enumerate(cell['links'])]
        actual = [(x['source']['page_index'], x['source']['table_index'], x['source']['row_index'],
                   x['source']['cell_index'], x['source']['link_index']) for x in report['links']]
        self.assertEqual(actual, occurrences)
        self.assertTrue(all(x['resolution'] == 'unresolved' for x in report['links']))
        self.assertEqual(report['counts']['links'], len(occurrences))

    def test_non_table_link_remains_unclassified(self):
        inv = {'limitations': [], 'fetch_failures': [], 'pages': [{'url': 'x', 'sha256': 'a',
               'tables': [{'id': None, 'heading': 'h', 'rows': [{'cells': [{'kind': 'td', 'text': 'Ring',
               'links': [{'href': '/ring', 'url': 'https://example.test/ring', 'text': 'Ring',
                          'status': 'unverified_target', 'role': 'unclassified'}]}]}]}]}]}
        link = build_report(inv)['links'][0]
        self.assertEqual(link['classification'], 'other_link_unclassified')
        self.assertEqual(link['target']['inventory_status'], 'unverified_target')
        self.assertEqual(link['resolution'], 'unresolved')


if __name__ == '__main__':
    unittest.main()
