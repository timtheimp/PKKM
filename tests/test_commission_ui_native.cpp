#ifdef NDEBUG
#undef NDEBUG
#endif
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace commission_ui_test {
std::wstring requested_menu_label;
std::vector<std::wstring> menu_labels;
UINT popup_count = 0;
UINT popup_flags = 0;
UINT selected_command = 0;
UINT message_box_count = 0;
UINT message_box_flags = 0;
std::wstring message_box_title;
std::wstring message_box_text;
}

BOOL WINAPI commission_ui_test_track_popup_menu(HMENU menu, UINT flags, int x, int y,
        int reserved, HWND owner, const RECT* rect) {
    (void)x;
    (void)y;
    (void)reserved;
    (void)owner;
    (void)rect;
    ++commission_ui_test::popup_count;
    commission_ui_test::popup_flags = flags;
    commission_ui_test::selected_command = 0;
    commission_ui_test::menu_labels.clear();
    const int item_count = GetMenuItemCount(menu);
    for (int index = 0; index < item_count; ++index) {
        wchar_t label[512]{};
        GetMenuStringW(menu, static_cast<UINT>(index), label,
            static_cast<int>(sizeof(label) / sizeof(label[0])), MF_BYPOSITION);
        commission_ui_test::menu_labels.emplace_back(label);
        if (!commission_ui_test::requested_menu_label.empty()
            && commission_ui_test::requested_menu_label == label)
            commission_ui_test::selected_command = GetMenuItemID(menu, index);
    }
    return static_cast<BOOL>(commission_ui_test::selected_command);
}

int WINAPI commission_ui_test_message_box(HWND owner, LPCWSTR text, LPCWSTR caption, UINT flags) {
    (void)owner;
    ++commission_ui_test::message_box_count;
    commission_ui_test::message_box_flags = flags;
    commission_ui_test::message_box_title = caption ? caption : L"";
    commission_ui_test::message_box_text = text ? text : L"";
    return IDOK;
}

#define TrackPopupMenu commission_ui_test_track_popup_menu
#define MessageBoxW commission_ui_test_message_box
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain
#undef MessageBoxW
#undef TrackPopupMenu

namespace {
constexpr int kExpectedCommissionPicker = 6510;
constexpr int kExpectedCommissionMarketPrice = 6511;
constexpr int kExpectedCommissionPreview = 6512;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool control_inside_client(HWND window, HWND control) {
    RECT screen{};
    RECT client{};
    if (!GetWindowRect(control, &screen) || !GetClientRect(window, &client)) return false;
    POINT corners[2] = {{screen.left, screen.top}, {screen.right, screen.bottom}};
    MapWindowPoints(nullptr, window, corners, 2);
    return corners[0].y >= client.top && corners[1].y <= client.bottom;
}
}

