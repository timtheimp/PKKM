import pathlib
import unittest
from source_contract_tools import between, function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')


class DashboardAdvanceFailClosed(unittest.TestCase):
    def test_manual_advance_is_guarded_before_and_after_confirmation(self):
        command = function_body(SOURCE, 'command')
        branch = between(command, '} else if (id == kAdvanceTurn) {', '} else if (id == kEditInputs)')
        guard = 'guard_auto_city_stock_before_advance(window, kingdom)'
        pre_workflow_guard = index_of(command, 'if (id == kAdvanceTurn && !guard_document_workflows(window)) return;')
        pre_stock_guard = index_of(command, f'if (id == kAdvanceTurn && !{guard}) return;')
        prompt = index_of(command, 'MessageBoxW(window, prompt.c_str(), L"Advance Turn"')
        post_stock_guard = command.rindex(guard)
        advance = index_of(command, 'pkkm::advance_turn(kingdom)')
        self.assertLess(pre_workflow_guard, pre_stock_guard)
        self.assertLess(pre_stock_guard, prompt)
        self.assertLess(prompt, post_stock_guard)
        self.assertLess(post_stock_guard, advance)
        self.assertLess(index_of(branch, 'IDYES'), index_of(branch, 'dashboard_has_open_workflows(window)'))
        self.assertLess(index_of(branch, 'dashboard_has_open_workflows(window)'), index_of(branch, 'pkkm::advance_turn(kingdom)'))
        self.assertLess(branch.rindex('confirmed_document'), branch.index('pkkm::advance_turn(kingdom)'))
        self.assertIn('confirmed_turn', branch)
        self.assertIn('current_path != confirmed_path', branch)
        self.assertIn('Previous checklist history will be preserved.', branch)
        self.assertNotIn('reset_open_turn_checklist()', branch)
        self.assertNotIn('collect_dashboard_upkeep_acknowledgements', command)
        self.assertNotIn('has_claimed_hex', command)


if __name__ == '__main__':
    unittest.main()
