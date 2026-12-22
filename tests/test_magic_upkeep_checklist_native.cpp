#ifdef NDEBUG
#undef NDEBUG
#endif
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
static int test_set_window_text_calls = 0;
static bool test_inject_checklist_refresh_failures = false;
static int test_fail_text_call_a = -1;
static int test_fail_text_call_b = -1;
static BOOL WINAPI test_set_window_text_w(HWND window, LPCWSTR text);
#define SetWindowTextW test_set_window_text_w
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain
#undef SetWindowTextW
#include <cassert>
#include <cstdio>

static BOOL WINAPI test_set_window_text_w(HWND window, LPCWSTR text) {
    ++test_set_window_text_calls;
    if (test_inject_checklist_refresh_failures &&
        (test_set_window_text_calls == test_fail_text_call_a ||
         test_set_window_text_calls == test_fail_text_call_b))
        throw std::runtime_error("injected checklist repaint failure");
    return ::SetWindowTextW(window, text);
}

static int warning_count = 0;
static std::vector<std::wstring> warning_titles;
static std::vector<std::wstring> warning_messages;
static constexpr int kExpectedChecklistApplyProgressId = 6233;
static HWND create_test_refresh_dashboard() {
    HWND dashboard = CreateWindowW(L"STATIC", L"Dashboard refresh fixture", WS_OVERLAPPEDWINDOW,
        80, 80, 900, 700, nullptr, nullptr, app_instance, nullptr);
    if (!dashboard) return nullptr;
    const HWND display = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        0, 0, 800, 600, dashboard,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDisplay)), app_instance, nullptr);
    if (!display) {
        DestroyWindow(dashboard);
        return nullptr;
    }
    return dashboard;
}
static HWND create_owned_test_checklist(const wchar_t* title, HWND owner) {
    return CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMUpkeepNativeRegression", title,
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        80, 80, 1100, 800, owner, nullptr, app_instance, nullptr);
}
static bool mutate_before_next_turn_confirmation = false;
static bool mutate_checklist_before_confirmation = false;
static BOOL CALLBACK close_test_warning(HWND window, LPARAM owner) {
    wchar_t class_name[32]{}, title[80]{};
    GetClassNameW(window, class_name, 32);
    if (std::wstring(class_name) == L"#32770" && GetWindow(window, GW_OWNER) == reinterpret_cast<HWND>(owner)) {
        ++warning_count;
        GetWindowTextW(window, title, 80);
        warning_titles.emplace_back(title);
        wchar_t message[512]{};
        if (const HWND text_control = GetDlgItem(window, 0xFFFF))
            GetWindowTextW(text_control, message, 512);
        warning_messages.emplace_back(message);
        if (std::wstring(title) == L"Incomplete turn checklist") {
            if (mutate_before_next_turn_confirmation) kingdom.name = "Changed during next-turn confirmation";
            if (mutate_checklist_before_confirmation) {
                const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
                assert(found != checklist_step_ids.end());
                SendMessageW(checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())],
                             BM_SETCHECK, BST_CHECKED, 0);
            }
            PostMessageW(window, WM_COMMAND, IDYES, 0);
        } else
            PostMessageW(window, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
static void CALLBACK dismiss_test_warning(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), close_test_warning, reinterpret_cast<LPARAM>(owner));
}

