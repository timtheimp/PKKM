import pathlib
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / "src" / "windows_app.cpp").read_text(encoding="utf-8")

class CityStockReportUiTests(unittest.TestCase):
    def test_turn_actions_exposes_read_only_report_and_refresh_surface(self):
        expected_tokens = (
            'L"City Stock Overview"',
            'preview_city_stock_report(kingdom, building_catalog)',
            'Sale checks not recorded:',
            '*city.checks_not_recorded',
            'Sale checks unknown: city ID missing or not unique.',
            'WARNING: ',
            'city.attribution_warning',
            'Sale eligibility and item transfer remain manual',
            'Select Refresh after changes; open drafts are not included',
            'kCityStockOverview',
        )
        for token in expected_tokens:
            self.assertTrue(token in SOURCE, f"missing source token: {token}")

if __name__ == "__main__":
    unittest.main()
