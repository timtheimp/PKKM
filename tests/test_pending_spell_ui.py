import pathlib
import re
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')


def extract_function_body(source: str, func_name: str) -> str:
    """Extract a function body by finding the function and matching braces."""
    search_from = 0
    while (start := source.find(func_name, search_from)) != -1:
        brace_pos = source.find('{', start)
        semicolon_pos = source.find(';', start)
        if brace_pos == -1:
            return ""
        if semicolon_pos != -1 and semicolon_pos < brace_pos:
            search_from = semicolon_pos + 1
            continue
        depth = 0
        for i in range(brace_pos, len(source)):
            if source[i] == '{':
                depth += 1
            elif source[i] == '}':
                depth -= 1
                if depth == 0:
                    return source[start:i+1]
        return ""
    return ""


def extract_dialog_body(source: str, proc_name: str) -> str:
    """Extract a dialog procedure body."""
    return extract_function_body(source, proc_name)


class PendingSpellUI(unittest.TestCase):
    def test_preview_is_explicit_and_read_only(self):
        body = extract_function_body(SOURCE, 'void preview_manual_stock_spell(')
        self.assertIn('preview_pending_spell_level(', body)
        self.assertIn('manager_text(window, kManualStockSpellRoll)', body)
        self.assertIn('manual_stock_spell_profile', body)
        self.assertIn('manual_stock_spell_profile = kingdom.spell_item_source_profile', SOURCE)
        self.assertNotIn('resolve_manual_magic_item_stock', body)
        self.assertNotIn('settlement_draft =', body)
        self.assertIn('source_url', body)
        self.assertIn('spell_selection_required', body)
        self.assertIn('catch (const std::exception&', body)

    def test_preview_rejects_stale_target_profile_and_unsaved_form(self):
        guard = extract_function_body(SOURCE, 'bool validate_manual_stock_preview_context(')
        self.assertTrue(guard.startswith('bool validate_manual_stock_preview_context('),
                        'preview context validator must return bool')
        for condition in ('settlement_baseline_matches_live(manual_stock_snapshot)', 'settlement_form_matches_snapshot(manual_stock_snapshot)',
                          'settlement_active_index != manual_stock_settlement_index',
                          'kingdom.spell_item_source_profile != manual_stock_spell_profile',
                          'settlement_state_matches(manual_stock_snapshot', 'kMagicStockList',
                          'stock_snapshot_matches('):
            self.assertIn(condition, guard)
        self.assertNotIn('save_active_settlement(', guard)
        body = extract_function_body(SOURCE, 'void preview_manual_stock_spell(')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('preview_pending_spell_level('))

    def test_scaffold_uses_typed_snapshot_and_reports_caught_error(self):
        baseline = extract_function_body(SOURCE, 'bool settlement_baseline_matches_live(')
        self.assertIn('const pkkm::Settlement&', baseline)
        self.assertIn('settlement_draft_matches_live()', baseline)
        preview = extract_function_body(SOURCE, 'void preview_manual_stock_spell(')
        self.assertIn('catch (const std::exception& error)', preview)
        self.assertIn('error.what()', preview)
        self.assertIn('manual_stock_class.lpfnWndProc = manual_stock_proc', SOURCE)
        self.assertIn('kPreviewManualStockSpell', SOURCE)

    def test_visible_preview_invalidated_after_context_drift(self):
        dialog = extract_dialog_body(SOURCE, 'LRESULT CALLBACK manual_stock_proc(')
        self.assertIn('SetTimer(', dialog)
        self.assertIn('case WM_TIMER:', dialog)
        self.assertIn('validate_manual_stock_preview_context(', dialog)
        self.assertIn('kManualStockSpellStatus', dialog)
        self.assertIn('KillTimer(', dialog)

    def test_controls_and_ids(self):
        dialog = extract_dialog_body(SOURCE, 'LRESULT CALLBACK manual_stock_proc(')
        for text in ('kManualStockSpellRoll', 'kManualStockSpellPreview', 'kManualStockSpellStatus', 'Preview spell level'):
            self.assertIn(text, dialog)
        ids = re.findall(r'constexpr int (k\w+) = (\d+);', SOURCE)
        for name, value in ids:
            if name.startswith('kManualStock') and name != 'kManualStockWondrousContentHeight':
                self.assertEqual(1, sum(v == value for _, v in ids), (name, value))

    def test_settlement_stock_and_inventory_controls_have_distinct_ids(self):
        ids = dict((name, value) for name, value in re.findall(
            r'constexpr int (k\w+) = (\d+);', SOURCE))
        self.assertNotEqual(ids['kInventoryDescription'], ids['kMagicStockList'])


if __name__ == '__main__':
    unittest.main()
