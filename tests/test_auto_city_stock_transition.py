import pathlib
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class AutoStockTransitionTest(unittest.TestCase):
    def test_checklist_applies_candidate_before_generating_and_committing(self):
        body = function_body(SOURCE, 'apply_turn_checklist')
        self.assertIn('pkkm::Kingdom candidate = kingdom', body)
        self.assertIn('const bool wants_magic_complete', body)
        self.assertLess(body.index('staged_completed.erase'), body.index('pkkm::complete_magic_item_upkeep(candidate'))
        self.assertLess(body.index('pkkm::complete_magic_item_upkeep(candidate'), body.index('kingdom = std::move(candidate)'))
        self.assertLess(body.index('pkkm::validate_city_stock_option_change(kingdom, candidate)'), body.index('kingdom = std::move(candidate)'))
        self.assertIn('if (advance && !guard_auto_city_stock_before_advance(window, candidate)) return;', body)

if __name__ == '__main__': unittest.main()
