import unittest
from pathlib import Path
from source_contract_tools import function_body

SOURCE = (Path(__file__).resolve().parents[1] / 'src' / 'windows_app.cpp').read_text(encoding='utf-8')

class CommissionArmorPickerTests(unittest.TestCase):
    def test_picker_distinguishes_named_market_prices_from_armor_base_prices(self):
        picker = function_body(SOURCE, 'show_commission_reference_picker')
        self.assertIn('Named items: market gp; armor: base gp', picker)
        self.assertNotIn('reviewed staffs and ring', picker)

    def test_armor_reference_is_informational_and_preserves_draft(self):
        self.assertIn('#include "pkkm/commission_armor_reference.hpp"', SOURCE)
        helper = function_body(SOURCE, 'show_commission_armor_reference')
        self.assertIn('pkkm::commission_armor_enhancement_reference(bonus)', helper)
        for field in ('base_price_gp', 'source_url', 'source_sha256', 'captured_at_utc', 'table_index', 'row_index'):
            self.assertIn('reference.' + field, helper)
        self.assertIn('not an item price', helper)
        self.assertIn('MessageBoxW', helper)
        self.assertNotIn('kCommissionItem', helper)
        self.assertNotIn('kCommissionCost', helper)
        self.assertNotIn('kingdom', helper)
        picker = function_body(SOURCE, 'show_commission_reference_picker')
        self.assertIn('Armor enhancement reference', picker)
        self.assertIn('show_commission_armor_reference(window', picker)
        self.assertIn('bonus <= 5', picker)

if __name__ == '__main__':
    unittest.main()
