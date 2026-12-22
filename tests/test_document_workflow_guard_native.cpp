#ifdef NDEBUG
#undef NDEBUG
#endif
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
BOOL WINAPI pkkm_test_get_open_file_name(LPOPENFILENAMEW dialog);
int WINAPI pkkm_test_message_box(HWND owner, LPCWSTR text, LPCWSTR caption, UINT type);
#define wWinMain pkkm_application_wWinMain
#define GetOpenFileNameW pkkm_test_get_open_file_name
#define MessageBoxW pkkm_test_message_box
#include "../src/windows_app.cpp"
#undef GetOpenFileNameW
#undef MessageBoxW
#undef wWinMain
#include <cassert>
#include <cstdio>
#include <system_error>
static std::wstring replacement_open_path;
static bool replacement_open_dialog_returns_file = false;
static int replacement_prompt_count = 0;
static UINT replacement_prompt_result = IDNO;
BOOL WINAPI pkkm_test_get_open_file_name(LPOPENFILENAMEW dialog) {
    if (!replacement_open_dialog_returns_file || !dialog || !dialog->lpstrFile) return FALSE;
    wcsncpy_s(dialog->lpstrFile, dialog->nMaxFile, replacement_open_path.c_str(), _TRUNCATE);
    if (dialog->hwndOwner) SendMessageW(dialog->hwndOwner, WM_CLOSE, 0, 0);
    return TRUE;
}
static BOOL CALLBACK answer_replacement_prompt(HWND dialog, LPARAM owner_param) {
    HWND owner = reinterpret_cast<HWND>(owner_param);
    wchar_t name[32]{}, title[64]{};
    GetClassNameW(dialog, name, 32);
    GetWindowTextW(dialog, title, 64);
    if (std::wstring(name) != L"#32770" || GetWindow(dialog, GW_OWNER) != owner ||
        std::wstring(title) != L"Unsaved Changes") return TRUE;
    ++replacement_prompt_count;
    SendMessageW(owner, WM_CLOSE, 0, 0);
    SendMessageW(dialog, WM_COMMAND, replacement_prompt_result, 0);
    return TRUE;
}
static void CALLBACK replacement_prompt_timer(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), answer_replacement_prompt, reinterpret_cast<LPARAM>(owner));
}
static int warnings = 0;
static HWND opened_during_prompt = nullptr;
static bool mutate_during_prompt = false;
static BOOL CALLBACK handle_advance_prompt(HWND dialog, LPARAM owner_param) {
    HWND owner = reinterpret_cast<HWND>(owner_param);
    wchar_t name[32]{}, title[64]{};
    GetClassNameW(dialog, name, 32);
    GetWindowTextW(dialog, title, 64);
    if (std::wstring(name) != L"#32770" || GetWindow(dialog, GW_OWNER) != owner) return TRUE;
    if (std::wstring(title) == L"Advance Turn") {
        if (mutate_during_prompt) kingdom.name = "Changed while prompt was open";
        else if (!opened_during_prompt)
            opened_during_prompt = CreateWindowW(L"PKKM_CityLayoutWorksheet", L"new workflow", WS_POPUP,
                0,0,100,100,owner,nullptr,app_instance,nullptr);
        PostMessageW(dialog, WM_COMMAND, IDYES, 0);
    } else {
        PostMessageW(dialog, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
static void CALLBACK advance_prompt_timer(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), handle_advance_prompt, reinterpret_cast<LPARAM>(owner));
}
static BOOL CALLBACK dismiss_warning(HWND window, LPARAM owner) {
    wchar_t name[32]{};
    GetClassNameW(window, name, 32);
    if (std::wstring(name) == L"#32770" && GetWindow(window, GW_OWNER) == reinterpret_cast<HWND>(owner)) {
        ++warnings;
        PostMessageW(window, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
static void CALLBACK poll_warning(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), dismiss_warning, reinterpret_cast<LPARAM>(owner));
}
static int greenbelt_entry_prompt_count = 0;
static std::wstring greenbelt_entry_prompt_title;
static std::wstring greenbelt_entry_prompt_body;
int WINAPI pkkm_test_message_box(HWND owner, LPCWSTR text, LPCWSTR caption, UINT type) {
    if (caption && std::wstring(caption) == L"Greenbelt Map") {
        ++greenbelt_entry_prompt_count;
        greenbelt_entry_prompt_title = caption;
        greenbelt_entry_prompt_body = text ? text : L"";
        return IDOK;
    }
    return ::MessageBoxW(owner, text, caption, type);
}
static bool post_button_click_and_pump(HWND button, DWORD timeout_ms = 1500) {
    if (!button || !PostMessageW(button, BM_CLICK, 0, 0)) return false;
    const DWORD started = GetTickCount();
    while (GetTickCount() - started < timeout_ms) {
        if (greenbelt_popout_window || greenbelt_entry_prompt_count) return true;
        MSG message{};
        if (PeekMessageW(&message, button, BM_CLICK, BM_CLICK, PM_REMOVE)) {
            DispatchMessageW(&message);
            return greenbelt_popout_window || greenbelt_entry_prompt_count;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 10, QS_ALLINPUT);
    }
    return false;
}
static std::wstring last_dashboard_guard_title;
static BOOL CALLBACK answer_dashboard_advance(HWND dialog, LPARAM owner_param) {
    HWND owner = reinterpret_cast<HWND>(owner_param);
    wchar_t name[32]{}, title[80]{};
    GetClassNameW(dialog, name, 32);
    GetWindowTextW(dialog, title, 80);
    if (std::wstring(name) != L"#32770" || GetWindow(dialog, GW_OWNER) != owner) return TRUE;
    last_dashboard_guard_title = title;
    ++warnings;
    if (last_dashboard_guard_title == L"Advance Turn")
        PostMessageW(dialog, WM_COMMAND, IDYES, 0);
    else
        PostMessageW(dialog, WM_CLOSE, 0, 0);
    return TRUE;
}
static void CALLBACK dashboard_advance_timer(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), answer_dashboard_advance, reinterpret_cast<LPARAM>(owner));
}
static bool check_document_replacement_safety() {
    WNDCLASSW main_class{};
    main_class.hInstance = app_instance;
    main_class.lpfnWndProc = main_proc;
    main_class.lpszClassName = L"PKKMDocumentReplacementRegression";
    assert(RegisterClassW(&main_class));
    HWND owner = CreateWindowW(main_class.lpszClassName, L"replacement owner", WS_OVERLAPPEDWINDOW,
        80, 80, 400, 400, nullptr, nullptr, app_instance, nullptr);
    assert(owner);

    const auto candidate_path = std::filesystem::temp_directory_path() /
        ("pkkm-document-replacement-" + std::to_string(GetCurrentProcessId()) + ".json");
    pkkm::Kingdom candidate{};
    candidate.name = "Loaded candidate";
    pkkm::save(candidate, narrow(candidate_path.wstring()));
    replacement_open_path = candidate_path.wstring();
    replacement_open_dialog_returns_file = true;

    kingdom = pkkm::Kingdom{};
    kingdom.name = "Unsaved original";
    dirty = true;
    current_path = L"original.json";
    document_generation = 71;
    replacement_prompt_count = 0;
    replacement_prompt_result = IDNO;
    UINT_PTR timer = SetTimer(owner, 109, 50, replacement_prompt_timer);
    assert(timer);
    command(owner, kNew);
    KillTimer(owner, timer);
    const bool new_cancel_preserved = IsWindow(owner) && kingdom.name == "Unsaved original" &&
        dirty && current_path == L"original.json" && document_generation == 71 &&
        replacement_prompt_count == 1;
    std::printf("New dirty cancellation preserves document=%d\n", new_cancel_preserved);

    replacement_prompt_count = 0;
    timer = SetTimer(owner, 110, 50, replacement_prompt_timer);
    assert(timer);
    command(owner, kOpen);
    KillTimer(owner, timer);
    const bool open_cancel_preserved = IsWindow(owner) && kingdom.name == "Unsaved original" &&
        dirty && current_path == L"original.json" && document_generation == 71 &&
        replacement_prompt_count == 1;
    std::printf("Open dirty cancellation preserves document and owner=%d\n", open_cancel_preserved);

    replacement_prompt_count = 0;
    replacement_prompt_result = IDYES;
    timer = SetTimer(owner, 111, 50, replacement_prompt_timer);
    assert(timer);
    command(owner, kNew);
    KillTimer(owner, timer);
    const bool new_confirmation_applied = IsWindow(owner) &&
        kingdom.name == pkkm::Kingdom{}.name && current_path.empty() && !dirty &&
        document_generation == 72 && replacement_prompt_count == 1;
    std::printf("New affirmative confirmation replaces document=%d\n", new_confirmation_applied);

    kingdom = pkkm::Kingdom{};
    kingdom.name = "Unsaved before open";
    dirty = true;
    current_path = L"original.json";
    replacement_prompt_count = 0;
    timer = SetTimer(owner, 112, 50, replacement_prompt_timer);
    assert(timer);
    command(owner, kOpen);
    KillTimer(owner, timer);
    const bool open_confirmation_applied = IsWindow(owner) && kingdom.name == "Loaded candidate" &&
        current_path == candidate_path.wstring() && !dirty && document_generation == 73 &&
        replacement_prompt_count == 1;
    std::printf("Open affirmative confirmation loads candidate=%d\n", open_confirmation_applied);

    kingdom = pkkm::Kingdom{};
    kingdom.name = "Automatic stock advance guard";
    kingdom.auto_generate_city_magic_items = true;
    kingdom.treasury_bp = 50;
    pkkm::GreenbeltHex claimed{};
    claimed.claimed = true;
    claimed.claim_turn = 1;
    kingdom.greenbelt_map.hexes.push_back(claimed);
    dirty = false;
    current_path = L"auto-stock-guard.json";
    document_generation = 99;
    const auto before_auto_advance = pkkm::serialize_kingdom(kingdom);
    warnings = 0;
    last_dashboard_guard_title.clear();
    timer = SetTimer(owner, 121, 50, dashboard_advance_timer);
    assert(timer);
    command(owner, kAdvanceTurn);
    KillTimer(owner, timer);
    const bool dashboard_auto_stock_guarded = kingdom.turn == 1 && !dirty &&
        pkkm::serialize_kingdom(kingdom) == before_auto_advance && warnings == 1 &&
        last_dashboard_guard_title == L"Automatic City Stock";
    std::printf("Dashboard advance blocks before unprocessed automatic stock=%d\n",
        dashboard_auto_stock_guarded);

    if (IsWindow(owner)) DestroyWindow(owner);
    UnregisterClassW(main_class.lpszClassName, app_instance);
    std::error_code error;
    std::filesystem::remove(candidate_path, error);
    replacement_open_path.clear();
    replacement_open_dialog_returns_file = false;
    return new_cancel_preserved && open_cancel_preserved && new_confirmation_applied &&
        open_confirmation_applied && dashboard_auto_stock_guarded;
}
static bool check_dirty_checklist_actions_are_blocked(HWND owner) {
    if (!checklist_window || !IsWindow(checklist_window)) return false;
    HWND event_input = GetDlgItem(checklist_window, kChecklistEventLastTurn);
    HWND transition_status = GetDlgItem(checklist_window, kChecklistTransitionStatus);
    if (!event_input || !transition_status) {
        std::printf("Checklist event input/status controls exist=0\n");
        return false;
    }
    kingdom = pkkm::Kingdom{};
    kingdom.name = "Checklist event input sentinel";
    dirty = true;
    current_path = L"checklist-event.json";
    document_generation = 202;
    refresh_turn_transition_preview(checklist_window);
    const auto format_transition = [](const auto& preview) {
        return L"Next turn: " + std::to_wstring(preview.next_turn)
            + L" | Event chance: " + std::to_wstring(preview.event_trigger_percent)
            + L"% | Event resolution: manual";
    };
    wchar_t transition_text[160]{};
    GetWindowTextW(transition_status, transition_text, 160);
    const bool default_preview_matches = std::wstring(transition_text) ==
        format_transition(pkkm::preview_turn_transition(kingdom, false));
    SendMessageW(event_input, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(checklist_window, WM_COMMAND, MAKEWPARAM(kChecklistEventLastTurn, BN_CLICKED),
        reinterpret_cast<LPARAM>(event_input));
    GetWindowTextW(transition_status, transition_text, 160);
    const bool checked_preview_matches = std::wstring(transition_text) ==
        format_transition(pkkm::preview_turn_transition(kingdom, true));
    const std::wstring preview_before_replace(transition_text);
    const auto before_replace = pkkm::serialize_kingdom(kingdom);
    const int warnings_before_replace = warnings;
    UINT_PTR replace_timer = SetTimer(owner, 115, 50, poll_warning);
    assert(replace_timer);
    command(owner, kNew);
    KillTimer(owner, replace_timer);
    const bool new_preserved_checklist_input = kingdom.name == "Checklist event input sentinel" &&
        pkkm::serialize_kingdom(kingdom) == before_replace && dirty &&
        current_path == L"checklist-event.json" && document_generation == 202 &&
        SendMessageW(event_input, BM_GETCHECK, 0, 0) == BST_CHECKED && warnings == warnings_before_replace + 1;
    GetWindowTextW(transition_status, transition_text, 160);
    const bool preview_preserved = std::wstring(transition_text) == preview_before_replace;
    replace_timer = SetTimer(owner, 116, 50, poll_warning);
    assert(replace_timer);
    command(owner, kOpen);
    KillTimer(owner, replace_timer);
    const bool open_preserved_checklist_input = kingdom.name == "Checklist event input sentinel" &&
        pkkm::serialize_kingdom(kingdom) == before_replace && dirty &&
        current_path == L"checklist-event.json" && document_generation == 202 &&
        SendMessageW(event_input, BM_GETCHECK, 0, 0) == BST_CHECKED && warnings == warnings_before_replace + 2;
    GetWindowTextW(transition_status, transition_text, 160);
    const bool open_preview_preserved = std::wstring(transition_text) == preview_before_replace;
    SendMessageW(checklist_window, WM_COMMAND, MAKEWPARAM(kChecklistCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(checklist_window, kChecklistCancel)));
    const bool cancel_reset_event_input =
        SendMessageW(event_input, BM_GETCHECK, 0, 0) == BST_UNCHECKED;
    std::printf("Temporary event preview=%d preserved on New/Open=%d reset on Cancel=%d\n",
        default_preview_matches && checked_preview_matches,
        new_preserved_checklist_input && open_preserved_checklist_input &&
            preview_preserved && open_preview_preserved,
        cancel_reset_event_input);

    const auto& steps = pkkm::turn_checklist_steps();
    HWND display = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
        0, 0, 300, 100, owner, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDisplay)), app_instance, nullptr);
    assert(display);
    const auto find_step = [&](const std::string& id) {
        return std::find_if(steps.begin(), steps.end(), [&](const auto& step) { return step.id == id; });
    };
    const auto seed_before = [&](const std::string& next_step_id) {
        kingdom = pkkm::Kingdom{};
        kingdom.treasury_bp = 50;
        const auto next = find_step(next_step_id);
        if (next == steps.end()) return false;
        pkkm::TurnProgress progress{};
        progress.turn = kingdom.turn;
        for (auto step = steps.begin(); step != next; ++step)
            progress.completed_step_ids.push_back(step->id);
        kingdom.turn_progress.push_back(std::move(progress));
        checklist_skipped_step_ids.clear();
        refresh_turn_checklist_controls();
        return pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id == next_step_id;
    };
    const auto mark_draft_step = [&](const std::string& step_id) {
        const auto found = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), step_id);
        if (found == checklist_step_ids.end()) return false;
        const auto index = static_cast<std::size_t>(found - checklist_step_ids.begin());
        if (index >= checklist_controls.size()) return false;
        SendMessageW(checklist_controls[index], BM_SETCHECK, BST_CHECKED, 0);
        return !turn_checklist_draft_matches_applied();
    };

    if (!seed_before("upkeep.loyalty_check") || !mark_draft_step("events.roll_d100")) return false;
    dirty = false;
    const auto before_skip = pkkm::serialize_kingdom(kingdom);
    skip_optional_turn_action_step(owner);
    const auto skip_status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const bool skip_synced = pkkm::serialize_kingdom(kingdom) != before_skip && dirty &&
        std::find(skip_status.skipped_step_ids.begin(), skip_status.skipped_step_ids.end(),
            "upkeep.loyalty_check") != skip_status.skipped_step_ids.end() &&
        SendMessageW(event_input, BM_GETCHECK, 0, 0) == BST_UNCHECKED &&
        SendMessageW(checklist_controls[static_cast<std::size_t>(std::find(checklist_step_ids.begin(),
            checklist_step_ids.end(), "events.roll_d100") - checklist_step_ids.begin())],
            BM_GETCHECK, 0, 0) == BST_CHECKED;
    std::printf("Skip action preserves unrelated checklist draft=%d\n", skip_synced);

    if (!seed_before("edicts.claim_hexes") || !mark_draft_step("events.roll_d100")) return false;
    dirty = false;
    WNDCLASSW action_class{};
    action_class.hInstance = app_instance;
    action_class.lpfnWndProc = DefWindowProcW;
    action_class.lpszClassName = L"PKKMChecklistDraftActionRegression";
    assert(RegisterClassW(&action_class));
    HWND actions = CreateWindowW(action_class.lpszClassName, L"Action test", WS_POPUP,
        0, 0, 320, 220, owner, nullptr, app_instance, nullptr);
    assert(actions);
    HWND choice = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        0, 0, 200, 80, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionChoice)), app_instance, nullptr);
    SendMessageW(choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Claim Hex"));
    SendMessageW(choice, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"EDIT", L"1", WS_CHILD | WS_VISIBLE,
        0, 90, 80, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionCount)), app_instance, nullptr);
    CreateWindowExW(0, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL,
        0, 120, 200, 60, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        0, 185, 200, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionDetails)), app_instance, nullptr);

    const auto before_apply = pkkm::serialize_kingdom(kingdom);
    const int warnings_before_apply = warnings;
    UINT_PTR timer = SetTimer(actions, 114, 50, poll_warning);
    assert(timer);
    apply_turn_action_dialog(actions);
    KillTimer(actions, timer);
    const auto apply_status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const bool apply_synced = pkkm::serialize_kingdom(kingdom) != before_apply && dirty &&
        kingdom.turn_actions.size() == 1 &&
        std::find(apply_status.completed_step_ids.begin(), apply_status.completed_step_ids.end(),
            "edicts.claim_hexes") != apply_status.completed_step_ids.end() &&
        SendMessageW(checklist_controls[static_cast<std::size_t>(std::find(checklist_step_ids.begin(),
            checklist_step_ids.end(), "events.roll_d100") - checklist_step_ids.begin())],
            BM_GETCHECK, 0, 0) == BST_CHECKED && !turn_checklist_draft_matches_applied() &&
        warnings == warnings_before_apply;
    std::printf("Apply action preserves unrelated checklist draft=%d\n", apply_synced);

    kingdom = pkkm::Kingdom{};
    kingdom.treasury_bp = 50;
    checklist_skipped_step_ids.clear();
    refresh_turn_checklist_controls();
    if (!mark_draft_step("edicts.city")) return false;
    dirty = false;
    HWND success = CreateWindowExW(0, L"BUTTON", L"Success",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 80, 24, actions,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilitySuccess)), app_instance, nullptr);
    SendMessageW(success, BM_SETCHECK, BST_CHECKED, 0);
    CreateWindowExW(0, L"EDIT", L"0", WS_CHILD | WS_VISIBLE,
        0, 30, 80, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityFailureBy)), app_instance, nullptr);
    CreateWindowExW(0, L"EDIT", L"0", WS_CHILD | WS_VISIBLE,
        0, 60, 80, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"EDIT", L"0", WS_CHILD | WS_VISIBLE,
        0, 90, 80, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionBp)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Royal Assassin",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 120, 140, 24, actions,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRoyalAssassinEmployed)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE,
        0, 150, 200, 24, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUpkeepStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE,
        0, 180, 180, 60, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE,
        0, 245, 180, 60, actions, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionHistory)), app_instance, nullptr);

    const auto before_resolution = pkkm::serialize_kingdom(kingdom);
    const int warnings_before_resolution = warnings;
    timer = SetTimer(actions, 115, 50, poll_warning);
    assert(timer);
    apply_turn_resolution_dialog(actions);
    KillTimer(actions, timer);
    const bool resolution_blocked = pkkm::serialize_kingdom(kingdom) == before_resolution && !dirty &&
        warnings == warnings_before_resolution + 1 && !turn_checklist_draft_matches_applied();
    std::printf("Monthly resolution blocked by dirty checklist draft=%d\n", resolution_blocked);

    DestroyWindow(actions);
    DestroyWindow(display);
    UnregisterClassW(action_class.lpszClassName, app_instance);
    return default_preview_matches && checked_preview_matches && new_preserved_checklist_input &&
        open_preserved_checklist_input && preview_preserved && open_preview_preserved &&
        cancel_reset_event_input && skip_synced && apply_synced && resolution_blocked;
}
static void check_settlement_snapshot_comparison() {
    pkkm::Settlement original{};
    original.building_inventory.emplace_back();
    original.building_inventory[0].stat_effects.emplace_back();
    original.random_magic_item_stock.emplace_back();
    original.random_magic_item_stock[0].audit.emplace();
    original.random_magic_item_stock[0].audit->capture.emplace();
    original.random_magic_item_stock[0].audit->metamagic_rod.emplace();
    auto& capture = *original.random_magic_item_stock[0].audit->capture;
    capture.profile = "original-profile"; capture.verification_status = "original-status";
    capture.source_code = "original-code"; capture.source_url = "original-url";
    auto& rod = *original.random_magic_item_stock[0].audit->metamagic_rod;
    rod.spell_level = 2; rod.roll = 2; rod.outcome = "original-outcome";
    rod.capture = capture;
    original.random_magic_item_stock[0].armor_resolution.emplace();
    original.random_magic_item_history.emplace_back();
    original.magic_item_upkeep_acknowledgements.emplace_back();
    for (auto& column : original.city_layout.item_columns) column.push_back("original item");
    assert(settlement_state_matches(original, original));
    const auto changed = [&](const auto& mutate) {
        auto other = original;
        mutate(other);
        assert(!settlement_state_matches(original, other));
        assert(!settlement_state_matches(other, original));
    };
    changed([](auto& s) { s.building_inventory[0].description = "changed"; });
    changed([](auto& s) { s.building_inventory[0].bp_cost = 1; });
    changed([](auto& s) { s.building_inventory[0].custom = true; });
    changed([](auto& s) { s.building_inventory[0].stat_effects[0].stat = "Economy"; });
    changed([](auto& s) { s.building_inventory[0].stat_effects[0].delta = 1; });
    changed([](auto& s) { s.building_inventory[0].stat_effects.clear(); });
    changed([](auto& s) { s.random_magic_item_stock.clear(); });
    changed([](auto& s) { s.random_magic_item_stock[0].tier = "minor"; });
    changed([](auto& s) { s.random_magic_item_stock[0].slot_index = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].state = "generated"; });
    changed([](auto& s) { s.random_magic_item_stock[0].item_name = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].price_gp = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].source_table = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].source_url = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].generated_turn = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].last_changed_turn = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].removal_turn = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].price_known = false; });
    changed([](auto& s) { s.random_magic_item_stock[0].resolution_kind = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].resolution_provenance = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].source_validation_identity = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->seed = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->category_roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->category = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->variant = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->item_roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->source_profile = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->algorithm = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->capture.reset(); });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->capture->profile = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->capture->verification_status = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->capture->source_code = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->capture->source_url = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod.reset(); });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->spell_level = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->outcome = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->capture.profile = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->capture.verification_status = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->capture.source_code = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit->metamagic_rod->capture.source_url = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].audit.reset(); });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution.reset(); });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->choice = pkkm::ArmorChoice::shield; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->nested_roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->source_profile = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_provenance_json = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->nested_provenance_json = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->source_identity = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.minimum = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.maximum = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.row_index = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.name = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.price_gp = "1"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.source_code = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->parent_row.provenance_json = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.minimum = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.maximum = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.row_index = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.roll = 1; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.name = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.price_gp = "1"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.source_code = "changed"; });
    changed([](auto& s) { s.random_magic_item_stock[0].armor_resolution->selected_row.provenance_json = "changed"; });
    changed([](auto& s) { s.random_magic_item_history[0].removal_turn = 1; });
    changed([](auto& s) { s.random_magic_item_history.clear(); });
    changed([](auto& s) { s.magic_item_upkeep_turn = 1; });
    changed([](auto& s) { s.magic_item_upkeep_acknowledgements[0].settlement_id = "changed"; });
    changed([](auto& s) { s.magic_item_upkeep_acknowledgements[0].turn = 1; });
    changed([](auto& s) { s.magic_item_upkeep_acknowledgements[0].status = "changed"; });
    changed([](auto& s) { s.magic_item_upkeep_acknowledgements[0].reason = "changed"; });
    changed([](auto& s) { s.magic_item_upkeep_acknowledgements.clear(); });
    for (std::size_t i = 0; i < 4; ++i)
        changed([i](auto& s) { s.city_layout.item_columns[i][0] = "changed item"; });
}
static bool check_greenbelt_settlement_link_safety() {
    const auto original_kingdom = kingdom;
    const auto original_draft = greenbelt_draft;
    const auto original_catalog = greenbelt_catalog;
    const int original_active = greenbelt_active_index;
    const int original_special_active = greenbelt_special_active_index;
    const int original_custom_active = greenbelt_custom_active_index;
    const HWND original_popout = greenbelt_popout_window;
    greenbelt_popout_window = nullptr;
    greenbelt_catalog = pkkm::greenbelt_improvement_catalog();

    kingdom = {};
    pkkm::Settlement linked_city{};
    linked_city.id = "current-city";
    linked_city.name = "Current city";
    kingdom.settlements.push_back(linked_city);
    greenbelt_draft = {};
    pkkm::GreenbeltHex missing_link{};
    missing_link.terrain = "forest";
    missing_link.claimed = true;
    missing_link.settlement_id = "missing-city";
    greenbelt_draft.hexes.push_back(missing_link);
    greenbelt_active_index = 0;

    HWND window = CreateWindowW(L"PKKMGreenbeltMapPopout", L"Missing-link safety regression",
        WS_POPUP, 0, 0, 1250, 850, nullptr, nullptr, app_instance, nullptr);
    if (!window) return false;
    greenbelt_popout_window = window;
    const HWND combo = GetDlgItem(window, kGreenbeltSettlement);
    const LRESULT missing_selection = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    save_greenbelt_form(window);
    const bool missing_link_preserved = missing_selection == CB_ERR
        && greenbelt_draft.hexes[0].settlement_id == "missing-city";
    SendMessageW(combo, CB_SETCURSEL, 0, 0);
    save_greenbelt_form(window);
    const bool explicit_none_clears_link = greenbelt_draft.hexes[0].settlement_id.empty();
    DestroyWindow(window);
    greenbelt_popout_window = nullptr;

    kingdom = {};
    linked_city.id = "stable-city-a";
    linked_city.name = "Stable city A";
    pkkm::Settlement second_city{};
    second_city.id = "stable-city-b";
    second_city.name = "Stable city B";
    kingdom.settlements = {linked_city, second_city};
    greenbelt_draft = {};
    pkkm::GreenbeltHex reordered_hex{};
    reordered_hex.terrain = "forest";
    reordered_hex.claimed = true;
    reordered_hex.settlement_id = "stable-city-a";
    greenbelt_draft.hexes.push_back(reordered_hex);
    greenbelt_active_index = 0;
    HWND reorder_window = CreateWindowW(L"PKKMGreenbeltMapPopout", L"Reordered-link safety regression",
        WS_POPUP, 0, 0, 1250, 850, nullptr, nullptr, app_instance, nullptr);
    if (!reorder_window) return false;
    greenbelt_popout_window = reorder_window;
    const LRESULT selected_before_reorder = SendMessageW(
        GetDlgItem(reorder_window, kGreenbeltSettlement), CB_GETCURSEL, 0, 0);
    SetWindowTextW(GetDlgItem(reorder_window, kGreenbeltTerrain), L"mountain");
    std::reverse(kingdom.settlements.begin(), kingdom.settlements.end());
    bool reorder_save_succeeded = false;
    try {
        save_greenbelt_form(reorder_window);
        reorder_save_succeeded = true;
    } catch (const std::invalid_argument&) {
    }
    const bool reordered_selection_preserved = selected_before_reorder == 1 && reorder_save_succeeded
        && greenbelt_draft.hexes[0].terrain == "mountain"
        && greenbelt_draft.hexes[0].settlement_id == "stable-city-a";
    DestroyWindow(reorder_window);
    greenbelt_popout_window = nullptr;

    kingdom = {};
    linked_city.id = "stable-city-id";
    linked_city.name = "Stable city";
    kingdom.settlements.push_back(linked_city);
    greenbelt_draft = {};
    pkkm::GreenbeltHex linked_hex{};
    linked_hex.terrain = "forest";
    linked_hex.claimed = true;
    linked_hex.settlement_id = "stable-city-id";
    greenbelt_draft.hexes.push_back(linked_hex);
    greenbelt_active_index = 0;
    HWND stale_window = CreateWindowW(L"PKKMGreenbeltMapPopout", L"Stale-link safety regression",
        WS_POPUP, 0, 0, 1250, 850, nullptr, nullptr, app_instance, nullptr);
    if (!stale_window) return false;
    greenbelt_popout_window = stale_window;
    SetWindowTextW(GetDlgItem(stale_window, kGreenbeltTerrain), L"mountain");
    kingdom.settlements[0].id = "replacement-city-id";
    bool stale_link_rejected = false;
    try {
        save_greenbelt_form(stale_window);
    } catch (const std::invalid_argument&) {
        stale_link_rejected = true;
    }
    const bool stale_save_atomic = greenbelt_draft.hexes[0].terrain == "forest"
        && greenbelt_draft.hexes[0].settlement_id == "stable-city-id";
    DestroyWindow(stale_window);
    greenbelt_popout_window = nullptr;

    kingdom = original_kingdom;
    greenbelt_draft = original_draft;
    greenbelt_catalog = original_catalog;
    greenbelt_active_index = original_active;
    greenbelt_special_active_index = original_special_active;
    greenbelt_custom_active_index = original_custom_active;
    greenbelt_popout_window = original_popout;
    std::printf("Greenbelt missing-link preserved=%d explicit None clears=%d reordered identity preserved=%d stale selection rejected=%d atomic=%d\n",
        missing_link_preserved, explicit_none_clears_link, reordered_selection_preserved,
        stale_link_rejected, stale_save_atomic);
    return missing_link_preserved && explicit_none_clears_link && reordered_selection_preserved
        && stale_link_rejected && stale_save_atomic;
}
static bool check_greenbelt_entry_safety(HWND owner) {
    if (!owner || !GetDlgItem(owner, kDisplay) || !checklist_window || !IsWindow(checklist_window)
        || action_window || greenbelt_popout_window)
        return false;

    const auto original_kingdom = kingdom;
    const bool original_dirty = dirty;
    const auto original_draft = greenbelt_draft;
    const auto original_catalog = greenbelt_catalog;
    const auto original_settlement_ids = greenbelt_settlement_ids;
    const int original_active = greenbelt_active_index;
    const int original_special_active = greenbelt_special_active_index;
    const int original_custom_active = greenbelt_custom_active_index;
    const HWND original_greenbelt_window = greenbelt_window;
    const HWND original_popout_window = greenbelt_popout_window;
    const HWND original_canvas = greenbelt_canvas;
    const int original_scroll_y = greenbelt_scroll_y;
    const int original_popout_scroll_y = greenbelt_popout_scroll_y;
    const int original_popout_layout_width = greenbelt_popout_layout_width;
    const bool original_alignment_mode = greenbelt_alignment_mode;
    const double original_zoom = greenbelt_popout_zoom;
    const double original_pan_x = greenbelt_popout_pan_x;
    const double original_pan_y = greenbelt_popout_pan_y;
    const bool original_dragging = greenbelt_popout_dragging;
    const POINT original_drag_start = greenbelt_popout_drag_start;
    const double original_drag_origin_x = greenbelt_popout_drag_origin_x;
    const double original_drag_origin_y = greenbelt_popout_drag_origin_y;
    const int original_custom_popup_edit_index = greenbelt_custom_popup_edit_index;
    const HWND original_action_window = action_window;
    const int original_action_filter = turn_action_filter;
    const int original_actions_scroll_y = turn_actions_scroll_y;
    const double original_actions_layout_scale_y = turn_actions_layout_scale_y;
    const int original_actions_content_height = turn_actions_content_height;
    const auto original_actions_layout_rects = turn_actions_layout_rects;
    const ULONG_PTR original_gdiplus_token = gdiplus_token;

    bool started_gdiplus = false;
    bool dashboard_initialized = false;
    bool turn_actions_initialized = false;
    bool dashboard_missing_id_blocked = false;
    bool turn_actions_missing_id_blocked = false;
    int catalog_combo_items = 0;
    std::string failure;
    const auto close_popout = [] {
        if (greenbelt_popout_window && IsWindow(greenbelt_popout_window))
            DestroyWindow(greenbelt_popout_window);
        if (greenbelt_window && IsWindow(greenbelt_window))
            DestroyWindow(greenbelt_window);
        greenbelt_popout_window = nullptr;
        greenbelt_window = nullptr;
    };

    try {
        if (!gdiplus_token) {
            Gdiplus::GdiplusStartupInput input;
            if (Gdiplus::GdiplusStartup(&gdiplus_token, &input, nullptr) != Gdiplus::Ok)
                throw std::runtime_error("Could not initialize GDI+ for the Greenbelt entry regression");
            started_gdiplus = true;
        }

        pkkm::Settlement city{};
        city.id = "greenbelt-entry-city";
        city.name = "Greenbelt Entry City";
        kingdom.settlements = {city};
        kingdom.greenbelt_map = {};
        dirty = false;
        greenbelt_draft = {};
        greenbelt_catalog.clear();
        const auto dashboard_live_before = pkkm::serialize_kingdom(kingdom);
        main_proc(owner, WM_COMMAND, MAKEWPARAM(kGreenbeltMap, 0), 0);
        const HWND dashboard_combo = greenbelt_popout_window
            ? GetDlgItem(greenbelt_popout_window, kGreenbeltImprovement) : nullptr;
        const LRESULT dashboard_combo_count = dashboard_combo
            ? SendMessageW(dashboard_combo, CB_GETCOUNT, 0, 0) : 0;
        dashboard_initialized = greenbelt_popout_window
            && GetWindow(greenbelt_popout_window, GW_OWNER) == owner
            && !greenbelt_catalog.empty() && dashboard_combo_count > 2
            && greenbelt_draft.asset_path == "Kingmaker-Greenbelt-Map.jpg"
            && greenbelt_draft.image_width == 7865 && greenbelt_draft.image_height == 2610
            && pkkm::serialize_kingdom(kingdom) == dashboard_live_before && !dirty;
        close_popout();

        if (!turn_checklist_draft_matches_applied())
            throw std::runtime_error("Greenbelt regression checklist draft is not applied");
        greenbelt_entry_prompt_count = 0;
        greenbelt_entry_prompt_title.clear();
        open_turn_actions_from_checklist(checklist_window);
        if (greenbelt_entry_prompt_count)
            throw std::runtime_error("Turn Actions creation displayed an unexpected modal prompt");
        const HWND actions = action_window;
        const HWND open_greenbelt_button = actions ? GetDlgItem(actions, kActionOpenGreenbelt) : nullptr;
        if (!actions || !open_greenbelt_button || !IsWindowEnabled(open_greenbelt_button))
            throw std::runtime_error("Turn Actions Greenbelt command is unavailable");

        greenbelt_draft = {};
        greenbelt_catalog.clear();
        const auto turn_actions_live_before = pkkm::serialize_kingdom(kingdom);
        greenbelt_entry_prompt_count = 0;
        greenbelt_entry_prompt_title.clear();
        const bool turn_actions_click_completed = post_button_click_and_pump(open_greenbelt_button);
        const HWND turn_actions_combo = greenbelt_popout_window
            ? GetDlgItem(greenbelt_popout_window, kGreenbeltImprovement) : nullptr;
        catalog_combo_items = turn_actions_combo
            ? static_cast<int>(SendMessageW(turn_actions_combo, CB_GETCOUNT, 0, 0)) : 0;
        turn_actions_initialized = turn_actions_click_completed && greenbelt_entry_prompt_count == 0
            && greenbelt_popout_window
            && GetAncestor(actions, GA_ROOTOWNER) == owner
            && GetWindow(greenbelt_popout_window, GW_OWNER) == owner
            && !greenbelt_catalog.empty() && catalog_combo_items > 2
            && greenbelt_draft.asset_path == "Kingmaker-Greenbelt-Map.jpg"
            && greenbelt_draft.image_width == 7865 && greenbelt_draft.image_height == 2610
            && pkkm::serialize_kingdom(kingdom) == turn_actions_live_before && !dirty;
        close_popout();

        kingdom.settlements[0].id.clear();
        dirty = false;
        greenbelt_draft = {};
        greenbelt_draft.asset_path = "entry-draft-sentinel.jpg";
        greenbelt_catalog.clear();
        const auto dashboard_missing_before = pkkm::serialize_kingdom(kingdom);
        greenbelt_entry_prompt_count = 0;
        greenbelt_entry_prompt_title.clear();
        greenbelt_entry_prompt_body.clear();
        main_proc(owner, WM_COMMAND, MAKEWPARAM(kGreenbeltMap, 0), 0);
        dashboard_missing_id_blocked = kingdom.settlements[0].id.empty()
            && pkkm::serialize_kingdom(kingdom) == dashboard_missing_before && !dirty
            && !greenbelt_popout_window && greenbelt_catalog.empty()
            && greenbelt_draft.asset_path == "entry-draft-sentinel.jpg"
            && greenbelt_entry_prompt_count == 1 && greenbelt_entry_prompt_title == L"Greenbelt Map"
            && greenbelt_entry_prompt_body.find(L"Apply Manage Settlements") != std::wstring::npos;
        close_popout();

        kingdom.settlements[0].id.clear();
        dirty = false;
        greenbelt_draft = {};
        greenbelt_draft.asset_path = "entry-draft-sentinel.jpg";
        greenbelt_catalog.clear();
        const auto turn_actions_missing_before = pkkm::serialize_kingdom(kingdom);
        greenbelt_entry_prompt_count = 0;
        greenbelt_entry_prompt_title.clear();
        greenbelt_entry_prompt_body.clear();
        const bool turn_actions_missing_click_completed = post_button_click_and_pump(open_greenbelt_button);
        turn_actions_missing_id_blocked = turn_actions_missing_click_completed
            && kingdom.settlements[0].id.empty()
            && pkkm::serialize_kingdom(kingdom) == turn_actions_missing_before && !dirty
            && !greenbelt_popout_window && greenbelt_catalog.empty()
            && greenbelt_draft.asset_path == "entry-draft-sentinel.jpg"
            && greenbelt_entry_prompt_count == 1 && greenbelt_entry_prompt_title == L"Greenbelt Map"
            && greenbelt_entry_prompt_body.find(L"Apply Manage Settlements") != std::wstring::npos;
    } catch (const std::exception& error) {
        failure = error.what();
    }

    close_popout();
    if (action_window && IsWindow(action_window)) DestroyWindow(action_window);
    if (started_gdiplus) Gdiplus::GdiplusShutdown(gdiplus_token);
    kingdom = original_kingdom;
    dirty = original_dirty;
    greenbelt_draft = original_draft;
    greenbelt_catalog = original_catalog;
    greenbelt_settlement_ids = original_settlement_ids;
    greenbelt_active_index = original_active;
    greenbelt_special_active_index = original_special_active;
    greenbelt_custom_active_index = original_custom_active;
    greenbelt_window = original_greenbelt_window;
    greenbelt_popout_window = original_popout_window;
    greenbelt_canvas = original_canvas;
    greenbelt_scroll_y = original_scroll_y;
    greenbelt_popout_scroll_y = original_popout_scroll_y;
    greenbelt_popout_layout_width = original_popout_layout_width;
    greenbelt_alignment_mode = original_alignment_mode;
    greenbelt_popout_zoom = original_zoom;
    greenbelt_popout_pan_x = original_pan_x;
    greenbelt_popout_pan_y = original_pan_y;
    greenbelt_popout_dragging = original_dragging;
    greenbelt_popout_drag_start = original_drag_start;
    greenbelt_popout_drag_origin_x = original_drag_origin_x;
    greenbelt_popout_drag_origin_y = original_drag_origin_y;
    greenbelt_custom_popup_edit_index = original_custom_popup_edit_index;
    action_window = original_action_window;
    turn_action_filter = original_action_filter;
    turn_actions_scroll_y = original_actions_scroll_y;
    turn_actions_layout_scale_y = original_actions_layout_scale_y;
    turn_actions_content_height = original_actions_content_height;
    turn_actions_layout_rects = original_actions_layout_rects;
    gdiplus_token = original_gdiplus_token;
    greenbelt_entry_prompt_count = 0;
    greenbelt_entry_prompt_title.clear();

    std::printf("Greenbelt entry dashboard-init=%d Turn-Actions-catalog-root-owner=%d dashboard-missing-ID-blocked=%d Turn-Actions-missing-ID-blocked=%d catalog-combo-items=%d%s%s\n",
        dashboard_initialized, turn_actions_initialized, dashboard_missing_id_blocked,
        turn_actions_missing_id_blocked, catalog_combo_items,
        failure.empty() ? "" : " error=", failure.c_str());
    return dashboard_initialized && turn_actions_initialized && dashboard_missing_id_blocked
        && turn_actions_missing_id_blocked && failure.empty();
}

