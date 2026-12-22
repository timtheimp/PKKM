import pathlib
import unittest
from source_contract_tools import function_body_from_signature, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def body(signature):
    return function_body_from_signature(SOURCE, signature)

class ChecklistActionRollback(unittest.TestCase):
    def test_complete_uses_commit_aware_rollback(self):
        part = body('void complete_current_turn_checklist_step(HWND window)')
        self.assertIn('bool committed = false;', part)
        self.assertIn('apply_turn_checklist(window, false, &committed)', part)
        self.assertIn('if (!committed)', part)
        self.assertIn('checklist_skipped_step_ids.swap(original_skipped)', part)
        self.assertIn('checklist_review_index = original_review_index;', part)

    def test_back_restores_entire_draft_on_precommit_failure(self):
        part = body('void return_to_previous_turn_checklist_step(HWND window)')
        self.assertIn('original_skipped', part)
        self.assertIn('original_checks', part)
        self.assertIn('if (!committed)', part)
        self.assertIn('checklist_skipped_step_ids = original_skipped;', part)
        self.assertIn('checklist_review_index = original_review_index;', part)

    def test_advance_rechecks_guards_after_confirmation(self):
        part = body('void advance_to_next_turn_from_checklist(HWND window)')
        apply = body('void apply_turn_checklist(HWND window, bool advance, bool* committed)')
        self.assertLess(index_of(part, 'const auto confirmed_document = pkkm::serialize_kingdom(kingdom)'),
                        index_of(part, 'const int answer = MessageBoxW'))
        self.assertIn('pkkm::serialize_kingdom(kingdom) != confirmed_document', part)
        self.assertIn('document_generation != confirmed_generation', part)
        self.assertIn('current_path != confirmed_path', part)
        self.assertIn('apply_turn_checklist(window, true, &committed)', part)
        self.assertLess(index_of(apply, 'guard_auto_city_stock_before_advance(window, candidate)'),
                        index_of(apply, 'pkkm::advance_turn(candidate)'))
        self.assertIn('Complete Step 3 before advancing', part)

if __name__ == '__main__': unittest.main()
