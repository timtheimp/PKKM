import pathlib
import unittest
from source_contract_tools import function_body, index_of

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class SettlementConflictBoundary(unittest.TestCase):
    def test_apply_checks_baseline_before_replacement(self):
        body = function_body(SOURCE, 'apply_settlement_manager')
        baseline = index_of(body, 'if (!settlement_apply_baseline_matches())')
        candidate = index_of(body, 'pkkm::Kingdom candidate = kingdom;')
        candidate_settlements = index_of(body, 'candidate.settlements = settlement_draft;')
        validation = index_of(body, 'pkkm::validate(candidate);')
        replacement = index_of(body, 'kingdom.settlements = settlement_draft;')
        self.assertLess(baseline, candidate)
        self.assertLess(candidate, candidate_settlements)
        self.assertLess(candidate_settlements, validation)
        self.assertLess(validation, replacement)
        self.assertIn('capture_settlement_apply_baseline()', body)

    def test_complete_comparator_and_document_boundary(self):
        body = function_body(SOURCE, 'settlement_state_matches')
        for field in ('description', 'bp_cost', 'custom', 'stat_effects', 'random_magic_item_stock', 'random_magic_item_history', 'magic_item_upkeep_turn', 'removal_turn', 'source_url', 'algorithm', 'template_id'):
            self.assertIn(field, body)
        baseline = function_body(SOURCE, 'settlement_apply_baseline_matches')
        self.assertIn('settlement_baseline_generation != document_generation', baseline)
        self.assertIn('settlement_baseline_path != current_path', baseline)
        self.assertIn('settlement_baseline_turn != kingdom.turn', baseline)

    def test_comparator_covers_current_model_members(self):
        import re
        header = (pathlib.Path(__file__).resolve().parents[1] / 'include/pkkm/kingdom.hpp').read_text(encoding='utf-8')
        body = SOURCE.split('bool settlement_state_matches(const pkkm::Settlement& left', 1)[1].split('\nbool settlement_draft_matches_live()', 1)[0]
        for typename in ('Settlement', 'Building', 'CustomStatEffect', 'SettlementMap', 'MapPlacement', 'MapLabel', 'CityLayoutWorksheet', 'SettlementMagicItemAudit', 'SettlementMagicItemStock'):
            struct = re.search(r'\bstruct ' + typename + r'\s*\{(.*?)\};', header, re.S).group(1)
            struct = re.sub(r'//[^\n]*', '', struct)
            members = re.findall(r'(?:std::vector<[^>]+>|std::optional<[^>]+>|std::(?:uint64_t|string)|int|bool|CityBoundarySurface|SettlementMap|CityLayoutWorksheet)\s+(\w+)', struct)
            for member in members:
                self.assertRegex(body, r'\b' + member + r'\b', f'{typename}.{member} missing')

    def test_acknowledgement_history_is_compared_field_by_field(self):
        body = SOURCE.split('bool settlement_state_matches(const pkkm::Settlement& left', 1)[1].split('\nbool settlement_draft_matches_live()', 1)[0]
        for field in ('settlement_id', 'turn', 'status', 'reason'):
            self.assertIn(f'x.{field} == y.{field}', body)
        self.assertIn('same_acknowledgements(left.magic_item_upkeep_acknowledgements, right.magic_item_upkeep_acknowledgements)', body)

    def test_armor_resolution_compares_all_fields_and_optional_presence(self):
        body = SOURCE.split('bool settlement_state_matches(const pkkm::Settlement& left', 1)[1].split('\nbool settlement_draft_matches_live()', 1)[0]
        self.assertIn('x.armor_resolution.has_value() == y.armor_resolution.has_value()', body)
        for field in ('choice', 'nested_roll', 'source_profile', 'parent_provenance_json', 'nested_provenance_json'):
            self.assertIn(f'x.armor_resolution->{field} == y.armor_resolution->{field}', body)
        for field in ('minimum', 'maximum', 'row_index', 'roll', 'name', 'price_gp', 'source_code', 'provenance_json'):
            self.assertIn(f'a.{field} == b.{field}', body)
        for row in ('parent_row', 'selected_row'):
            self.assertIn(f'same_armor_row(x.armor_resolution->{row}, y.armor_resolution->{row})', body)

    def test_armor_preview_has_no_confirmation_route(self):
        # The preview is informational; manual resolution remains a separate,
        # caller-entered action rather than accepting the preview as confirmation.
        self.assertNotIn('kManualStockArmorConfirm', SOURCE)
        self.assertNotIn('confirm_manual_stock_armor(', SOURCE)
        preview = function_body(SOURCE, 'preview_manual_stock_armor')
        self.assertIn('validate_manual_stock_preview_context(', preview)
        self.assertIn('preview_pending_armor(', preview)
        for forbidden in ('prepare_pending_armor_resolution', 'confirm_pending_armor_resolution',
                          'resolve_manual_magic_item_stock', 'settlement_draft =', 'kingdom ='):
            self.assertNotIn(forbidden, preview)

        dialog = function_body(SOURCE, 'manual_stock_proc')
        stage_start = index_of(dialog, 'else if (LOWORD(wparam) == kManualStockCommit')
        stage_end = dialog.index('case WM_CLOSE', stage_start)
        stage = dialog[stage_start:stage_end]
        self.assertIn('L"Stage Resolution"', dialog)
        for token in ('manager_text(window, kManualStockName)',
                      'manager_text(window, kManualStockPrice)',
                      'manager_text(window, kManualStockProvenance)',
                      'resolve_manual_magic_item_stock'):
            self.assertIn(token, stage)
        self.assertNotIn('confirm_pending_armor_resolution', stage)

    def test_construction_does_not_replace_open_draft(self):
        body = function_body(SOURCE, 'finalize_construction')
        guard = index_of(body, 'require_clean_construction_settlement(window);')
        apply = index_of(body, 'pkkm::apply_construction(candidate, request, settlement_catalog)')
        commit = index_of(body, 'kingdom = std::move(candidate);')
        refresh = index_of(body, 'settlement_draft = kingdom.settlements;')
        self.assertLess(guard, apply)
        self.assertLess(apply, commit)
        self.assertLess(commit, refresh)
        guard_body = function_body(SOURCE, 'require_clean_construction_settlement')
        self.assertIn('settlement_draft_matches_live()', guard_body)
        self.assertIn('settlement_form_matches_snapshot', guard_body)

if __name__ == '__main__':
    unittest.main()
