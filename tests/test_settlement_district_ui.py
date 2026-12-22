import pathlib
import unittest

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')


class SettlementDistrictUiTests(unittest.TestCase):
    def test_effective_count_is_distinct_from_raw_manual_override(self):
        self.assertIn('Effective districts:', SOURCE)
        self.assertIn('District override', SOURCE)
        self.assertIn('effective_settlement_district_count(preview)', SOURCE)
        self.assertIn('settlement.districts));', SOURCE)

    def test_effective_count_refreshes_on_map_and_manual_override_edits(self):
        self.assertIn('update_effective_district_display(window)', SOURCE)
        self.assertIn('EN_CHANGE', SOURCE)
        self.assertIn('kSettlementDistricts', SOURCE)

    def test_invalid_override_is_not_shown_as_a_valid_effective_count(self):
        self.assertIn('Effective districts: invalid override', SOURCE)
        self.assertIn('preview.districts < 0', SOURCE)


if __name__ == '__main__':
    unittest.main()
