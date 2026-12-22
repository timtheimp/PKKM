// Native regression harness: compile as a console executable on Windows.
// It includes the production implementation so the real procedure and its
// internal IDs/state are available in this translation unit.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
namespace {
bool reserve_test_taskbar = false;
BOOL WINAPI test_monitor_info(HMONITOR monitor, LPMONITORINFO info) {
    const BOOL result = GetMonitorInfoW(monitor, info);
    if (result && reserve_test_taskbar) info->rcWork.bottom -= 120;
    return result;
}
}
// Model a reserved taskbar without changing the desktop's global work area.
#define GetMonitorInfoW test_monitor_info
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain

#include <cstdio>
#include <commctrl.h>

namespace {

void pump_deferred(HWND) {
    MSG message{};
    for (int pass = 0; pass != 8; ++pass) {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }

    }
}

bool inspect_combo(HWND parent, int id, const wchar_t* label) {
    HWND combo = GetDlgItem(parent, id);
    if (!combo) {
        std::fwprintf(stderr, L"FAIL %ls: missing child control\n", label);
        return false;
    }
    SendMessageW(parent, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
    RECT client{}, child{};
    GetClientRect(parent, &client);
    bool in_view = false;
    for (int page = 0; page < 50; ++page) {
        GetWindowRect(combo, &child);
        MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&child), 2);
        in_view = child.left >= client.left && child.right <= client.right &&
                  child.top >= client.top && child.bottom <= client.bottom;
        if (in_view) break;
        const int before = GetScrollPos(parent, SB_VERT);
        SendMessageW(parent, WM_VSCROLL, MAKEWPARAM(SB_PAGEDOWN, 0), 0);
        if (GetScrollPos(parent, SB_VERT) == before) break;
    }
    const LRESULT count = SendMessageW(combo, CB_GETCOUNT, 0, 0);
    const LRESULT row_height = SendMessageW(combo, CB_GETITEMHEIGHT, 0, 0);
    RECT popup{};
    const LRESULT has_rect = SendMessageW(combo, CB_GETDROPPEDCONTROLRECT, 0,
                                          reinterpret_cast<LPARAM>(&popup));
    std::printf("%ls: CB_GETCOUNT=%lld CB_GETITEMHEIGHT=%lld ", label,
                static_cast<long long>(count), static_cast<long long>(row_height));
    if (has_rect) {
        std::printf("CB_GETDROPPEDCONTROLRECT={%ld,%ld,%ld,%ld} ",
                    popup.left, popup.top, popup.right, popup.bottom);
    } else {
        std::printf("CB_GETDROPPEDCONTROLRECT=unavailable ");
    }
    std::printf("\n");
    RECT control{};
    const bool have_control = GetWindowRect(combo, &control) != FALSE;
    const long required_height = have_control ? (control.bottom - control.top) + 3 * static_cast<long>(row_height) : 0;
    bool ok = in_view && count == 3 && row_height > 0 && has_rect && have_control &&
              popup.bottom - popup.top >= required_height;
    const wchar_t* expected_rows[] = {L"Minor", L"Medium", L"Major"};
    for (int index = 0; index < 3 && ok; ++index) {
        wchar_t text[64]{};
        const LRESULT length = SendMessageW(combo, CB_GETLBTEXTLEN, index, 0);
        if (length < 0 || length >= static_cast<LRESULT>(sizeof(text) / sizeof(text[0])) ||
            SendMessageW(combo, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(text)) != length ||
            std::wstring(text) != expected_rows[index]) ok = false;
    }
    COMBOBOXINFO info{sizeof(info)};
    SendMessageW(combo, CB_SHOWDROPDOWN, TRUE, 0);
    pump_deferred(parent);
    RECT list_client{};
    const bool list_ok = GetComboBoxInfo(combo, &info) && info.hwndList &&
                         IsWindowVisible(info.hwndList) && GetClientRect(info.hwndList, &list_client);
    RECT list_screen{};
    MONITORINFO monitor{sizeof(monitor)};
    const bool on_screen = list_ok && GetWindowRect(info.hwndList, &list_screen) &&
        GetMonitorInfoW(MonitorFromWindow(info.hwndList, MONITOR_DEFAULTTONEAREST), &monitor) &&
        list_screen.left >= monitor.rcWork.left && list_screen.right <= monitor.rcWork.right &&
        list_screen.top >= monitor.rcWork.top && list_screen.bottom <= monitor.rcWork.bottom;
    bool rows_fit = list_ok;
    for (int index = 0; index < 3 && rows_fit; ++index) {
        RECT item{};
        rows_fit = SendMessageW(info.hwndList, LB_GETITEMRECT, index, reinterpret_cast<LPARAM>(&item)) != LB_ERR &&
                   item.top >= list_client.top && item.bottom <= list_client.bottom;
    }
    std::printf("  in_client=%d list_visible=%d on_work_area=%d rows_fit=%d list_height=%ld\n",
                in_view, list_ok, on_screen, rows_fit, list_client.bottom - list_client.top);
    ok = ok && list_ok && on_screen && rows_fit && list_client.bottom - list_client.top >= 3 * row_height;
    if (ok) {
        for (int index = 0; index < 3; ++index) {
            const LRESULT selected = SendMessageW(combo, CB_SETCURSEL, index, 0);
            if (selected != index) ok = false;
            const LRESULT actual = SendMessageW(combo, CB_GETCURSEL, 0, 0);
            if (actual != index) ok = false;
        }
    }
    SendMessageW(combo, CB_SHOWDROPDOWN, FALSE, 0);
    if (!ok) std::fwprintf(stderr, L"FAIL %ls: three selectable rows and sufficient configured height required\n", label);
    return ok;
}

