import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TIERS = [
    ("lesser-minor", 15, "Lesser Minor Chest", "table-chest-slot-lesser-minor"),
    ("greater-minor", 16, "Greater Minor Chest", "table-chest-slot-greater-minor"),
    ("lesser-medium", 17, "Lesser Medium Chest", "table-chest-slot-lesser-medium"),
    ("greater-medium", 18, "Greater Medium Chest", "table-chest-slot-greater-medium"),
    ("lesser-major", 19, "Lesser Major Chest", "table-chest-slot-lesser-major"),
    ("greater-major", 20, "Greater Major Chest Item", "table-chest-slot-greater-major"),
]


def digest(value):
    payload = json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    return hashlib.sha256(payload).hexdigest()


class WondrousChestBindingsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = (ROOT / "references/magic-item-link-inventory.json").read_bytes()
        cls.inventory = json.loads(raw)
        cls.page = cls.inventory["pages"][7]
        cls.bindings = json.loads(
            (ROOT / "references/magic-item-wondrous-chest-bindings.json").read_text(encoding="utf-8")
        )
        cls.inventory_sha256 = hashlib.sha256(raw).hexdigest()

    def test_six_live_observed_binding_records_match_inventory(self):
        manifest = self.bindings
        self.assertEqual(self.inventory_sha256, manifest["inventory_file_sha256"])
        self.assertEqual(manifest["inventory_captured_at_utc"], self.inventory["captured_at_utc"])
        self.assertEqual(manifest["source_url"], self.page["url"])
        self.assertEqual(manifest["inventory_page_response_sha256"], self.page["sha256"])
        self.assertEqual(len(manifest["bindings"]), 6)
        self.assertEqual(len(TIERS), 6)
        for binding, (tier, index, caption, anchor) in zip(manifest["bindings"], TIERS):
            with self.subTest(tier=tier):
                self.assertEqual(binding["tier"], tier)
                self.assertEqual(binding["inventory_table_index"], index)
                self.assertEqual(binding["rendered_document_table_index"], index)
                self.assertEqual(binding["caption"], caption)
                self.assertEqual(binding["anchor_name"], anchor)
                table = self.page["tables"][index]
                rows = table["rows"]
                self.assertEqual(table["heading"], "Table: Chest Slot Wondrous Items")
                self.assertEqual(len(rows), binding["row_count"])
                self.assertEqual(
                    digest([[cell["text"] for cell in row["cells"]] for row in rows]),
                    binding["row_text_sha256"],
                )
                self.assertEqual(
                    digest([[[[link["text"], link["href"]] for link in cell["links"]]
                            for cell in row["cells"]] for row in rows]),
                    binding["cell_links_sha256"],
                )

    def test_greater_major_caption_anomaly_is_preserved_literally(self):
        final = self.bindings["bindings"][-1]
        self.assertEqual(final["caption"], "Greater Major Chest Item")
        self.assertEqual(final["anchor_name"], "table-chest-slot-greater-major")
        self.assertEqual(
            digest([[cell["text"] for cell in row["cells"]]
                    for row in self.page["tables"][20]["rows"]]),
            final["row_text_sha256"],
        )


if __name__ == "__main__":
    unittest.main()
