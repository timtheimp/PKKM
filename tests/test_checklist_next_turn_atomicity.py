import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class ChecklistNextTurnAtomicity(unittest.TestCase):
    def test_advance_stages_draft_and_turn_before_single_commit(self):
        advance = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        apply = function_body(SOURCE, 'apply_turn_checklist')
        self.assertIn('bool committed = false;', advance)
        self.assertIn('apply_turn_checklist(window, true, &committed);', advance)
        self.assertLess(index_of(advance, 'apply_turn_checklist(window, true, &committed)'),
                        index_of(advance, 'if (!committed) return;'))
        self.assertNotIn('kingdom = std::move(candidate)', advance)
        self.assertIn('pkkm::Kingdom candidate = kingdom;', apply)
        self.assertLess(index_of(apply, 'pkkm::advance_turn(candidate)'),
                        index_of(apply, 'kingdom = std::move(candidate)'))

    def test_failures_cannot_touch_live_state_or_reset_controls(self):
        body = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        apply = function_body(SOURCE, 'apply_turn_checklist')
        committed_check = index_of(body, 'if (!committed) return;')
        for mutation in ('checklist_skipped_step_ids.clear();', 'SendMessageW(control, BM_SETCHECK, BST_UNCHECKED, 0);'):
            self.assertGreater(index_of(body, mutation), committed_check)
        self.assertLess(index_of(apply, 'if (advance && !guard_auto_city_stock_before_advance(window, candidate)) return;'),
                        index_of(apply, 'kingdom = std::move(candidate)'))
        self.assertLess(index_of(apply, 'if (advance) pkkm::advance_turn(candidate);'),
                        index_of(apply, 'kingdom = std::move(candidate)'))
        self.assertNotIn('pkkm::advance_turn(kingdom)', body)

    def test_confirmation_rejects_replaced_document_before_restage(self):
        body = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        self.assertLess(index_of(body, 'const auto confirmed_document = pkkm::serialize_kingdom(kingdom);'),
                        index_of(body, 'const int answer = MessageBoxW'))
        self.assertLess(index_of(body, 'pkkm::serialize_kingdom(kingdom) != confirmed_document'),
                        index_of(body, 'apply_turn_checklist(window, true, &committed)'))
        for guard in ('document_generation != confirmed_generation', 'current_path != confirmed_path',
                      'checklist_skipped_step_ids != confirmed_skipped'):
            self.assertIn(guard, body)

    def test_apply_validates_candidate_and_domain_guard_before_commit(self):
        body = function_body(SOURCE, 'apply_turn_checklist')
        self.assertIn('pkkm::Kingdom candidate = kingdom;', body)
        self.assertLess(index_of(body, 'staged_completed.erase'), index_of(body, 'pkkm::complete_magic_item_upkeep(candidate'))
        self.assertLess(index_of(body, 'pkkm::validate_city_stock_option_change(kingdom, candidate)'),
                        index_of(body, 'pkkm::validate(candidate)'))
        self.assertLess(index_of(body, 'pkkm::validate(candidate)'), index_of(body, 'kingdom = std::move(candidate)'))
        self.assertLess(index_of(body, 'if (advance) pkkm::advance_turn(candidate);'),
                        index_of(body, 'kingdom = std::move(candidate)'))

if __name__ == '__main__': unittest.main()