bool check_state(HWND window, const wchar_t* state) {
    pump_deferred(window);
    std::wprintf(L"STATE %ls\n", state);
    const bool magic_ok = inspect_combo(window, kMagicItemCategory, L"kMagicItemCategory");
    const bool sale_ok = inspect_combo(window, kSaleCategory, L"kSaleCategory");
    return magic_ok && sale_ok;
}

} // namespace

int main() {
    app_instance = GetModuleHandleW(nullptr);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    WNDCLASSEXW klass{sizeof(klass)};
    klass.lpfnWndProc = turn_actions_proc;
    klass.hInstance = app_instance;
    klass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    klass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    klass.lpszClassName = L"PKKM_TurnActionsDropdownRegression";
    if (!RegisterClassExW(&klass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        std::fprintf(stderr, "RegisterClassExW failed: %lu\n", GetLastError());
        return 2;
    }
    HWND window = CreateWindowExW(0, klass.lpszClassName, L"Turn Actions regression",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL, 80, 80, 1050, 850, nullptr, nullptr,
        app_instance, nullptr);
    if (!window) {
        std::fprintf(stderr, "CreateWindowExW failed: %lu\n", GetLastError());
        return 2;
    }
    ShowWindow(window, SW_SHOWNORMAL);
    UpdateWindow(window);
    bool ok = check_state(window, L"initial");

    SetWindowPos(window, nullptr, 80, 80, 900, 720, SWP_NOZORDER | SWP_NOACTIVATE);
    pump_deferred(window);
    ok = check_state(window, L"resize") && ok;

    ShowWindow(window, SW_MAXIMIZE);
    pump_deferred(window);
    ok = check_state(window, L"maximize") && ok;

    ShowWindow(window, SW_RESTORE);
    pump_deferred(window);
    ok = check_state(window, L"restore") && ok;

    SendMessageW(window, WM_VSCROLL, MAKEWPARAM(SB_PAGEDOWN, 0), 0);
    pump_deferred(window);
    ok = check_state(window, L"scroll") && ok;

    // Exercise taskbar-adjacent placement independently of the runner's display size.
    reserve_test_taskbar = true;
    ok = inspect_combo(window, kMagicItemCategory, L"edge setup") && ok;
    RECT combo_rect{}, window_rect{};
    MONITORINFO monitor{sizeof(monitor)};
    if (GetWindowRect(GetDlgItem(window, kMagicItemCategory), &combo_rect) &&
        GetWindowRect(window, &window_rect) &&
        GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor)) {
        SetWindowPos(window, nullptr, window_rect.left,
            window_rect.top + monitor.rcWork.bottom - 10 - combo_rect.bottom,
            0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        ok = check_state(window, L"work-area edge") && ok;
    } else {
        ok = false;
    }

    DestroyWindow(window);
    UnregisterClassW(klass.lpszClassName, app_instance);
    std::puts(ok ? "PASS: native turn-action dropdown regression" : "FAIL: native turn-action dropdown regression");
    return ok ? 0 : 1;
}
