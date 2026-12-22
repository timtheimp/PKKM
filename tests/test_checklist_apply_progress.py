import pathlib
import re
import unittest
from source_contract_tools import function_body

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / 'src/windows_app.cpp').read_text(encoding='utf-8')


class ChecklistApplyProgress(unittest.TestCase):
    def test_apply_progress_has_unique_id_and_routes_to_existing_atomic_apply(self):
        ids = dict(re.findall(r'constexpr int (k\w+) = (\d+);', SOURCE))
        self.assertIn('kChecklistApplyProgress', ids)
        self.assertEqual(list(ids.values()).count(ids['kChecklistApplyProgress']), 1)
        creation = function_body(SOURCE, 'create_turn_checklist_controls')
        self.assertRegex(creation, r'L"Apply Progress"[\s\S]*?kChecklistApplyProgress')
        proc = function_body(SOURCE, 'turn_checklist_proc')
        self.assertRegex(
            proc,
            r'LOWORD\(wparam\) == kChecklistApplyProgress\)\s*apply_turn_checklist\(window,\s*false\);',
        )

    def test_apply_progress_is_anchored_in_footer(self):
        creation = function_body(SOURCE, 'create_turn_checklist_controls')
        match = re.search(
            r'CreateWindowExW\(0, L"BUTTON", L"Apply Progress"[\s\S]*?'
            r'(\d+),\s*(\d+),\s*(\d+),\s*(\d+), window,[\s\S]*?'
            r'kChecklistApplyProgress\)',
            creation,
        )
        self.assertIsNotNone(match)
        x, y, width, height = map(int, match.groups())
        self.assertEqual((y, height), (625, 30))
        self.assertLessEqual(x + width, 692)

        layout = function_body(SOURCE, 'layout_turn_checklist_controls')
        self.assertIn('checklist_layout_rects', layout)
        self.assertIn('SetWindowPos(item.first', layout)
        proc = function_body(SOURCE, 'turn_checklist_proc')
        self.assertRegex(proc, r'case WM_SIZE:[\s\S]*?layout_turn_checklist_controls\(window\);')


if __name__ == '__main__':
    unittest.main()
