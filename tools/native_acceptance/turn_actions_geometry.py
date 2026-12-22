"""Inspect a running PKKM Win32 window and emit a JSON control inventory.

This module is intentionally independent of the PKKM executable. It is used by
native acceptance tests after the exact Release binary has been launched and
after the caller has captured the current window state.
"""

from __future__ import annotations

import argparse
import ctypes
import json
import os
import sys
import time
from ctypes import wintypes
from dataclasses import dataclass
from typing import Any, Iterable


PHASE_FRAME_TITLES = (
    "Phase 1 - Upkeep",
    "Phase 2 - Improvement",
    "Phase 3 - Income",
    "Phase 4 - Event",
    "Audit history and reversals",
)


@dataclass(frozen=True)
class Rect:
    left: int
    top: int
    right: int
    bottom: int

    @classmethod
    def from_value(cls, value: Iterable[int]) -> "Rect":
        left, top, right, bottom = (int(part) for part in value)
        return cls(left, top, right, bottom)

    def to_list(self) -> list[int]:
        return [self.left, self.top, self.right, self.bottom]

    @property
    def width(self) -> int:
        return self.right - self.left

    @property
    def height(self) -> int:
        return self.bottom - self.top

    def matches_size(self, width: int, height: int) -> bool:
        return self.width == int(width) and self.height == int(height)

    def overlaps(self, other: "Rect") -> bool:
        return (
            max(self.left, other.left) < min(self.right, other.right)
            and max(self.top, other.top) < min(self.bottom, other.bottom)
        )


def _control_name(child: dict[str, Any]) -> str:
    text = str(child.get("text", ""))
    if text:
        return text
    class_name = str(child.get("class", ""))
    control_id = child.get("id", 0)
    return f"<{class_name or 'anonymous'}:{control_id}>"


def extract_phase_frames(children: Iterable[dict[str, Any]]) -> dict[str, list[int]]:
    """Return phase-frame rectangles in child-enumeration order."""

    frames: dict[str, list[int]] = {}
    for child in children:
        text = str(child.get("text", ""))
        if text in PHASE_FRAME_TITLES and text not in frames:
            frames[text] = [int(part) for part in child["rect"]]
    return frames


def find_overlaps(
    children: Iterable[dict[str, Any]],
    excluded_titles: Iterable[str] = (),
) -> list[list[str]]:
    """Return true pairwise intersections, excluding named frame controls."""

    excluded = set(excluded_titles)
    visible = [
        child
        for child in children
        if child.get("visible", True)
        and child.get("rect")
        and str(child.get("text", "")) not in excluded
    ]
    overlaps: list[list[str]] = []
    for index, left in enumerate(visible):
        left_rect = Rect.from_value(left["rect"])
        for right in visible[index + 1 :]:
            if left_rect.overlaps(Rect.from_value(right["rect"])):
                overlaps.append([_control_name(left), _control_name(right)])
    return overlaps


def _require_windows() -> None:
    if os.name != "nt":
        raise RuntimeError("turn_actions_geometry requires Windows Win32 APIs")


def _win32() -> Any:
    _require_windows()
    return ctypes.WinDLL("user32", use_last_error=True)


def enable_per_monitor_dpi() -> bool:
    """Make this inspector use the target process' physical coordinate space."""

    if os.name != "nt":
        return False
    user32 = _win32()
    setter = getattr(user32, "SetProcessDpiAwarenessContext", None)
    if setter is None:
        return False
    setter.argtypes = [ctypes.c_void_p]
    setter.restype = ctypes.c_bool
    return bool(setter(ctypes.c_void_p(-4)))  # PER_MONITOR_AWARE_V2


def _text(user32: Any, hwnd: int) -> str:
    buffer = ctypes.create_unicode_buffer(512)
    user32.GetWindowTextW(hwnd, buffer, len(buffer))
    return buffer.value


def _class_name(user32: Any, hwnd: int) -> str:
    buffer = ctypes.create_unicode_buffer(256)
    user32.GetClassNameW(hwnd, buffer, len(buffer))
    return buffer.value


def _screen_rect(user32: Any, hwnd: int) -> Rect:
    rect = wintypes.RECT()
    if not user32.GetWindowRect(hwnd, ctypes.byref(rect)):
        raise ctypes.WinError(ctypes.get_last_error())
    return Rect(rect.left, rect.top, rect.right, rect.bottom)


