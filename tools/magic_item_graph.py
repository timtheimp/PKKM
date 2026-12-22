"""Source-table validation helpers for the magic-item graph inventory.

Validation reports issues without modifying or filling in source data.
"""
from __future__ import annotations

import re

ROLL_RE = re.compile(r"^\s*(\d{1,3})(?:\s*[-–—]\s*(\d{1,3}))?\s*$")


def validate_table(rows: list[dict]) -> dict:
    """Report d100 coverage and unparseable or non-random rows by index."""
    counts = [0] * 101
    invalid_rows = []
    nonrandom_rows = []
    for index, row in enumerate(rows):
        raw = row.get("roll", "")
        if not isinstance(raw, str):
            invalid_rows.append(index)
            continue
        value = raw.strip()
        if value in {"—", "–", "-"}:
            nonrandom_rows.append(index)
            continue
        match = ROLL_RE.fullmatch(value)
        if not match:
            invalid_rows.append(index)
            continue
        low = int(match.group(1))
        high = int(match.group(2)) if match.group(2) else low
        if low < 1 or high > 100 or low > high:
            invalid_rows.append(index)
            continue
        for roll in range(low, high + 1):
            counts[roll] += 1
    gaps = [roll for roll in range(1, 101) if counts[roll] == 0]
    overlaps = [roll for roll in range(1, 101) if counts[roll] > 1]
    status = "invalid" if invalid_rows else "incomplete" if gaps or overlaps else "complete"
    return {"status": status, "gaps": gaps, "overlaps": overlaps,
            "invalid_rows": invalid_rows, "nonrandom_rows": nonrandom_rows}


def audit_catalog(catalog: dict) -> dict:
    """Validate each normalized table separately without claiming source completeness."""
    groups = {}
    for record in catalog["records"]:
        key = tuple(record[field] for field in
                    ("category", "tier", "variant", "table", "source_url"))
        groups.setdefault(key, []).append({"roll": f"{record['low']}-{record['high']}"})
    tables = []
    for key, rows in sorted(groups.items()):
        category, tier, variant, table, source_url = key
        tables.append({"category": category, "tier": tier, "variant": variant,
                       "table": table, "source_url": source_url,
                       "row_count": len(rows), "validation": validate_table(rows)})
    return {"source_profile": catalog["source_profile"], "table_count": len(tables),
            "tables": tables}
