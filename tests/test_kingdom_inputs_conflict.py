import pathlib
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class KingdomInputsConflict(unittest.TestCase):
    def test_apply_validates_live_candidate_and_checks_baseline(self):
        body = SOURCE.split('void apply_editor(HWND window) {', 1)[1].split('\n}', 1)[0]
        self.assertIn('editor_baseline_generation != document_generation', body)
        self.assertIn('editor_baseline_path != current_path', body)
        self.assertIn('editor_baseline_document != pkkm::serialize_kingdom(kingdom)', body)
        self.assertIn('editor_baseline_document', body)
        self.assertIn('pkkm::Kingdom candidate = edit_draft;', body)
        self.assertIn('pkkm::validate(candidate)', body)
        self.assertIn('kingdom = std::move(candidate)', body)
        self.assertNotIn('kingdom = edit_draft;', body)

    def test_spell_profile_is_a_draft_choice_in_conflict_tracking(self):
        prepare = SOURCE.split('void prepare_editor_fields() {', 1)[1].split('\n}', 1)[0]
        self.assertIn('L"Spell item source"', prepare)
        for label in ('Legacy unspecified', 'd20PFSRD', 'Ultimate Equipment (unverified)'):
            self.assertIn('L"' + label + '"', prepare)
        self.assertIn('edit_draft.spell_item_source_profile', prepare)
        spell_preview = SOURCE.split('void preview_manual_stock_spell(HWND window) {', 1)[1].split('\n}', 1)[0]
        self.assertIn('preview_pending_spell_level', spell_preview)
        self.assertNotIn('resolve_manual_magic_item_stock', spell_preview)
        controls = SOURCE.split('void refresh_editor_controls() {', 1)[1].split('\n}', 1)[0]
        self.assertIn('field.read_choice()', controls)
        apply = SOURCE.split('void apply_editor(HWND window) {', 1)[1].split('\n}', 1)[0]
        self.assertIn('pkkm::Kingdom candidate = edit_draft;', apply)
        self.assertIn('field.write_choice(field.option_values[static_cast<size_t>(selected)])', apply)
        cancel = SOURCE.split('void cancel_editor() {', 1)[1].split('\n}', 1)[0]
        self.assertIn('edit_draft = kingdom;', cancel)
        self.assertNotIn('kingdom =', cancel)

    def test_cancel_and_apply_rebase_baseline(self):
        cancel = SOURCE.split('void cancel_editor() {', 1)[1].split('\n}', 1)[0]
        apply = SOURCE.split('void apply_editor(HWND window) {', 1)[1].split('\n}', 1)[0]
        self.assertIn('capture_editor_baseline()', cancel)
        self.assertIn('capture_editor_baseline()', apply)

if __name__ == '__main__':
    unittest.main()
