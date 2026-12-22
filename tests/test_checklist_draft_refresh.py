import pathlib
import unittest
from source_contract_tools import between, function_body_from_signature, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def body(start, end):
    if start.startswith('else if (LOWORD'):
        return between(SOURCE, start, end)
    return function_body_from_signature(SOURCE, start)

class ChecklistDraftRefresh(unittest.TestCase):
    def test_unrelated_refresh_preserves_checked_and_skipped_draft(self):
        refresh = body('void refresh_open_applied_views(HWND display) {', '\nvoid generate_auto_city_stock')
        self.assertNotIn('refresh_turn_checklist_controls()', refresh)
        self.assertNotIn('checklist_skipped_step_ids =', refresh)
        economy = body('void apply_economy_check_dialog(HWND window) {', '\nvoid roll_economy_d20')
        self.assertNotIn('refresh_turn_checklist_controls()', economy)

    def test_competing_actions_sync_only_the_applied_checklist_step(self):
        skip = body('void skip_optional_turn_action_step(HWND window) {', '\nvoid open_turn_actions_from_checklist')
        self.assertLess(index_of(skip, 'pkkm::skip_current_turn_checklist_step'),
                        index_of(skip, 'refresh_one_applied_checklist_step(step->id)'))
        action = body('void apply_turn_action_dialog(HWND window) {', '\nvoid apply_economy_check_dialog')
        self.assertIn('pkkm::apply_turn_action(kingdom, action, count)', action)
        self.assertIn('complete_turn_action_checklist_step(step_id)', action)
        commit = body('bool complete_turn_action_checklist_step(const std::string& step_id) {', '')
        self.assertIn('refresh_one_applied_checklist_step(step_id)', commit)

    def test_turn_changes_reject_open_unapplied_draft_before_mutation(self):
        commands = body('void command(HWND window, int id) {', '\nvoid create_turn_checklist_controls')
        advance = commands.split('else if (id == kAdvanceTurn)', 1)[1].split('else if (id == kEditInputs)', 1)[0]
        monthly = body('void apply_turn_resolution_dialog(HWND window) {', '\nvoid preview_food_resource_dialog')
        self.assertIn('id == kAdvanceTurn && !guard_document_workflows(window)', commands)
        self.assertLess(index_of(advance, 'dashboard_has_open_workflows(window)'), index_of(advance, 'pkkm::advance_turn'))
        self.assertIn('checklist_window && IsWindow(checklist_window) && !turn_checklist_draft_matches_applied()', monthly)
        self.assertLess(index_of(monthly, 'turn_checklist_draft_matches_applied()'), index_of(monthly, 'pkkm::apply_turn_resolution'))
        self.assertIn('return;', monthly[index_of(monthly, 'turn_checklist_draft_matches_applied()'):index_of(monthly, 'pkkm::apply_turn_resolution')])

    def test_new_and_open_guard_owned_workflows_before_replacement(self):
        commands = body('void command(HWND window, int id) {', '\nvoid create_turn_checklist_controls')
        opening = between(commands, 'if (id == kOpen)', '} else if (id == kSave)')
        new = between(commands, '} else if (id == kNew)', '} else if (id == kAdvanceTurn)')
        for segment in (opening, new):
            self.assertLess(index_of(segment, 'DocumentReplacementGuard'), index_of(segment, 'guard_document_workflows(window)'))
            self.assertLess(index_of(segment, 'guard_document_workflows(window)'), index_of(segment, 'kingdom ='))
        self.assertLess(index_of(opening, 'DocumentReplacementGuard'), index_of(opening, 'choose_file'))
        self.assertLess(index_of(opening, 'pkkm::load'), index_of(opening, 'confirm_discard_applied_changes(window)'))

    def test_event_preview_input_is_present_and_document_guard_is_side_effect_free(self):
        guard = body('bool guard_document_workflows(HWND owner) {', '\nvoid confirm_discard_applied_changes')
        checklist = body('LRESULT CALLBACK turn_checklist_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {', '')
        self.assertIn('dashboard_has_open_workflows(owner)', guard)
        self.assertIn('return false;', guard)
        self.assertNotIn('kingdom =', guard)
        self.assertIn('L"Event occurred last turn"', SOURCE)
        self.assertIn('kChecklistEventLastTurn && HIWORD(wparam) == BN_CLICKED', checklist)
        self.assertIn('refresh_turn_transition_preview(window)', checklist)

    def test_checklist_apply_validates_candidate_before_commit(self):
        apply = body('void apply_turn_checklist(HWND window, bool advance = false, bool* committed = nullptr) {', '')
        self.assertIn('pkkm::Kingdom candidate = kingdom;', apply)
        self.assertIn('pkkm::validate(candidate)', apply)
        self.assertLess(index_of(apply, 'pkkm::validate(candidate)'), index_of(apply, 'kingdom = std::move(candidate)'))

    def test_auto_city_stock_is_integrated_into_checklist_candidate(self):
        apply = body('void apply_turn_checklist(HWND window, bool advance = false, bool* committed = nullptr) {', '')
        generation = index_of(apply, 'pkkm::complete_magic_item_upkeep(candidate')
        commit = index_of(apply, 'kingdom = std::move(candidate)')
        self.assertIn('candidate.auto_generate_city_magic_items', apply)
        self.assertIn('wants_magic_complete && !was_magic_complete', apply)
        self.assertLess(generation, commit)

    def test_draft_comparison_is_order_independent_and_preserves_multiplicity(self):
        comparison = body('bool turn_checklist_draft_matches_applied() {', '\nvoid refresh_turn_checklist_guidance')
        self.assertIn('std::sort(values.begin(), values.end())', comparison)
        self.assertIn('std::adjacent_find(values.begin(), values.end()) == values.end()', comparison)
        self.assertIn('return completed == applied_completed && draft_skipped == applied_skipped;', comparison)

    def test_cancel_and_close_release_transient_checklist_state(self):
        checklist = body('LRESULT CALLBACK turn_checklist_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {', '')
        cancel = between(checklist, 'else if (LOWORD(wparam) == kChecklistCancel) {',
                         'else if (LOWORD(wparam) == kChecklistClose)')
        destroy = between(checklist, 'case WM_DESTROY:', 'return DefWindowProcW')
        self.assertIn('refresh_turn_checklist_controls()', cancel)
        self.assertIn('checklist_skipped_step_ids =', cancel)
        self.assertIn('CheckDlgButton(window, kChecklistEventLastTurn, BST_UNCHECKED)', cancel)
        for state in ('checklist_controls.clear()', 'checklist_step_ids.clear()', 'checklist_skipped_step_ids.clear()'):
            self.assertIn(state, destroy)

if __name__ == '__main__':
    unittest.main()
