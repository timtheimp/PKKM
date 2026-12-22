import pathlib
import unittest
from source_contract_tools import between, function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class PendingStockNavigation(unittest.TestCase):
    def test_modeless_navigation_and_focus_visibility(self):
        loop = function_body(SOURCE, 'wWinMain')
        dispatch = index_of(loop, 'IsDialogMessageW(manual_stock_window, &message)')
        focus_visibility = index_of(loop, 'manual_stock_ensure_focus_visible(manual_stock_window)')
        self.assertLess(dispatch, focus_visibility)
        self.assertLess(focus_visibility, loop.index('continue;', focus_visibility))
        preview = function_body(SOURCE, 'open_pending_spell_preview')
        self.assertIn('WS_EX_CONTROLPARENT', preview)
        proc = function_body(SOURCE, 'manual_stock_proc')
        create = between(proc, 'case WM_CREATE:', 'case WM_SIZE:')
        self.assertIn('WS_TABSTOP', create)
        self.assertIn('kManualStockSpellStatus', create)
        self.assertIn('kManualStockArmorStatus', create)
        commands = between(proc, 'case WM_COMMAND:', 'case WM_CLOSE:')
        escape_cancel = between(commands, 'else if (LOWORD(wparam) == IDCANCEL',
                                 'else if (LOWORD(wparam) == kManualStockCancel')
        self.assertIn('HIWORD(wparam) == 0 && lparam == 0', escape_cancel)
        self.assertIn('DestroyWindow(window);', escape_cancel)

    def test_wheel_and_stale_error_are_handled(self):
        proc = function_body(SOURCE, 'manual_stock_proc')
        self.assertIn('case WM_MOUSEWHEEL:', proc)
        self.assertIn('WHEEL_DELTA', proc)
        timer = between(proc, 'case WM_TIMER:', 'case WM_COMMAND:')
        self.assertIn('validate_manual_stock_preview_context()', timer)

if __name__ == '__main__': unittest.main()