struct CityStockOverviewWindowSearch {
    HWND owner = nullptr;
    HWND result = nullptr;
};

static BOOL CALLBACK find_city_stock_overview_window(HWND candidate, LPARAM context) {
    auto* search = reinterpret_cast<CityStockOverviewWindowSearch*>(context);
    wchar_t title[128]{};
    GetWindowTextW(candidate, title, static_cast<int>(std::size(title)));
    if (GetWindow(candidate, GW_OWNER) == search->owner
        && std::wstring(title) == L"City Stock Overview") {
        search->result = candidate;
        return FALSE;
    }
    return TRUE;
}

static HWND find_city_stock_overview_window(HWND owner) {
    CityStockOverviewWindowSearch search{owner, nullptr};
    EnumThreadWindows(GetCurrentThreadId(), find_city_stock_overview_window,
        reinterpret_cast<LPARAM>(&search));
    return search.result;
}

static HWND find_direct_child_by_class_and_text(
    HWND parent, const wchar_t* expected_class, const wchar_t* expected_text) {
    for (HWND child = GetWindow(parent, GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT)) {
        wchar_t class_name[64]{};
        wchar_t text[256]{};
        GetClassNameW(child, class_name, static_cast<int>(std::size(class_name)));
        GetWindowTextW(child, text, static_cast<int>(std::size(text)));
        if (std::wstring(class_name) == expected_class && std::wstring(text) == expected_text)
            return child;
    }
    return nullptr;
}

