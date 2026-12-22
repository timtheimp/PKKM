import copy
import json
import unittest
from unittest.mock import patch
from pathlib import Path
from tools import magic_item_other_weapon_graph as parents
from tools import lesser_medium_ability_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class LesserMediumAbilityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        cls.report = parents.build_report(raw, bindings)
        cls.table = json.loads(raw)['pages'][12]['tables'][10]['rows']

    def test_all_rolls_preserve_rows_and_report(self):
        before = copy.deepcopy(self.report)
        for parent in range(57, 69):
            for roll in range(1, 101):
                result = graph.resolve(self.report, parent, 'melee', roll)
                self.assertEqual(result['status'], 'pending_unverified_route')
                self.assertEqual(result['ability']['binding']['inventory_table_index'], 10)
                hits = []
                for row in self.table[1:]:
                    parts = row['cells'][0]['text'].replace('—', '-').split('-')
                    if all(p.isdecimal() for p in parts) and int(parts[0]) <= roll <= int(parts[-1]): hits.append(row)
                self.assertEqual(result['ability']['row'], hits[0])
        self.assertEqual(self.report, before)
        self.assertTrue(any(r['cells'][0]['text'] == '–' for r in self.table))

    def test_manual_states_invalid_and_other_branches(self):
        self.assertEqual(graph.resolve(self.report, 57)['status'], 'pending_weapon_category')
        self.assertEqual(graph.resolve(self.report, 57, 'melee')['status'], 'pending_nested_roll')
        self.assertEqual(graph.resolve(self.report, 57, 'ranged', 2)['status'], 'pending_unverified_route')
        self.assertEqual(graph.resolve(self.report, 56)['status'], 'pending_unsupported')
        self.assertEqual(graph.resolve(self.report, 69)['status'], 'pending_unsupported')
        for bad in (True, 0, 101, '1'):
            with self.assertRaises(ValueError): graph.resolve(self.report, bad)
            with self.assertRaises(ValueError): graph.resolve(self.report, 57, 'melee', bad)
        with self.assertRaises(ValueError): graph.resolve(self.report, 57, None, 1)
        with self.assertRaises(ValueError): graph.resolve(self.report, 56, 'melee', 1)
        with self.assertRaises(ValueError): graph.resolve(self.report, 57, 'bogus', 1)

    def test_nested_gap_is_not_filled(self):
        gap = {'status': 'captured_source_gap', 'row': None,
               'binding': {'anchor_name': 'table-plus2-weapon-abilities'}}
        with patch.object(graph.abilities, 'lookup', return_value=gap):
            result = graph.resolve(self.report, 57, 'melee', 1)
        self.assertEqual(result['status'], 'pending_source_gap')
        self.assertIsNone(result['ability']['row'])

    def test_changed_parent_link_rejected(self):
        report = copy.deepcopy(self.report)
        report['pairs'][1]['parent']['rows'][5]['source_row']['cells'][1]['links'][0]['href'] = '#wrong'
        with self.assertRaisesRegex(ValueError, 'parent ability link mismatch'):
            graph.resolve(report, 57, 'melee', 1)

if __name__ == '__main__': unittest.main()
