import pathlib
import unittest
from source_contract_tools import function_body_from_signature, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def body(start, end):
    return function_body_from_signature(SOURCE, start)

class TransitionRegressions(unittest.TestCase):
    def test_no_claimed_hex_bypasses_both_auto_advance_guards(self):
        guard = body('bool auto_city_stock_unprocessed(', '\n}')
        self.assertIn('if (query.skipped_for_no_hexes) return false;', guard)
        self.assertIn('!step_complete || !auto_city_stock_blockers(state).empty()', guard)
        query = body('std::string auto_city_stock_blockers(', '\n}')
        self.assertIn('query.skipped_for_no_hexes) return {};', query)
        advance = body('void advance_to_next_turn_from_checklist(HWND window) {', '\nvoid apply_turn_checklist')
        self.assertIn('!pkkm::query_city_magic_item_upkeep(kingdom).skipped_for_no_hexes', advance)
        apply = body('void apply_turn_checklist(HWND window, bool advance, bool* committed) {', '\nvoid refresh_manual_city_choices')
        self.assertLess(index_of(apply, 'guard_auto_city_stock_before_advance(window, candidate)'),
                        index_of(apply, 'pkkm::advance_turn(candidate)'))

    def test_option_changes_use_domain_guard_and_advance_stays_blocked(self):
        code = body('void apply_editor(HWND window) {', '\nstd::string bundled_catalog_path')
        self.assertLess(index_of(code, 'pkkm::validate_city_stock_option_change(kingdom, candidate)'),
                        index_of(code, 'kingdom = std::move(candidate);'))
        unprocessed = body('bool auto_city_stock_unprocessed(', '\n}')
        self.assertIn('return !step_complete || !auto_city_stock_blockers(state).empty();', unprocessed)
        apply = body('void apply_turn_checklist(HWND window, bool advance, bool* committed) {', '\nvoid refresh_manual_city_choices')
        self.assertLess(index_of(apply, 'guard_auto_city_stock_before_advance(window, candidate)'),
                        index_of(apply, 'pkkm::advance_turn(candidate)'))

    def test_complete_restores_draft_only_before_commit(self):
        code = body('void complete_current_turn_checklist_step(HWND window) {', '\nvoid skip_current_turn_checklist_step')
        self.assertIn('catch (...)', code)
        self.assertIn('apply_turn_checklist(window, false, &committed)', code)
        self.assertIn('if (!committed)', code)
        self.assertIn('BM_SETCHECK, original_checks[i]', code)
        self.assertIn('checklist_skipped_step_ids.swap(original_skipped)', code)
        self.assertIn('checklist_review_index = original_review_index', code)
        self.assertIn('throw;', code)

    def test_next_turn_stops_after_entering_step_three(self):
        code = body('void advance_to_next_turn_from_checklist(HWND window) {', '\nvoid apply_turn_checklist')
        checkpoint = index_of(code, 'if (draft_next >= magic_index)')
        checkpoint_body = code[checkpoint:]
        apply_prior_steps = checkpoint + index_of(checkpoint_body, 'apply_turn_checklist(window, false)')
        checkpoint_return = checkpoint + index_of(checkpoint_body, 'return;')
        normal_advance = index_of(code, 'apply_turn_checklist(window, true, &committed)')
        self.assertLess(apply_prior_steps, checkpoint_return)
        self.assertLess(checkpoint_return, normal_advance)
        self.assertIn('Complete Step 3 before advancing; no city stock was generated.', code)

    def test_automatic_generation_requires_applied_step_three(self):
        code = body('void generate_auto_city_stock(HWND window) {', '\nvoid open_manual_city_picker')
        self.assertIn('!turn_checklist_draft_matches_applied()', code)
        self.assertIn('next_step_id != "upkeep.magic_items"', code)
        self.assertIn('pkkm::generate_kingdom_magic_items_upkeep(candidate', code)

    def test_unlinked_settlements_remain_fail_closed_without_revision_acknowledgement(self):
        code = body('std::string auto_city_stock_blockers(', '\n}')
        self.assertIn('if (!entry.blocks_progress) continue;', code)
        self.assertIn('case pkkm::CityUpkeepClassification::Unlinked:', code)
        self.assertIn('entry.blocks_progress', code)
        domain = (pathlib.Path(__file__).resolve().parents[1] / 'src/building_catalog.cpp').read_text(encoding='utf-8')
        query = function_body_from_signature(domain, 'CityUpkeepQuery query_city_magic_item_upkeep(')
        self.assertIn('const bool acknowledged = false;', query)
        acknowledge = function_body_from_signature(domain, 'void acknowledge_city_magic_item_upkeep(')
        self.assertIn('Cannot safely acknowledge without tracked condition revisions', acknowledge)

    def test_success_refreshes_open_workflow(self):
        code = body('void apply_turn_checklist(HWND window) {', '\nvoid create_turn_action_controls')
        self.assertIn('refresh_open_applied_views(', code)

if __name__ == '__main__': unittest.main()
