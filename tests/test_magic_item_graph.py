import unittest

from tools.magic_item_graph import validate_table, audit_catalog


class MagicItemTableValidationTests(unittest.TestCase):
    def test_catalog_audit_keeps_table_identity_and_flags_gaps(self):
        catalog = {"source_profile": "example", "records": [
            {"category": "rings", "tier": "major", "variant": "greater",
             "table": "Table A", "low": 1, "high": 100, "source_url": "https://example.test/a"},
            {"category": "rings", "tier": "major", "variant": "greater",
             "table": "Table B", "low": 1, "high": 99, "source_url": "https://example.test/b"},
        ]}
        report = audit_catalog(catalog)
        self.assertEqual(report["source_profile"], "example")
        self.assertEqual(report["table_count"], 2)
        self.assertEqual(report["tables"][0]["validation"]["status"], "complete")
        self.assertEqual(report["tables"][1]["validation"]["gaps"], [100])
        self.assertEqual(report["tables"][1]["source_url"], "https://example.test/b")

    def test_complete_table_accepts_single_value_and_range_rows(self):
        result = validate_table([{"roll": "01", "result": "A"},
                                 {"roll": "02–100", "result": "B"}])
        self.assertEqual(result["status"], "complete")
        self.assertEqual(result["gaps"], [])
        self.assertEqual(result["overlaps"], [])

    def test_reports_gaps_overlaps_and_nonrandom_rows(self):
        result = validate_table([{"roll": "01-50", "result": "A"},
                                 {"roll": "50-99", "result": "B"},
                                 {"roll": "—", "result": "Extra"}])
        self.assertEqual(result["status"], "incomplete")
        self.assertEqual(result["gaps"], [100])
        self.assertEqual(result["overlaps"], [50])
        self.assertEqual(result["nonrandom_rows"], [2])

    def test_rejects_invalid_ranges_without_hiding_them(self):
        result = validate_table([{"roll": "00-01"}, {"roll": "95-90"},
                                 {"roll": "unknown"}])
        self.assertEqual(result["invalid_rows"], [0, 1, 2])
        self.assertEqual(result["status"], "invalid")


if __name__ == "__main__":
    unittest.main()
