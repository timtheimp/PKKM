"""Compare the native shoulders API to an independently parsed capture oracle."""
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TIERS = [('lesser-minor', 57, 'Lesser Minor Shoulders', 'table-shoulders-slot-lesser-minor'), ('greater-minor', 58, 'Greater Minor Shoulders', 'table-shoulders-slot-greater-minor'), ('lesser-medium', 59, 'Lesser Medium Shoulders', 'table-shoulders-slot-lesser-medium'), ('greater-medium', 60, 'Greater Medium Shoulders', 'table-shoulders-slot-greater-medium'), ('lesser-major', 61, 'Lesser Major Shoulders', 'table-shoulders-slot-lesser-major'), ('greater-major', 62, 'Greater Major Shoulders', 'table-shoulders-slot-greater-major')]
SOURCE = "https://www.d20pfsrd.com/magic-items/wondrous-items/"

def build_oracle():
    """Parse table rows directly; intentionally do not call the production parser."""
    if not __debug__:
        raise RuntimeError("oracle requires assertions enabled")
    raw = (ROOT / "references/magic-item-link-inventory.json").read_bytes()
    inventory = json.loads(raw)
    page = next(p for p in inventory["pages"] if p["url"] == SOURCE)
    manifest = json.loads((ROOT / "references/magic-item-wondrous-shoulders-bindings.json").read_text(encoding="utf-8"))
    assert hashlib.sha256(raw).hexdigest() == manifest["inventory_file_sha256"]
    assert hashlib.sha256(raw).hexdigest() == "001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66"
    assert page["sha256"] == manifest["inventory_page_response_sha256"]
    expected = []
    for (tier, index, caption, anchor), binding in zip(TIERS, manifest["bindings"]):
        assert (binding["tier"], binding["inventory_table_index"], binding["rendered_document_table_index"], binding["caption"], binding["anchor_name"]) == (tier, index, index, caption, anchor)
        table = page["tables"][index]
        assert table["heading"] == "Table: Shoulders Slot Wondrous Items"
        assert [cell["text"] for cell in table["rows"][0]["cells"]] == ["d%", "Item", "Price"]
        by_roll = [[] for _ in range(101)]
        for row in table["rows"][1:]:
            match = re.fullmatch(r"(\d+)(?:[—–-](\d+))?", row["cells"][0]["text"])
            assert match, f"unparsed source row for {tier}: {row!r}"
            lo, hi = int(match[1]), int(match[2] or match[1])
            assert 1 <= lo <= hi <= 100
            for roll in range(lo, hi + 1):
                by_roll[roll].append(row)
        metadata = {
            "selection": "caller_selected", "tier": tier, "table_index": index,
            "caption": caption, "anchor": anchor, "source_url": SOURCE,
            "source_response_sha256": page["sha256"],
            "inventory_sha256": hashlib.sha256(raw).hexdigest(),
            "cell_matrix_sha256": binding["row_text_sha256"],
            "cell_links_sha256": binding["cell_links_sha256"],
        }
        for roll in range(1, 101):
            hits = by_roll[roll]
            expected.append({**metadata, "roll": roll,
                             "status": "captured_row" if len(hits) == 1 else "pending_source_gap",
                             "row": hits[0] if len(hits) == 1 else None})
    return expected

def main(executable):
    expected = build_oracle()
    proc = subprocess.run([executable], check=True, capture_output=True, text=True, encoding="utf-8")
    actual = [json.loads(line) for line in proc.stdout.splitlines()]
    if len(actual) != 600:
        raise AssertionError(f"expected 600 native outcomes, got {len(actual)}")
    for pos, (got, want) in enumerate(zip(actual, expected)):
        if got != want:
            raise AssertionError(f"outcome {pos} differs:\nactual={got!r}\nsource={want!r}")
    gaps = sum(x["status"] == "pending_source_gap" for x in expected)
    print(f"600 shoulders outcomes match independently parsed capture oracle; {gaps} uncovered/ambiguous rolls preserved")

if __name__ == "__main__":
    main(sys.argv[1])
