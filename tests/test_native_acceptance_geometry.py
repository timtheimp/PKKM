import unittest

from tools.native_acceptance.turn_actions_geometry import (
    PHASE_FRAME_TITLES,
    Rect,
    extract_phase_frames,
    find_overlaps,
)


class NativeAcceptanceGeometryTests(unittest.TestCase):
    def test_rectangles_touching_at_an_edge_do_not_overlap(self):
        left = Rect(0, 0, 100, 40)
        right = Rect(100, 0, 200, 40)
        self.assertFalse(left.overlaps(right))

    def test_rect_reports_physical_size_and_requested_size_match(self):
        rect = Rect(80, 90, 840, 800)
        self.assertEqual(rect.width, 760)
        self.assertEqual(rect.height, 710)
        self.assertTrue(rect.matches_size(760, 710))
        self.assertFalse(rect.matches_size(759, 710))

    def test_extract_phase_frames_preserves_semantic_titles(self):
        children = [
            {"text": "Phase 3 - Income", "rect": [10, 20, 400, 900]},
            {"text": "anonymous", "rect": [20, 40, 100, 70]},
            {"text": "Audit history and reversals", "rect": [420, 20, 800, 400]},
        ]
        frames = extract_phase_frames(children)
        self.assertEqual(
            list(frames),
            ["Phase 3 - Income", "Audit history and reversals"],
        )
        self.assertEqual(frames["Phase 3 - Income"], [10, 20, 400, 900])

    def test_find_overlaps_reports_only_true_intersections(self):
        children = [
            {"text": "Label", "rect": [0, 0, 100, 20]},
            {"text": "Input", "rect": [90, 5, 180, 30]},
            {"text": "Adjacent", "rect": [180, 5, 240, 30]},
        ]
        overlaps = find_overlaps(children)
        self.assertEqual(overlaps, [["Label", "Input"]])

    def test_phase_frame_title_contract_is_complete(self):
        self.assertEqual(
            PHASE_FRAME_TITLES,
            (
                "Phase 1 - Upkeep",
                "Phase 2 - Improvement",
                "Phase 3 - Income",
                "Phase 4 - Event",
                "Audit history and reversals",
            ),
        )


if __name__ == "__main__":
    unittest.main()
