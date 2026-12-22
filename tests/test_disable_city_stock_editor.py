import pathlib
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')

class DisableCityStockEditorTest(unittest.TestCase):
    def test_apply_checks_live_state_before_candidate_commit_and_reports_error(self):
        body = SOURCE.split('void apply_editor(HWND window) {', 1)[1].split('\nstd::string bundled_catalog_path', 1)[0]
        self.assertLess(body.index('pkkm::validate_city_stock_option_change(kingdom, candidate)'), body.index('kingdom = std::move(candidate)'))
        self.assertIn('catch (const std::exception& error)', body)
        self.assertIn('widen(error.what())', body)

    def test_cancel_reloads_applied_state(self):
        body = SOURCE.split('void cancel_editor() {', 1)[1].split('\n}', 1)[0]
        self.assertIn('edit_draft = kingdom;', body)
        self.assertNotIn('kingdom =', body)

if __name__ == '__main__':
    unittest.main()
