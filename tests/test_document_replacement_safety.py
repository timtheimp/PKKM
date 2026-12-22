import pathlib
import unittest
from source_contract_tools import between, function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class DocumentReplacementSafety(unittest.TestCase):
    def test_close_cannot_destroy_owner_during_replacement(self):
        main = function_body(SOURCE, 'main_proc')
        self.assertIn('case WM_CLOSE:', main)
        self.assertIn('if (dashboard_confirmation_active) return 0;', between(main, 'case WM_CLOSE:', 'case WM_DESTROY:'))

    def test_replacement_holds_reentrancy_guard_and_confirms_dirty_before_commit(self):
        body = function_body(SOURCE, 'command')
        for start, end in [('if (id == kOpen)', '} else if (id == kSave)'), ('} else if (id == kNew)', '} else if (id == kAdvanceTurn)')]:
            part = between(body, start, end)
            self.assertLess(index_of(part, 'DocumentReplacementGuard'), index_of(part, 'guard_document_workflows(window)'))
            self.assertLess(index_of(part, 'confirm_discard_applied_changes(window)'), index_of(part, 'kingdom ='))
        opening = between(body, 'if (id == kOpen)', '} else if (id == kSave)')
        self.assertLess(index_of(opening, 'DocumentReplacementGuard'), index_of(opening, 'choose_file'))
        self.assertLess(index_of(opening, 'pkkm::load'), index_of(opening, 'confirm_discard_applied_changes(window)'))
        self.assertLess(index_of(opening, 'pkkm::load'), index_of(opening, 'kingdom ='))

if __name__ == '__main__': unittest.main()