static std::wstring full_control_text(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<std::size_t>(length));
    return text;
}

static bool check_city_stock_overview(HWND owner) {
    if (!owner || !checklist_window || !IsWindow(checklist_window) || action_window)
        return false;

    const auto original_kingdom = kingdom;
    const auto original_settlement_draft = settlement_draft;
    const auto original_building_catalog = building_catalog;
    const bool original_dirty = dirty;
    const HWND original_action_window = action_window;
    const int original_action_filter = turn_action_filter;
    const int original_actions_scroll_y = turn_actions_scroll_y;
    const double original_actions_layout_scale_y = turn_actions_layout_scale_y;
    const int original_actions_content_height = turn_actions_content_height;
    const auto original_actions_layout_rects = turn_actions_layout_rects;
    HWND actions = nullptr;
    HWND overview = nullptr;
    bool passed = false;
    std::string failure;

    try {
        if (!turn_checklist_draft_matches_applied())
            throw std::runtime_error("City Stock Overview fixture checklist is not applied");
        open_turn_actions_from_checklist(checklist_window);
        actions = action_window;
        if (!actions || !IsWindowEnabled(actions))
            throw std::runtime_error("Turn Actions did not remain available for the report route");
        const HWND open_button = find_direct_child_by_class_and_text(
            actions, L"Button", L"City Stock Overview");
        if (!open_button)
            throw std::runtime_error("Turn Actions does not expose the City Stock Overview button");

        pkkm::Settlement city{};
        city.id = "report.city.1";
        city.name = "Test";
        city.districts = 2;
        city.building_inventory.push_back({"Magic Shop", 1});
        pkkm::SettlementMagicItemStock unknown_price{};
        unknown_price.tier = "minor";
        unknown_price.slot_index = 1;
        unknown_price.state = "manual_resolution";
        unknown_price.item_name = "Unknown-price item";
        unknown_price.price_known = false;
        city.random_magic_item_stock.push_back(unknown_price);

        pkkm::Settlement second{};
        second.id = "report.city.2";
        second.name = "Second City";
        second.districts = 1;
        pkkm::SettlementMagicItemStock known_price{};
        known_price.tier = "minor";
        known_price.slot_index = 1;
        known_price.state = "generated";
        known_price.item_name = "Known-price item";
        known_price.price_gp = 12000;
        known_price.price_known = true;
        second.random_magic_item_stock.push_back(known_price);

        kingdom.settlements = {city, second};
        kingdom.valuable_item_sales.clear();
        pkkm::BuildingCatalogEntry shop{};
        shop.kind = pkkm::CatalogRowKind::Improvement;
        shop.name = "Magic Shop";
        shop.magic_item = "1 minor, 2 medium";
        building_catalog = {shop};
        pkkm::apply_valuable_item_sale(kingdom, {"Success", city.id, 1, 5000,
            pkkm::MagicItemCategory::Minor, 20});
        pkkm::apply_valuable_item_sale(kingdom, {"Failure", city.id, 2, 5000,
            pkkm::MagicItemCategory::Minor, 1});
        settlement_draft = kingdom.settlements;
        settlement_draft[0].name = "Draft-only city";
        settlement_draft[1].name = "Draft-only second city";
        const auto applied_before_open = pkkm::serialize_kingdom(kingdom);

        SendMessageW(open_button, BM_CLICK, 0, 0);
        overview = find_city_stock_overview_window(actions);
        if (!overview || GetWindow(overview, GW_OWNER) != actions
            || !IsWindowEnabled(actions) || !IsWindowEnabled(overview))
            throw std::runtime_error("Report did not open as an enabled modeless Turn Actions child");
        HWND report = GetDlgItem(overview, kCityStockOverviewText);
        HWND refresh = find_direct_child_by_class_and_text(overview, L"Button", L"Refresh");
        HWND close = find_direct_child_by_class_and_text(overview, L"Button", L"Close");
        if (!report || !refresh || !close
            || (GetWindowLongPtrW(report, GWL_STYLE) & ES_READONLY) == 0)
            throw std::runtime_error("Report text or Refresh/Close controls are missing or editable");

        std::wstring text = full_control_text(report);
        const auto first_city_section = [&text]() {
            const auto begin = text.find(L"City: Test");
            if (begin == std::wstring::npos) return std::wstring{};
            const auto end = text.find(L"\r\nCity: ", begin + 1);
            return text.substr(begin, end == std::wstring::npos ? std::wstring::npos : end - begin);
        };
        if (text.find(L"Applied kingdom snapshot") == std::wstring::npos
            || text.find(L"Select Refresh after changes; open drafts are not included") == std::wstring::npos
            || text.find(L"Sale eligibility and item transfer remain manual") == std::wstring::npos
            || text.find(L"Second City") == std::wstring::npos
            || text.find(L"Draft-only city") != std::wstring::npos
            || text.find(L"Capacity: 1 minor, 2 medium, 0 major") == std::wstring::npos
            || text.find(L"Unknown-price item") == std::wstring::npos
            || text.find(L"price unknown") == std::wstring::npos
            || text.find(L"Known-price item") == std::wstring::npos
            || text.find(L"12000 gp") == std::wstring::npos
            || text.find(L"Sale checks not recorded: 0") == std::wstring::npos
            || text.find(L"District 1: checks used 1, remaining 0, failed 0") == std::wstring::npos
            || text.find(L"District 2: checks used 1, remaining 0, failed 1") == std::wstring::npos)
            throw std::runtime_error("Initial report omitted applied stock, capacity, or sale-check details");

        SendMessageW(refresh, BM_CLICK, 0, 0);
        if (pkkm::serialize_kingdom(kingdom) != applied_before_open)
            throw std::runtime_error("Opening or refreshing the report mutated the applied kingdom");

        kingdom.turn++;
        kingdom.settlements[1].name = "Changed after Apply";
        settlement_draft[1].name = "Other un-applied draft";
        SendMessageW(refresh, BM_CLICK, 0, 0);
        text = full_control_text(report);
        if (text.find(L"turn 2") == std::wstring::npos
            || text.find(L"Changed after Apply") == std::wstring::npos
            || text.find(L"Other un-applied draft") != std::wstring::npos)
            throw std::runtime_error("Refresh did not use the applied kingdom snapshot exclusively");

        kingdom.settlements[0].id.clear();
        SendMessageW(refresh, BM_CLICK, 0, 0);
        text = full_control_text(report);
        std::wstring section = first_city_section();
        if (section.find(L"Sale checks unknown: city ID missing or not unique.") == std::wstring::npos
            || section.find(L"Sale checks not recorded:") != std::wstring::npos)
            throw std::runtime_error("Blank city identity was not shown as unknown without partial counts");

        kingdom.settlements[0].id = kingdom.settlements[1].id;
        SendMessageW(refresh, BM_CLICK, 0, 0);
        text = full_control_text(report);
        section = first_city_section();
        if (section.find(L"Sale checks unknown: city ID missing or not unique.") == std::wstring::npos
            || section.find(L"Sale checks not recorded:") != std::wstring::npos)
            throw std::runtime_error("Duplicate city identity was not shown as unknown without partial counts");

        kingdom.settlements[0].id = "report.city.1";
        kingdom.valuable_item_sales.push_back({kingdom.turn, "Malformed", "report.city.1", 99, 5000,
            pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
        const auto malformed_count = kingdom.valuable_item_sales.size();
        SendMessageW(refresh, BM_CLICK, 0, 0);
        text = full_control_text(report);
        section = first_city_section();
        const auto second_city_position = text.find(L"City: Changed after Apply");
        const std::wstring second_city_section = second_city_position == std::wstring::npos
            ? std::wstring{} : text.substr(second_city_position);
        if (section.find(L"WARNING: ") == std::wstring::npos
            || section.find(L"Sale checks not recorded:") != std::wstring::npos
            || second_city_section.find(L"Sale checks not recorded: 1") == std::wstring::npos
            || kingdom.valuable_item_sales.size() != malformed_count
            || kingdom.valuable_item_sales.back().district != 99)
            throw std::runtime_error("Malformed check attribution was not isolated and displayed fail-closed");

        SetWindowPos(overview, nullptr, 0, 0, 520, 360, SWP_NOMOVE | SWP_NOZORDER);
        RECT client{}, report_bounds{}, refresh_bounds{}, close_bounds{};
        if (!GetClientRect(overview, &client)
            || !GetWindowRect(report, &report_bounds)
            || !GetWindowRect(refresh, &refresh_bounds)
            || !GetWindowRect(close, &close_bounds))
            throw std::runtime_error("Could not inspect report controls after resize");
        MapWindowPoints(nullptr, overview, reinterpret_cast<POINT*>(&report_bounds), 2);
        MapWindowPoints(nullptr, overview, reinterpret_cast<POINT*>(&refresh_bounds), 2);
        MapWindowPoints(nullptr, overview, reinterpret_cast<POINT*>(&close_bounds), 2);
        if (report_bounds.left < 0 || report_bounds.top < 0
            || report_bounds.right > client.right || report_bounds.bottom > refresh_bounds.top
            || refresh_bounds.left < 0 || refresh_bounds.top < 0
            || refresh_bounds.right > client.right || refresh_bounds.bottom > client.bottom
            || close_bounds.left < 0 || close_bounds.top < 0
            || close_bounds.right > client.right || close_bounds.bottom > client.bottom
            || GetNextDlgTabItem(overview, report, FALSE) != refresh
            || GetNextDlgTabItem(overview, refresh, FALSE) != close
            || GetNextDlgTabItem(overview, close, FALSE) != report)
            throw std::runtime_error("Report resize bounds or complete Tab sequence are invalid");
        SetFocus(report);
        if (GetFocus() != report) throw std::runtime_error("Report text is not keyboard reachable");
        SetFocus(refresh);
        if (GetFocus() != refresh) throw std::runtime_error("Refresh button is not keyboard reachable");

        SendMessageW(close, BM_CLICK, 0, 0);
        if (IsWindow(overview)) throw std::runtime_error("Close button did not close the report");
        overview = nullptr;
        SendMessageW(open_button, BM_CLICK, 0, 0);
        overview = find_city_stock_overview_window(actions);
        if (!overview) throw std::runtime_error("Closed report could not be reopened from Turn Actions");
        passed = true;
    } catch (const std::exception& error) {
        failure = error.what();
    }

    if (overview && IsWindow(overview)) DestroyWindow(overview);
    if (actions && IsWindow(actions)) DestroyWindow(actions);
    if (action_window && IsWindow(action_window)) DestroyWindow(action_window);
    kingdom = original_kingdom;
    settlement_draft = original_settlement_draft;
    building_catalog = original_building_catalog;
    dirty = original_dirty;
    action_window = original_action_window;
    turn_action_filter = original_action_filter;
    turn_actions_scroll_y = original_actions_scroll_y;
    turn_actions_layout_scale_y = original_actions_layout_scale_y;
    turn_actions_content_height = original_actions_content_height;
    turn_actions_layout_rects = original_actions_layout_rects;
    std::printf("City Stock Overview report/refresh/modeless/identity/layout=%d%s%s\n",
        passed, failure.empty() ? "" : " error=", failure.c_str());
    return passed;
}

int main() {
    check_settlement_snapshot_comparison();
    app_instance = GetModuleHandleW(nullptr);
    WNDCLASSW owner_class{}; owner_class.hInstance = app_instance;
    owner_class.lpfnWndProc = DefWindowProcW; owner_class.lpszClassName = L"PKKMGuardOwner";
    assert(RegisterClassW(&owner_class));
    WNDCLASSW child_class{}; child_class.hInstance = app_instance;
    child_class.lpfnWndProc = DefWindowProcW; child_class.lpszClassName = L"PKKM_CityLayoutWorksheet";
    assert(RegisterClassW(&child_class));
    HWND owner = CreateWindowW(owner_class.lpszClassName, L"owner", WS_OVERLAPPEDWINDOW, 80,80,400,400,nullptr,nullptr,app_instance,nullptr);
    assert(owner);
    HWND dashboard_display = CreateWindowExW(0, L"STATIC", L"test dashboard display",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 100, 24, owner,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDisplay)), app_instance, nullptr);
    assert(dashboard_display);
    WNDCLASSW checklist_window_class{};
    checklist_window_class.hInstance = app_instance;
    checklist_window_class.lpfnWndProc = turn_checklist_proc;
    checklist_window_class.lpszClassName = L"PKKMGreenbeltReopenChecklistRegression";
    assert(RegisterClassW(&checklist_window_class));
    WNDCLASSW popout_window_class{};
    popout_window_class.hInstance = app_instance;
    popout_window_class.lpfnWndProc = greenbelt_popout_proc;
    popout_window_class.lpszClassName = L"PKKMGreenbeltMapPopout";
    assert(RegisterClassW(&popout_window_class));
    WNDCLASSW turn_actions_window_class{};
    turn_actions_window_class.hInstance = app_instance;
    turn_actions_window_class.lpfnWndProc = turn_actions_proc;
    turn_actions_window_class.lpszClassName = L"PKKMTurnActions";
    assert(RegisterClassW(&turn_actions_window_class));
    kingdom = {};
    if (!check_greenbelt_settlement_link_safety()) return 1;
    for (const auto& step : pkkm::turn_checklist_steps()) {
        if (step.id == "edicts.claim_hexes") break;
        pkkm::set_turn_checklist_step(kingdom, kingdom.turn, step.id, true);
    }
    assert(pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id == "edicts.claim_hexes");
    checklist_window = CreateWindowExW(WS_EX_DLGMODALFRAME,
        checklist_window_class.lpszClassName, L"Checklist",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        80, 80, 1010, 710, owner, nullptr, app_instance, nullptr);
    assert(checklist_window);
    const bool greenbelt_entry_safe = check_greenbelt_entry_safety(owner);
    const bool city_stock_report_safe = check_city_stock_overview(owner);
    UnregisterClassW(turn_actions_window_class.lpszClassName, app_instance);
    pkkm::GreenbeltHex sentinel_hex{};
    sentinel_hex.q = 17;
    sentinel_hex.terrain = "reopen-sentinel";
    greenbelt_draft.hexes = {sentinel_hex};
    greenbelt_popout_window = CreateWindowW(popout_window_class.lpszClassName, L"Existing Greenbelt popout",
        WS_POPUP, 0, 0, 100, 100, owner, nullptr, app_instance, nullptr);
    assert(greenbelt_popout_window);
    open_greenbelt_from_turn_actions(owner);
    const bool greenbelt_reopen_preserved_draft = greenbelt_draft.hexes.size() == 1
        && greenbelt_draft.hexes[0].q == 17
        && greenbelt_draft.hexes[0].terrain == "reopen-sentinel";
    std::printf("Re-enter Turn Actions with Greenbelt popout open preserves draft=%d\n",
        greenbelt_reopen_preserved_draft);
    if (!greenbelt_reopen_preserved_draft) return 1;
    DestroyWindow(greenbelt_popout_window);
    greenbelt_popout_window = nullptr;
    DestroyWindow(checklist_window);
    checklist_window = nullptr;
    greenbelt_draft = {};
    UnregisterClassW(popout_window_class.lpszClassName, app_instance);
    UnregisterClassW(checklist_window_class.lpszClassName, app_instance);
    HWND helper = CreateWindowW(L"STATIC", L"helper", WS_POPUP, 0,0,10,10,owner,nullptr,app_instance,nullptr);
    assert(helper && !dashboard_has_open_workflows(owner));
    HWND unrelated = CreateWindowW(child_class.lpszClassName, L"unrelated", WS_POPUP, 0,0,10,10,nullptr,nullptr,app_instance,nullptr);
    assert(unrelated && !dashboard_has_open_workflows(owner));
    DestroyWindow(unrelated);
    HWND child = CreateWindowW(child_class.lpszClassName, L"workflow", WS_POPUP, 80,80,200,200,owner,nullptr,app_instance,nullptr);
    assert(child && dashboard_has_open_workflows(owner));
    HWND nested = CreateWindowW(child_class.lpszClassName, L"nested", WS_POPUP, 0,0,10,10,child,nullptr,app_instance,nullptr);
    assert(nested && dashboard_has_open_workflows(owner));
    kingdom = {}; kingdom.name = "Must remain unchanged"; dirty = false;
    UINT_PTR timer = SetTimer(owner, 101, 50, poll_warning); assert(timer);
    command(owner, kNew);
    KillTimer(owner, timer);
    const bool blocked = kingdom.name == "Must remain unchanged" && warnings == 1;
    std::printf("New with open owned workflow: blocked=%d warnings=%d\n", blocked, warnings);
    DestroyWindow(nested);
    DestroyWindow(child);
    assert(!dashboard_has_open_workflows(owner));
    if (blocked) {
        command(owner, kNew);
        assert(kingdom.name == "New Kingdom");
    }
    const int prior_turn = kingdom.turn;
    timer = SetTimer(owner, 102, 50, advance_prompt_timer); assert(timer);
    command(owner, kAdvanceTurn);
    KillTimer(owner, timer);
    assert(opened_during_prompt);
    const bool protected_from_reentry = kingdom.turn == prior_turn;
    std::printf("Advance with workflow opened during confirmation: blocked=%d\n", protected_from_reentry);
    DestroyWindow(opened_during_prompt);
    opened_during_prompt = nullptr;
    mutate_during_prompt = true;
    timer = SetTimer(owner, 103, 50, advance_prompt_timer); assert(timer);
    command(owner, kAdvanceTurn);
    KillTimer(owner, timer);
    const bool protected_from_change = kingdom.turn == prior_turn && kingdom.name == "Changed while prompt was open";
    std::printf("Advance with same-turn document change during confirmation: blocked=%d\n", protected_from_change);
    WNDCLASSW editor_class{}; editor_class.hInstance = app_instance;
    editor_class.lpfnWndProc = editor_proc; editor_class.lpszClassName = L"PKKMGuardEditor";
    assert(RegisterClassW(&editor_class));
    kingdom = pkkm::Kingdom{};
    kingdom.name = "Original";
    prepare_editor_fields();
    HWND editor = CreateWindowW(editor_class.lpszClassName, L"editor", WS_OVERLAPPEDWINDOW,
        0, 0, 1025, 700, owner, nullptr, app_instance, nullptr);
    assert(editor && !editor_fields.empty() && editor_fields[0].control);
    const auto profile = std::find_if(editor_fields.begin(), editor_fields.end(),
        [](const auto& field) { return field.label == L"Spell item source"; });
    if (profile == editor_fields.end()) {
        std::printf("Spell item source selector missing\n");
        return 1;
    }
    assert(profile->options.size() == 3 && profile->option_values.size() == 3);
    RECT button_rect{};
    assert(GetWindowRect(GetDlgItem(editor, kEditorApply), &button_rect));
    for (const auto& field : editor_fields) {
        RECT field_rect{};
        assert(field.control && GetWindowRect(field.control, &field_rect));
        if (field_rect.bottom > button_rect.top) {
            std::fwprintf(stderr, L"Editor field below footer: %ls y=%ld..%ld footer=%ld\n",
                field.label.c_str(), field_rect.top, field_rect.bottom, button_rect.top);
            return 1;
        }
    }
    const int source_index = static_cast<int>(std::find(profile->option_values.begin(), profile->option_values.end(),
        static_cast<int>(pkkm::SpellItemProfile::D20PFSRD)) - profile->option_values.begin());
    assert(source_index < 3);
    SendMessageW(profile->control, CB_SETCURSEL, source_index, 0);
    cancel_editor();
    assert(kingdom.spell_item_source_profile == pkkm::SpellItemProfile::UltimateEquipment);
    SendMessageW(profile->control, CB_SETCURSEL, source_index, 0);
    apply_editor(editor);
    assert(kingdom.spell_item_source_profile == pkkm::SpellItemProfile::D20PFSRD);
    SetWindowTextW(editor_fields[0].control, L"Draft name");
    kingdom.name = "Changed externally";
    const int warnings_before = warnings;
    timer = SetTimer(editor, 104, 50, poll_warning); assert(timer);
    apply_editor(editor);
    KillTimer(editor, timer);
    wchar_t draft_text[64]{};
    GetWindowTextW(editor_fields[0].control, draft_text, 64);
    const bool stale_editor_blocked = kingdom.name == "Changed externally" &&
        std::wstring(draft_text) == L"Draft name" && warnings == warnings_before + 1;
    std::printf("Apply stale editor: protected=%d\n", stale_editor_blocked);
    cancel_editor();
    SetWindowTextW(editor_fields[0].control, L"Rebased name");
    const int warnings_after_conflict = warnings;
    timer = SetTimer(editor, 105, 50, poll_warning); assert(timer);
    apply_editor(editor);
    KillTimer(editor, timer);
    const bool rebase_applied = kingdom.name == "Rebased name" && warnings == warnings_after_conflict;
    current_path = L"replacement.json";
    timer = SetTimer(editor, 106, 50, poll_warning); assert(timer);
    apply_editor(editor);
    KillTimer(editor, timer);
    const bool path_blocked = warnings == warnings_after_conflict + 1 && kingdom.name == "Rebased name";
    cancel_editor();
    ++document_generation;
    timer = SetTimer(editor, 107, 50, poll_warning); assert(timer);
    apply_editor(editor);
    KillTimer(editor, timer);
    const bool identity_blocked = warnings == warnings_after_conflict + 2 && kingdom.name == "Rebased name";
    std::printf("Editor rebase=%d path=%d identity=%d\n", rebase_applied, path_blocked, identity_blocked);
    cancel_editor();
    WNDCLASSW checklist_class{}; checklist_class.hInstance = app_instance;
    checklist_class.lpfnWndProc = turn_checklist_proc; checklist_class.lpszClassName = L"PKKMEditorChecklistRegression";
    assert(RegisterClassW(&checklist_class));
    checklist_window = CreateWindowW(checklist_class.lpszClassName, L"Checklist", WS_OVERLAPPEDWINDOW,
        0, 0, 1010, 710, owner, nullptr, app_instance, nullptr);
    assert(checklist_window);
    const auto draft = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(draft != checklist_step_ids.end());
    const HWND draft_control = checklist_controls[static_cast<std::size_t>(draft - checklist_step_ids.begin())];
    SendMessageW(draft_control, BM_SETCHECK, BST_CHECKED, 0);
    SetWindowTextW(editor_fields[0].control, L"Same turn edited");
    apply_editor(editor);
    const bool same_turn_preserved = kingdom.name == "Same turn edited" &&
        SendMessageW(draft_control, BM_GETCHECK, 0, 0) == BST_CHECKED;
    SetWindowTextW(editor_fields[1].control, L"2");
    timer = SetTimer(editor, 108, 50, poll_warning); assert(timer);
    apply_editor(editor);
    KillTimer(editor, timer);
    const bool dirty_turn_blocked = kingdom.turn == 1 &&
        SendMessageW(draft_control, BM_GETCHECK, 0, 0) == BST_CHECKED;
    SendMessageW(checklist_window, WM_COMMAND, MAKEWPARAM(kChecklistCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(checklist_window, kChecklistCancel)));
    apply_editor(editor);
    wchar_t checklist_title[100]{};
    GetWindowTextW(checklist_window, checklist_title, 100);
    const bool clean_turn_synced = kingdom.turn == 2 &&
        SendMessageW(draft_control, BM_GETCHECK, 0, 0) == BST_UNCHECKED &&
        std::wstring(checklist_title).find(L"Turn 2") != std::wstring::npos;
    std::printf("Editor/checklist same-turn=%d dirty-turn=%d clean-turn=%d\n",
        same_turn_preserved, dirty_turn_blocked, clean_turn_synced);
    const bool checklist_actions_guarded = check_dirty_checklist_actions_are_blocked(owner);
    DestroyWindow(checklist_window);
    UnregisterClassW(checklist_class.lpszClassName, app_instance);
    DestroyWindow(editor);
    UnregisterClassW(editor_class.lpszClassName, app_instance);
    DestroyWindow(helper);
    const bool document_replacement_safe = check_document_replacement_safety();
    DestroyWindow(owner);
    UnregisterClassW(child_class.lpszClassName, app_instance);
    UnregisterClassW(owner_class.lpszClassName, app_instance);
    return greenbelt_entry_safe && city_stock_report_safe && checklist_actions_guarded && document_replacement_safe && blocked && protected_from_reentry && protected_from_change && stale_editor_blocked &&
        rebase_applied && path_blocked && identity_blocked && same_turn_preserved && dirty_turn_blocked && clean_turn_synced ? 0 : 1;
}
