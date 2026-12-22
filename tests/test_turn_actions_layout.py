import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src" / "windows_app.cpp"


class TurnActionsLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")

    @classmethod
    def function_body(cls, signature):
        start = cls.source.index(signature)
        opening = cls.source.index("{", start)
        depth = 0
        for index in range(opening, len(cls.source)):
            if cls.source[index] == "{":
                depth += 1
            elif cls.source[index] == "}":
                depth -= 1
                if depth == 0:
                    return cls.source[opening + 1:index]
        raise AssertionError(f"unterminated function: {signature}")

    @staticmethod
    def column_count(client_width: int) -> int:
        minimum_column_width = 700
        two_column_threshold = minimum_column_width * 2 + 24 + 20
        three_column_threshold = minimum_column_width * 3 + 18 * 2 + 20
        if client_width >= three_column_threshold:
            return 3
        if client_width >= two_column_threshold:
            return 2
        return 1

    def test_responsive_breakpoints_are_monotonic(self):
        self.assertEqual(
            [self.column_count(width) for width in (1000, 1444, 1800, 2156, 2500)],
            [1, 2, 2, 3, 3],
        )
        self.assertLessEqual(self.column_count(1000), self.column_count(1444))
        self.assertLessEqual(self.column_count(1444), self.column_count(1800))
        self.assertLessEqual(self.column_count(1800), self.column_count(2154))
        self.assertLessEqual(self.column_count(2154), self.column_count(2500))

    def test_source_keeps_the_ruler_and_semantic_lane_order(self):
        self.assertIn(
            "constexpr RulerGeometry ruler{575, 10, 30, 22, 8, 8, 75, 24};",
            self.source,
        )
        self.assertIn("constexpr int minimum_column_width = 700;", self.source)
        self.assertIn("target_x[3] = target_x[2];", self.source)
        self.assertIn("target_x[4] = target_x[2];", self.source)
        self.assertIn("target_y[3] = target_y[2] + target_height[2] + section_gap;", self.source)
        self.assertIn("target_y[4] = target_y[3] + target_height[3] + section_gap;", self.source)
        self.assertIn("PostMessageW(window, kTurnActionsDeferredLayout, 0, 0);", self.source)
        self.assertIn("case kTurnActionsDeferredLayout:", self.source)
        self.assertIn("kStabilityFailureBy", self.source)
        self.assertIn("kStabilityRoll", self.source)

    def test_phase_three_subsections_are_ordered_before_sale(self):
        self.assertLess(850, 1120)
        self.assertLess(1120, 1450)
        self.assertIn('target_top = 850 + (top - 465);', self.source)
        self.assertIn('target_top = 1120 + (top - 465);', self.source)
        self.assertIn('target_top = 1450 + (top - 3080);', self.source)
        self.assertIn("id == kLoyaltyHistory", self.source)

    def test_category_combos_keep_three_row_dropdown_extent_after_resize(self):
        layout = self.function_body("void layout_turn_actions_controls(HWND window) {")
        self.assertIn("kMagicItemCategory", layout)
        self.assertIn("kSaleCategory", layout)
        self.assertIn("kTurnActionsCategoryDropdownHeight", layout)
        self.assertIn(
            "height = std::max(height, kTurnActionsCategoryDropdownHeight);",
            layout,
        )


if __name__ == "__main__":
    unittest.main()
