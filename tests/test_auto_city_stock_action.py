import pathlib
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

def body(name):
    return function_body(SOURCE, name)

class AutoCityStockAction(unittest.TestCase):
    def test_action_is_guarded_and_transactional(self):
        action = body('generate_auto_city_stock')
        for expected in ('turn_checklist_draft_matches_applied()', 'auto_generate_city_magic_items', 'upkeep.magic_items', 'settlement_window', 'editor_window', 'greenbelt_popout_window', 'pkkm::Kingdom candidate = kingdom', 'pkkm::generate_kingdom_magic_items_upkeep(candidate', 'kingdom = std::move(candidate)'):
            self.assertIn(expected, action)
        self.assertLess(action.index('pkkm::generate_kingdom_magic_items_upkeep(candidate'), action.index('kingdom = std::move(candidate)'))
        self.assertNotIn('complete_turn_action_checklist_step', action)
        self.assertNotIn('advance_turn', action)

    def test_no_claimed_hex_is_reported_as_skip_before_generation_or_mutation(self):
        action = body('generate_auto_city_stock')
        skip = action.index('if (query.skipped_for_no_hexes)')
        branch = action[skip:action.index('const bool hard_blocker', skip)]
        self.assertIn('MessageBoxW', branch)
        self.assertIn('return;', branch)
        for mutation in ('kingdom =', 'dirty =', 'generate_kingdom_magic_items_upkeep'):
            self.assertNotIn(mutation, branch)
        self.assertLess(skip, action.index('load_random_magic_item_catalog'))

    def test_all_statuses_and_pending_are_reported(self):
        action = body('generate_auto_city_stock')
        for expected in ('CityUpkeepStatus::Processed', 'CityUpkeepStatus::AlreadyProcessed', 'CityUpkeepStatus::LegacyAmbiguous', 'CityUpkeepStatus::Unlinked', 'manual_resolution', 'slot_index', 'tier'):
            self.assertIn(expected, action)
        self.assertIn('random_magic_item_catalog.json', SOURCE)
        self.assertIn('Generate Auto City Stock', SOURCE)
        self.assertIn('kAutoCityStockGenerate', body('refresh_turn_action_workflow_status'))

if __name__ == '__main__':
    unittest.main()
