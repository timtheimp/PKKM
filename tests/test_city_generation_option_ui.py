import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class CityGenerationOptionUI(unittest.TestCase):
    def test_kingdom_editor_registers_pending_opt_in_on_draft(self):
        source = (ROOT / 'src/windows_app.cpp').read_text(encoding='utf-8')
        editor = source.split('void prepare_editor_fields()', 1)[1].split('void ', 1)[0]
        self.assertIn('add_boolean_field(L"Automatic city magic items", 0, edit_draft.auto_generate_city_magic_items);', editor)
        self.assertIn('edit_draft = kingdom;', editor)
        cancel = source.split('void cancel_editor()', 1)[1].split('void apply_editor', 1)[0]
        self.assertIn('edit_draft = kingdom;', cancel)
        self.assertIn('refresh_editor_controls();', cancel)
        apply = source.split('void apply_editor(HWND window)', 1)[1].split('std::string bundled_catalog_path', 1)[0]
        self.assertIn('field.write_bool(SendMessageW(field.control, BM_GETCHECK', apply)
        self.assertIn('pkkm::Kingdom candidate = edit_draft;', apply)
        self.assertLess(apply.index('pkkm::validate_city_stock_option_change(kingdom, candidate)'), apply.index('kingdom = std::move(candidate);'))
        self.assertIn('kingdom = std::move(candidate);', apply)


if __name__ == '__main__':
    unittest.main()
