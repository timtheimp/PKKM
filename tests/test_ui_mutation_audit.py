import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / 'tools' / 'audit_ui_mutations.py'


class UiMutationAuditTests(unittest.TestCase):
    def test_pointer_aliases_are_reported_but_const_pointers_are_not(self):
        source = '''auto* writable = &kingdom;
const auto* readonly = &kingdom;
auto *draft = &settlement_draft[0];
// auto* ignored = &kingdom;
'''
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'fixture.cpp'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([sys.executable, str(TOOL), str(path)], capture_output=True, text=True, check=True)
            report = json.loads(result.stdout)
        self.assertEqual(report['counts']['mutable_pointer_alias'], 2)
        self.assertEqual([item['line'] for item in report['findings']
                          if item['kind'] == 'mutable_pointer_alias'], [1, 3])

    def test_fixture_inventory_and_cli_json(self):
        source = '''// kingdom.fake = 9;
const char* s = "settlement_draft.clear()";
kingdom = candidate;
kingdom.turn += 1;
++kingdom.unrest;
settlement_draft[0].name = "new";
settlement_draft.push_back(city);
const auto &read = kingdom;
auto &alias = settlement_draft[0];
update(kingdom, settlement_draft[0]);
if (kingdom.turn == 2) observe(kingdom.turn);
'''
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'fixture.cpp'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([sys.executable, str(TOOL), str(path)], capture_output=True, text=True, check=True)
            report = json.loads(result.stdout)
        self.assertEqual(report['counts']['direct_mutation'], 5)
        self.assertEqual(report['counts']['mutable_reference'], 1)
        self.assertGreaterEqual(report['counts']['potential_call_argument'], 3)
        self.assertEqual([x['line'] for x in report['findings'] if x['kind'] == 'direct_mutation'], [3, 4, 5, 6, 7])
        self.assertTrue(report['limitations'])


if __name__ == '__main__':
    unittest.main()
