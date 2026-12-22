import pathlib
import unittest
from source_contract_tools import between, function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class AutoCityStockAdvanceGuard(unittest.TestCase):
    def test_all_turn_advances_guard_before_mutation(self):
        dashboard = function_body(SOURCE, 'command')
        checklist = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        monthly = function_body(SOURCE, 'apply_turn_resolution_dialog')
        apply_checklist = function_body(SOURCE, 'apply_turn_checklist')
        guard = 'guard_auto_city_stock_before_advance(window, kingdom)'
        self.assertGreaterEqual(dashboard.count(guard), 2)
        self.assertLess(index_of(dashboard, guard), index_of(dashboard, 'pkkm::advance_turn(kingdom)'))
        self.assertIn('apply_turn_checklist(window, true, &committed)', checklist)
        self.assertLess(index_of(apply_checklist, 'guard_auto_city_stock_before_advance(window, candidate)'),
                        index_of(apply_checklist, 'pkkm::advance_turn(candidate)'))
        self.assertLess(index_of(monthly, guard), index_of(monthly, 'pkkm::apply_turn_resolution(kingdom'))

    def test_checklist_cannot_mark_unprocessed_step_complete(self):
        body = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        self.assertIn('upkeep.magic_items', body)
        self.assertIn('if (draft_next >= magic_index)', body)
        self.assertIn('if (draft_next != magic_index)', body)
        self.assertIn('Complete the earlier Upkeep steps, then review Step 3 before advancing.', body)
        self.assertIn('apply_turn_checklist(window, false)', body)
        self.assertIn('Complete Step 3 before advancing; no city stock was generated.', body)
        checkpoint = index_of(body, 'apply_turn_checklist(window, false)')
        checkpoint_return = body.index('return;', checkpoint)
        self.assertIn('Complete Step 3 before advancing; no city stock was generated.',
                      body[checkpoint:checkpoint_return])
        self.assertNotIn('pkkm::advance_turn(candidate)', body)

    def test_no_claimed_hex_skips_automatic_generation(self):
        body = function_body(SOURCE, 'generate_auto_city_stock')
        skip = index_of(body, 'query.skipped_for_no_hexes')
        self.assertLess(skip, index_of(body, 'pkkm::Kingdom candidate = kingdom'))
        self.assertLess(skip, index_of(body, 'pkkm::generate_kingdom_magic_items_upkeep(candidate'))
        self.assertIn('No stock or checklist progress changed.', body)

    def test_guard_uses_query_and_lists_each_blocker(self):
        body = function_body(SOURCE, 'auto_city_stock_blockers')
        for text in ('query_city_magic_item_upkeep(state)', 'query.cities', 'entry.blocks_progress',
                     'entry.settlement_index', 'entry.settlement_id', 'BlankId', 'DuplicateId',
                     'Unlinked', 'LegacyAmbiguous', 'Ready'):
            self.assertIn(text, body)
        guard = function_body(SOURCE, 'auto_city_stock_unprocessed')
        self.assertIn('state.auto_generate_city_magic_items', guard)
        self.assertIn('query.skipped_for_no_hexes', guard)
        self.assertIn('auto_city_stock_blockers(state)', guard)
        dialog = function_body(SOURCE, 'guard_auto_city_stock_before_advance')
        self.assertIn('auto_city_stock_unprocessed(state)', dialog)
        self.assertIn('auto_city_stock_blockers(state)', dialog)
        self.assertIn('temporarily unavailable', dialog)

if __name__ == '__main__': unittest.main()