int main(int argc, char** argv) {
    assert(argc == 2 || (argc == 3 && std::string(argv[2]) == "--missing-capture"));
    app_instance = GetModuleHandleW(nullptr);
    kingdom = {};
    prepare_editor_fields();
    const auto source_field = std::find_if(editor_fields.begin(), editor_fields.end(), [](const auto& field) {
        return field.label == L"City stock source";
    });
    assert(source_field != editor_fields.end() && source_field->kind == FieldKind::Choice);
    assert(source_field->read_choice() == 0);
    source_field->write_choice(1);
    assert(edit_draft.magic_item_upkeep_source == "capture-tables" && kingdom.magic_item_upkeep_source == "legacy-catalog");
    edit_draft.magic_item_upkeep_source = "unsupported-future-source";
    assert(source_field->read_choice() == -1);
    try { source_field->write_choice(-1); assert(false); } catch (const std::invalid_argument&) {}
    assert(edit_draft.magic_item_upkeep_source == "unsupported-future-source");
    building_catalog = pkkm::load_building_catalog(argv[1]);
    kingdom = {};
    kingdom.auto_generate_city_magic_items = true;
    pkkm::Settlement city{"Native fixture",0,0,0,0,0,0,{{"Black Market (2H)",2}}};
    city.id = "native.fixture";
    kingdom.settlements = {city};
    pkkm::GreenbeltHex hex; hex.claimed = true; hex.claim_turn = 1; hex.settlement_id = city.id;
    kingdom.greenbelt_map.hexes = {hex};
    pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.stability", true);
    pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.consumption", true);
    const auto initial = kingdom;
    WNDCLASSW cls{};
    cls.lpfnWndProc = turn_checklist_proc;
    cls.hInstance = app_instance;
    cls.lpszClassName = L"PKKMUpkeepNativeRegression";
    assert(RegisterClassW(&cls));

    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    kingdom.turn_progress.clear();
    const bool original_dirty = dirty;
    dirty = false;
    HWND apply_progress = CreateWindowW(cls.lpszClassName, L"Apply Progress regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(apply_progress);
    checklist_window = apply_progress;
    const HWND apply_progress_button = GetDlgItem(apply_progress, kExpectedChecklistApplyProgressId);
    assert(apply_progress_button);
    RECT client{};
    RECT progress_rect{}, next_turn_rect{};
    assert(GetClientRect(apply_progress, &client));
    assert(GetWindowRect(apply_progress_button, &progress_rect));
    assert(GetWindowRect(GetDlgItem(apply_progress, kChecklistApply), &next_turn_rect));
    POINT progress_points[2] = {{progress_rect.left, progress_rect.top}, {progress_rect.right, progress_rect.bottom}};
    POINT next_turn_points[2] = {{next_turn_rect.left, next_turn_rect.top}, {next_turn_rect.right, next_turn_rect.bottom}};
    MapWindowPoints(nullptr, apply_progress, progress_points, 2);
    MapWindowPoints(nullptr, apply_progress, next_turn_points, 2);
    assert(progress_points[0].y == next_turn_points[0].y);
    assert(progress_points[1].x <= next_turn_points[0].x);
    assert(progress_points[1].x <= client.right && progress_points[1].y <= client.bottom);
    assert(client.bottom - progress_points[1].y >= 8);
    const auto stability = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.stability");
    assert(stability != checklist_step_ids.end());
    const auto stability_index = static_cast<std::size_t>(stability - checklist_step_ids.begin());
    const HWND stability_control = checklist_controls[stability_index];
    SendMessageW(stability_control, BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids = {"income.buy_magic_item"};
    const auto before_apply_progress = pkkm::serialize_kingdom(kingdom);
    SendMessageW(apply_progress, WM_COMMAND,
        MAKEWPARAM(kExpectedChecklistApplyProgressId, BN_CLICKED),
        reinterpret_cast<LPARAM>(apply_progress_button));
    const auto applied_progress = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
        [&](const auto& progress) { return progress.turn == kingdom.turn; });
    assert(kingdom.turn == 1);
    assert(applied_progress != kingdom.turn_progress.end());
    assert(applied_progress->completed_step_ids == std::vector<std::string>{"upkeep.stability"});
    assert(applied_progress->skipped_step_ids == std::vector<std::string>{"income.buy_magic_item"});
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 0);
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    assert(pkkm::serialize_kingdom(kingdom) != before_apply_progress);
    assert(dirty && IsWindow(apply_progress));
    assert(SendMessageW(stability_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    assert(turn_checklist_draft_matches_applied());
    DestroyWindow(apply_progress);
    dirty = original_dirty;
    kingdom = initial;

    std::reverse(kingdom.turn_progress[0].completed_step_ids.begin(), kingdom.turn_progress[0].completed_step_ids.end());
    HWND reordered = CreateWindowW(cls.lpszClassName, L"Reordered applied progress", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(reordered);
    const bool reordered_matches = turn_checklist_draft_matches_applied();
    std::printf("Reordered equivalent checklist matches=%d\n", reordered_matches);
    kingdom.turn_progress[0].skipped_step_ids = {"income.buy_magic_item", "income.buy_for_kingdom"};
    checklist_skipped_step_ids = {"income.buy_for_kingdom", "income.buy_magic_item"};
    const bool skipped_order_matches = turn_checklist_draft_matches_applied();
    checklist_skipped_step_ids.push_back("income.buy_magic_item");
    const bool duplicate_rejected = !turn_checklist_draft_matches_applied();
    kingdom.turn_progress[0].completed_step_ids.push_back("income.buy_magic_item");
    const auto contradictory = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "income.buy_magic_item");
    assert(contradictory != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(contradictory - checklist_step_ids.begin())],
        BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids = {"income.buy_for_kingdom", "income.buy_magic_item"};
    const bool contradiction_rejected = !turn_checklist_draft_matches_applied();
    DestroyWindow(reordered);
    kingdom = initial;
    if (!reordered_matches || !skipped_order_matches || !duplicate_rejected || !contradiction_rejected) return 1;
    if (argc == 3) {
        kingdom.magic_item_upkeep_source = "capture-tables";
        const auto before = pkkm::serialize_kingdom(kingdom);
        HWND missing = CreateWindowW(cls.lpszClassName, L"Missing capture", WS_OVERLAPPEDWINDOW,
            80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
        assert(missing);
        const auto magic = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
        assert(magic != checklist_step_ids.end());
        SendMessageW(checklist_controls[static_cast<std::size_t>(magic - checklist_step_ids.begin())], BM_SETCHECK, BST_CHECKED, 0);
        bool rejected = false;
        try { apply_turn_checklist(missing); } catch (const std::exception&) { rejected = true; }
        assert(rejected && pkkm::serialize_kingdom(kingdom) == before);
        assert(SendMessageW(checklist_controls[static_cast<std::size_t>(magic - checklist_step_ids.begin())], BM_GETCHECK, 0, 0) == BST_CHECKED);
        DestroyWindow(missing);
        for (const auto* profile : {"capture-tables", "legacy-catalog"}) {
            kingdom = initial; kingdom.greenbelt_map.hexes.clear(); kingdom.magic_item_upkeep_source = profile;
            missing = CreateWindowW(cls.lpszClassName, L"No hexes missing data", WS_OVERLAPPEDWINDOW,
                80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
            assert(missing);
            warning_count = 0;
            const auto skip_timer = SetTimer(missing, 106, 50, dismiss_test_warning); assert(skip_timer);
            SendMessageW(missing, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                         reinterpret_cast<LPARAM>(GetDlgItem(missing, kChecklistCompleteCurrent)));
            KillTimer(missing, skip_timer);
            assert(warning_count == 0);
            assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id != "upkeep.magic_items");
            assert(kingdom.settlements[0].random_magic_item_stock.empty() && kingdom.settlements[0].magic_item_upkeep_turn == 0);
            DestroyWindow(missing);
        }
        std::puts("PASS: missing capture asset leaves kingdom and checklist unchanged");
        return 0;
    }
    WNDCLASSW auto_action_cls{};
    auto_action_cls.lpfnWndProc = turn_actions_proc;
    auto_action_cls.hInstance = app_instance;
    auto_action_cls.lpszClassName = L"PKKMTurnActions";
    assert(RegisterClassW(&auto_action_cls));

    const auto before_refresh_fixture = kingdom;
    const bool before_refresh_dirty = dirty;
    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    kingdom.turn_progress.clear();
    checklist_skipped_step_ids.clear();
    dirty = false;
    HWND refresh_checklist = CreateWindowW(cls.lpszClassName, L"Apply Progress refresh fixture",
        WS_OVERLAPPEDWINDOW, 80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(refresh_checklist);
    checklist_window = refresh_checklist;
    open_turn_actions_from_checklist(refresh_checklist);
    assert(action_window && IsWindow(action_window));
    const auto read_workflow_status = [] {
        wchar_t text[512]{};
        GetWindowTextW(GetDlgItem(action_window, kActionWorkflowStatus), text, 512);
        return std::wstring(text);
    };
    const auto workflow_before_apply = read_workflow_status();
    const auto stability_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.stability");
    assert(stability_step != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(stability_step - checklist_step_ids.begin())],
        BM_SETCHECK, BST_CHECKED, 0);
    const HWND refresh_apply_progress_button = GetDlgItem(refresh_checklist, kExpectedChecklistApplyProgressId);
    assert(refresh_apply_progress_button);
    SendMessageW(refresh_checklist, WM_COMMAND,
        MAKEWPARAM(kExpectedChecklistApplyProgressId, BN_CLICKED),
        reinterpret_cast<LPARAM>(refresh_apply_progress_button));
    const auto workflow_after_apply = read_workflow_status();
    std::printf("Apply Progress workflow status changed=%d\n", workflow_before_apply != workflow_after_apply);
    assert(workflow_after_apply != workflow_before_apply);
    assert(kingdom.turn == 1 && dirty && turn_checklist_draft_matches_applied());
    assert(IsWindowEnabled(refresh_checklist));
    DestroyWindow(action_window);
    action_window = nullptr;
    DestroyWindow(refresh_checklist);
    kingdom = before_refresh_fixture;
    dirty = before_refresh_dirty;

    HWND action_checklist = CreateWindowW(cls.lpszClassName, L"Auto stock action fixture",
        WS_OVERLAPPEDWINDOW, 80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(action_checklist);
    checklist_window = action_checklist;
    open_turn_actions_from_checklist(action_checklist);
    HWND auto_stock_button = FindWindowExW(action_window, nullptr, L"BUTTON", L"Generate Auto City Stock");
    const bool auto_stock_action_present = auto_stock_button != nullptr;
    std::printf("Automatic Step 3 action button present=%d\n", auto_stock_action_present);
    if (!auto_stock_action_present) {
        if (action_window && IsWindow(action_window)) DestroyWindow(action_window);
        DestroyWindow(action_checklist);
        UnregisterClassW(auto_action_cls.lpszClassName, app_instance);
        return 1;
    }
    dirty = false;
    warning_count = 0;
    warning_titles.clear();
    const auto generation_timer = SetTimer(action_window, 117, 50, dismiss_test_warning);
    assert(generation_timer);
    SendMessageW(action_window, WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(auto_stock_button), BN_CLICKED), reinterpret_cast<LPARAM>(auto_stock_button));
    KillTimer(action_window, generation_timer);
    const bool generation_reported = warning_count == 1 &&
        warning_titles[0] == L"Automatic City Stock";
    const auto after_auto_generation = kingdom;
    const auto after_auto_status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const auto auto_status_text = [&] {
        wchar_t text[512]{};
        GetWindowTextW(GetDlgItem(action_window, kUpkeepStatus), text, 512);
        return std::wstring(text);
    }();
    const bool generated_by_action = kingdom.turn == 1 && dirty &&
        kingdom.settlements[0].magic_item_upkeep_turn == 1 &&
        !kingdom.settlements[0].random_magic_item_stock.empty() &&
        after_auto_status.next_step_id == "upkeep.magic_items" &&
        std::find(after_auto_status.completed_step_ids.begin(), after_auto_status.completed_step_ids.end(),
            "upkeep.magic_items") == after_auto_status.completed_step_ids.end() &&
        auto_status_text.find(L"Processed") != std::wstring::npos && generation_reported;
    std::printf("Auto action diagnostic: marker=%d stock=%zu dirty=%d step3=%d reportProcessed=%d reportDialog=%d modals=%zu\n",
        kingdom.settlements[0].magic_item_upkeep_turn,
        kingdom.settlements[0].random_magic_item_stock.size(), dirty,
        after_auto_status.next_step_id == "upkeep.magic_items",
        auto_status_text.find(L"Processed") != std::wstring::npos,
        generation_reported, warning_titles.size());
    std::printf("Auto stock action generates without completing Step 3=%d\n", generated_by_action);

    const auto stock_count_after_action = kingdom.settlements[0].random_magic_item_stock.size();
    warning_count = 0;
    warning_titles.clear();
    const auto retry_timer = SetTimer(action_window, 118, 50, dismiss_test_warning);
    assert(retry_timer);
    SendMessageW(action_window, WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(auto_stock_button), BN_CLICKED), reinterpret_cast<LPARAM>(auto_stock_button));
    KillTimer(action_window, retry_timer);
    const bool retry_does_not_duplicate = pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(after_auto_generation) &&
        kingdom.settlements[0].random_magic_item_stock.size() == stock_count_after_action &&
        warning_count == 1 && warning_titles[0] == L"Automatic City Stock";
    std::printf("Auto stock action retry avoids duplicate generation=%d\n", retry_does_not_duplicate);

    if (action_window && IsWindow(action_window)) DestroyWindow(action_window);
    const auto step3 = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
    assert(step3 != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(step3 - checklist_step_ids.begin())], BM_SETCHECK, BST_CHECKED, 0);
    apply_turn_checklist(action_checklist, false);
    const auto completed_status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const bool later_step_completion_does_not_regenerate =
        std::find(completed_status.completed_step_ids.begin(), completed_status.completed_step_ids.end(),
            "upkeep.magic_items") != completed_status.completed_step_ids.end() &&
        kingdom.settlements[0].random_magic_item_stock.size() == stock_count_after_action;
    std::printf("Completing Step 3 after generation avoids duplicate stock=%d\n",
        later_step_completion_does_not_regenerate);

    kingdom = initial;
    kingdom.greenbelt_map.hexes.clear();
    checklist_skipped_step_ids.clear();
    refresh_turn_checklist_controls();
    open_turn_actions_from_checklist(action_checklist);
    auto_stock_button = FindWindowExW(action_window, nullptr, L"BUTTON", L"Generate Auto City Stock");
    assert(auto_stock_button);
    dirty = false;
    const auto before_no_hex = pkkm::serialize_kingdom(kingdom);
    warning_count = 0;
    warning_titles.clear();
    const auto no_hex_timer = SetTimer(action_window, 119, 50, dismiss_test_warning);
    assert(no_hex_timer);
    SendMessageW(action_window, WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(auto_stock_button), BN_CLICKED), reinterpret_cast<LPARAM>(auto_stock_button));
    KillTimer(action_window, no_hex_timer);
    wchar_t no_hex_status[512]{};
    GetWindowTextW(GetDlgItem(action_window, kUpkeepStatus), no_hex_status, 512);
    const bool no_hex_skipped = pkkm::serialize_kingdom(kingdom) == before_no_hex && !dirty &&
        kingdom.settlements[0].magic_item_upkeep_turn == 0 &&
        std::wstring(no_hex_status).find(L"skipped") != std::wstring::npos &&
        warning_count == 1 && warning_titles[0] == L"Automatic City Stock";
    std::printf("Auto stock no-hex skip is read-only=%d\n", no_hex_skipped);
    DestroyWindow(action_window);

    kingdom = initial;
    auto unlinked_city = kingdom.settlements.front();
    unlinked_city.id = "native.unlinked";
    unlinked_city.name = "Unlinked fixture";
    unlinked_city.magic_item_upkeep_turn = 0;
    unlinked_city.random_magic_item_stock.clear();
    kingdom.settlements.push_back(unlinked_city);
    checklist_skipped_step_ids.clear();
    refresh_turn_checklist_controls();
    open_turn_actions_from_checklist(action_checklist);
    auto_stock_button = FindWindowExW(action_window, nullptr, L"BUTTON", L"Generate Auto City Stock");
    assert(auto_stock_button);
    dirty = false;
    const auto before_blocker = pkkm::serialize_kingdom(kingdom);
    warning_count = 0;
    warning_titles.clear();
    warning_messages.clear();
    const auto blocker_timer = SetTimer(action_window, 120, 50, dismiss_test_warning);
    assert(blocker_timer);
    SendMessageW(action_window, WM_COMMAND,
        MAKEWPARAM(GetDlgCtrlID(auto_stock_button), BN_CLICKED), reinterpret_cast<LPARAM>(auto_stock_button));
    KillTimer(action_window, blocker_timer);
    const bool blocker_reported = pkkm::serialize_kingdom(kingdom) == before_blocker && !dirty &&
        kingdom.settlements[0].magic_item_upkeep_turn == 0 &&
        kingdom.settlements[0].random_magic_item_stock.empty() &&
        warning_count == 1 && warning_titles[0] == L"Automatic City Stock" &&
        warning_messages[0].find(L"Unlinked") != std::wstring::npos;
    std::printf("Auto stock unresolved-city blocker is atomic=%d\n", blocker_reported);
    DestroyWindow(action_window);

    DestroyWindow(action_checklist);
    UnregisterClassW(auto_action_cls.lpszClassName, app_instance);
    if (!generated_by_action || !retry_does_not_duplicate || !later_step_completion_does_not_regenerate ||
        !no_hex_skipped || !blocker_reported) return 1;

    kingdom = initial;

    HWND window = CreateWindowW(cls.lpszClassName, L"Upkeep regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    const bool generated = kingdom.settlements[0].magic_item_upkeep_turn == 1 &&
        !kingdom.settlements[0].random_magic_item_stock.empty();
    const bool completed = pkkm::turn_checklist_status(kingdom, 1).next_step_id != "upkeep.magic_items";
    std::printf("native Complete Step: generated=%d completed=%d\n", generated, completed);
    DestroyWindow(window);
    assert(generated && completed);

    // A blocked Previous Step must restore the whole existing checklist draft.
    kingdom = initial;
    kingdom.turn_progress[0].skipped_step_ids.push_back("income.buy_for_kingdom");
    window = CreateWindowW(cls.lpszClassName, L"Blocked previous step", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto extra_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(extra_step != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(extra_step - checklist_step_ids.begin())],
                 BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids.push_back("income.buy_magic_item");
    assert(checklist_skipped_step_ids.size() == 2);
    checklist_review_index = 5;
    const auto before_back = pkkm::serialize_kingdom(kingdom);
    const auto before_back_skipped = checklist_skipped_step_ids;
    const int before_back_review = checklist_review_index;
    std::vector<LRESULT> before_back_checks;
    for (HWND control : checklist_controls) before_back_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
    warning_count = 0; warning_titles.clear();
    const auto back_timer = SetTimer(window, 111, 50, dismiss_test_warning); assert(back_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistBack, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistBack)));
    KillTimer(window, back_timer);
    assert(warning_count == 1 && warning_titles[0] == L"Turn checklist");
    assert(pkkm::serialize_kingdom(kingdom) == before_back);
    assert(checklist_skipped_step_ids == before_back_skipped && checklist_review_index == before_back_review);
    assert(checklist_controls.size() == before_back_checks.size());
    for (std::size_t i = 0; i < checklist_controls.size(); ++i)
        assert(SendMessageW(checklist_controls[i], BM_GETCHECK, 0, 0) == before_back_checks[i]);
    DestroyWindow(window);

    // Once committed, a later dashboard-refresh exception must not roll back
    // the controls to a state that disagrees with the committed kingdom.
    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    kingdom.rule_inputs.economy.improvements = std::numeric_limits<int>::max();
    kingdom.settlements[0].economy = 1;
    pkkm::validate(kingdom);
    bool refresh_would_throw = false;
    try { (void)pkkm::calculate_kingdom_summary(kingdom.unrest, kingdom.rule_inputs,
        kingdom.settlements, &building_catalog, &kingdom.greenbelt_map); }
    catch (const std::exception&) { refresh_would_throw = true; }
    assert(refresh_would_throw);
    HWND refresh_dashboard = create_test_refresh_dashboard();
    assert(refresh_dashboard);
    window = create_owned_test_checklist(L"Previous step post-commit refresh", refresh_dashboard);
    assert(window);
    assert(GetParent(window) == refresh_dashboard);
    assert(GetDlgItem(GetParent(window), kDisplay));
    const auto consumption = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.consumption");
    assert(consumption != checklist_step_ids.end());
    const HWND consumption_control = checklist_controls[static_cast<std::size_t>(consumption - checklist_step_ids.begin())];
    assert(SendMessageW(consumption_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    warning_count = 0; warning_titles.clear();
    const auto post_commit_timer = SetTimer(window, 112, 50, dismiss_test_warning); assert(post_commit_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistBack, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistBack)));
    KillTimer(window, post_commit_timer);
    assert(warning_count == 1 && warning_titles[0] == L"Turn checklist");
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.consumption");
    assert(SendMessageW(consumption_control, BM_GETCHECK, 0, 0) == BST_UNCHECKED);
    DestroyWindow(window);
    DestroyWindow(refresh_dashboard);

    // A rejected Complete Step must leave the full staged draft untouched.
    kingdom = initial;
    kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    kingdom.turn_progress[0].skipped_step_ids.push_back("income.buy_for_kingdom");
    window = CreateWindowW(cls.lpszClassName, L"Blocked Complete Step", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto complete_extra = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(complete_extra != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(complete_extra - checklist_step_ids.begin())],
                 BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids.push_back("income.buy_magic_item");
    checklist_review_index = 5;
    dirty = false;
    const auto before_complete = pkkm::serialize_kingdom(kingdom);
    const auto before_complete_skipped = checklist_skipped_step_ids;
    const int before_complete_review = checklist_review_index;
    std::vector<LRESULT> before_complete_checks;
    for (HWND control : checklist_controls) before_complete_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
    warning_count = 0; warning_titles.clear();
    const auto complete_block_timer = SetTimer(window, 114, 50, dismiss_test_warning); assert(complete_block_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    KillTimer(window, complete_block_timer);
    assert(warning_count == 1 && warning_titles[0] == L"Turn checklist");
    assert(pkkm::serialize_kingdom(kingdom) == before_complete);
    assert(!dirty);
    assert(checklist_skipped_step_ids == before_complete_skipped && checklist_review_index == before_complete_review);
    assert(checklist_controls.size() == before_complete_checks.size());
    for (std::size_t i = 0; i < checklist_controls.size(); ++i)
        assert(SendMessageW(checklist_controls[i], BM_GETCHECK, 0, 0) == before_complete_checks[i]);
    DestroyWindow(window);

    // A refresh failure before Apply must restore a dirty checklist draft and
    // report that refresh exception without committing progress.
    kingdom = initial;
    window = CreateWindowW(cls.lpszClassName, L"Complete Step pre-commit refresh failure", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto refresh_extra = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(refresh_extra != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(refresh_extra - checklist_step_ids.begin())],
                 BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids = {"income.buy_magic_item"};
    checklist_review_index = 5;
    dirty = false;
    const auto before_precommit_refresh = pkkm::serialize_kingdom(kingdom);
    const auto before_precommit_skipped = checklist_skipped_step_ids;
    const int before_precommit_review = checklist_review_index;
    std::vector<LRESULT> before_precommit_checks;
    for (HWND control : checklist_controls)
        before_precommit_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
    warning_count = 0; warning_titles.clear(); warning_messages.clear();
    test_set_window_text_calls = 0;
    test_fail_text_call_a = 1; test_fail_text_call_b = -1;
    test_inject_checklist_refresh_failures = true;
    const auto precommit_refresh_timer = SetTimer(window, 116, 50, dismiss_test_warning);
    assert(precommit_refresh_timer);
    bool precommit_refresh_escaped = false;
    try {
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                     reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    } catch (const std::exception&) {
        precommit_refresh_escaped = true;
    }
    test_inject_checklist_refresh_failures = false;
    test_fail_text_call_a = test_fail_text_call_b = -1;
    KillTimer(window, precommit_refresh_timer);
    const bool precommit_refresh_reported = warning_messages.size() == 1 &&
        warning_messages[0].find(L"injected checklist repaint failure") != std::wstring::npos;
    bool precommit_draft_preserved = pkkm::serialize_kingdom(kingdom) == before_precommit_refresh
        && checklist_skipped_step_ids == before_precommit_skipped
        && checklist_review_index == before_precommit_review && !dirty
        && checklist_controls.size() == before_precommit_checks.size();
    for (std::size_t i = 0; i < checklist_controls.size() && i < before_precommit_checks.size(); ++i)
        precommit_draft_preserved = precommit_draft_preserved &&
            SendMessageW(checklist_controls[i], BM_GETCHECK, 0, 0) == before_precommit_checks[i];
    std::printf("pre-commit refresh failure: calls=%d escaped=%d error_reported=%d draft_preserved=%d\n",
        test_set_window_text_calls, precommit_refresh_escaped, precommit_refresh_reported, precommit_draft_preserved);
    if (test_set_window_text_calls != 3 || precommit_refresh_escaped ||
        !precommit_refresh_reported || !precommit_draft_preserved) {
        std::puts("FAIL: pre-commit refresh failure changed draft or escaped the command handler");
        DestroyWindow(window);
        return 1;
    }
    DestroyWindow(window);

    // A failure during rollback repaint and a second failure in the outer
    // command handler must not replace the original checklist error or escape
    // the Win32 procedure.
    kingdom = initial;
    kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    window = CreateWindowW(cls.lpszClassName, L"Complete Step rollback repaint failure", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    warning_count = 0; warning_titles.clear(); warning_messages.clear();
    test_set_window_text_calls = 0;
    test_fail_text_call_a = 2; test_fail_text_call_b = 3;
    test_inject_checklist_refresh_failures = true;
    const auto repaint_timer = SetTimer(window, 115, 50, dismiss_test_warning); assert(repaint_timer);
    bool repaint_exception_escaped = false;
    try {
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                     reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    } catch (...) {
        repaint_exception_escaped = true;
    }
    test_inject_checklist_refresh_failures = false;
    test_fail_text_call_a = test_fail_text_call_b = -1;
    KillTimer(window, repaint_timer);
    const bool original_error_preserved = warning_messages.size() == 1 &&
        warning_messages[0].find(L"City upkeep requires resolution before advancing") != std::wstring::npos;
    std::printf("rollback repaint injection: calls=%d escaped=%d original_error=%d\n",
        test_set_window_text_calls, repaint_exception_escaped, original_error_preserved);
    if (test_set_window_text_calls != 3 || repaint_exception_escaped || !original_error_preserved) {
        std::puts("FAIL: checklist repaint failure replaced or escaped the original error");
        DestroyWindow(window);
        return 1;
    }
    DestroyWindow(window);

    // Complete Step must not uncheck a step that was committed before a
    // subsequent dashboard-refresh failure.
    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    kingdom.rule_inputs.economy.improvements = std::numeric_limits<int>::max();
    kingdom.settlements[0].economy = 1;
    pkkm::validate(kingdom);
    dirty = false;
    HWND complete_refresh_dashboard = create_test_refresh_dashboard();
    assert(complete_refresh_dashboard);
    window = create_owned_test_checklist(L"Complete Step post-commit refresh", complete_refresh_dashboard);
    assert(window);
    const auto magic_complete = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
    assert(magic_complete != checklist_step_ids.end());
    const HWND magic_complete_control = checklist_controls[static_cast<std::size_t>(magic_complete - checklist_step_ids.begin())];
    assert(SendMessageW(magic_complete_control, BM_GETCHECK, 0, 0) == BST_UNCHECKED);
    warning_count = 0; warning_titles.clear();
    const auto complete_refresh_timer = SetTimer(window, 113, 50, dismiss_test_warning); assert(complete_refresh_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    KillTimer(window, complete_refresh_timer);
    assert(warning_count == 1 && warning_titles[0] == L"Turn checklist");
    const auto complete_status = pkkm::turn_checklist_status(kingdom, 1);
    assert(std::find(complete_status.completed_step_ids.begin(), complete_status.completed_step_ids.end(),
                     "upkeep.magic_items") != complete_status.completed_step_ids.end());
    assert(SendMessageW(magic_complete_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    assert(dirty);
    DestroyWindow(window);
    DestroyWindow(complete_refresh_dashboard);

    // Next Turn from earlier Upkeep must stop at the magic-item checkpoint.
    kingdom = initial;
    kingdom.turn_progress.clear();
    window = CreateWindowW(cls.lpszClassName, L"Enter magic upkeep checkpoint", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    for (const auto* id : {"upkeep.stability", "upkeep.consumption"}) {
        const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), id);
        assert(found != checklist_step_ids.end());
        SendMessageW(checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())],
                     BM_SETCHECK, BST_CHECKED, 0);
    }
    warning_count = 0; warning_titles.clear();
    const auto checkpoint_timer = SetTimer(window, 107, 50, dismiss_test_warning); assert(checkpoint_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, checkpoint_timer);
    assert(kingdom.turn == 1);
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.magic_items");
    const auto checkpoint_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
    assert(checkpoint_step != checklist_step_ids.end());
    assert(SendMessageW(checklist_controls[static_cast<std::size_t>(checkpoint_step - checklist_step_ids.begin())],
                        BM_GETCHECK, 0, 0) == BST_UNCHECKED);
    assert((warning_titles == std::vector<std::wstring>{L"Incomplete turn checklist", L"Magic-item upkeep checkpoint"}));
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 0);
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    DestroyWindow(window);

    // Unrelated staged choices or a pre-checked Step 3 must not be committed
    // by the checkpoint handoff or cause generation/turn advancement.
    for (const auto* extra_id : {"edicts.city", "upkeep.magic_items"}) {
        kingdom = initial;
        kingdom.turn_progress.clear();
        window = CreateWindowW(cls.lpszClassName, L"Unsafe checkpoint draft", WS_OVERLAPPEDWINDOW,
            80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
        assert(window);
        HWND extra_control = nullptr;
        for (const auto* id : {"upkeep.stability", "upkeep.consumption", extra_id}) {
            const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), id);
            assert(found != checklist_step_ids.end());
            const HWND control = checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())];
            SendMessageW(control, BM_SETCHECK, BST_CHECKED, 0);
            if (id == extra_id) extra_control = control;
        }
        const auto before_unsafe = pkkm::serialize_kingdom(kingdom);
        const auto before_unsafe_skipped = checklist_skipped_step_ids;
        const auto before_unsafe_review = checklist_review_index;
        std::vector<LRESULT> before_unsafe_checks;
        for (HWND control : checklist_controls)
            before_unsafe_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
        warning_count = 0; warning_titles.clear();
        const auto unsafe_timer = SetTimer(window, 108, 50, dismiss_test_warning); assert(unsafe_timer);
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                     reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
        KillTimer(window, unsafe_timer);
        assert(pkkm::serialize_kingdom(kingdom) == before_unsafe);
        assert(extra_control && SendMessageW(extra_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
        assert(checklist_skipped_step_ids == before_unsafe_skipped && checklist_review_index == before_unsafe_review);
        assert(checklist_controls.size() == before_unsafe_checks.size());
        for (std::size_t i = 0; i < checklist_controls.size(); ++i)
            assert(SendMessageW(checklist_controls[i], BM_GETCHECK, 0, 0) == before_unsafe_checks[i]);
        assert((warning_titles == std::vector<std::wstring>{L"Incomplete turn checklist", L"Turn checklist"}));
        DestroyWindow(window);
    }

    // Reentry during the confirmation must not commit the checkpoint draft.
    kingdom = initial;
    kingdom.turn_progress.clear();
    window = CreateWindowW(cls.lpszClassName, L"Checkpoint confirmation reentry", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    for (const auto* id : {"upkeep.stability", "upkeep.consumption"}) {
        const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), id);
        assert(found != checklist_step_ids.end());
        SendMessageW(checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())],
                     BM_SETCHECK, BST_CHECKED, 0);
    }
    auto expected_reentry = kingdom;
    expected_reentry.name = "Changed during next-turn confirmation";
    mutate_before_next_turn_confirmation = true;
    const auto checkpoint_reentry_timer = SetTimer(window, 110, 50, dismiss_test_warning); assert(checkpoint_reentry_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, checkpoint_reentry_timer);
    mutate_before_next_turn_confirmation = false;
    assert(pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(expected_reentry));
    for (const auto* id : {"upkeep.stability", "upkeep.consumption"}) {
        const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), id);
        assert(SendMessageW(checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())], BM_GETCHECK, 0, 0) == BST_CHECKED);
    }
    DestroyWindow(window);

    // Preserve the established no-hex/manual-mode Next Turn behavior.
    for (const bool no_hex : {false, true}) {
        kingdom = initial;
        kingdom.turn_progress.clear();
        if (no_hex) kingdom.greenbelt_map.hexes.clear();
        else kingdom.auto_generate_city_magic_items = false;
        window = CreateWindowW(cls.lpszClassName, L"Checkpoint bypass", WS_OVERLAPPEDWINDOW,
            80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
        assert(window);
        for (const auto* id : {"upkeep.stability", "upkeep.consumption"}) {
            const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), id);
            assert(found != checklist_step_ids.end());
            SendMessageW(checklist_controls[static_cast<std::size_t>(found - checklist_step_ids.begin())],
                         BM_SETCHECK, BST_CHECKED, 0);
        }
        const auto bypass_timer = SetTimer(window, 109, 50, dismiss_test_warning); assert(bypass_timer);
        SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                     reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
        KillTimer(window, bypass_timer);
        assert(kingdom.turn == 2 && kingdom.settlements[0].random_magic_item_stock.empty());
        DestroyWindow(window);
    }

    kingdom = initial;
    kingdom.magic_item_upkeep_source = "capture-tables";
    window = CreateWindowW(cls.lpszClassName, L"Capture upkeep regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 1);
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id != "upkeep.magic_items");
    assert(!kingdom.settlements[0].random_magic_item_stock.empty());
    for (const auto& stock : kingdom.settlements[0].random_magic_item_stock)
        assert(stock.audit && stock.audit->source_profile == "d20pfsrd-magic-item-tables-v1");
    DestroyWindow(window);

    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    window = CreateWindowW(cls.lpszClassName, L"Manual upkeep regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 0);
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id != "upkeep.magic_items");
    const auto manual_timer = SetTimer(window, 103, 50, dismiss_test_warning);
    assert(manual_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, manual_timer);
    assert(kingdom.turn == 2 && kingdom.settlements[0].random_magic_item_stock.empty());
    DestroyWindow(window);

    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    window = CreateWindowW(cls.lpszClassName, L"Next-turn confirmation reentry", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    mutate_before_next_turn_confirmation = true;
    const auto reentry_timer = SetTimer(window, 104, 50, dismiss_test_warning);
    assert(reentry_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, reentry_timer);
    mutate_before_next_turn_confirmation = false;
    assert(kingdom.turn == 1 && kingdom.name == "Changed during next-turn confirmation");
    DestroyWindow(window);

    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    window = CreateWindowW(cls.lpszClassName, L"Next-turn draft reentry", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto draft_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(draft_step != checklist_step_ids.end());
    const HWND draft_control = checklist_controls[static_cast<std::size_t>(draft_step - checklist_step_ids.begin())];
    const auto before_draft_reentry = pkkm::serialize_kingdom(kingdom);
    mutate_checklist_before_confirmation = true;
    const auto draft_timer = SetTimer(window, 105, 50, dismiss_test_warning);
    assert(draft_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, draft_timer);
    mutate_checklist_before_confirmation = false;
    assert(pkkm::serialize_kingdom(kingdom) == before_draft_reentry);
    assert(SendMessageW(draft_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    DestroyWindow(window);

    kingdom = initial;
    window = CreateWindowW(cls.lpszClassName, L"Direct checkbox regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto magic = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
    assert(magic != checklist_step_ids.end());
    const auto index = static_cast<std::size_t>(magic - checklist_step_ids.begin());
    SendMessageW(checklist_controls[index], BM_SETCHECK, BST_CHECKED, 0);
    apply_turn_checklist(window);
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 1);
    assert(!kingdom.settlements[0].random_magic_item_stock.empty());
    DestroyWindow(window);

    kingdom = initial;
    kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    window = CreateWindowW(cls.lpszClassName, L"Blocker regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto blocked = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "upkeep.magic_items");
    assert(blocked != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(blocked - checklist_step_ids.begin())], BM_SETCHECK, BST_CHECKED, 0);
    bool rejected = false;
    try { apply_turn_checklist(window); } catch (const std::logic_error&) { rejected = true; }
    assert(rejected && kingdom.settlements[0].random_magic_item_stock.empty());
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.magic_items");
    SendMessageW(checklist_controls[static_cast<std::size_t>(blocked - checklist_step_ids.begin())], BM_SETCHECK, BST_UNCHECKED, 0);
    warning_count = 0;
    const auto timer = SetTimer(window, 101, 50, dismiss_test_warning);
    assert(timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistCompleteCurrent, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistCompleteCurrent)));
    KillTimer(window, timer);
    assert(warning_count == 1);
    assert(SendMessageW(checklist_controls[static_cast<std::size_t>(blocked - checklist_step_ids.begin())], BM_GETCHECK, 0, 0) == BST_UNCHECKED);
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.magic_items");
    DestroyWindow(window);

    kingdom = initial;
    window = CreateWindowW(cls.lpszClassName, L"Next Turn rollback regression", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    const auto later = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(later != checklist_step_ids.end());
    SendMessageW(checklist_controls[static_cast<std::size_t>(later - checklist_step_ids.begin())], BM_SETCHECK, BST_CHECKED, 0);
    const auto before_advance = pkkm::serialize_kingdom(kingdom);
    warning_count = 0;
    warning_titles.clear();
    const auto advance_timer = SetTimer(window, 102, 50, dismiss_test_warning);
    assert(advance_timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kChecklistApply, BN_CLICKED),
                 reinterpret_cast<LPARAM>(GetDlgItem(window, kChecklistApply)));
    KillTimer(window, advance_timer);
    const bool advance_atomic = pkkm::serialize_kingdom(kingdom) == before_advance;
    const bool draft_preserved = SendMessageW(checklist_controls[static_cast<std::size_t>(later - checklist_step_ids.begin())],
        BM_GETCHECK, 0, 0) == BST_CHECKED;
    std::fprintf(stderr, "Next Turn auto-stock guard: kingdom unchanged=%d draft preserved=%d warnings=%d\n",
        advance_atomic, draft_preserved, warning_count);
    assert(advance_atomic && draft_preserved && warning_count == 2);
    assert((warning_titles == std::vector<std::wstring>{L"Incomplete turn checklist", L"Automatic City Stock"}));
    DestroyWindow(window);

    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    for (const auto& step : pkkm::turn_checklist_steps()) {
        if (step.id == "income.economy_check") break;
        pkkm::set_turn_checklist_step(kingdom, kingdom.turn, step.id, true);
    }
    checklist_window = CreateWindowW(cls.lpszClassName, L"Checklist draft", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(checklist_window);
    const auto income_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "income.economy_check");
    assert(income_step != checklist_step_ids.end() && income_step + 1 != checklist_step_ids.end());
    const auto target = income_step + 1;
    const HWND target_control = checklist_controls[static_cast<std::size_t>(target - checklist_step_ids.begin())];
    SendMessageW(target_control, BM_SETCHECK, BST_CHECKED, 0);
    const auto optional = std::find_if(pkkm::turn_checklist_steps().begin(), pkkm::turn_checklist_steps().end(),
        [](const auto& step) { return step.id == "income.buy_magic_item" && step.optional; });
    assert(optional != pkkm::turn_checklist_steps().end());
    checklist_skipped_step_ids = {optional->id};
    WNDCLASSW action_cls{}; action_cls.lpfnWndProc = turn_actions_proc;
    action_cls.hInstance = app_instance; action_cls.lpszClassName = L"PKKMEconomyDraftRegression";
    assert(RegisterClassW(&action_cls));
    action_window = CreateWindowW(action_cls.lpszClassName, L"Actions", WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        80, 80, 1100, 800, checklist_window, nullptr, app_instance, nullptr);
    assert(action_window);
    SetWindowTextW(GetDlgItem(action_window, kEconomyRoll), L"10");
    SetWindowTextW(GetDlgItem(action_window, kEconomyModifier), L"0");
    SendMessageW(action_window, WM_COMMAND, MAKEWPARAM(kEconomyApply, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(action_window, kEconomyApply)));
    assert(kingdom.economy_checks.size() == 1);
    const bool sibling_draft_preserved = SendMessageW(target_control, BM_GETCHECK, 0, 0) == BST_CHECKED &&
        checklist_skipped_step_ids == std::vector<std::string>{optional->id};
    const bool economy_reflected = SendMessageW(checklist_controls[static_cast<std::size_t>(income_step - checklist_step_ids.begin())],
        BM_GETCHECK, 0, 0) == BST_CHECKED;
    std::printf("Economy action preserves checklist draft=%d\n", sibling_draft_preserved);
    SendMessageW(checklist_window, WM_COMMAND, MAKEWPARAM(kChecklistCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(checklist_window, kChecklistCancel)));
    const bool cancel_rebased = SendMessageW(target_control, BM_GETCHECK, 0, 0) == BST_UNCHECKED &&
        checklist_skipped_step_ids.empty();
    kingdom = initial;
    kingdom.auto_generate_city_magic_items = false;
    for (const auto& step : pkkm::turn_checklist_steps()) {
        if (step.id == "income.buy_magic_item") break;
        pkkm::set_turn_checklist_step(kingdom, kingdom.turn, step.id, true);
    }
    SendMessageW(checklist_window, WM_COMMAND, MAKEWPARAM(kChecklistCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(checklist_window, kChecklistCancel)));
    const auto event_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "events.roll_d100");
    assert(event_step != checklist_step_ids.end());
    const HWND event_control = checklist_controls[static_cast<std::size_t>(event_step - checklist_step_ids.begin())];
    SendMessageW(event_control, BM_SETCHECK, BST_CHECKED, 0);
    checklist_skipped_step_ids = {"income.buy_for_kingdom"};
    SendMessageW(action_window, WM_COMMAND, MAKEWPARAM(kActionSkipOptional, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(action_window, kActionSkipOptional)));
    const auto skipped_applied = pkkm::turn_checklist_status(kingdom, kingdom.turn).skipped_step_ids;
    const bool skip_preserved = SendMessageW(event_control, BM_GETCHECK, 0, 0) == BST_CHECKED &&
        std::find(skipped_applied.begin(), skipped_applied.end(), "income.buy_magic_item") != skipped_applied.end() &&
        std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), "income.buy_magic_item") != checklist_skipped_step_ids.end() &&
        std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), "income.buy_for_kingdom") != checklist_skipped_step_ids.end();
    std::printf("Skip action preserves other draft=%d\n", skip_preserved);
    DestroyWindow(action_window);
    DestroyWindow(checklist_window);
    UnregisterClassW(action_cls.lpszClassName, app_instance);
    UnregisterClassW(cls.lpszClassName, app_instance);
    std::puts(advance_atomic && draft_preserved
        ? "PASS: native automatic, manual, checkbox, blocker"
        : "FAIL: native Next Turn rollback");
    return advance_atomic && draft_preserved && sibling_draft_preserved && economy_reflected && cancel_rebased && skip_preserved ? 0 : 1;
}
