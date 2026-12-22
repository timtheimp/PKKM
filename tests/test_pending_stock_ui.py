import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class PendingStockUI(unittest.TestCase):
    def test_resolution_is_staged_and_guarded(self):
        self.assertIn('Resolve Pending...', SOURCE)
        body = function_body(SOURCE, 'manual_stock_proc')
        commit_start = index_of(body, 'else if (LOWORD(wparam) == kManualStockCommit')
        commit_end = body.index('case WM_CLOSE', commit_start)
        commit = body[commit_start:commit_end]
        self.assertIn('validate_manual_stock_preview_context()', commit)
        self.assertIn('std::optional<int> price', commit)
        self.assertIn('pkkm::resolve_manual_magic_item_stock(candidate', commit)
        self.assertIn('settlement_draft[static_cast<std::size_t>(manual_stock_settlement_index)]', commit)
        self.assertIn('std::move(candidate.settlements', commit)
        self.assertNotIn('save_active_settlement', commit)

    def test_target_is_shown_and_selection_change_rejected_before_saving(self):
        opener = function_body(SOURCE, 'open_pending_spell_preview')
        self.assertIn('manual_stock_snapshot.name', opener)
        self.assertIn('manual_stock_target_snapshot.tier', opener)
        self.assertIn('manual_stock_target_snapshot.slot_index', opener)
        self.assertIn('resolution_title.c_str()', opener)
        validator = function_body(SOURCE, 'validate_manual_stock_preview_context')
        self.assertIn('manual_stock_settlement_index', validator)
        self.assertIn('manual_stock_stock_index', validator)
        self.assertIn('manual_stock_target_snapshot', validator)
        self.assertIn('stock_snapshot_matches', validator)

    def test_legacy_id_requires_apply_before_opening(self):
        body = function_body(SOURCE, 'open_pending_spell_preview')
        self.assertIn('city.id.empty()', body)
        self.assertIn('Apply this legacy settlement once', body)
        self.assertLess(index_of(body, 'city.id.empty()'), index_of(body, 'CreateWindowExW'))

    def test_unknown_price_is_reported(self):
        body = function_body(SOURCE, 'refresh_magic_stock_list')
        self.assertIn('stock.price_known', body)
        self.assertIn('price unknown', body)
        self.assertIn('std::to_wstring(stock.price_gp)', body)

if __name__ == '__main__':
    unittest.main()
