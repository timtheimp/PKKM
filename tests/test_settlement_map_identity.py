import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')
MAP_SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/map_editor.cpp').read_text(encoding='utf-8')

class SettlementMapIdentity(unittest.TestCase):
    def test_map_callback_revalidates_snapshot_and_document_before_mutation(self):
        body = SOURCE.split('else if (id == kEditMap) {', 1)[1].split('else if (id == kConstruction)', 1)[0]
        for expected in (
            'const auto settlement_snapshot = settlement;',
            'const auto baseline = pkkm::serialize_kingdom(kingdom);',
            'const auto generation = document_generation;',
            'const auto path = current_path;',
            '[window, index, settlement_snapshot, baseline, generation, path]',
            '!IsWindow(window)',
            'settlement_window != window',
            'document_generation != generation',
            'current_path != path',
            'pkkm::serialize_kingdom(kingdom) != baseline',
            'index < 0 || index >= static_cast<int>(settlement_draft.size())',
            'settlement_active_index != index',
            'settlement_state_matches(settlement_snapshot, settlement_draft[static_cast<size_t>(index)])',
        ):
            self.assertIn(expected, body)
        guard = index_of(body, 'settlement_state_matches(settlement_snapshot,')
        mutation = index_of(body, '.map = std::move(map)')
        refresh = index_of(body, 'refresh_settlement_form(window)')
        self.assertLess(guard, mutation)
        self.assertLess(mutation, refresh)

    def test_map_editor_owns_parent_and_keeps_rejected_callback_open(self):
        open_body = function_body(MAP_SOURCE, 'open_map_editor')
        proc = function_body(MAP_SOURCE, 'map_editor_proc')
        self.assertLess(index_of(open_body, 'EnableWindow(owner, FALSE)'), index_of(open_body, 'ShowWindow(window, SW_SHOW)'))
        self.assertIn('if (apply_callback) apply_callback(map_draft);', proc)
        self.assertIn('set_status(L"Map rejected: " + widen(error.what()))', proc)
        self.assertIn('EnableWindow(editor_owner, TRUE)', proc)
        self.assertIn('apply_callback = {}', proc)
        apply_start = index_of(proc, 'if (apply_callback) apply_callback(map_draft);')
        self.assertIn('DestroyWindow(window);', proc[apply_start:])

    def test_successful_settlement_apply_rebases_draft_and_baseline(self):
        body = function_body(SOURCE, 'apply_settlement_manager')
        self.assertIn('if (!settlement_apply_baseline_matches())', body)
        commit = index_of(body, 'kingdom.settlements = settlement_draft;')
        rebase = index_of(body, 'settlement_draft = kingdom.settlements;')
        baseline = index_of(body, 'capture_settlement_apply_baseline();')
        self.assertLess(commit, rebase)
        self.assertLess(rebase, baseline)
        self.assertLess(baseline, index_of(body, 'return true'))

if __name__ == '__main__':
    unittest.main()
