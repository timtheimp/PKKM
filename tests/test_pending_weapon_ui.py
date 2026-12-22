import pathlib
import re
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class PendingWeaponUI(unittest.TestCase):
    def test_preview_is_guarded_read_only_and_shows_both_sources(self):
        body = function_body(SOURCE, 'preview_manual_stock_weapon')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('preview_pending_weapon('))
        for token in ('kManualStockWeaponRoll', 'std::optional<int> nested_roll;', 'preview_pending_weapon(stock, nested_roll)', 'result.parent_row_json', 'result.item_row_json', 'result.parent_provenance_json', 'result.nested_provenance_json', 'result.unresolved', 'stock.audit->item_roll', 'catch (const std::exception&'):
            self.assertIn(token, body)
        self.assertIn('Unresolved captured source outcome; see source provenance.', body)
        self.assertIn('result.item_row_json.empty()', body)
        for token in ('resolve_manual_magic_item_stock', 'settlement_draft =', 'confirm_pending_armor_resolution'):
            self.assertNotIn(token, body)

    def test_inputs_context_and_geometry(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        self.assertIn('Specific-weapon tables: all tiers; other branches remain manual.', dialog)
        self.assertNotIn('other weapon tiers and variants are unsupported', dialog)
        for token in ('kManualStockWeaponRoll', 'kManualStockWeaponPreview', 'kManualStockWeaponStatus', 'EN_CHANGE', 'Preview weapon', 'read-only', 'WM_TIMER'):
            self.assertIn(token, dialog)
        self.assertIn('const bool weapon_reference', dialog)
        self.assertIn('if (weapon_reference)', dialog)
        self.assertIn('validate_manual_stock_preview_context()', dialog)
        opener = function_body(SOURCE, 'open_pending_spell_preview')
        self.assertIn('const bool weapon_reference', opener)
        self.assertIn('manual_stock_target_snapshot.audit->source_profile == "d20pfsrd-all-captured"', opener)
        self.assertNotIn('weapon_reference ? WS_VSCROLL', opener)

    def test_stale_context_invalidates_weapon_preview_status(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        timer_case = dialog.split('case WM_TIMER:', 1)[1].split('case WM_COMMAND:', 1)[0]
        self.assertIn('GetDlgItem(window, kManualStockWeaponStatus)', timer_case)
        self.assertIn('Preview invalidated', timer_case)

if __name__ == '__main__': unittest.main()
