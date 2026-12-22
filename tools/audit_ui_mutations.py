#!/usr/bin/env python3
"""Produce a heuristic JSON inventory for UI ownership migration, not a C++ proof.

Usage: python tools/audit_ui_mutations.py [path/to/windows_app.cpp]
Findings are syntactic candidates, not verified writes or mutable-reference calls.
"""
import argparse
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIMITATIONS = [
    'Lexical heuristic, not a C++ parser or compiler: macros, templates, preprocessing, raw strings, complex expressions and overloads can cause missed or spurious findings.',
    'Only the literal identifiers kingdom and settlement_draft are tracked; aliases, pointers, indirect writes, shadowing and other mutable state are not resolved. Simple pointer declarations are reported as candidates only.',
    'Potential call arguments include read-only and by-value calls: signatures and actual mutability are not resolved. Member calls outside the listed mutator names are not classified as direct mutations.',
    'Counts are syntactic findings, not unique runtime writes, proof of safety, or an exhaustive migration checklist.',
]
TARGET = r'\b(?:kingdom|settlement_draft)\b'
# Keep source offsets and line numbers stable while ignoring ordinary comments and literals.
MASK = re.compile(r'//[^\n]*|/\*[\s\S]*?\*/|(?:u8|u|U|L)?"(?:\\.|[^"\\])*"|(?:u8|u|U|L)?\'(?:\\.|[^\'\\])*\'')
PATH = TARGET + r'(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]\n]*\])*'
MUTATORS = r'(?:push_back|emplace_back|insert|erase|clear|assign|resize|reserve|swap|pop_back|emplace|remove|remove_if|sort)'
DIRECT = re.compile(r'(?:\+\+|--)\s*' + PATH + r'|' + PATH + r'\s*(?:(?:\+\+|--)|(?:<<=|>>=|[+*/%&|^\-]=|=(?!=))|\.\s*' + MUTATORS + r'\s*\()')
REFERENCE = re.compile(r'\b(?!const\b)(?:auto|[\w:]+(?:\s*<[^;\n]*?>)?)\s*&\s*\w+\s*=\s*' + PATH)
POINTER_ALIAS = re.compile(r'\b(?!const\b)(?:auto|[\w:]+(?:\s*<[^;\n]*?>)?)\s*\*\s*\w+\s*=\s*&\s*' + PATH)
ARGUMENT = re.compile(r'(?<=[(,])\s*(&\s*)?(' + PATH + r')(?=\s*[,)]\s*)')


def audit(path):
    source = path.read_text(encoding='utf-8')
    masked = MASK.sub(lambda m: re.sub(r'[^\n]', ' ', m.group()), source)
    findings = []
    for kind, regex in [('direct_mutation', DIRECT), ('mutable_reference', REFERENCE), ('mutable_pointer_alias', POINTER_ALIAS), ('potential_call_argument', ARGUMENT)]:
        for match in regex.finditer(masked):
            if kind in ('mutable_reference', 'mutable_pointer_alias') and re.search(r'\bconst\s*$', masked[masked.rfind('\n', 0, match.start()) + 1:match.start()]):
                continue
            offset = match.start(2) if kind == 'potential_call_argument' else match.start()
            line = source.count('\n', 0, offset) + 1
            start = source.rfind('\n', 0, offset) + 1
            end = source.find('\n', offset)
            findings.append({'kind': kind, 'line': line, 'column': offset - start + 1,
                             'text': source[start:end if end >= 0 else len(source)].strip()})
    findings.sort(key=lambda item: (item['line'], item['column'], item['kind']))
    counts = {kind: sum(item['kind'] == kind for item in findings) for kind in
              ('direct_mutation', 'mutable_reference', 'mutable_pointer_alias', 'potential_call_argument')}
    return {'schema_version': 1, 'file': str(path), 'counts': counts,
            'findings': findings, 'limitations': LIMITATIONS}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('path', nargs='?', type=Path, default=ROOT / 'src' / 'windows_app.cpp')
    args = parser.parse_args()
    print(json.dumps(audit(args.path), indent=2, ensure_ascii=False))


if __name__ == '__main__':
    main()
