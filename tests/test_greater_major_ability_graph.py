import copy
import json
import unittest
from pathlib import Path
from tools import magic_item_other_weapon_graph as parents
from tools import greater_major_ability_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class GreaterMajorGraphTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        bindings = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        cls.report = parents.build_report(raw, bindings)
        cls.tables = json.loads(raw)['pages'][12]['tables']

    def test_all_rolls_and_no_mutation(self):
        before = copy.deepcopy(self.report)
        for parent in range(1, 101):
            if not 21 <= parent <= 80:
                self.assertEqual(graph.resolve(self.report, parent)['status'], 'pending_unsupported')
                continue
            for bonus in (1, 2, 3, 4):
                allowed = ([1] if parent <= 30 or 52 <= parent <= 59 else [2] if parent <= 38 or 60 <= parent <= 67 else [3] if parent <= 46 or 68 <= parent <= 71 else [4] if parent <= 51 or 72 <= parent <= 74 else [4, 1] if parent <= 77 else [3, 2])
                if bonus not in allowed:
                    with self.assertRaises(ValueError): graph.resolve(self.report, parent, bonus, 'melee', 1)
                    continue
                for roll in range(1, 101):
                    result = graph.resolve(self.report, parent, bonus, 'melee', roll)
                    if bonus == 4:
                        self.assertEqual(result['status'], 'pending_missing_plus4_fragment')
                        self.assertNotIn('ability', result)
                    else:
                        self.assertEqual(result['status'], 'pending_unverified_route')
                        self.assertEqual(result['ability']['table_index'], bonus + 8)
                        rows = []
                        for row in self.tables[bonus + 8]['rows'][1:]:
                            parts = row['cells'][0]['text'].replace('—', '-').split('-')
                            if all(p.isdecimal() for p in parts) and int(parts[0]) <= roll <= int(parts[-1]): rows.append(row)
                        self.assertEqual(result['ability']['row'], rows[0])
                    self.assertEqual(result['parent_source']['table_index'], 8)
        self.assertEqual(self.report, before)

    def test_validation_and_manual_choices(self):
        self.assertEqual(graph.resolve(self.report, 21)['status'], 'pending_ability_selection')
        self.assertEqual(graph.resolve(self.report, 21, 1)['status'], 'pending_weapon_category')
        self.assertEqual(graph.resolve(self.report, 21, 1, 'melee')['status'], 'pending_nested_roll')
        for category in ('ranged', 'ammunition'):
            self.assertEqual(graph.resolve(self.report, 21, 1, category, 1)['status'], 'pending_unverified_route')
        for args in ((0,), (101,), (True,), (21, True), (21, 1, None, 1), (20, 1), (21, 1, 'bad'), (21, 1, 'melee', 0), (21, 1, 'melee', True)):
            with self.assertRaises(ValueError): graph.resolve(self.report, *args)
        modified = copy.deepcopy(self.report)
        modified['pairs'][4]['parent']['rows'][2]['source_row']['cells'][1]['links'][0]['href'] = '#wrong'
        with self.assertRaises(ValueError): graph.resolve(modified, 21, 1, 'melee', 1)

if __name__ == '__main__': unittest.main()
