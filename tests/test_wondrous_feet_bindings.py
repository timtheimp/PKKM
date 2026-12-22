import hashlib
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TIERS = [
    ("lesser-minor", 27, "Lesser Minor Feet", "table-feet-slot-lesser-minor"),
    ("greater-minor", 28, "Greater Minor Feet", "table-feet-slot-greater-minor"),
    ("lesser-medium", 29, "Lesser Medium Feet", "table-feet-slot-lesser-medium"),
    ("greater-medium", 30, "Greater Medium Feet", "table-feet-slot-greater-medium"),
    ("lesser-major", 31, "Lesser Major Feet", "table-feet-slot-lesser-major"),
    ("greater-major", 32, "Greater Major Feet", "table-feet-slot-greater-major"),
]


def digest(value):
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode("utf-8")).hexdigest()


class WondrousFeetBindingsTests(unittest.TestCase):
    def test_six_live_observed_bindings_match_inventory(self):
        raw = (ROOT / "references/magic-item-link-inventory.json").read_bytes()
        inventory = json.loads(raw)
        page = inventory["pages"][7]
        manifest = json.loads((ROOT / "references/magic-item-wondrous-feet-bindings.json").read_text(encoding="utf-8"))
        self.assertEqual(hashlib.sha256(raw).hexdigest(), manifest["inventory_file_sha256"])
        self.assertEqual(inventory["captured_at_utc"], manifest["inventory_captured_at_utc"])
        self.assertEqual(page["url"], manifest["source_url"])
        self.assertEqual(page["sha256"], manifest["inventory_page_response_sha256"])
        self.assertEqual(len(manifest["bindings"]), len(TIERS))
        for binding, (tier, index, caption, anchor) in zip(manifest["bindings"], TIERS):
            with self.subTest(tier=tier):
                self.assertEqual((binding["tier"], binding["inventory_table_index"], binding["rendered_document_table_index"], binding["caption"], binding["anchor_name"]), (tier, index, index, caption, anchor))
                table = page["tables"][index]
                self.assertEqual(table["heading"], "Table: Feet Slot Wondrous Items")
                rows = table["rows"]
                self.assertEqual(len(rows), binding["row_count"])
                self.assertEqual(digest([[c["text"] for c in r["cells"]] for r in rows]), binding["row_text_sha256"])
                self.assertEqual(digest([[[[a["text"], a["href"]] for a in c["links"]] for c in r["cells"]] for r in rows]), binding["cell_links_sha256"])


if __name__ == "__main__":
    unittest.main()
