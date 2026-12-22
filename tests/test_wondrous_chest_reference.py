"""Python-level chest contract and deterministic generated-data checks."""
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import wondrous_chest_reference as chest


class WondrousChestReferenceTests(unittest.TestCase):
    def test_all_tiers_keep_every_roll_and_unresolved_multiplicity_explicit(self):
        self.assertEqual(len(chest.BINDINGS), 6)
        for tier in chest.BINDINGS:
            outcomes = [chest.lookup(tier, roll) for roll in range(1, 101)]
            self.assertEqual([item["roll"] for item in outcomes], list(range(1, 101)))
            for outcome in outcomes:
                self.assertEqual(outcome["tier"], tier)
                if outcome["status"] == "pending_source_gap":
                    self.assertIsNone(outcome["row"])
                else:
                    self.assertEqual(outcome["status"], "captured_row")
                    self.assertIsNotNone(outcome["row"])

    def test_invalid_tier_and_roll_inputs_are_rejected(self):
        for tier, roll in (("unknown", 1), ("lesser-minor", 0), ("lesser-minor", 101), ("lesser-minor", True), ("lesser-minor", 1.0)):
            with self.subTest(tier=tier, roll=roll):
                with self.assertRaises(ValueError):
                    chest.lookup(tier, roll)

    def test_literal_greater_major_caption_is_not_normalized(self):
        result = chest.lookup("greater-major", 1)
        self.assertEqual(result["caption"], "Greater Major Chest Item")
        self.assertEqual(result["anchor"], "table-chest-slot-greater-major")

    def test_generator_reproduces_checked_in_cpp_data_byte_for_byte(self):
        target = ROOT / "include/pkkm/wondrous_chest_data.inc"
        before = target.read_bytes()
        subprocess.run([sys.executable, str(ROOT / "tools/generate_wondrous_chest_cpp.py")], cwd=ROOT, check=True, capture_output=True, text=True)
        self.assertEqual(target.read_bytes(), before)
        chunks = [line for line in before.decode("utf-8").splitlines() if line.startswith('R"CHEST(')]
        self.assertTrue(chunks)
        self.assertTrue(all(len(line.split("(", 1)[1].rsplit(")CHEST\"", 1)[0]) <= 6500 for line in chunks))


if __name__ == "__main__":
    unittest.main()
