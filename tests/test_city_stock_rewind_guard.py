import pathlib
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class CityStockRewindGuard(unittest.TestCase):
    def test_staged_progress_uses_domain_guard_before_commit(self):
        body = function_body(SOURCE, 'apply_turn_checklist')
        self.assertIn('pkkm::validate_city_stock_option_change(kingdom, candidate)', body)
        self.assertLess(body.index('pkkm::validate_city_stock_option_change(kingdom, candidate)'),
                        body.index('pkkm::validate(candidate)'))
        self.assertLess(body.index('pkkm::validate(candidate)'), body.index('kingdom = std::move(candidate)'))

if __name__ == '__main__': unittest.main()
