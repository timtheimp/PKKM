import unittest
from pathlib import Path
from source_contract_tools import function_body

SOURCE = (Path(__file__).resolve().parents[1] / 'src' / 'windows_app.cpp').read_text(encoding='utf-8')

class CommissionPickerUiTests(unittest.TestCase):
    def test_new_commission_flow_uses_gp_preview_and_apply_api(self):
        controls_start = SOURCE.index('void create_turn_action_controls(')
        controls_end = SOURCE.index('L"Commission history"', controls_start)
        controls = SOURCE[controls_start:controls_end]
        commission_logic = '\n'.join(function_body(SOURCE, name) for name in (
            'preview_commission_dialog', 'commission_source_assertion', 'apply_commission_dialog'))
        self.assertIn('kCommissionMarketPrice', controls)
        self.assertIn('market price (gp)', controls.lower())
        self.assertIn('pkkm::preview_market_price_commission', commission_logic)
        self.assertIn('pkkm::apply_market_price_commission', commission_logic)
        self.assertNotIn('pkkm::preview_commission(kingdom, values.item_name', commission_logic)
        self.assertNotIn('pkkm::apply_commission_selected(kingdom', commission_logic)
        self.assertIn('1 BP minimum', controls)
        self.assertIn('No Unrest', controls)
        self.assertIn('round', controls.lower())

    def test_commission_controls_are_tab_reachable_and_scroll_into_view(self):
        controls_start = SOURCE.index('void create_turn_action_controls(')
        controls_end = SOURCE.index('L"Commission history"', controls_start)
        controls = SOURCE[controls_start:controls_end]
        for name in ('kCommissionItem', 'kCommissionRecipient', 'kCommissionMarketPrice',
                     'kCommissionCrafters', 'kCommissionApply', 'kCommissionPreview', 'kCommissionPicker'):
            prefix = controls[:controls.index(name)]
            create = prefix[prefix.rfind('CreateWindowExW'):]
            self.assertIn('WS_TABSTOP', create, name)
        loop = SOURCE[SOURCE.index('while (GetMessageW(&message'):]
        self.assertIn('turn_actions_handle_tab', loop)
        helper = SOURCE[SOURCE.index('bool turn_actions_handle_tab('):SOURCE.index('LRESULT CALLBACK turn_actions_proc')]
        self.assertIn('turn_actions_tab_order', helper)
        self.assertIn('scroll_turn_actions_to', helper)

    def test_picker_is_reference_only_and_stages_name(self):
        self.assertIn('#include "pkkm/commission_catalog.hpp"', SOURCE)
        picker = function_body(SOURCE, 'show_commission_reference_picker')
        self.assertIn('pkkm::commission_reference_catalog()', picker)
        self.assertIn('TPM_RETURNCMD', picker)
        self.assertIn('SetWindowTextW(GetDlgItem(window, kCommissionItem)', picker)
        self.assertNotIn('kingdom', picker)
        self.assertIn('SetWindowTextW(GetDlgItem(window, kCommissionMarketPrice), L"")', picker)
        self.assertIn('invalidate_commission_preview(window', picker)
        invalidation = function_body(SOURCE, 'invalidate_commission_preview')
        self.assertIn('kCommissionStatus', invalidation)
        self.assertIn('SetWindowTextW(control, status.c_str())', invalidation)
        self.assertIn('Limited item and armor reference', picker)
        self.assertNotIn('four reviewed staffs only', picker)
        self.assertIn('Craft eligibility and BP cost are manual', picker)
        self.assertIn('Named items: market gp; armor: base gp', picker)
        self.assertIn('if (choice >=', picker)

    def test_selected_identity_is_invalidated_and_applied_explicitly(self):
        self.assertIn('struct CommissionSelection', SOURCE)
        input_change = function_body(SOURCE, 'handle_commission_input_change')
        source_assertion = function_body(SOURCE, 'commission_source_assertion')
        apply = function_body(SOURCE, 'apply_commission_dialog')
        self.assertIn('if (HIWORD(wparam) != EN_CHANGE) return false;', input_change)
        self.assertIn('commission_selection.document != document_generation', source_assertion)
        self.assertIn('commission_selection.name != values.item_name', source_assertion)
        self.assertIn('item->market_price_gp != values.market_price_gp', source_assertion)
        self.assertIn('commission_selection.clear()', input_change)
        self.assertIn('commission_source_assertion(values)', apply)
        self.assertIn('pkkm::apply_market_price_commission', apply)
        self.assertNotIn('pkkm::apply_commission_selected(kingdom', apply)
        self.assertNotIn('pkkm::apply_commission(kingdom, values.item_name', apply)
        proc = function_body(SOURCE, 'turn_actions_proc')
        self.assertIn('handle_commission_input_change(window, wparam, lparam)', proc)

    def test_existing_item_remains_editable_and_picker_is_routed(self):
        self.assertIn('kCommissionPicker', SOURCE)
        self.assertIn('show_commission_reference_picker(window)', SOURCE)
        self.assertIn('preview_commission_dialog(window)', SOURCE)
        self.assertIn('L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,\n        105, 1768', SOURCE)

if __name__ == '__main__':
    unittest.main()
