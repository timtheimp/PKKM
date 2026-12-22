import copy
import json
import unittest
from pathlib import Path
from unittest.mock import patch
from tools import magic_item_other_weapon_graph as parents
from tools import lesser_major_ability_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class LesserMajorAbilityTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        cls.report = parents.build_report(raw, bindings)
        cls.tables = json.loads(raw)['pages'][12]['tables']

    def test_every_parent_and_nested_roll(self):
        before = copy.deepcopy(self.report)
        for parent in range(1, 101):
            if not 23 <= parent <= 80:
                self.assertEqual(graph.resolve(self.report, parent)['status'], 'pending_unsupported')
                continue
            index = 10 if parent <= 32 or 45 <= parent <= 56 else 11 if parent <= 44 else 9
            for roll in range(1, 101):
                result = graph.resolve(self.report, parent, 'melee', roll)
                self.assertEqual(result['status'], 'pending_unverified_route')
                self.assertTrue(result['routing_unverified'])
                self.assertEqual(result['parent_source']['table_index'], 7)
                self.assertEqual(result['ability']['table_index'], index)
                rows = []
                for row in self.tables[index]['rows'][1:]:
                    parts = row['cells'][0]['text'].replace('—', '-').split('-')
                    if all(p.isdecimal() for p in parts) and int(parts[0]) <= roll <= int(parts[-1]): rows.append(row)
                self.assertEqual(len(rows), 1)
                self.assertEqual(result['ability']['row'], rows[0])
        self.assertEqual(self.report, before)

    def test_choices_invalid_and_gap(self):
        self.assertEqual(graph.resolve(self.report, 23)['status'], 'pending_weapon_category')
        self.assertEqual(graph.resolve(self.report, 23, 'melee')['status'], 'pending_nested_roll')
        for category in ('ranged', 'ammunition'):
            self.assertEqual(graph.resolve(self.report, 23, category, 1)['status'], 'pending_unverified_route')
        for bad in (True, 0, 101, '1'):
            with self.assertRaises(ValueError): graph.resolve(self.report, bad)
            with self.assertRaises(ValueError): graph.resolve(self.report, 23, 'melee', bad)
        for args in ((23, None, 1), (22, 'melee', 1), (23, 'bad', 1)):
            with self.assertRaises(ValueError): graph.resolve(self.report, *args)
        with patch.object(graph.abilities, 'lookup', return_value={'status':'captured_source_gap','row':None,'binding':{'anchor_name':'table-plus2-weapon-abilities'}}):
            self.assertEqual(graph.resolve(self.report, 23, 'melee', 1)['status'], 'pending_source_gap')

    def test_tampered_parent_link_is_rejected(self):
        report = copy.deepcopy(self.report)
        report['pairs'][3]['parent']['rows'][2]['source_row']['cells'][1]['links'][0]['href'] = '#wrong'
        with self.assertRaisesRegex(ValueError, 'link mismatch'): graph.resolve(report, 23, 'melee', 1)

if __name__ == '__main__': unittest.main()
