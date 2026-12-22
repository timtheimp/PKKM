import pathlib
import unittest
from source_contract_tools import between, function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class DashboardAcknowledgements(unittest.TestCase):
    def test_dashboard_automatic_advance_is_blocked_pending_safe_integration(self):
        command = function_body(SOURCE, 'command')
        branch = between(command, '} else if (id == kAdvanceTurn) {', '} else if (id == kEditInputs)')
        guard = 'guard_auto_city_stock_before_advance(window, kingdom)'
        pre_guard = index_of(command, f'if (id == kAdvanceTurn && !{guard}) return;')
        prompt = index_of(command, 'MessageBoxW(window, prompt.c_str(), L"Advance Turn"')
        post_guard = command.rindex(guard)
        advance = index_of(command, 'pkkm::advance_turn(kingdom)')
        self.assertLess(pre_guard, prompt)
        self.assertLess(prompt, post_guard)
        self.assertLess(post_guard, advance)
        self.assertLess(index_of(branch, 'IDYES'), index_of(branch, guard))
        self.assertIn('if (!guard_auto_city_stock_before_advance(window, kingdom)) return;', branch)
        self.assertNotIn('collect_dashboard_upkeep_acknowledgements', command)

    def test_city_stock_guard_warns_and_fails_closed_for_unprocessed_stock(self):
        body = function_body(SOURCE, 'guard_auto_city_stock_before_advance')
        self.assertIn('auto_city_stock_unprocessed(state)', body)
        self.assertIn('auto_city_stock_blockers(state)', body)
        self.assertIn('temporarily unavailable', body)
        self.assertIn('return false;', body)
        self.assertNotIn('advance_turn(', body)

if __name__ == '__main__': unittest.main()