def _client_rect(user32: Any, hwnd: int) -> Rect:
    rect = wintypes.RECT()
    if not user32.GetClientRect(hwnd, ctypes.byref(rect)):
        raise ctypes.WinError(ctypes.get_last_error())
    return Rect(rect.left, rect.top, rect.right, rect.bottom)


def _child_client_rect(user32: Any, parent: int, child: int) -> Rect:
    screen = _screen_rect(user32, child)
    left_top = wintypes.POINT(screen.left, screen.top)
    right_bottom = wintypes.POINT(screen.right, screen.bottom)
    user32.ScreenToClient(parent, ctypes.byref(left_top))
    user32.ScreenToClient(parent, ctypes.byref(right_bottom))
    return Rect(left_top.x, left_top.y, right_bottom.x, right_bottom.y)


def _process_id(user32: Any, hwnd: int) -> int:
    process_id = wintypes.DWORD()
    user32.GetWindowThreadProcessId(hwnd, ctypes.byref(process_id))
    return int(process_id.value)


def _configure_user32(user32: Any) -> None:
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user32.GetClassNameW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user32.GetWindowRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
    user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
    user32.ScreenToClient.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.POINT)]
    user32.GetDlgCtrlID.argtypes = [wintypes.HWND]
    user32.GetDlgCtrlID.restype = ctypes.c_int
    user32.IsWindowVisible.argtypes = [wintypes.HWND]
    user32.IsWindowVisible.restype = ctypes.c_bool
    user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user32.SetCursorPos.argtypes = [ctypes.c_int, ctypes.c_int]
    user32.SetCursorPos.restype = ctypes.c_bool
    user32.SetForegroundWindow.argtypes = [wintypes.HWND]
    user32.SetForegroundWindow.restype = ctypes.c_bool
    user32.mouse_event.argtypes = [wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_ulonglong]


def find_top_level_window(title: str, process_id: int | None = None) -> int:
    """Find the first visible top-level window with the requested title."""

    user32 = _win32()
    _configure_user32(user32)
    matches: list[int] = []
    callback_type = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)

    @callback_type
    def callback(hwnd: int, _lparam: int) -> bool:
        if not user32.IsWindowVisible(hwnd) or _text(user32, hwnd) != title:
            return True
        if process_id is None or _process_id(user32, hwnd) == process_id:
            matches.append(int(hwnd))
        return True

    user32.EnumWindows(callback, 0)
    if not matches:
        raise RuntimeError(f"No visible top-level window matched title {title!r}")
    return matches[0]


def capture_window(hwnd: int, include_hidden: bool = False) -> dict[str, Any]:
    """Capture the target window and all direct/indirect child controls."""

    enable_per_monitor_dpi()
    user32 = _win32()
    _configure_user32(user32)
    children: list[dict[str, Any]] = []
    callback_type = ctypes.WINFUNCTYPE(ctypes.c_bool, wintypes.HWND, wintypes.LPARAM)

    @callback_type
    def callback(child: int, _lparam: int) -> bool:
        visible = bool(user32.IsWindowVisible(child))
        if include_hidden or visible:
            rect = _child_client_rect(user32, hwnd, child)
            children.append(
                {
                    "hwnd": int(child),
                    "id": int(user32.GetDlgCtrlID(child)),
                    "class": _class_name(user32, child),
                    "text": _text(user32, child),
                    "visible": visible,
                    "rect": rect.to_list(),
                }
            )
        return True

    user32.EnumChildWindows(hwnd, callback, 0)
    client = _client_rect(user32, hwnd)
    window_rect = _screen_rect(user32, hwnd)
    snapshot = {
        "pid": _process_id(user32, hwnd),
        "hwnd": int(hwnd),
        "title": _text(user32, hwnd),
        "window_rect": window_rect.to_list(),
        "client": client.to_list(),
        "children": children,
    }
    snapshot["phase_frames"] = extract_phase_frames(children)
    snapshot["overlaps"] = find_overlaps(children, PHASE_FRAME_TITLES)
    snapshot["all_overlaps"] = find_overlaps(children)
    return snapshot


