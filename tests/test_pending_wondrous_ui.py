import pathlib
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def timer_case(dialog):
    return dialog.split('case WM_TIMER:', 1)[1].split('case WM_COMMAND:', 1)[0]

class PendingWondrousUI(unittest.TestCase):
    def assert_wondrous_scroll_extent(self):
        self.assertIn('constexpr int kManualStockWondrousContentHeight = 6400;', SOURCE)
        opener = function_body(SOURCE, 'open_pending_spell_preview')
        self.assertIn('manual_stock_content_height = armor_reference', opener)
        self.assertIn('kManualStockWondrousContentHeight', opener)
        scrollbar = function_body(SOURCE, 'update_manual_stock_scrollbar')
        self.assertIn('info.nMax = std::max(1, manual_stock_content_height) - 1;', scrollbar)
        self.assertIn('manual_stock_scroll_y = std::clamp(manual_stock_scroll_y, 0, max_position);', scrollbar)
        self.assertIn('SetScrollInfo(window, SB_VERT, &info, TRUE)', scrollbar)

    def test_reference_is_explicit_guarded_and_read_only(self):
        body = function_body(SOURCE, 'preview_manual_stock_wondrous')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_type_reference('))
        for value in ('stock.state', 'stock.audit', 'stock.audit->category', 'Wondrous items', 'kManualStockWondrousRoll', 'result.range', 'result.item', 'result.fragment', 'result.fragment_status', 'result.source_url', 'result.table_heading', 'unresolved', 'not a stock route'):
            self.assertIn(value, body)
        for value in ('resolve_manual_magic_item_stock', 'settlement_draft =', 'confirm_pending_armor_resolution'):
            self.assertNotIn(value, body)

    def test_belt_reference_is_explicit_and_read_only(self):
        body = function_body(SOURCE, 'preview_manual_stock_belt')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_belt_reference('))
        for text in ('stock.state', 'stock.audit->category', 'kManualStockBeltTier', 'kManualStockBeltRoll', 'GM manual', 'No stock or audit changed'):
            self.assertIn(text, body)
        self.assertNotIn('settlement_draft =', body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for text in ('kManualStockBeltTier', 'kManualStockBeltRoll', 'kManualStockBeltPreview', 'kManualStockBeltStatus', 'CBN_SELCHANGE'):
            self.assertIn(text, dialog)

    def test_body_reference_controls_and_production_routing(self):
        self.assertIn('void preview_manual_stock_body(', SOURCE)
        body = function_body(SOURCE, 'preview_manual_stock_body')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_body_reference('))
        for value in ('kManualStockBodyTier', 'kManualStockBodyRoll', 'kManualStockBodyStatus', 'result.at("row")', 'source_url', 'not stock routing', 'No stock or audit changed'):
            self.assertIn(value, body)
        self.assertNotIn('resolve_manual_magic_item_stock', body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for value in ('kManualStockBodyTier', 'kManualStockBodyRoll', 'kManualStockBodyPreview', 'CBN_SELCHANGE', 'EN_CHANGE'):
            self.assertIn(value, dialog)
        self.assertIn('preview_manual_stock_body(window)', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockBodyStatus)', timer)
        self.assertIn('set_manager_text(window, kManualStockBodyStatus,', timer)

    def test_chest_reference_is_explicit_and_manual(self):
        self.assertIn('void preview_manual_stock_chest(', SOURCE)
        body = function_body(SOURCE, 'preview_manual_stock_chest')
        self.assertIn('wondrous_chest_reference(', body)
        self.assertIn('not stock routing', body)
        self.assertIn('source_url', body)
        self.assertIn('anchor', body)
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_chest_reference('))
        for token in ('stock.state', 'stock.audit->category', 'kManualStockChestTier', 'kManualStockChestRoll', 'result.at("row")', 'No stock or audit changed'):
            self.assertIn(token, body)

    def test_chest_controls_invalidation_and_scroll(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('kManualStockChestTier', 'kManualStockChestRoll', 'kManualStockChestPreview', 'kManualStockChestStatus', 'Preview Chest table', 'CBN_SELCHANGE', 'EN_CHANGE'):
            self.assertIn(token, dialog)
        self.assertIn('set_manager_text(window, kManualStockChestStatus, L"Inputs changed; preview again.")', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockChestStatus)', timer)
        self.assertIn('set_manager_text(window, kManualStockChestStatus,', timer)
        self.assertIn('preview_manual_stock_chest(window)', dialog)
        context = function_body(SOURCE, 'validate_manual_stock_preview_context')
        self.assertIn('settlement_baseline_matches_live(manual_stock_snapshot)', context)
        self.assertIn('stock_snapshot_matches(manual_stock_target_snapshot, draft_stock)', context)
        self.assert_wondrous_scroll_extent()

    def test_eyes_reference_and_routing(self):
        body = function_body(SOURCE, 'preview_manual_stock_eyes')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_eyes_reference('))
        for token in ('stock.state', 'stock.audit->category', 'kManualStockEyesTier', 'kManualStockEyesRoll', 'source_url', 'anchor', 'result.at("row")', 'not stock routing', 'No stock or audit changed'):
            self.assertIn(token, body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('kManualStockEyesTier', 'kManualStockEyesRoll', 'kManualStockEyesPreview', 'kManualStockEyesStatus', 'preview_manual_stock_eyes(window)'):
            self.assertIn(token, dialog)
        self.assertIn('set_manager_text(window, kManualStockEyesStatus, L"Inputs changed; preview again.")', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockEyesStatus)', timer)
        self.assert_wondrous_scroll_extent()

    def test_feet_reference_and_routing(self):
        self.assertIn('void preview_manual_stock_feet(', SOURCE)
        body = function_body(SOURCE, 'preview_manual_stock_feet')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_feet_reference('))
        for token in ('stock.state', 'stock.audit->category', 'kManualStockFeetTier', 'kManualStockFeetRoll', 'source_url', 'anchor', 'result.at("row")', 'not stock routing', 'No stock or audit changed'):
            self.assertIn(token, body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('kManualStockFeetTier', 'kManualStockFeetRoll', 'kManualStockFeetPreview', 'kManualStockFeetStatus', 'preview_manual_stock_feet(window)'):
            self.assertIn(token, dialog)
        self.assertIn('set_manager_text(window, kManualStockFeetStatus, L"Inputs changed; preview again.")', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockFeetStatus)', timer)
        self.assert_wondrous_scroll_extent()

    def test_head_reference_and_routing(self):
        body = function_body(SOURCE, 'preview_manual_stock_head')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_head_reference('))
        for token in ('stock.state', 'stock.audit->category', 'kManualStockHeadTier', 'kManualStockHeadRoll', 'source_url', 'anchor', 'result.at("row")', 'not stock routing', 'No stock or audit changed', 'href'):
            self.assertIn(token, body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for token in ('kManualStockHeadTier', 'kManualStockHeadRoll', 'kManualStockHeadPreview', 'kManualStockHeadStatus', 'preview_manual_stock_head(window)'):
            self.assertIn(token, dialog)
        self.assertIn('set_manager_text(window, kManualStockHeadStatus, L"Inputs changed; preview again.")', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockHeadStatus)', timer)
        self.assert_wondrous_scroll_extent()

    def test_neck_and_shoulders_reference_and_routing(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        timer = timer_case(dialog)
        context = function_body(SOURCE, 'validate_manual_stock_preview_context')
        for slot in ('Neck', 'Shoulders'):
            low = slot.lower()
            body = function_body(SOURCE, f'preview_manual_stock_{low}')
            self.assertLess(body.index('validate_manual_stock_preview_context('), body.index(f'wondrous_{low}_reference('))
            for token in ('source_url', 'anchor', 'caption', 'result.at("row")', 'href', 'No stock or audit changed'):
                self.assertIn(token, body)
            for suffix in ('Tier', 'Roll', 'Preview', 'Status'):
                self.assertIn(f'kManualStock{slot}{suffix}', dialog)
            self.assertIn(f'GetDlgItem(window, kManualStock{slot}Status)', timer)
            self.assertIn(f'set_manager_text(window, kManualStock{slot}Status,', timer)
            self.assertIn('settlement_window != manual_stock_owner_snapshot', context)

    def test_hand_and_wrists_reference_and_routing(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        timer = timer_case(dialog)
        context = function_body(SOURCE, 'validate_manual_stock_preview_context')
        for slot in ('Hand', 'Wrists'):
            low = slot.lower()
            body = function_body(SOURCE, f'preview_manual_stock_{low}')
            self.assertLess(body.index('validate_manual_stock_preview_context('), body.index(f'wondrous_{low}_reference('))
            for token in ('source_url', 'anchor', 'caption', 'result.at("row")', 'href',
                          'No stock or audit changed', 'Unresolved source gap'):
                self.assertIn(token, body)
            for suffix in ('Tier', 'Roll', 'Preview', 'Status'):
                self.assertIn(f'kManualStock{slot}{suffix}', dialog)
            self.assertIn(f'GetDlgItem(window, kManualStock{slot}Status)', timer)
            self.assertIn(f'set_manager_text(window, kManualStock{slot}Status,', timer)
            self.assertIn('settlement_window != manual_stock_owner_snapshot', context)

    def test_slotless_reference_is_guarded_and_manual(self):
        body = function_body(SOURCE, 'preview_manual_stock_slotless')
        self.assertLess(body.index('validate_manual_stock_preview_context('), body.index('wondrous_slotless_reference('))
        for token in ('source_url', 'anchor', 'caption', 'result.at("row")', 'href', 'Unresolved source gap', 'No stock or audit changed'):
            self.assertIn(token, body)
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for suffix in ('Tier', 'Roll', 'Preview', 'Status'):
            self.assertIn(f'kManualStockSlotless{suffix}', dialog)
        timer = timer_case(dialog)
        self.assertIn('GetDlgItem(window, kManualStockSlotlessStatus)', timer)
        self.assertIn('set_manager_text(window, kManualStockSlotlessStatus,', timer)

    def test_controls_invalidation_and_scroll(self):
        dialog = function_body(SOURCE, 'manual_stock_proc')
        for value in ('kManualStockWondrousRoll', 'kManualStockWondrousPreview', 'kManualStockWondrousStatus', 'Preview Wondrous Type', 'EN_CHANGE', 'WM_TIMER'):
            self.assertIn(value, dialog)
        self.assertIn('set_manager_text(window, kManualStockWondrousStatus, L"Inputs changed; preview again.")', dialog)
        timer = timer_case(dialog)
        self.assertIn('!validate_manual_stock_preview_context()', timer)
        self.assertIn('GetDlgItem(window, kManualStockWondrousStatus)', timer)

if __name__ == '__main__': unittest.main()
