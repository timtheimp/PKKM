"""Audit workbook formulas without modifying the source workbook.

The audit is intentionally conservative: it reports provenance and cached
values, classifies only a small explicit function set as supported, and marks
cross-sheet or unsupported-function formulas for review rather than guessing
at parity.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any

from openpyxl import load_workbook

SUPPORTED_FUNCTIONS = frozenset({"ABS", "AND", "IF", "MAX", "MIN", "OR", "ROUND", "ROUNDUP", "SUM"})
LOOKUP_FUNCTIONS = frozenset({"HLOOKUP", "INDEX", "INDIRECT", "MATCH", "OFFSET", "VLOOKUP", "XLOOKUP"})
FUNCTION_RE = re.compile(r"(?<![A-Z0-9_])([A-Z][A-Z0-9_.]*)\s*\(", re.IGNORECASE)
CELL_REFERENCE_RE = re.compile(
    r"^=\s*(?:(?:'[^']+'|[A-Za-z_][A-Za-z0-9_ ]*)!)?\$?[A-Z]{1,3}\$?\d+\s*$",
    re.IGNORECASE,
)
CROSS_SHEET_RE = re.compile(r"(?:'[^']+'|[A-Za-z_][^!+\-*/(), ]*)!")
EXTERNAL_REF_RE = re.compile(r"\[[^\]]+\]")
STRING_LITERAL_RE = re.compile(r'"(?:[^"]|"")*"')


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def json_value(value: Any) -> Any:
    if value is None or isinstance(value, (bool, int, float, str)):
        return value
    if hasattr(value, "isoformat"):
        return value.isoformat()
    return str(value)


def classify_formula(formula: str) -> tuple[str, list[str], str]:
    reasons: list[str] = []
    scan_formula = STRING_LITERAL_RE.sub('""', formula)
    functions = {match.upper() for match in FUNCTION_RE.findall(scan_formula)}
    for function in sorted(functions - SUPPORTED_FUNCTIONS):
        reasons.append(f"unsupported function {function}")
    if CROSS_SHEET_RE.search(scan_formula):
        reasons.append("cross-sheet reference")
    if EXTERNAL_REF_RE.search(scan_formula):
        reasons.append("external workbook reference")
    classification = "supported" if not reasons else "review_required"
    if functions & LOOKUP_FUNCTIONS:
        semantic_family = "source_table_lookup"
    elif classification == "supported" and CELL_REFERENCE_RE.match(formula):
        semantic_family = "direct_input_passthrough"
    elif classification == "supported":
        semantic_family = "deterministic_derived"
    else:
        semantic_family = "manual_unsupported"
    return classification, reasons, semantic_family


def audit_workbook(source: Path) -> dict[str, Any]:
    source = source.resolve()
    if not source.is_file():
        raise FileNotFoundError(source)
    before = sha256(source)
    formulas: list[dict[str, Any]] = []
    formulas_workbook = load_workbook(source, data_only=False, read_only=True)
    cached_workbook = load_workbook(source, data_only=True, read_only=True)
    try:
        for sheet in formulas_workbook.worksheets:
            cached_sheet = cached_workbook[sheet.title]
            for row in sheet.iter_rows():
                for cell in row:
                    if not (isinstance(cell.value, str) and cell.value.startswith("=")):
                        continue
                    classification, reasons, semantic_family = classify_formula(cell.value)
                    formulas.append(
                        {
                            "sheet": sheet.title,
                            "cell": cell.coordinate,
                            "formula": cell.value,
                            "cached_value": json_value(cached_sheet[cell.coordinate].value),
                            "classification": classification,
                            "semantic_family": semantic_family,
                            "reasons": reasons,
                        }
                    )
    finally:
        formulas_workbook.close()
        cached_workbook.close()
    after = sha256(source)
    supported_count = sum(entry["classification"] == "supported" for entry in formulas)
    review_reason_counts = Counter(
        reason
        for entry in formulas
        if entry["classification"] == "review_required"
        for reason in entry["reasons"]
    )
    sheet_formula_counts = Counter(entry["sheet"] for entry in formulas)
    semantic_family_counts = Counter(entry["semantic_family"] for entry in formulas)
    sheet_semantic_family_counts: defaultdict[str, Counter[str]] = defaultdict(Counter)
    for entry in formulas:
        sheet_semantic_family_counts[entry["sheet"]][entry["semantic_family"]] += 1
    return {
        "source_path": str(source),
        "source_sha256_before": before,
        "source_sha256_after": after,
        "source_unchanged": before == after,
        "formula_count": len(formulas),
        "supported_count": supported_count,
        "review_required_count": len(formulas) - supported_count,
        "review_reason_counts": dict(sorted(review_reason_counts.items())),
        "sheet_formula_counts": dict(sorted(sheet_formula_counts.items())),
        "semantic_family_counts": dict(sorted(semantic_family_counts.items())),
        "sheet_semantic_family_counts": {
            sheet: dict(sorted(counts.items()))
            for sheet, counts in sorted(sheet_semantic_family_counts.items())
        },
        "supported_functions": sorted(SUPPORTED_FUNCTIONS),
        "formulas": formulas,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="source .xlsx workbook; never modified")
    parser.add_argument("--output", type=Path, help="write the JSON report to this separate path")
    args = parser.parse_args()
    source = args.source.resolve()
    if args.output is not None and args.output.resolve() == source:
        parser.error("--output must not overwrite the source workbook")
    report = audit_workbook(source)
    encoded = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.output is None:
        print(encoded, end="")
    else:
        args.output.resolve().parent.mkdir(parents=True, exist_ok=True)
        args.output.resolve().write_text(encoded, encoding="utf-8")
        print(json.dumps({"report": str(args.output.resolve()), "source_unchanged": report["source_unchanged"]}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