def resize_window(hwnd: int, width: int, height: int) -> None:
    """Resize a top-level window from the inspector's DPI-aware process."""

    enable_per_monitor_dpi()
    user32 = _win32()
    _configure_user32(user32)
    user32.SetWindowPos.argtypes = [
        wintypes.HWND,
        wintypes.HWND,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_int,
        ctypes.c_uint,
    ]
    user32.SetWindowPos.restype = ctypes.c_bool
    flags = 0x0040 | 0x0010  # SWP_SHOWWINDOW | SWP_NOACTIVATE
    if not user32.SetWindowPos(hwnd, 0, 80, 80, width, height, flags):
        raise ctypes.WinError(ctypes.get_last_error())


def mouse_resize_window(
    hwnd: int,
    width: int,
    height: int,
    settle_ms: int = 500,
) -> dict[str, Any]:
    """Perform one genuine bottom-right mouse resize and report its result.

    This is deliberately an evidence-producing gesture, not a fallback for
    ``SetWindowPos``. The returned ``changed`` flag must be verified by the
    caller before treating the gesture as accepted.
    """

    enable_per_monitor_dpi()
    user32 = _win32()
    _configure_user32(user32)
    before = _screen_rect(user32, hwnd)
    target = Rect(before.left, before.top, before.left + int(width), before.top + int(height))
    if not user32.SetForegroundWindow(hwnd):
        foreground_warning = "SetForegroundWindow returned false"
    else:
        foreground_warning = None
    start_x = before.right - 2
    start_y = before.bottom - 2
    end_x = target.right - 2
    end_y = target.bottom - 2
    if not user32.SetCursorPos(start_x, start_y):
        raise ctypes.WinError(ctypes.get_last_error())
    time.sleep(0.1)
    user32.mouse_event(0x0002, 0, 0, 0, 0)  # MOUSEEVENTF_LEFTDOWN
    steps = 20
    for step in range(1, steps + 1):
        x = start_x + (end_x - start_x) * step // steps
        y = start_y + (end_y - start_y) * step // steps
        if not user32.SetCursorPos(x, y):
            user32.mouse_event(0x0004, 0, 0, 0, 0)
            raise ctypes.WinError(ctypes.get_last_error())
        time.sleep(0.02)
    user32.mouse_event(0x0004, 0, 0, 0, 0)  # MOUSEEVENTF_LEFTUP
    time.sleep(max(0, int(settle_ms)) / 1000)
    after = _screen_rect(user32, hwnd)
    return {
        "before": before.to_list(),
        "after": after.to_list(),
        "requested_size": [int(width), int(height)],
        "changed": before.to_list() != after.to_list(),
        "requested_size_reached": after.matches_size(width, height),
        "foreground_warning": foreground_warning,
        "gesture_start": [start_x, start_y],
        "gesture_end": [end_x, end_y],
    }


def _parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--window-id", type=int, help="top-level HWND")
    target.add_argument("--title", help="visible top-level window title")
    parser.add_argument("--pid", type=int, help="restrict --title lookup to this PID")
    parser.add_argument("--include-hidden", action="store_true")
    parser.add_argument(
        "--resize",
        nargs=2,
        type=int,
        metavar=("WIDTH", "HEIGHT"),
        help="resize the target before capturing",
    )
    parser.add_argument(
        "--mouse-resize",
        nargs=2,
        type=int,
        metavar=("WIDTH", "HEIGHT"),
        help="perform one genuine bottom-right mouse resize before capturing",
    )
    parser.add_argument("--settle-ms", type=int, default=500)
    parser.add_argument("--output", help="JSON output path; stdout when omitted")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = _parse_args(sys.argv[1:] if argv is None else argv)
    hwnd = args.window_id
    if hwnd is None:
        hwnd = find_top_level_window(args.title, args.pid)
    if args.resize:
        resize_window(hwnd, args.resize[0], args.resize[1])
        time.sleep(max(0, args.settle_ms) / 1000)
    snapshot = capture_window(hwnd, include_hidden=args.include_hidden)
    if args.mouse_resize:
        snapshot["mouse_resize"] = mouse_resize_window(
            hwnd,
            args.mouse_resize[0],
            args.mouse_resize[1],
            args.settle_ms,
        )
        snapshot = capture_window(hwnd, include_hidden=args.include_hidden) | {
            "mouse_resize": snapshot["mouse_resize"],
        }
    rendered = json.dumps(snapshot, indent=2, sort_keys=True) + "\n"
    if args.output:
        with open(args.output, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(rendered)
    else:
        print(rendered, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
