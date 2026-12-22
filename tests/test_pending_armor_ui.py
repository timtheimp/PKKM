import pathlib
import re
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class PendingArmorUI(unittest.TestCase):
    def test_preview_is_explicit_guarded_and_read_only(self):
        body = function_body(SOURCE, 'preview_manual_stock_armor')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('preview_pending_armor('))
        for token in ('kManualStockArmorChoice', 'CB_GETCURSEL', 'kManualStockArmorRoll', 'std::nullopt', 'result.parent', 'result.item', 'result.unresolved', 'format_pending_armor_provenance', 'catch (const std::exception&'):
            self.assertIn(token, body)
        for token in ('resolve_manual_magic_item_stock', 'settlement_draft ='):
            self.assertNotIn(token, body)

    def test_parent_reference_shows_saved_roll_and_manual_boundary(self):
        body = function_body(SOURCE, 'preview_manual_stock_armor')
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('stock.tier', 'stock.audit->variant', 'selected == 0', 'Saved parent d100', 'result.unresolved'):
            self.assertIn(token, body)
        self.assertIn('Armor parent reference - all tiers (read-only)', dialog)
        self.assertIn('Lesser-minor armor and greater-minor, medium, or major specific d100', dialog)
        self.assertIn('Shield routing may be unresolved', dialog)
        self.assertNotIn('Greater-major armor reference (read-only)', dialog)

    def test_reference_price_has_ungrouped_copyable_value(self):
        body = function_body(SOURCE, 'preview_manual_stock_armor')
        self.assertIn('Source price:', body)
        self.assertIn('Copyable price (gp):', body)
        self.assertIn('ungroup_reference_price(', body)
        self.assertIn('copyable_price != L"unavailable - verify source"', body)
        self.assertIn('if (numeric_price)', body)
        self.assertNotIn('widen(result.item.price_gp) + L" gp | "', body)

    def test_armor_preview_dialog_scrolls_vertically_and_clamps(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        opener = function_body(SOURCE, 'open_pending_spell_preview')
        for token in ('WM_SIZE', 'WM_VSCROLL', 'WM_GETMINMAXINFO', 'manual_stock_scroll_enabled', 'update_manual_stock_scrollbar'):
            self.assertIn(token, dialog)
        for token in ('WS_THICKFRAME', 'WS_VSCROLL', 'manual_stock_scroll_enabled = wondrous_reference || armor_reference'):
            self.assertIn(token, opener)

    def test_local_input_checks_context_before_invalidation(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        self.assertIn('invalidate_manual_stock_preview(window', dialog)
        body = function_body(SOURCE, 'invalidate_manual_stock_preview')
        guard = body.index('if (!validate_manual_stock_preview_context())')
        unavailable = body.index('L"Preview unavailable:')
        invalidated = body.index('L"Inputs changed; preview again."')
        self.assertLess(guard, unavailable)
        self.assertLess(unavailable, invalidated)
        self.assertIn('EnableWindow(GetDlgItem(window, kManualStockArmorPreview), FALSE)', body)
        self.assertIn('return;', body)
        self.assertIn('Preview unavailable:', body)

    def test_inputs_and_context_invalidate_display(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('kManualStockArmorChoice', 'kManualStockArmorRoll', 'kManualStockArmorPreview', 'kManualStockArmorStatus', 'CBN_SELCHANGE', 'EN_CHANGE', 'case WM_TIMER:', 'validate_manual_stock_preview_context(', 'kManualStockCommit', 'kManualStockCancel'):
            self.assertIn(token, dialog)
        ids = re.findall(r'constexpr int (k\w+) = (\d+);', SOURCE)
        for name, value in ids:
            if name.startswith('kManualStock') and not name.endswith('ContentHeight'):
                self.assertEqual(1, sum(v == value for _, v in ids), (name, value))

if __name__ == '__main__':
    unittest.main()
