"""Small, dependency-free helpers for C++ source-contract tests."""

from __future__ import annotations

import re


def _mask_comments_and_literals(source: str) -> str:
    """Blank comments and C++ literals while preserving source offsets."""
    masked = list(source)
    length = len(source)
    i = 0

    def blank(start: int, end: int) -> None:
        for position in range(start, min(end, length)):
            if source[position] not in "\r\n":
                masked[position] = " "

    while i < length:
        if source.startswith("//", i):
            end = i + 2
            while end < length and source[end] not in "\r\n":
                end += 1
            blank(i, end)
            i = end
            continue

        if source.startswith("/*", i):
            close = source.find("*/", i + 2)
            end = length if close < 0 else close + 2
            blank(i, end)
            i = end
            continue

        if source.startswith('R"', i):
            delimiter_start = i + 2
            open_paren = source.find("(", delimiter_start)
            if open_paren >= 0:
                delimiter = source[delimiter_start:open_paren]
                terminator = ")" + delimiter + '"'
                close = source.find(terminator, open_paren + 1)
                end = length if close < 0 else close + len(terminator)
                blank(i, end)
                i = end
                continue

        if source[i] in ('"', "'"):
            quote = source[i]
            end = i + 1
            while end < length:
                if source[end] == "\\":
                    end += 2
                    continue
                if source[end] == quote:
                    end += 1
                    break
                end += 1
            blank(i, end)
            i = end
            continue

        i += 1

    return "".join(masked)


def _matching_delimiter(masked: str, start: int, opening: str, closing: str) -> int | None:
    depth = 0
    for position in range(start, len(masked)):
        char = masked[position]
        if char == opening:
            depth += 1
        elif char == closing:
            depth -= 1
            if depth == 0:
                return position
    return None


def function_body(source: str, function_name: str) -> str:
    """Return a named C++ function definition body, ignoring declarations."""
    masked = _mask_comments_and_literals(source)
    pattern = re.compile(r"(?<![A-Za-z0-9_])" + re.escape(function_name) + r"\s*\(")

    for match in pattern.finditer(masked):
        opening_paren = masked.find("(", match.start())
        closing_paren = _matching_delimiter(masked, opening_paren, "(", ")")
        if closing_paren is None:
            continue

        position = closing_paren + 1
        paren_depth = 0
        bracket_depth = 0
        while position < len(masked):
            char = masked[position]
            if char == "(":
                paren_depth += 1
            elif char == ")" and paren_depth:
                paren_depth -= 1
            elif char == ")":
                break
            elif char == "[":
                bracket_depth += 1
            elif char == "]" and bracket_depth:
                bracket_depth -= 1
            elif not paren_depth and not bracket_depth:
                if char == ";":
                    break
                if char == "{":
                    closing_brace = _matching_delimiter(masked, position, "{", "}")
                    if closing_brace is not None:
                        return source[position + 1:closing_brace]
                    break
            position += 1

    raise AssertionError(f"C++ function definition not found: {function_name}")


def function_body_from_signature(source: str, signature: str) -> str:
    """Extract by the function name in a recorded declaration/signature."""
    match = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*\(", signature)
    if match is None:
        raise AssertionError(f"function name not found in source signature: {signature!r}")
    return function_body(source, match.group(1))


def between(source: str, start: str, end: str) -> str:
    """Return text between required literal markers or fail as a test assertion."""
    start_at = source.find(start)
    if start_at < 0:
        raise AssertionError(f"source start marker not found: {start!r}")
    content_at = start_at + len(start)
    end_at = source.find(end, content_at)
    if end_at < 0:
        raise AssertionError(f"source end marker not found after {start!r}: {end!r}")
    return source[content_at:end_at]


def index_of(source: str, token: str) -> int:
    """Return a required token position or raise a clear assertion failure."""
    position = source.find(token)
    if position < 0:
        raise AssertionError(f"required source token not found: {token!r}")
    return position


def rindex_of(source: str, token: str) -> int:
    """Return the last required token position or raise a clear assertion failure."""
    position = source.rfind(token)
    if position < 0:
        raise AssertionError(f"required source token not found: {token!r}")
    return position
