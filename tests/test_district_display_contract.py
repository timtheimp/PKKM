import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / "src/windows_app.cpp").read_text(encoding="utf-8")
DOMAIN = (ROOT / "src/kingdom.cpp").read_text(encoding="utf-8")


class DistrictDisplayContractTests(unittest.TestCase):
    def test_template_effective_counts_are_one_for_6x6_and_four_for_15x15(self):
        start = DOMAIN.index("int map_occupied_district_count(const SettlementMap& map)")
        end = DOMAIN.index("int effective_settlement_district_count", start)
        body = DOMAIN[start:end]
        self.assertIn('is_map_template(map, "pdf.city_layout", 6, 6)', body)
        self.assertIn("districts.push_back({0, 0, 6, 6});", body)
        self.assertIn('is_map_template(map, "workbook.multi_district", 15, 15)', body)
        self.assertIn("districts = {{1, 1, 6, 6}, {1, 8, 6, 6}, {8, 1, 6, 6}, {8, 8, 6, 6}};", body)
        self.assertIn("return std::max(settlement.districts, map_occupied_district_count(settlement.map));", DOMAIN)

    def test_form_shows_raw_override_and_separate_effective_count(self):
        self.assertIn('manager_label(window, L"District override"', UI)
        self.assertIn('manager_text(window, kSettlementDistricts)', UI)
        self.assertIn("update_effective_district_display", UI)
        self.assertIn("Effective districts:", UI)

    def test_map_apply_refreshes_form_and_effective_count(self):
        self.assertIn("refresh_settlement_form", UI)
        self.assertIn("kEditMap", UI)
        self.assertIn("update_effective_district_display", UI)


if __name__ == "__main__":
    unittest.main()
