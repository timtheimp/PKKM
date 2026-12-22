import pathlib
import unittest
from source_contract_tools import between, function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class PendingStockRecoveryResize(unittest.TestCase):
    def test_recovered_context_invalidates_all_previews(self):
        proc = function_body(SOURCE, 'manual_stock_proc')
        timer = between(proc, 'case WM_TIMER:', 'case WM_COMMAND:')
        for status in ('kManualStockSpellStatus', 'kManualStockArmorStatus',
                       'kManualStockWeaponStatus', 'kManualStockWondrousStatus',
                       'kManualStockEyesStatus', 'kManualStockBeltStatus',
                       'kManualStockBodyStatus', 'kManualStockChestStatus',
                       'kManualStockHeadStatus', 'kManualStockFeetStatus',
                       'kManualStockNeckStatus', 'kManualStockShouldersStatus',
                       'kManualStockHandStatus', 'kManualStockWristsStatus',
                       'kManualStockSlotlessStatus'):
            self.assertIn(status, timer)
        self.assertIn('if (!validate_manual_stock_preview_context())', timer)
        self.assertIn('manual_stock_previewed_rod.reset();', timer)
        self.assertIn('manual_stock_preview_context_ready = false;', timer)
        self.assertIn('KillTimer(window, 1);', timer)
        self.assertIn('Preview invalidated.', timer)

    def test_resize_recomputes_scroll_range_and_clamps_position(self):
        proc = function_body(SOURCE, 'manual_stock_proc')
        size_handler = between(proc, 'case WM_SIZE:', 'case WM_VSCROLL:')
        self.assertIn('update_manual_stock_scrollbar(window);', size_handler)
        scrollbar = function_body(SOURCE, 'update_manual_stock_scrollbar')
        self.assertIn('GetClientRect(window, &client)', scrollbar)
        self.assertIn('info.nMax = std::max(1, manual_stock_content_height) - 1;', scrollbar)
        self.assertIn('info.nPage = static_cast<UINT>', scrollbar)
        self.assertIn('manual_stock_scroll_y = std::clamp(manual_stock_scroll_y, 0, max_position);', scrollbar)
        self.assertIn('ScrollWindowEx(window, 0, previous_position - manual_stock_scroll_y', scrollbar)
        self.assertIn('SetScrollInfo(window, SB_VERT, &info, TRUE)', scrollbar)

if __name__ == '__main__': unittest.main()
