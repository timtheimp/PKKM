import pathlib
import unittest
from source_contract_tools import between, function_body_from_signature, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def body(signature):
    return function_body_from_signature(SOURCE, signature)

class GreenbeltEntrySafetyTests(unittest.TestCase):
    def test_both_entry_paths_initialize_catalog_and_asset(self):
        dashboard = between(SOURCE, '} else if (id == kGreenbeltMap) {', '\n        }')
        turn = body('void open_greenbelt_from_turn_actions(HWND owner)')
        for entry in (dashboard, turn):
            self.assertIn('initialize_greenbelt_draft(', entry)
        init = body('void initialize_greenbelt_draft(HWND dashboard)')
        for expected in (
            'auto candidate_catalog = pkkm::greenbelt_improvement_catalog()',
            'greenbelt_catalog = std::move(candidate_catalog);',
            'candidate_draft.asset_path = "Kingmaker-Greenbelt-Map.jpg"',
            'candidate_draft.image_width = 7865',
            'candidate_draft.image_height = 2610',
        ):
            self.assertIn(expected, init)

    def test_opening_does_not_assign_missing_settlement_ids(self):
        init = body('void initialize_greenbelt_draft(HWND dashboard)')
        self.assertIn('settlement.id.empty()', init)
        self.assertIn('MessageBoxW(dashboard', init)
        self.assertNotIn('ensure_settlement_ids(', init)
        self.assertNotIn('dirty = true;', init)

    def test_turn_actions_opens_greenbelt_owned_by_dashboard(self):
        turn = body('void open_greenbelt_from_turn_actions(HWND owner)')
        self.assertIn('GetAncestor(owner, GA_ROOTOWNER)', turn)
        self.assertIn('GetDlgItem(dashboard, kDisplay)', turn)
        self.assertIn('if (!initialize_greenbelt_draft(dashboard)) return;', turn)
        self.assertIn('open_greenbelt_popout(dashboard);', turn)

    def test_form_saves_stable_id_and_rechecks_live_settlements(self):
        save = body('void save_greenbelt_form(HWND window)')
        self.assertIn('CB_GETITEMDATA', save)
        self.assertIn('greenbelt_settlement_ids[static_cast<size_t>(settlement_item - 1)]', save)
        self.assertIn('std::none_of(kingdom.settlements.begin(), kingdom.settlements.end()', save)
        self.assertLess(index_of(save, 'std::none_of(kingdom.settlements.begin()'), index_of(save, 'target = std::move(hex);'))

    def test_missing_existing_link_is_not_selected_as_none(self):
        load = body('void load_greenbelt_form(HWND window)')
        self.assertIn('hex.settlement_id.empty() ? 0 : -1', load)
        self.assertIn('CB_GETITEMDATA', load)
        self.assertIn('== hex.settlement_id', load)

if __name__ == '__main__':
    unittest.main()
