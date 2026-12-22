import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')


class GreenbeltReopenDraftTests(unittest.TestCase):
    def test_turn_actions_preserves_existing_popout_before_resetting_draft(self):
        body = function_body(SOURCE, 'open_greenbelt_from_turn_actions')
        guard = index_of(body, 'if (greenbelt_popout_window && IsWindow(greenbelt_popout_window))')
        initialize = index_of(body, 'if (!initialize_greenbelt_draft(dashboard)) return;')
        self.assertLess(guard, initialize)
        live_window_path = body[guard:initialize]
        self.assertIn('open_greenbelt_popout(dashboard);', live_window_path)
        self.assertIn('return;', live_window_path)
        self.assertLess(index_of(body, 'turn_checklist_draft_matches_applied()'), guard)
        self.assertLess(index_of(body, 'status.next_step_id'), guard)
        initializer = function_body(SOURCE, 'initialize_greenbelt_draft')
        self.assertIn('auto candidate_draft = kingdom.greenbelt_map;', initializer)
        self.assertIn('greenbelt_draft = std::move(candidate_draft);', initializer)


if __name__ == '__main__':
    unittest.main()
