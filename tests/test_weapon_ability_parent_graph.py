import copy
import json
import unittest
from pathlib import Path
from tools import magic_item_other_weapon_graph as parents
from tools import weapon_ability_parent_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class WeaponAbilityParentGraphTests(unittest.TestCase):
    def test_greater_minor_melee_parent_and_nested_rolls(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        report = parents.build_report(raw, bindings)
        snapshot = copy.deepcopy(report)
        page = json.loads(raw)['pages'][12]
        for parent in range(54, 81):
            for roll in range(1, 101):
                result = graph.resolve(report, parent, 'melee', roll)
                self.assertEqual(result['status'], 'pending_unverified_route')
                self.assertEqual(result['routing'], 'gm_selected_conditional_reference')
                self.assertTrue(result['routing_unverified'])
                self.assertEqual(result['parent']['source_row'], page['tables'][4]['rows'][3])
                self.assertEqual(result['parent_source']['table_index'], 4)
                self.assertEqual(result['ability']['binding']['inventory_table_index'], 9)
                self.assertEqual(result['ability']['roll'], roll)
                matches = []
                for row in page['tables'][9]['rows'][1:]:
                    label = row['cells'][0]['text'].replace('—', '-')
                    parts = label.split('-')
                    if all(part.isdecimal() for part in parts):
                        lo, hi = int(parts[0]), int(parts[-1])
                        if lo <= roll <= hi:
                            matches.append(row)
                self.assertEqual(result['ability']['row'], matches[0])
        self.assertEqual(report, snapshot)

    def test_tampered_parent_href_is_rejected(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        report = parents.build_report(raw, bindings)
        row = report['pairs'][0]['parent']['rows'][2]['source_row']
        row['cells'][1]['links'][0]['href'] = '#table-plus1-ranged-weapon-abilities'
        with self.assertRaisesRegex(ValueError, 'parent ability link mismatch'):
            graph.resolve(report, 54, 'melee', 1)

    def test_unresolved_choices_and_invalid_inputs(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        report = parents.build_report(raw, bindings)
        self.assertEqual(graph.resolve(report, 54)['status'], 'pending_weapon_category')
        self.assertEqual(graph.resolve(report, 54, 'ranged', 1)['status'], 'pending_unverified_route')
        self.assertEqual(graph.resolve(report, 54, 'melee')['status'], 'pending_nested_roll')
        self.assertEqual(graph.resolve(report, 53)['status'], 'pending_unsupported')
        self.assertEqual(graph.resolve(report, 81)['status'], 'pending_unsupported')
        for bad in (True, 0, 101, '1'):
            with self.assertRaises(ValueError): graph.resolve(report, bad)
            with self.assertRaises(ValueError): graph.resolve(report, 54, 'melee', bad)
        with self.assertRaises(ValueError): graph.resolve(report, 54, 'invalid', 1)
        with self.assertRaises(ValueError): graph.resolve(report, 53, 'melee', 1)

if __name__ == '__main__': unittest.main()
