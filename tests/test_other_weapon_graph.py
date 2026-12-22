import copy
import json
import unittest
from pathlib import Path
from tools import magic_item_other_weapon_graph as graph

ROOT = Path(__file__).resolve().parents[1]

class OtherWeaponGraphTests(unittest.TestCase):
    def test_all_pairs_and_rolls_follow_inventory_or_defer_gap(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        binding = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        report = graph.build_report(raw, binding)
        page = json.loads(raw)['pages'][12]
        for pair in binding['pairs']:
            tier = pair['tier']
            for parent in range(81, 101):
                for roll in range(1, 101):
                    result = graph.resolve(report, tier, parent, roll)
                    if tier == 'lesser medium' and 40 <= roll <= 44:
                        self.assertEqual(result['status'], 'pending_source_gap')
                    else:
                        self.assertEqual(result['status'], 'conditional_result')
                        row = page['tables'][pair['specific']['inventory_table_index']]['rows'][result['item']['row_index']]
                        self.assertEqual(result['item']['source_row'], row)
            self.assertEqual(graph.resolve(report, tier, 80)['status'], 'pending_unsupported')
            self.assertEqual(graph.resolve(report, tier, 81)['status'], 'pending_nested_roll')
            self.assertEqual(graph.resolve(report, tier, 100, 1)['status'], 'conditional_result')
        node = next(n for n in report['pairs'] if n['tier'] == 'greater medium')
        unrolled = [e['source_row']['cells'][1]['text'] for e in node['specific']['rows'] if e['condition']['type'] == 'unrolled']
        self.assertEqual(unrolled, ['Shard of Cocytus', 'Erratic blade'])

    def test_invalid_or_changed_source_rejected(self):
        raw = (ROOT / 'references/magic-item-link-inventory.json').read_bytes()
        binding = json.loads((ROOT / 'references/magic-item-other-weapon-bindings.json').read_text(encoding='utf-8'))
        report = graph.build_report(raw, binding)
        for value in (True, 0, 101, '1'):
            with self.assertRaises(ValueError): graph.resolve(report, 'greater minor', value)
            with self.assertRaises(ValueError): graph.resolve(report, 'greater minor', 81, value)
        with self.assertRaises(ValueError): graph.resolve(report, 'unknown', 81)
        bad = copy.deepcopy(binding)
        bad['pairs'][0]['specific']['row_text_sha256'] = '0' * 64
        with self.assertRaises(ValueError): graph.build_report(raw, bad)
        with self.assertRaises(ValueError): graph.build_report(raw + b' ', binding)

if __name__ == '__main__': unittest.main()
