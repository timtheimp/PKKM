import unittest
from tools.magic_item_direct_graph import build_node, resolve


def fixture(rows):
    return {'url': 'https://example.test/staves/', 'sha256': 'a' * 64, 'tables': [
        {'heading': 'Table: Staffs', 'rows': [
            {'cells': [{'text': 'd%'}, {'text': 'Greater Major Staff'}, {'text': 'Price (gp)'}, {'text': 'Source'}]},
            *[{'cells': [{'text': r}, {'text': n}, {'text': '1'}, {'text': 'UE'}]} for r, n in rows]]}]}


class DirectGraphTests(unittest.TestCase):
    def test_fixture_exhaustive_rolls_and_provenance(self):
        node = build_node(fixture([('01–49', 'Alpha'), ('50–100', 'Beta')]))
        self.assertEqual([resolve(node, r)['name'] for r in range(1, 101)], ['Alpha'] * 49 + ['Beta'] * 51)
        self.assertEqual(node['source']['sha256'], 'a' * 64)
        self.assertEqual(resolve(node, 50)['source_row'], 2)

    def test_invalid_ranges_and_rolls_are_rejected(self):
        for rows in [[('01–49', 'A'), ('51–100', 'B')], [('01–50', 'A'), ('50–100', 'B')], [('00–100', 'A')], [('01–100*', 'A')]]:
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                build_node(fixture(rows))
        node = build_node(fixture([('01–100', 'A')]))
        for roll in [0, 101, True, 1.0]:
            with self.subTest(roll=roll), self.assertRaises(ValueError):
                resolve(node, roll)

    def test_captured_inventory_covers_all_rolls(self):
        import json
        from pathlib import Path
        inventory = json.loads(Path('references/magic-item-link-inventory.json').read_text(encoding='utf-8'))
        page = next(p for p in inventory['pages'] if p['url'] == 'https://www.d20pfsrd.com/magic-items/staves/')
        node = build_node(page)
        self.assertEqual(len(node['edges']), 30)
        for roll in range(1, 101):
            edge = resolve(node, roll)
            row = page['tables'][node['source']['table_index']]['rows'][edge['source_row']]
            self.assertEqual(edge['name'], row['cells'][1]['text'])
            self.assertLessEqual(edge['min'], roll)
            self.assertGreaterEqual(edge['max'], roll)

    def test_ambiguous_table_rejected(self):
        page = fixture([('01–100', 'A')])
        page['tables'].append(page['tables'][0])
        with self.assertRaises(ValueError):
            build_node(page)

if __name__ == '__main__':
    unittest.main()
