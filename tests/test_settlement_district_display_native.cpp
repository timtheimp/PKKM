#ifdef NDEBUG
#undef NDEBUG
#endif
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain
#include <cassert>
#include <cstdio>

static std::vector<std::wstring> warning_messages;
static BOOL CALLBACK dismiss_owned_warning(HWND dialog, LPARAM owner) {
    wchar_t name[32]{}; GetClassNameW(dialog, name, 32);
    if (std::wstring(name) == L"#32770" && GetWindow(dialog, GW_OWNER) == reinterpret_cast<HWND>(owner)) {
        wchar_t title[128]{}, text[512]{};
        GetWindowTextW(dialog, title, 128);
        GetWindowTextW(GetDlgItem(dialog, 0xffff), text, 512);
        warning_messages.push_back(std::wstring(title) + L": " + text);
        PostMessageW(dialog, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
static void CALLBACK dismiss_warning_timer(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), dismiss_owned_warning, reinterpret_cast<LPARAM>(owner));
}

static int reversal_reentry = 0;
static HWND reversal_settlement_owner = nullptr;
static BOOL CALLBACK confirm_owned_dialog(HWND dialog, LPARAM owner) {
    wchar_t name[32]{}; GetClassNameW(dialog, name, 32);
    if (std::wstring(name) == L"#32770" && GetWindow(dialog, GW_OWNER) == reinterpret_cast<HWND>(owner)) {
        HWND yes = GetDlgItem(dialog, IDYES);
        if (yes) {
            if (reversal_reentry == -1) {
                reversal_reentry = 0;
                PostMessageW(GetDlgItem(dialog, IDNO), BM_CLICK, 0, 0);
                return TRUE;
            }
            if (reversal_reentry == 1) kingdom.name = "Changed during reversal confirmation";
            if (reversal_reentry == 2) settlement_draft[0].population = 44;
            if (reversal_reentry == 3) SetWindowTextW(GetDlgItem(reversal_settlement_owner, kSettlementPopulation), L"45");
            if (reversal_reentry == 4) SendMessageW(GetDlgItem(reinterpret_cast<HWND>(owner), kConstructionHistory), LB_SETCURSEL, -1, 0);
            if (reversal_reentry == 5) ++document_generation;
            if (reversal_reentry == 6) current_path = L"changed-during-confirmation.json";
            if (reversal_reentry == 7) settlement_window = nullptr;
            reversal_reentry = 0;
            PostMessageW(yes, BM_CLICK, 0, 0);
        }
        else PostMessageW(dialog, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
static void CALLBACK confirm_dialog_timer(HWND owner, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), confirm_owned_dialog, reinterpret_cast<LPARAM>(owner));
}

static BOOL CALLBACK find_district_value(HWND child, LPARAM result) {
    wchar_t name[32]{}, text[128]{};
    GetClassNameW(child, name, 32);
    GetWindowTextW(child, text, 128);
    if (std::wstring(name) == L"Static" && std::wstring(text).find(L"Effective districts:") == 0) {
        *reinterpret_cast<HWND*>(result) = child;
        return FALSE;
    }
    return TRUE;
}
int main() {
    app_instance = GetModuleHandleW(nullptr);
    settlement_draft.clear();
    pkkm::Settlement city; city.name = "District fixture"; city.id = "district.fixture";
    city.map = {6, 6, {}, {}, "pdf.city_layout"};
    settlement_draft.push_back(city);
    WNDCLASSW cls{}; cls.hInstance = app_instance; cls.lpfnWndProc = settlement_manager_proc;
    cls.lpszClassName = L"PKKMDistrictDisplayRegression";
    assert(RegisterClassW(&cls));
    HWND window = CreateWindowW(cls.lpszClassName, L"Districts", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    settlement_window = window;
    HWND display = nullptr;
    EnumChildWindows(window, find_district_value, reinterpret_cast<LPARAM>(&display));
    std::printf("effective district display present=%d\n", display != nullptr);
    if (!display) { DestroyWindow(window); return 1; }
    wchar_t text[128]{};
    GetWindowTextW(display, text, 128); assert(std::wstring(text) == L"Effective districts: 1");
    assert(manager_text(window, kSettlementDistricts) == L"0" && settlement_draft[0].districts == 0);
    SetWindowTextW(GetDlgItem(window, kSettlementDistricts), L"5");
    GetWindowTextW(display, text, 128); assert(std::wstring(text) == L"Effective districts: 5");
    assert(settlement_draft[0].districts == 0);
    SetWindowTextW(GetDlgItem(window, kSettlementDistricts), L"-1");
    GetWindowTextW(display, text, 128); assert(std::wstring(text) == L"Effective districts: invalid override");
    SetWindowTextW(GetDlgItem(window, kSettlementDistricts), L"0");
    settlement_draft[0].map = {15, 15, {}, {}, "workbook.multi_district"};
    refresh_settlement_form(window);
    GetWindowTextW(display, text, 128); assert(std::wstring(text) == L"Effective districts: 4");
    assert(manager_text(window, kSettlementDistricts) == L"0" && settlement_draft[0].districts == 0);
    // A stale map callback must not redirect an edit to a different settlement.
    pkkm::Settlement first; first.name = "First"; first.id = "map.first";
    pkkm::Settlement second; second.name = "Second"; second.id = "map.second";
    kingdom = {}; kingdom.settlements = {first, second}; settlement_draft = kingdom.settlements;
    settlement_active_index = 0; refresh_settlement_form(window);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kEditMap, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kEditMap)));
    HWND map = FindWindowW(L"PKKMMapEditor", L"Settlement Map Editor");
    assert(map && !IsWindowEnabled(window));
    std::swap(settlement_draft[0], settlement_draft[1]); // Simulate a concurrent draft replacement.
    SendMessageW(map, WM_COMMAND, MAKEWPARAM(7309, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(map, 7309)));
    std::fprintf(stderr, "stale map callback: editor remains open=%d, second map rows=%d\n",
        IsWindow(map), settlement_draft[0].map.rows);
    assert(IsWindow(map) && settlement_draft[0].id == "map.second" && settlement_draft[0].map.rows == 0);
    std::swap(settlement_draft[0], settlement_draft[1]);
    SendMessageW(map, WM_COMMAND, MAKEWPARAM(7309, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(map, 7309)));
    assert(!IsWindow(map) && settlement_draft[0].id == "map.first" && settlement_draft[0].map.rows == 8);
    assert(kingdom.settlements[0].map.rows == 0); // Map Apply only stages the draft.
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kEditMap, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kEditMap)));
    map = FindWindowW(L"PKKMMapEditor", L"Settlement Map Editor"); assert(map);
    kingdom.unrest = 1; // Simulate a concurrent change to the live document.
    SendMessageW(map, WM_COMMAND, MAKEWPARAM(7309, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(map, 7309)));
    assert(IsWindow(map) && kingdom.unrest == 1 && settlement_draft[0].map.rows == 8);
    wchar_t status[256]{}; GetWindowTextW(GetDlgItem(map, 7311), status, 256);
    assert(std::wstring(status).find(L"Map rejected") != std::wstring::npos);
    SendMessageW(map, WM_CLOSE, 0, 0);
    kingdom.unrest = 0;
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kEditMap, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kEditMap)));
    map = FindWindowW(L"PKKMMapEditor", L"Settlement Map Editor"); assert(map);
    settlement_draft[0].population = 9; // Simulated selected-city draft edit.
    SendMessageW(map, WM_COMMAND, MAKEWPARAM(7309, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(map, 7309)));
    assert(IsWindow(map) && settlement_draft[0].population == 9 && settlement_draft[0].map.rows == 8);
    settlement_draft[0].population = 0;
    settlement_draft[1].name = "Other draft remains"; // Unrelated draft stays intact.
    SendMessageW(map, WM_COMMAND, MAKEWPARAM(7309, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(map, 7309)));
    assert(!IsWindow(map) && settlement_draft[1].name == "Other draft remains");
    DestroyWindow(window);
    kingdom = {}; kingdom.settlements = {first}; settlement_draft = kingdom.settlements;
    window = CreateWindowW(cls.lpszClassName, L"Conflict", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window); settlement_window = window;
    SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"19");
    kingdom.settlements[0].population = 12; // Simulate independently applied live change.
    UINT_PTR timer = SetTimer(window, 1741, 25, dismiss_warning_timer); assert(timer);
    std::fprintf(stderr, "conflict: dispatch Apply\n");
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kApplySettlements, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kApplySettlements)));
    std::fprintf(stderr, "conflict: Apply returned\n");
    KillTimer(window, timer);
    std::fprintf(stderr, "stale settlement Apply: live=%d draft input=%ls\n",
        kingdom.settlements[0].population, manager_text(window, kSettlementPopulation).c_str());
    assert(kingdom.settlements[0].population == 12 && manager_text(window, kSettlementPopulation) == L"19");
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kCancelSettlements, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kCancelSettlements)));
    assert(manager_text(window, kSettlementPopulation) == L"12");
    SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"20");
    kingdom.treasury_bp = 5; // An unrelated live change is retained and does not block Apply.
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kApplySettlements, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kApplySettlements)));
    assert(kingdom.settlements[0].population == 20 && kingdom.treasury_bp == 5);
    assert(settlement_apply_baseline_matches());
    kingdom.settlements[0].random_magic_item_stock.push_back({});
    assert(!settlement_apply_baseline_matches()); // Stock-only changes must not be overwritten.
    kingdom.settlements[0].random_magic_item_stock.pop_back();
    assert(settlement_apply_baseline_matches());
    ++kingdom.turn;
    assert(!settlement_apply_baseline_matches());
    --kingdom.turn;
    DestroyWindow(window);
    WNDCLASSW construction_cls{}; construction_cls.hInstance = app_instance;
    construction_cls.lpfnWndProc = construction_proc; construction_cls.lpszClassName = L"PKKMConstruction";
    assert(RegisterClassW(&construction_cls));
    pkkm::BuildingCatalogEntry library; library.source_row = 1; library.kind = pkkm::CatalogRowKind::Improvement;
    library.name = "Library"; library.cost = 7; library.lots = 1;
    settlement_catalog = {library}; kingdom = {}; kingdom.name = "Construction fixture";
    kingdom.turn = 2; kingdom.treasury_bp = 100; kingdom.rule_inputs.kingdom_size = 26;
    first.map = {2, 8, {}}; kingdom.settlements = {first}; settlement_draft = kingdom.settlements;
    window = CreateWindowW(cls.lpszClassName, L"Construction owner", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr);
    assert(window); settlement_window = window;
    timer = SetTimer(window, 1743, 25, dismiss_warning_timer); assert(timer);
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kConstruction, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kConstruction)));
    KillTimer(window, timer);
    std::fprintf(stderr, "construction opened=%d\n", construction_window != nullptr);
    HWND construction = construction_window; assert(construction && !IsWindowEnabled(window));
    SetWindowTextW(GetDlgItem(construction, kConstructionTarget), L"Library");
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionAddLine, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionAddLine)));
    assert(construction_lines.size() == 1);
    std::fprintf(stderr, "construction line added\n");
    // Simulate a sibling callback changing an open editor after construction
    // was opened. Finalize must not replace either its staged model or text.
    settlement_draft[0].population = 19;
    const auto live_before_draft_conflict = pkkm::serialize_kingdom(kingdom);
    const auto draft_before_conflict = settlement_draft;
    warning_messages.clear();
    timer = SetTimer(construction, 1745, 25, dismiss_warning_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionFinalize, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionFinalize)));
    KillTimer(construction, timer);
    assert(warning_messages.size() == 1 && warning_messages[0].find(L"apply or cancel") != std::wstring::npos);
    assert(pkkm::serialize_kingdom(kingdom) == live_before_draft_conflict);
    assert(settlement_draft.size() == draft_before_conflict.size());
    assert(settlement_state_matches(settlement_draft[0], draft_before_conflict[0]));
    assert(construction_lines.size() == 1);

    settlement_draft = kingdom.settlements;
    SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"21");
    const auto live_before_text_conflict = pkkm::serialize_kingdom(kingdom);
    warning_messages.clear();
    timer = SetTimer(construction, 1746, 25, dismiss_warning_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionFinalize, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionFinalize)));
    KillTimer(construction, timer);
    assert(warning_messages.size() == 1 && warning_messages[0].find(L"apply or cancel") != std::wstring::npos);
    assert(pkkm::serialize_kingdom(kingdom) == live_before_text_conflict);
    assert(manager_text(window, kSettlementPopulation) == L"21");
    assert(construction_lines.size() == 1);
    SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"0");

    // A stale owner must not authorize a transaction or reset the draft.
    settlement_window = nullptr;
    warning_messages.clear();
    timer = SetTimer(construction, 1747, 25, dismiss_warning_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionFinalize, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionFinalize)));
    KillTimer(construction, timer);
    assert(warning_messages.size() == 1 && warning_messages[0].find(L"context changed") != std::wstring::npos);
    assert(pkkm::serialize_kingdom(kingdom) == live_before_text_conflict);
    assert(construction_lines.size() == 1);
    settlement_window = window;

    // A same-document, same-turn change outside settlements stays intact.
    kingdom.name = "Concurrent kingdom rename";
    timer = SetTimer(construction, 1744, 25, dismiss_warning_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionFinalize, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionFinalize)));
    KillTimer(construction, timer);
    assert(kingdom.construction_transactions.size() == 1 && kingdom.construction_transactions[0].successful);
    assert(kingdom.treasury_bp == 93 && settlement_apply_baseline_matches());
    assert(kingdom.name == "Concurrent kingdom rename");
    std::fprintf(stderr, "construction finalized\n");
    SendMessageW(GetDlgItem(construction, kConstructionHistory), LB_SETCURSEL, 0, 0);
    // A sibling draft edit must survive a requested reversal, including when
    // the confirmation is accepted by the user.
    settlement_draft[0].population = 33;
    const auto before_dirty_reverse = pkkm::serialize_kingdom(kingdom);
    const auto dirty_reverse_draft = settlement_draft[0];
    timer = SetTimer(construction, 1748, 25, confirm_dialog_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionReverse, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionReverse)));
    KillTimer(construction, timer);
    assert(pkkm::serialize_kingdom(kingdom) == before_dirty_reverse);
    assert(settlement_state_matches(settlement_draft[0], dirty_reverse_draft));
    settlement_draft = kingdom.settlements;

    reversal_reentry = -1;
    timer = SetTimer(construction, 1749, 25, confirm_dialog_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionReverse, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionReverse)));
    KillTimer(construction, timer);
    assert(reversal_reentry == 0 && pkkm::serialize_kingdom(kingdom) == before_dirty_reverse);

    // Revalidate live state, draft, form text and row selection after the
    // confirmation's nested message loop before reversing anything.
    reversal_settlement_owner = window;
    const auto original_path = current_path;
    const auto original_generation = document_generation;
    for (int mode = 1; mode <= 7; ++mode) {
        const auto before_reentry = pkkm::serialize_kingdom(kingdom);
        const auto before_reentry_draft = settlement_draft[0];
        reversal_reentry = mode;
        timer = SetTimer(construction, 1750 + mode, 25, confirm_dialog_timer); assert(timer);
        SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionReverse, BN_CLICKED),
            reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionReverse)));
        KillTimer(construction, timer);
        assert(reversal_reentry == 0);
        assert(kingdom.construction_transactions.size() == 1 && kingdom.treasury_bp == 93);
        if (mode == 1) { assert(kingdom.name == "Changed during reversal confirmation"); kingdom.name = "Concurrent kingdom rename"; }
        if (mode == 2) { assert(settlement_draft[0].population == 44); settlement_draft = kingdom.settlements; }
        if (mode == 3) { assert(manager_text(window, kSettlementPopulation) == L"45"); SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"0"); }
        if (mode == 4) SendMessageW(GetDlgItem(construction, kConstructionHistory), LB_SETCURSEL, 0, 0);
        if (mode == 5) { assert(document_generation == original_generation + 1); document_generation = original_generation; }
        if (mode == 6) { assert(current_path != original_path); current_path = original_path; }
        if (mode == 7) { assert(settlement_window == nullptr); settlement_window = window; }
        assert(pkkm::serialize_kingdom(kingdom) == before_reentry);
        assert(settlement_state_matches(settlement_draft[0], before_reentry_draft));
    }

    timer = SetTimer(construction, 1742, 25, confirm_dialog_timer); assert(timer);
    SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionReverse, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionReverse)));
    KillTimer(construction, timer);
    assert(kingdom.construction_transactions.size() == 2 && kingdom.construction_transactions[1].reversal);
    std::fprintf(stderr, "reverse treasury=%d inventory=%zu first count=%d placements=%zu\n", kingdom.treasury_bp,
        kingdom.settlements[0].building_inventory.size(), kingdom.settlements[0].building_inventory.empty() ? -1 : kingdom.settlements[0].building_inventory[0].count,
        kingdom.settlements[0].map.placements.size());
    assert(kingdom.treasury_bp == 100 && kingdom.settlements[0].map.placements.empty());
    assert(kingdom.settlements[0].building_inventory.size() == 1 &&
        kingdom.settlements[0].building_inventory[0].name == "Library" &&
        kingdom.settlements[0].building_inventory[0].count == 0);
    assert(settlement_apply_baseline_matches());
    const auto after_reverse = pkkm::serialize_kingdom(kingdom);
    for (int selected_row : {-1, 0, 1}) {
        SendMessageW(GetDlgItem(construction, kConstructionHistory), LB_SETCURSEL, selected_row, 0);
        timer = SetTimer(construction, 1760 + selected_row, 25, confirm_dialog_timer); assert(timer);
        SendMessageW(construction, WM_COMMAND, MAKEWPARAM(kConstructionReverse, BN_CLICKED),
            reinterpret_cast<LPARAM>(GetDlgItem(construction, kConstructionReverse)));
        KillTimer(construction, timer);
        assert(pkkm::serialize_kingdom(kingdom) == after_reverse);
        assert(settlement_apply_baseline_matches() && settlement_draft_matches_live());
    }
    SendMessageW(construction, WM_CLOSE, 0, 0);
    assert(IsWindowEnabled(window));
    SetWindowTextW(GetDlgItem(window, kSettlementPopulation), L"42");
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kApplySettlements, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(window, kApplySettlements)));
    assert(kingdom.settlements[0].population == 42 && kingdom.construction_transactions.size() == 2);
    DestroyWindow(window); UnregisterClassW(construction_cls.lpszClassName, app_instance);
    UnregisterClassW(cls.lpszClassName, app_instance);
    std::puts("PASS: effective districts, edits, invalid override, map refresh");
}
