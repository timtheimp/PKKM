#ifdef NDEBUG
#undef NDEBUG
#endif
#define NOMINMAX
#define UNICODE
#include <windows.h>
int pkkm_test_confirm_unlinked_city(HWND, const wchar_t*);
#define PKKM_TEST_UNLINKED_CONFIRMATION
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain
#include <cassert>
#include <cstdio>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif

static int unlinked_prompt_count = 0;
static int unlinked_prompt_answer = IDNO;
static bool mutate_document_during_prompt = false;
static bool open_editor_during_prompt = false;
static bool alter_draft_during_prompt = false;
static int identity_change_during_prompt = 0;
static bool unlinked_warning_text_valid = false;
int pkkm_test_confirm_unlinked_city(HWND, const wchar_t* text) {
    ++unlinked_prompt_count;
    const std::wstring message(text ? text : L"");
    unlinked_warning_text_valid = message.find(L"does not clear the city-linkage blocker") != std::wstring::npos
        && message.find(L"When automatic city upkeep applies, it will remain blocked until the city is linked") != std::wstring::npos;
    if (mutate_document_during_prompt) kingdom.name = "Changed during confirmation";
    if (identity_change_during_prompt == 1) current_path = L"another-kingdom.json";
    if (identity_change_during_prompt == 2) ++document_generation;
    if (identity_change_during_prompt == 3) ++kingdom.turn;
    if (identity_change_during_prompt == 4) kingdom.greenbelt_map.hexes[0].settlement_id = kingdom.settlements[0].id;
    if (open_editor_during_prompt)
        editor_window = CreateWindowW(L"STATIC", L"opened during confirmation", WS_OVERLAPPED, 0, 0, 10, 10,
            nullptr, nullptr, app_instance, nullptr);
    if (alter_draft_during_prompt && checklist_window && IsWindow(checklist_window)) {
        const auto step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
        if (step != checklist_step_ids.end())
            SendMessageW(checklist_controls[static_cast<std::size_t>(step - checklist_step_ids.begin())], BM_SETCHECK, BST_CHECKED, 0);
    }
    return unlinked_prompt_answer;
}
static void dispatch_manual_generate(HWND picker, HWND generate) {
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
}
static BOOL CALLBACK find_generate_button(HWND child, LPARAM result) {
    wchar_t cls[32]{}, text[128]{};
    GetClassNameW(child, cls, 32);
    GetWindowTextW(child, text, 128);
    if (std::wstring(cls) == L"Button" && std::wstring(text) == L"Generate City Stock...") {
        *reinterpret_cast<HWND*>(result) = child;
        return FALSE;
    }
    return TRUE;
}
int main(int argc, char** argv) {
#ifdef _MSC_VER
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    setvbuf(stdout, nullptr, _IONBF, 0);
    assert(argc == 2 || (argc == 3 && std::string(argv[2]) == "--missing-capture"));
    app_instance = GetModuleHandleW(nullptr);
    building_catalog = pkkm::load_building_catalog(argv[1]);
    kingdom = {};
    pkkm::Settlement city{"Native city",0,0,0,0,0,0,{{"Black Market (2H)",2}}};
    city.id = "native.city";
    kingdom.settlements = {city};
    pkkm::GreenbeltHex hex; hex.claimed = true; hex.claim_turn = 1; hex.settlement_id = city.id;
    kingdom.greenbelt_map.hexes = {hex};
    WNDCLASSW cls{}; cls.hInstance = app_instance;
    cls.lpfnWndProc = turn_actions_proc; cls.lpszClassName = L"PKKMManualGenerateRegression";
    assert(RegisterClassW(&cls));
    HWND window = CreateWindowW(cls.lpszClassName, L"Turn Actions regression", WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        80, 80, 1050, 850, nullptr, nullptr, app_instance, nullptr);
    assert(window);
    HWND button = nullptr;
    EnumChildWindows(window, find_generate_button, reinterpret_cast<LPARAM>(&button));
    std::printf("manual city stock action present=%d\n", button != nullptr);
    if (!button) { DestroyWindow(window); UnregisterClassW(cls.lpszClassName, app_instance); return 1; }
    SendMessageW(window, WM_COMMAND, MAKEWPARAM(kManualCityOpen, BN_CLICKED), reinterpret_cast<LPARAM>(button));
    assert(manual_city_picker && IsWindow(manual_city_picker));
    const HWND picker = manual_city_picker;
    HWND generate = GetDlgItem(picker, kManualCityGenerate);
    HWND choice = GetDlgItem(picker, kManualCityChoice);
    assert(generate && choice && SendMessageW(choice, CB_GETCOUNT, 0, 0) == 1);
    RECT picker_client{}, status_rect{}, generate_rect{};
    assert(GetClientRect(picker, &picker_client) && GetWindowRect(GetDlgItem(picker, kManualCityStatus), &status_rect)
        && GetWindowRect(generate, &generate_rect));
    MapWindowPoints(nullptr, picker, reinterpret_cast<POINT*>(&status_rect), 2);
    MapWindowPoints(nullptr, picker, reinterpret_cast<POINT*>(&generate_rect), 2);
    assert(status_rect.bottom <= picker_client.bottom && status_rect.bottom - status_rect.top >= 65);
    assert(generate_rect.left >= 0 && generate_rect.right <= picker_client.right && IsWindowEnabled(generate));
    SendMessageW(choice, CB_SETCURSEL, 0, 0);
    if (argc == 3) {
        pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.stability", true);
        pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.consumption", true);
        kingdom.magic_item_upkeep_source = "capture-tables";
        const auto before = pkkm::serialize_kingdom(kingdom);
        SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
        assert(pkkm::serialize_kingdom(kingdom) == before);
        assert(manager_text(picker, kManualCityStatus).find(L"Not generated:") != std::wstring::npos);
        DestroyWindow(window);
        std::puts("PASS: missing capture asset leaves manual generation unchanged");
        return 0;
    }
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    assert(manager_text(picker, kManualCityStatus).find(L"Upkeep Step 3") != std::wstring::npos);
    pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.stability", true);
    pkkm::set_turn_checklist_step(kingdom, 1, "upkeep.consumption", true);
    const auto ready = kingdom;
    auto second = city; second.id = "another.city"; second.name = "Another city";
    kingdom.settlements.insert(kingdom.settlements.begin(), second);
    SendMessageW(picker, WM_ACTIVATE, WA_ACTIVE, 0);
    assert(SendMessageW(choice, CB_GETCOUNT, 0, 0) == 2);
    assert(manual_city_picker_ids[static_cast<std::size_t>(SendMessageW(choice, CB_GETCURSEL, 0, 0))] == city.id);
    kingdom = ready;
    SendMessageW(picker, WM_ACTIVATE, WA_ACTIVE, 0);
    kingdom.settlements.push_back(city);
    SendMessageW(picker, WM_ACTIVATE, WA_ACTIVE, 0);
    wchar_t duplicate_label[256]{};
    SendMessageW(choice, CB_GETLBTEXT, 0, reinterpret_cast<LPARAM>(duplicate_label));
    assert(std::wstring(duplicate_label).find(L"duplicate ID") != std::wstring::npos);
    SendMessageW(choice, CB_SETCURSEL, 0, 0);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(kingdom.settlements[0].random_magic_item_stock.empty());
    assert(manager_text(picker, kManualCityStatus).find(L"exactly one") != std::wstring::npos);
    kingdom = ready;
    SendMessageW(picker, WM_ACTIVATE, WA_ACTIVE, 0);
    SendMessageW(choice, CB_SETCURSEL, 0, 0);
    kingdom.settlements[0].id = "stale.id";
    kingdom.greenbelt_map.hexes[0].settlement_id = "stale.id";
    auto before = pkkm::serialize_kingdom(kingdom);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == before);
    assert(manager_text(picker, kManualCityStatus).find(L"no longer") != std::wstring::npos);
    kingdom = ready;
    kingdom.greenbelt_map.hexes.clear();
    before = pkkm::serialize_kingdom(kingdom);
    unlinked_prompt_answer = IDNO; unlinked_prompt_count = 0;
    dispatch_manual_generate(picker, generate);
    assert(unlinked_prompt_count == 1);
    assert(pkkm::serialize_kingdom(kingdom) == before);
    assert(manager_text(picker, kManualCityStatus).find(L"Not generated:") != std::wstring::npos);
    kingdom = ready;
    SetWindowTextW(GetDlgItem(picker, kManualCitySeed), L"");
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(ready));
    assert(manager_text(picker, kManualCityStatus).find(L"unsigned seed") != std::wstring::npos);
    SetWindowTextW(GetDlgItem(picker, kManualCitySeed), L"18446744073709551616");
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(ready));
    assert(manager_text(picker, kManualCityStatus).find(L"Seed is too large") != std::wstring::npos);
    SetWindowTextW(GetDlgItem(picker, kManualCitySeed), L"17");
    editor_window = CreateWindowW(L"STATIC", L"open editor", WS_OVERLAPPED, 0, 0, 10, 10, nullptr, nullptr, app_instance, nullptr);
    assert(editor_window);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(ready));
    assert(manager_text(picker, kManualCityStatus).find(L"Close open") != std::wstring::npos);
    DestroyWindow(editor_window); editor_window = nullptr;
    WNDCLASSW checklist_cls{}; checklist_cls.hInstance = app_instance;
    checklist_cls.lpfnWndProc = turn_checklist_proc; checklist_cls.lpszClassName = L"PKKMManualDraftRegression";
    assert(RegisterClassW(&checklist_cls));
    checklist_window = CreateWindowW(checklist_cls.lpszClassName, L"Checklist", WS_OVERLAPPEDWINDOW,
        80, 80, 900, 700, nullptr, nullptr, app_instance, nullptr);
    assert(checklist_window);
    const auto draft_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(draft_step != checklist_step_ids.end());
    HWND draft_control = checklist_controls[static_cast<std::size_t>(draft_step - checklist_step_ids.begin())];
    SendMessageW(draft_control, BM_SETCHECK, BST_CHECKED, 0);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == pkkm::serialize_kingdom(ready));
    assert(SendMessageW(draft_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    assert(manager_text(picker, kManualCityStatus).find(L"checklist draft") != std::wstring::npos);
    DestroyWindow(checklist_window); checklist_window = nullptr;
    UnregisterClassW(checklist_cls.lpszClassName, app_instance);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 1);
    assert(!kingdom.settlements[0].random_magic_item_stock.empty());
    for (const auto& stock : kingdom.settlements[0].random_magic_item_stock) {
        assert(stock.audit && stock.audit->seed == 17);
    }
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.magic_items");
    assert(manager_text(picker, kManualCityStatus).find(L"Processed:") != std::wstring::npos);
    const auto after = pkkm::serialize_kingdom(kingdom);
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(pkkm::serialize_kingdom(kingdom) == after);
    assert(manager_text(picker, kManualCityStatus).find(L"Already processed") != std::wstring::npos);
    kingdom = ready;
    kingdom.magic_item_upkeep_source = "capture-tables";
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 1);
    assert(!kingdom.settlements[0].random_magic_item_stock.empty());
    for (const auto& stock : kingdom.settlements[0].random_magic_item_stock)
        assert(stock.audit && stock.audit->source_profile == "d20pfsrd-magic-item-tables-v1");
    kingdom = ready;
    kingdom.auto_generate_city_magic_items = true;
    kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    const auto unlinked_before = pkkm::serialize_kingdom(kingdom);
    dirty = false;
    unlinked_prompt_count = 0; unlinked_prompt_answer = IDNO; mutate_document_during_prompt = false;
    dispatch_manual_generate(picker, generate);
    assert(unlinked_prompt_count == 1 && unlinked_warning_text_valid && pkkm::serialize_kingdom(kingdom) == unlinked_before);
    assert(!dirty);
    assert(manager_text(picker, kManualCityStatus).find(L"Not generated:") != std::wstring::npos);
    unlinked_prompt_answer = IDYES; mutate_document_during_prompt = true;
    dispatch_manual_generate(picker, generate);
    assert(kingdom.name == "Changed during confirmation" && kingdom.settlements[0].random_magic_item_stock.empty());
    assert(manager_text(picker, kManualCityStatus).find(L"changed while confirmation") != std::wstring::npos);
    mutate_document_during_prompt = false;
    for (int change = 1; change <= 4; ++change) {
        kingdom = ready; kingdom.auto_generate_city_magic_items = true;
        kingdom.greenbelt_map.hexes[0].settlement_id.clear();
        current_path.clear();
        identity_change_during_prompt = change;
        dirty = false;
        dispatch_manual_generate(picker, generate);
        assert(kingdom.settlements[0].random_magic_item_stock.empty());
        assert(!dirty);
        assert(manager_text(picker, kManualCityStatus).find(L"changed while confirmation") != std::wstring::npos);
    }
    identity_change_during_prompt = 0;
    current_path.clear();
    kingdom = ready; kingdom.auto_generate_city_magic_items = true; kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    mutate_document_during_prompt = false; open_editor_during_prompt = true; unlinked_prompt_answer = IDYES;
    const auto before_editor_reentry = pkkm::serialize_kingdom(kingdom);
    dispatch_manual_generate(picker, generate);
    assert(editor_window && pkkm::serialize_kingdom(kingdom) == before_editor_reentry);
    assert(manager_text(picker, kManualCityStatus).find(L"editor opened during confirmation") != std::wstring::npos);
    DestroyWindow(editor_window); editor_window = nullptr; open_editor_during_prompt = false;
    WNDCLASSW reentry_checklist_cls{}; reentry_checklist_cls.hInstance = app_instance;
    reentry_checklist_cls.lpfnWndProc = turn_checklist_proc; reentry_checklist_cls.lpszClassName = L"PKKMManualDraftReentryRegression";
    assert(RegisterClassW(&reentry_checklist_cls));
    checklist_window = CreateWindowW(reentry_checklist_cls.lpszClassName, L"Checklist during confirmation", WS_OVERLAPPEDWINDOW,
        80, 80, 900, 700, nullptr, nullptr, app_instance, nullptr);
    assert(checklist_window);
    const auto reentry_draft_step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "edicts.city");
    assert(reentry_draft_step != checklist_step_ids.end());
    const HWND reentry_draft_control = checklist_controls[static_cast<std::size_t>(reentry_draft_step - checklist_step_ids.begin())];
    assert(SendMessageW(reentry_draft_control, BM_GETCHECK, 0, 0) == BST_UNCHECKED);
    kingdom = ready; kingdom.auto_generate_city_magic_items = true; kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    alter_draft_during_prompt = true;
    const auto before_draft_reentry = pkkm::serialize_kingdom(kingdom);
    dispatch_manual_generate(picker, generate);
    assert(SendMessageW(reentry_draft_control, BM_GETCHECK, 0, 0) == BST_CHECKED);
    assert(pkkm::serialize_kingdom(kingdom) == before_draft_reentry);
    assert(manager_text(picker, kManualCityStatus).find(L"checklist draft changed while confirmation") != std::wstring::npos);
    alter_draft_during_prompt = false;
    DestroyWindow(checklist_window); checklist_window = nullptr;
    UnregisterClassW(reentry_checklist_cls.lpszClassName, app_instance);
    kingdom = ready; kingdom.auto_generate_city_magic_items = true; kingdom.greenbelt_map.hexes[0].settlement_id.clear();
    unlinked_prompt_answer = IDYES;
    dirty = false;
    dispatch_manual_generate(picker, generate);
    assert(kingdom.settlements[0].magic_item_upkeep_turn == 1 && !kingdom.settlements[0].random_magic_item_stock.empty());
    assert(dirty);
    assert(pkkm::turn_checklist_status(kingdom, 1).next_step_id == "upkeep.magic_items");
    const auto unlinked_status = pkkm::query_city_magic_item_upkeep(kingdom);
    assert(unlinked_status.cities[0].classification == pkkm::CityUpkeepClassification::Unlinked
        && unlinked_status.cities[0].blocks_progress);
    assert(manager_text(picker, kManualCityStatus).find(L"If automatic upkeep applies, it remains blocked") != std::wstring::npos);
    kingdom = ready;
    const int prompts_before_linked = unlinked_prompt_count;
    SendMessageW(picker, WM_COMMAND, MAKEWPARAM(kManualCityGenerate, BN_CLICKED), reinterpret_cast<LPARAM>(generate));
    assert(unlinked_prompt_count == prompts_before_linked);
    DestroyWindow(window);
    assert(!IsWindow(picker) && manual_city_picker == nullptr);
    UnregisterClassW(cls.lpszClassName, app_instance);
    std::puts("PASS: manual city action, wrong step, generation, retry");
    return 0;
}