int main() {
    try {
        app_instance = GetModuleHandleW(nullptr);
        kingdom = pkkm::Kingdom{};
        kingdom.name = "Commission UI fixture";
        kingdom.treasury_bp = 12;
        kingdom.unrest = 3;
        dirty = false;

        const HWND tab_a = reinterpret_cast<HWND>(static_cast<INT_PTR>(1));
        const HWND tab_b = reinterpret_cast<HWND>(static_cast<INT_PTR>(2));
        const HWND tab_c = reinterpret_cast<HWND>(static_cast<INT_PTR>(3));
        const std::vector<HWND> tab_controls{tab_a, tab_b, tab_c};
        const auto ordered_controls = order_tab_dependencies(tab_controls, {{tab_a, tab_b}, {tab_c, tab_a}});
        require(ordered_controls == std::vector<HWND>{tab_c, tab_a, tab_b},
            "valid tab dependency graph was not topologically ordered");
        const auto cyclic_controls = order_tab_dependencies(tab_controls, {{tab_a, tab_b}, {tab_b, tab_a}});
        require(cyclic_controls.empty(), "tab dependency cycle was not rejected");
        const HWND missing_tab = reinterpret_cast<HWND>(static_cast<INT_PTR>(4));
        const auto missing_prerequisite = order_tab_dependencies(tab_controls, {{missing_tab, tab_a}});
        require(missing_prerequisite.empty(), "missing tab prerequisite was not rejected");
        require(tab_controls == std::vector<HWND>{tab_a, tab_b, tab_c},
            "tab-order validation mutated the input controls");

        WNDCLASSW action_class{};
        action_class.hInstance = app_instance;
        action_class.lpfnWndProc = turn_actions_proc;
        action_class.lpszClassName = L"PKKMCommissionUiNativeTest";
        require(RegisterClassW(&action_class), "commission UI test class registration failed");

        HWND owner = CreateWindowW(L"STATIC", L"commission owner", WS_OVERLAPPED,
            80, 80, 480, 240, nullptr, nullptr, app_instance, nullptr);
        require(owner != nullptr, "commission UI owner creation failed");
        HWND display = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
            0, 0, 400, 200, owner,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDisplay)), app_instance, nullptr);
        require(display != nullptr, "commission UI owner display creation failed");

        HWND window = CreateWindowExW(0, action_class.lpszClassName, L"commission test",
            WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_VISIBLE,
            80, 80, 900, 900, owner, nullptr, app_instance, nullptr);
        require(window != nullptr, "production Turn Actions window creation failed");

        HWND item = GetDlgItem(window, kCommissionItem);
        HWND picker = GetDlgItem(window, kExpectedCommissionPicker);
        HWND recipient = GetDlgItem(window, kCommissionRecipient);
        HWND market_price = GetDlgItem(window, kExpectedCommissionMarketPrice);
        HWND crafters = GetDlgItem(window, kCommissionCrafters);
        HWND preview = GetDlgItem(window, kExpectedCommissionPreview);
        HWND apply = GetDlgItem(window, kCommissionApply);
        require(item && picker && recipient && market_price && crafters && preview && apply,
            "commission reference, market-price, preview, or apply control is missing");

        for (const HWND control : {item, picker, recipient, market_price, crafters, preview, apply}) {
            require((GetWindowLongPtrW(control, GWL_STYLE) & WS_TABSTOP) != 0,
                "commission workflow control is not keyboard reachable");
        }

        SetWindowPos(window, nullptr, 80, 80, 760, 650, SWP_NOZORDER | SWP_NOACTIVATE);
        MSG queued{};
        while (PeekMessageW(&queued, window, kTurnActionsDeferredLayout,
                   kTurnActionsDeferredLayout, PM_REMOVE)) {
            TranslateMessage(&queued);
            DispatchMessageW(&queued);
        }
        const std::vector<HWND> expected_commission_order{
            item, picker, recipient, market_price, crafters, preview, apply};
        const auto sequence = std::search(turn_actions_tab_order.begin(), turn_actions_tab_order.end(),
            expected_commission_order.begin(), expected_commission_order.end());
        require(sequence != turn_actions_tab_order.end(),
            "commission handler dependencies are absent from the generated tab order");
        SetFocus(item);
        SendMessageW(window, WM_KEYDOWN, VK_TAB, 0);
        require(GetFocus() == picker, "Tab did not move from the editable item to its reference picker");
        SetFocus(recipient);
        std::array<BYTE, 256> keyboard_state{};
        GetKeyboardState(keyboard_state.data());
        keyboard_state[VK_SHIFT] = 0x80;
        SetKeyboardState(keyboard_state.data());
        SendMessageW(window, WM_KEYDOWN, VK_TAB, 0);
        keyboard_state[VK_SHIFT] = 0;
        SetKeyboardState(keyboard_state.data());
        require(GetFocus() == picker, "Shift+Tab did not traverse the generated tab order in reverse");
        require(control_inside_client(window, picker), "Tab navigation left the focused picker off-screen");

        const auto& commission_catalog = pkkm::commission_reference_catalog();
        require(!commission_catalog.empty(), "commission reference catalog is empty");
        const auto& reference_item = commission_catalog.front();
        SetWindowTextW(item, L"Previous manual item");
        SetWindowTextW(recipient, L"Test recipient");
        SetWindowTextW(market_price, L"9876");
        SetWindowTextW(crafters, L"2");
        const std::string kingdom_before_cancel = pkkm::serialize_kingdom(kingdom);
        dirty = false;
        commission_ui_test::requested_menu_label.clear();
        commission_ui_test::popup_count = 0;
        commission_ui_test::message_box_count = 0;
        SendMessageW(picker, BM_CLICK, 0, 0);
        require(commission_ui_test::popup_count == 1
                && commission_ui_test::selected_command == 0,
            "canceling the reference picker did not return without a selection");
        require(manager_text(window, kCommissionItem) == L"Previous manual item"
                && manager_text(window, kCommissionRecipient) == L"Test recipient"
                && manager_text(window, kCommissionMarketPrice) == L"9876"
                && manager_text(window, kCommissionCrafters) == L"2",
            "canceling the reference picker changed the commission draft");
        require(pkkm::serialize_kingdom(kingdom) == kingdom_before_cancel && !dirty,
            "canceling the reference picker mutated the kingdom or dirty state");

        const std::wstring named_item_label = widen(reference_item.name) + L" - market "
            + std::to_wstring(reference_item.market_price_gp) + L" gp";
        commission_ui_test::requested_menu_label = named_item_label;
        commission_ui_test::popup_count = 0;
        SendMessageW(picker, BM_CLICK, 0, 0);
        require(commission_ui_test::popup_count == 1
                && (commission_ui_test::popup_flags & TPM_RETURNCMD) != 0
                && (commission_ui_test::popup_flags & TPM_RIGHTBUTTON) != 0,
            "the Reference button did not open the command-returning production menu");
        require(std::find(commission_ui_test::menu_labels.begin(), commission_ui_test::menu_labels.end(),
                    named_item_label) != commission_ui_test::menu_labels.end(),
            "the production reference menu omitted the named market-price entry");
        require(manager_text(window, kCommissionItem) == widen(reference_item.name)
                && manager_text(window, kCommissionMarketPrice).empty()
                && manager_text(window, kCommissionRecipient) == L"Test recipient"
                && manager_text(window, kCommissionCrafters) == L"2",
            "named reference selection did not stage its name while preserving the other fields");
        require(manager_text(window, kCommissionStatus).find(L"enter its market price (gp)")
                != std::wstring::npos,
            "named reference selection did not require an explicit market price");
        require(pkkm::serialize_kingdom(kingdom) == kingdom_before_cancel && !dirty,
            "named reference selection mutated the kingdom or dirty state");
        const std::wstring selected_market_price = std::to_wstring(reference_item.market_price_gp);
        SetWindowTextW(market_price, selected_market_price.c_str());
        require(commission_source_assertion(read_commission_inputs(window)).has_value(),
            "matching the catalog market price did not retain its source assertion");

        const auto armor_reference = pkkm::commission_armor_enhancement_reference(2);
        const std::wstring armor_menu_label = L"Armor enhancement reference +2 - base "
            + std::to_wstring(armor_reference.base_price_gp) + L" gp";
        const std::wstring item_before_armor = manager_text(window, kCommissionItem);
        const std::wstring recipient_before_armor = manager_text(window, kCommissionRecipient);
        const std::wstring price_before_armor = manager_text(window, kCommissionMarketPrice);
        const std::wstring crafters_before_armor = manager_text(window, kCommissionCrafters);
        const std::string kingdom_before_armor = pkkm::serialize_kingdom(kingdom);
        const bool dirty_before_armor = dirty;
        commission_ui_test::requested_menu_label = armor_menu_label;
        commission_ui_test::popup_count = 0;
        commission_ui_test::message_box_count = 0;
        SendMessageW(picker, BM_CLICK, 0, 0);
        require(commission_ui_test::popup_count == 1
                && commission_ui_test::message_box_count == 1,
            "armor reference selection did not route through the informational preview");
        require(std::find(commission_ui_test::menu_labels.begin(), commission_ui_test::menu_labels.end(),
                    armor_menu_label) != commission_ui_test::menu_labels.end(),
            "the production reference menu omitted the armor enhancement entry");
        require(commission_ui_test::message_box_title == L"Armor Enhancement Reference"
                && (commission_ui_test::message_box_flags & MB_ICONINFORMATION) != 0
                && commission_ui_test::message_box_text.find(L"Base price "
                    + std::to_wstring(armor_reference.base_price_gp) + L" gp") != std::wstring::npos
                && commission_ui_test::message_box_text.find(L"not an item price") != std::wstring::npos,
            "armor reference preview omitted its informational price boundary");
        require(manager_text(window, kCommissionItem) == item_before_armor
                && manager_text(window, kCommissionRecipient) == recipient_before_armor
                && manager_text(window, kCommissionMarketPrice) == price_before_armor
                && manager_text(window, kCommissionCrafters) == crafters_before_armor,
            "armor reference preview changed the commission draft");
        require(pkkm::serialize_kingdom(kingdom) == kingdom_before_armor
                && dirty == dirty_before_armor,
            "armor reference preview mutated the kingdom or dirty state");

        SetWindowTextW(item, L"Manual commission item");
        SetWindowTextW(recipient, L"Test recipient");
        SetWindowTextW(market_price, L"16000");
        SetWindowTextW(crafters, L"1");
        const std::string before_preview = pkkm::serialize_kingdom(kingdom);
        const int unrest_before = kingdom.unrest;
        dirty = false;
        SetFocus(preview);
        SendMessageW(window, WM_KEYDOWN, VK_RETURN, 0);
        require(pkkm::serialize_kingdom(kingdom) == before_preview,
            "commission Preview mutated the kingdom");
        require(!dirty && kingdom.unrest == unrest_before,
            "commission Preview changed dirty state or Unrest");
        require(IsWindowEnabled(apply), "Apply was not enabled after a valid Preview");
        const std::wstring preview_status = manager_text(window, kCommissionStatus);
        require(preview_status.find(L"BP") != std::wstring::npos,
            "commission Preview did not display the BP conversion");

        SetFocus(apply);
        SendMessageW(window, WM_KEYDOWN, VK_RETURN, 0);
        require(kingdom.treasury_bp == 10, "Apply did not deduct 2 BP from a 16,000 gp commission");
        require(kingdom.unrest == unrest_before, "commission Apply changed Unrest");
        require(kingdom.commissions.size() == 1, "Apply did not append exactly one commission record");
        const auto& record = kingdom.commissions.back();
        require(record.item_name == "Manual commission item" && record.recipient == "Test recipient",
            "commission Apply lost the entered identity");
        require(record.market_price_gp == std::optional<int>{16000} && record.cost_bp == 2,
            "commission Apply did not persist market price and converted BP cost");
        require(!record.source_assertion.has_value(),
            "manual commission unexpectedly claimed a named-reference source assertion");
        require(dirty, "commission Apply did not mark the document dirty");
        SendMessageW(window, WM_KEYDOWN, VK_RETURN, 1 | 0x40000000);
        require(kingdom.commissions.size() == 1 && kingdom.treasury_bp == 10,
            "repeated Enter applied the commission more than once");

        DestroyWindow(window);
        DestroyWindow(owner);
        UnregisterClassW(action_class.lpszClassName, app_instance);
        std::cout << "commission UI native workflow passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
