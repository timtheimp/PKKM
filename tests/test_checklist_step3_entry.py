import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class ChecklistStep3Entry(unittest.TestCase):
    def test_entry_commits_candidate_without_advancing(self):
        body = function_body(SOURCE, 'advance_to_next_turn_from_checklist')
        checkpoint = index_of(body, 'if (draft_next >= magic_index)')
        checkpoint_body = body[checkpoint:]
        apply_prior_steps = checkpoint + index_of(checkpoint_body, 'apply_turn_checklist(window, false)')
        checkpoint_return = checkpoint + index_of(checkpoint_body, 'return;')
        normal_advance = index_of(body, 'apply_turn_checklist(window, true, &committed)')
        self.assertLess(apply_prior_steps, checkpoint_return)
        self.assertLess(checkpoint_return, normal_advance)
        self.assertIn('no city stock was generated.', body)
        apply = function_body(SOURCE, 'apply_turn_checklist')
        self.assertIn('if (advance) pkkm::advance_turn(candidate);', apply)
        self.assertIn('if (advance && !guard_auto_city_stock_before_advance(window, candidate)) return;', apply)

    def test_actual_advance_fails_closed_for_acknowledged_blockers(self):
        blockers = function_body(SOURCE, 'auto_city_stock_blockers')
        self.assertIn('if (!entry.blocks_progress) continue;', blockers)
        self.assertIn('CityUpkeepClassification::Unlinked', blockers)
        self.assertIn('CityUpkeepClassification::LegacyAmbiguous', blockers)
        apply = function_body(SOURCE, 'apply_turn_checklist')
        self.assertLess(index_of(apply, 'guard_auto_city_stock_before_advance(window, candidate)'),
                        index_of(apply, 'pkkm::advance_turn(candidate)'))

if __name__ == '__main__': unittest.main()
