import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from openpyxl import Workbook


ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "spreadsheet" / "formula_audit.py"


class FormulaAuditTests(unittest.TestCase):
    def make_workbook(self, path: Path) -> None:
        workbook = Workbook()
        sheet = workbook.active
        sheet.title = "Summary"
        sheet["A1"] = 10
        sheet["A2"] = 5
        sheet["B1"] = "=SUM(A1:A2)"
        sheet["B2"] = "=IF(A1>A2,A1,A2)"
        sheet["B3"] = "=XLOOKUP(A1,A1:A2,B1:B2)"
        sheet["B4"] = "='Other Sheet'!A1"
        sheet["B5"] = '="Economy (" &TEXT.LEGACY(IF(A1>A2,1,2),1)'
        sheet["B6"] = "=A1"
        other = workbook.create_sheet("Other Sheet")
        other["A1"] = 7
        workbook.save(path)

    def test_audit_preserves_source_and_reports_formula_provenance(self):
        with tempfile.TemporaryDirectory() as directory:
            workbook_path = Path(directory) / "source.xlsx"
            self.make_workbook(workbook_path)
            before = hashlib.sha256(workbook_path.read_bytes()).hexdigest()

            result = subprocess.run(
                [sys.executable, str(SCRIPT), str(workbook_path)],
                check=True,
                capture_output=True,
                text=True,
                cwd=ROOT,
            )
            report = json.loads(result.stdout)
            after = hashlib.sha256(workbook_path.read_bytes()).hexdigest()

            self.assertEqual(before, after)
            self.assertEqual(report["source_sha256_before"], before)
            self.assertEqual(report["source_sha256_after"], after)
            self.assertEqual(report["formula_count"], 6)
            self.assertEqual(report["supported_count"], 3)
            self.assertEqual(report["review_required_count"], 3)
            self.assertEqual(report["review_reason_counts"]["unsupported function XLOOKUP"], 1)
            self.assertEqual(report["review_reason_counts"]["cross-sheet reference"], 1)
            self.assertEqual(report["sheet_formula_counts"]["Summary"], 6)
            self.assertEqual(report["semantic_family_counts"]["deterministic_derived"], 2)
            self.assertEqual(report["semantic_family_counts"]["direct_input_passthrough"], 1)
            self.assertEqual(report["semantic_family_counts"]["source_table_lookup"], 1)
            self.assertEqual(report["semantic_family_counts"]["manual_unsupported"], 2)
            self.assertEqual(report["sheet_semantic_family_counts"]["Summary"], {
                "deterministic_derived": 2,
                "direct_input_passthrough": 1,
                "manual_unsupported": 2,
                "source_table_lookup": 1,
            })
            entries = {(entry["sheet"], entry["cell"]): entry for entry in report["formulas"]}
            self.assertEqual(entries[("Summary", "B1")]["classification"], "supported")
            self.assertEqual(entries[("Summary", "B1")]["semantic_family"], "deterministic_derived")
            self.assertEqual(entries[("Summary", "B2")]["classification"], "supported")
            self.assertEqual(entries[("Summary", "B3")]["classification"], "review_required")
            self.assertEqual(entries[("Summary", "B3")]["semantic_family"], "source_table_lookup")
            self.assertEqual(entries[("Summary", "B4")]["classification"], "review_required")
            self.assertEqual(entries[("Summary", "B4")]["semantic_family"], "manual_unsupported")
            self.assertEqual(entries[("Summary", "B6")]["semantic_family"], "direct_input_passthrough")
            self.assertIn("unsupported function XLOOKUP", entries[("Summary", "B3")]["reasons"])
            self.assertIn("cross-sheet reference", entries[("Summary", "B4")]["reasons"])
            self.assertEqual(entries[("Summary", "B5")]["reasons"], ["unsupported function TEXT.LEGACY"])

    def test_json_output_can_be_written_to_a_separate_path(self):
        with tempfile.TemporaryDirectory() as directory:
            workbook_path = Path(directory) / "source.xlsx"
            report_path = Path(directory) / "audit.json"
            self.make_workbook(workbook_path)
            subprocess.run(
                [sys.executable, str(SCRIPT), str(workbook_path), "--output", str(report_path)],
                check=True,
                capture_output=True,
                text=True,
                cwd=ROOT,
            )
            self.assertTrue(report_path.exists())
            report = json.loads(report_path.read_text(encoding="utf-8"))
            self.assertEqual(report["source_path"], str(workbook_path.resolve()))


if __name__ == "__main__":
    unittest.main()
