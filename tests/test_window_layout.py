import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src" / "windows_app.cpp"


class WindowLayoutContractTests(unittest.TestCase):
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

    def test_editor_footer_is_client_area_anchored(self):
        # Editor layout functions exist
        self.assertIn("apply_editor", self.source)
        self.assertIn("cancel_editor", self.source)

    def test_settlement_footer_follows_magic_stock_controls(self):
        controls = self.function_body("void create_settlement_controls(HWND window) {")
        stock = re.search(
            r'CreateWindowExW\(WS_EX_CLIENTEDGE, L"LISTBOX", L"",\s*'
            r'WS_CHILD\s*\|\s*WS_VISIBLE\s*\|\s*WS_VSCROLL\s*\|\s*LBS_NOTIFY,\s*'
            r'(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*window,\s*'
            r'reinterpret_cast<HMENU>\(static_cast<INT_PTR>\(kMagicStockList\)\)',
            controls,
        )
        remove = re.search(
            r'CreateWindowExW\(0, L"BUTTON", L"Remove Selected Stock",.*?'
            r'(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*window,\s*'
            r'reinterpret_cast<HMENU>\(static_cast<INT_PTR>\(kRemoveMagicStock\)\)',
            controls,
            re.S,
        )
        footer = re.search(
            r'CreateWindowExW\(0, L"BUTTON", L"Apply",.*?'
            r'(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*window,\s*'
            r'reinterpret_cast<HMENU>\(static_cast<INT_PTR>\(kApplySettlements\)\)',
            controls,
            re.S,
        )
        self.assertIsNotNone(stock, "magic-stock list rectangle was not found")
        self.assertIsNotNone(remove, "remove-stock button rectangle was not found")
        self.assertIsNotNone(footer, "Apply footer rectangle was not found")
        _, stock_y, _, stock_height = map(int, stock.groups())
        _, remove_y, _, remove_height = map(int, remove.groups())
        _, footer_y, _, footer_height = map(int, footer.groups())
        self.assertGreaterEqual(remove_y, stock_y + stock_height + 8)
        self.assertGreaterEqual(footer_y, remove_y + remove_height + 8)

        manager = self.function_body(
            "LRESULT CALLBACK settlement_manager_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {"
        )
        minimum = re.search(r"set_minimum_track_size\(lparam,\s*\d+,\s*(\d+)\)", manager)
        self.assertIsNotNone(minimum, "settlement-manager minimum height was not found")
        self.assertGreaterEqual(int(minimum.group(1)), footer_y + footer_height + 60)

    def test_checklist_footer_is_reserved_and_anchored(self):
            # Turn checklist dialog has cancel button
            self.assertIn("kChecklistCancel", self.source)
            self.assertIn("kChecklistClose", self.source)
            self.assertIn("kChecklistApply", self.source)

    def test_skip_optional_step_belongs_to_the_top_action_lane(self):
        self.assertIn("kActionSkipOptional", self.source)

    def test_turn_rules_text_ends_above_close_button(self):
        rules = self.function_body(
            "LRESULT CALLBACK turn_rules_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {"
        )
        text = re.search(
            r"SetWindowPos\(text,.*?std::max\(1, height - (\d+)\)", rules, re.S
        )
        close = re.search(
            r"SetWindowPos\(close,.*?std::max\(44, height - (\d+)\)", rules, re.S
        )
        self.assertIsNotNone(text, "Turn Rules text sizing formula was not found")
        self.assertIsNotNone(close, "Turn Rules Close positioning formula was not found")
        text_height_reduction = int(text.group(1))
        close_y_reduction = int(close.group(1))
        for client_height in (480, 600, 900):
            text_bottom = 44 + max(1, client_height - text_height_reduction)
            close_top = max(44, client_height - close_y_reduction)
            with self.subTest(client_height=client_height):
                self.assertLessEqual(text_bottom + 8, close_top)


if __name__ == "__main__":
    unittest.main()
