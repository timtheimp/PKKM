import copy
import json
import unittest
from pathlib import Path

from tools import magic_item_lesser_minor_weapon_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class LesserMinorWeaponGraphTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        cls.bindings = json.loads((ROOT / 'references/magic-item-lesser-minor-weapon-bindings.json').read_text(encoding='utf-8'))
        cls.inventory = json.loads(cls.raw)

    def test_exhaustive_explicit_rolls_and_literal_rows(self):
        report = graph.build_report(self.raw, self.bindings)
        page = self.inventory['pages'][12]
        for node, index in zip(report['nodes'], (3, 19)):
            self.assertEqual([r['source_row'] for r in node['rows']], page['tables'][index]['rows'][1:])
        self.assertEqual(report, json.loads((ROOT / 'references/magic-item-lesser-minor-weapon-review.json').read_text(encoding='utf-8')))
        import re
        expected = {}
        for row in page['tables'][19]['rows'][1:]:
            text = row['cells'][0]['text']
            m = re.fullmatch(r'(\d+)(?:[—–-](\d+))?', text)
            if m:
                for roll in range(int(m[1]), int(m[2] or m[1]) + 1):
                    self.assertNotIn(roll, expected)
                    expected[roll] = row
        self.assertEqual(set(expected), set(range(1, 101)))
        for parent in range(1, 101):
            result = graph.resolve(report, parent)
            self.assertEqual(result['status'], 'pending_unsupported' if parent < 81 else 'pending_nested_roll')
            if parent >= 81:
                for roll in range(1, 101):
                    result = graph.resolve(report, parent, roll)
                    self.assertEqual(result['status'], 'conditional_result')
                    self.assertEqual(result['item']['source_row'], expected[roll])
                    self.assertEqual(result['parent_source']['table_index'], 3)
                    self.assertEqual(result['item_source']['table_index'], 19)
                    self.assertEqual(result['parent']['source_row'], page['tables'][3]['rows'][2])
                    c = result['item']['condition']
                    self.assertLessEqual(c['min'], roll)
                    self.assertGreaterEqual(c['max'], roll)
        self.assertEqual([r['source_row']['cells'][1]['text'] for r in report['nodes'][1]['rows'] if r['condition']['type'] == 'unrolled'], ['Mephit-head arrow'])
        self.assertEqual(report['nodes'][1]['rows'][9]['source_row']['cells'][1]['links'][0]['href'], report['nodes'][1]['rows'][10]['source_row']['cells'][1]['links'][0]['href'])

    def test_malformed_inventory_shapes_raise_descriptive_value_error(self):
        import hashlib
        from unittest.mock import patch

        cases = [
            ('pages', lambda d: d.pop('pages')),
            ('pages', lambda d: d.update(pages=[])),
            ('page', lambda d: d['pages'].__setitem__(12, None)),
            ('tables', lambda d: d['pages'][12].update(tables=[])),
            ('table', lambda d: d['pages'][12]['tables'].__setitem__(3, None)),
            ('rows', lambda d: d['pages'][12]['tables'][3].update(rows=None)),
            ('row', lambda d: d['pages'][12]['tables'][3]['rows'].__setitem__(1, None)),
            ('cells', lambda d: d['pages'][12]['tables'][3]['rows'][1].update(cells=[])),
            ('cell', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'].__setitem__(0, None)),
            ('text', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'][0].update(text=None)),
            ('links', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'][0].pop('links')),
            ('links', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'][0].update(links=None)),
            ('link', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'][0].update(links=[None])),
            ('href', lambda d: d['pages'][12]['tables'][3]['rows'][1]['cells'][0].update(links=[{'text': 'x'}])),
        ]
        for expected, mutate in cases:
            with self.subTest(shape=expected):
                inventory = copy.deepcopy(self.inventory)
                mutate(inventory)
                raw = json.dumps(inventory, ensure_ascii=False).encode('utf-8')
                digest = hashlib.sha256(raw).hexdigest()
                bindings = copy.deepcopy(self.bindings)
                bindings['inventory_file_sha256'] = digest
                with patch.object(graph, 'INVENTORY_HASH', digest):
                    with self.assertRaisesRegex(ValueError, expected):
                        graph.build_report(raw, bindings)

    def test_missing_reference_metadata_and_nonobject_bindings_fail_closed(self):
        for bad in (None, [], {'bindings': []}):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                graph.build_report(self.raw, bad)
        bad = copy.deepcopy(self.bindings)
        bad['bindings'][0] = None
        with self.assertRaisesRegex(ValueError, 'binding'):
            graph.build_report(self.raw, bad)
        bad = copy.deepcopy(self.bindings)
        del bad['limitations_and_discrepancies']
        with self.assertRaisesRegex(ValueError, 'limitations'):
            graph.build_report(self.raw, bad)

    def test_invalid_and_mismatched_inputs_fail_closed(self):
        report = graph.build_report(self.raw, self.bindings)
        for value in (None, True, 0, 101, 1.0, '1'):
            with self.subTest(value=value), self.assertRaises(ValueError): graph.resolve(report, value)
        for value in (True, 0, 101, 1.0, '1'):
            with self.subTest(nested=value), self.assertRaises(ValueError): graph.resolve(report, 81, value)
        for parent in (1, 80):
            with self.subTest(parent=parent), self.assertRaises(ValueError): graph.resolve(report, parent, 1)
        for field, value in [('inventory_file_sha256', '0'*64), ('parent_specific_href', '#wrong'), ('inventory_page_response_sha256', '0'*64)]:
            bad = copy.deepcopy(self.bindings); bad[field] = value
            with self.subTest(field=field), self.assertRaises(ValueError): graph.build_report(self.raw, bad)
        bad = copy.deepcopy(self.bindings); bad['bindings'][1]['row_text_sha256'] = '0'*64
        with self.assertRaises(ValueError): graph.build_report(self.raw, bad)
        bad = copy.deepcopy(self.bindings); bad['link_text_href_sha256'][1] = '0'*64
        with self.assertRaises(ValueError): graph.build_report(self.raw, bad)
        with self.assertRaises(ValueError): graph.build_report(self.raw + b' ', self.bindings)

if __name__ == '__main__': unittest.main()
