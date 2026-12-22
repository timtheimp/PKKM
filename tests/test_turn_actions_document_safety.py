import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class TurnActionsDocumentSafety(unittest.TestCase):
    def test_new_open_block_owned_workflows_before_document_replacement(self):
        body = function_body(SOURCE, 'command')
        for marker in ('if (id == kOpen)', '} else if (id == kNew)'):
            part = body[index_of(body, marker):]
            self.assertLess(index_of(part, 'guard_document_workflows(window)'), index_of(part, 'kingdom ='))
        self.assertIn('auto candidate = pkkm::load', body)
        candidate_at = index_of(body, 'auto candidate =')
        candidate_body = body[candidate_at:]
        self.assertLess(index_of(candidate_body, 'guard_document_workflows(window)'), index_of(candidate_body, 'kingdom ='))

    def test_turn_actions_uses_owned_window_lifecycle(self):
        opener = function_body(SOURCE, 'open_turn_actions_from_checklist')
        self.assertIn('turn_checklist_draft_matches_applied()', opener)
        self.assertIn('L"PKKMTurnActions"', opener)
        self.assertIn('checklist, nullptr, app_instance', opener)

        body = function_body(SOURCE, 'turn_actions_proc')
        self.assertIn('case WM_CLOSE:', body)
        self.assertIn('case WM_DESTROY:', body)
        self.assertIn('action_window = nullptr;', body)
        self.assertIn('GetWindow(window, GW_OWNER)', body)

        workflow_guard = function_body(SOURCE, 'dashboard_has_open_workflows')
        self.assertIn('GetWindow(candidate, GW_OWNER)', workflow_guard)
        self.assertIn('state.owner', workflow_guard)

if __name__ == '__main__': unittest.main()
