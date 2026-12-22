#ifdef NDEBUG
#undef NDEBUG
#endif
#define wWinMain pkkm_application_wWinMain
#include "../src/windows_app.cpp"
#undef wWinMain
#include "pkkm/wondrous_eyes_reference.hpp"
#include "pkkm/wondrous_type_reference.hpp"
#include "pkkm/wondrous_belt_reference.hpp"
#include "pkkm/wondrous_body_reference.hpp"
#include "pkkm/wondrous_chest_reference.hpp"
#include "pkkm/wondrous_head_reference.hpp"
#include "pkkm/wondrous_feet_reference.hpp"
#include "pkkm/wondrous_neck_reference.hpp"
#include "pkkm/wondrous_shoulders_reference.hpp"
#include "pkkm/wondrous_hand_reference.hpp"
#include "pkkm/wondrous_wrists_reference.hpp"
#include "pkkm/wondrous_slotless_reference.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <nlohmann/json.hpp>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif

static HWND alternate_settlement_owner_for_type_test = nullptr;
static std::wstring legacy_guard_message_box_text;
static constexpr int kBeltTierTestId = 6780;
static constexpr int kBeltRollTestId = 6781;
static constexpr int kBeltPreviewTestId = 6782;
static constexpr int kBeltStatusTestId = 6783;
static constexpr int kBodyTierTestId = 6790;
static constexpr int kBodyRollTestId = 6791;
static constexpr int kBodyPreviewTestId = 6792;
static constexpr int kBodyStatusTestId = 6793;
static constexpr int kChestTierTestId = 6800;
static constexpr int kChestRollTestId = 6801;
static constexpr int kChestPreviewTestId = 6802;
static constexpr int kChestStatusTestId = 6803;
static constexpr int kHeadTierTestId = 6804;
static constexpr int kHeadRollTestId = 6805;
static constexpr int kHeadPreviewTestId = 6806;
static constexpr int kHeadStatusTestId = 6807;
static constexpr int kFeetTierTestId = 6808;
static constexpr int kFeetRollTestId = 6809;
static constexpr int kFeetPreviewTestId = 6810;
static constexpr int kFeetStatusTestId = 6811;
static constexpr int kNeckTierTestId = 6812;
static constexpr int kNeckRollTestId = 6813;
static constexpr int kNeckPreviewTestId = 6814;
static constexpr int kNeckStatusTestId = 6815;
static constexpr int kShouldersTierTestId = 6816;
static constexpr int kShouldersRollTestId = 6817;
static constexpr int kShouldersPreviewTestId = 6818;
static constexpr int kShouldersStatusTestId = 6819;
static constexpr int kHandTierTestId = 6820;
static constexpr int kHandRollTestId = 6821;
static constexpr int kHandPreviewTestId = 6822;
static constexpr int kHandStatusTestId = 6823;
static constexpr int kWristsTierTestId = 6824;
static constexpr int kWristsRollTestId = 6825;
static constexpr int kWristsPreviewTestId = 6826;
static constexpr int kWristsStatusTestId = 6827;
static constexpr int kSlotlessTierTestId = 6828;
static constexpr int kSlotlessRollTestId = 6829;
static constexpr int kSlotlessPreviewTestId = 6830;
static constexpr int kSlotlessStatusTestId = 6831;
static constexpr int kArmorChoiceControlTestId = 6840;
static constexpr int kArmorRollControlTestId = 6841;
static constexpr int kArmorPreviewControlTestId = 6842;
static constexpr int kArmorStatusControlTestId = 6843;

static BOOL CALLBACK find_stage(HWND child, LPARAM result) {
    wchar_t name[32]{}, text[128]{};
    GetClassNameW(child, name, 32); GetWindowTextW(child, text, 128);
    if (std::wstring(name) == L"Button" && std::wstring(text) == L"Stage Resolution") {
        *reinterpret_cast<HWND*>(result) = child; return FALSE;
    }
    return TRUE;
}

static BOOL CALLBACK capture_message_box_text(HWND child, LPARAM) {
    wchar_t class_name[32]{}, text[512]{};
    GetClassNameW(child, class_name, static_cast<int>(std::size(class_name)));
    if (std::wstring(class_name) == L"Static") {
        GetWindowTextW(child, text, static_cast<int>(std::size(text)));
        if (text[0]) legacy_guard_message_box_text = text;
    }
    return TRUE;
}

static LRESULT CALLBACK close_legacy_guard_message_box(int code, WPARAM wparam, LPARAM lparam) {
    if (code == HCBT_ACTIVATE) {
        const HWND dialog = reinterpret_cast<HWND>(wparam);
        wchar_t title[128]{};
        GetWindowTextW(dialog, title, static_cast<int>(std::size(title)));
        if (std::wstring(title) == L"Settlement editor") {
            legacy_guard_message_box_text.clear();
            EnumChildWindows(dialog, capture_message_box_text, 0);
            PostMessageW(dialog, WM_CLOSE, 0, 0);
        }
    }
    return CallNextHookEx(nullptr, code, wparam, lparam);
}

static void dispatch_type_preview(HWND dialog, int roll) {
    const HWND edit = GetDlgItem(dialog, 6770);
    const HWND button = GetDlgItem(dialog, 6771);
    assert(edit && button);
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(6770, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(6771, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static void assert_type_status_matches(HWND dialog, const pkkm::WondrousTypeReference& expected) {
    const auto text = manager_text(dialog, 6772);
    for (const char* field : {expected.range, expected.item, expected.fragment,
            expected.fragment_status, expected.source_url, expected.table_heading})
        assert(text.find(widen(field)) != std::wstring::npos);
    assert(text.find(L"Table index: " + std::to_wstring(expected.table_index)) != std::wstring::npos);
    assert(text.find(L"not a stock route") != std::wstring::npos);
    assert(text.find(L"No stock or audit changed") != std::wstring::npos);
    if (std::string(expected.fragment_status) == "broken_fragment")
        assert(text.find(L"unresolved") != std::wstring::npos);
    else {
        assert(text.find(L"identifier appeared") != std::wstring::npos);
        assert(text.find(L"destination is unverified") != std::wstring::npos);
    }
}

static void assert_type_preview_rejected(HWND dialog, const wchar_t* value) {
    const HWND edit = GetDlgItem(dialog, 6770);
    const HWND button = GetDlgItem(dialog, 6771);
    assert(edit && button);
    SetWindowTextW(edit, value);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(6770, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(6771, BN_CLICKED), reinterpret_cast<LPARAM>(button));
    assert(manager_text(dialog, 6772).find(L"Preview unavailable") != std::wstring::npos);
}

static void assert_live_and_draft_unchanged(const std::string& live_before,
        const std::string& draft_before) {
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    auto draft_kingdom = kingdom;
    draft_kingdom.settlements = settlement_draft;
    assert(pkkm::serialize_kingdom(draft_kingdom) == draft_before);
}

static void synchronize_type_guard_context(const pkkm::Settlement& city) {
    kingdom.settlements[0] = city;
    settlement_draft[0] = city;
    settlement_active_index = 0;
    manual_stock_settlement_index = 0;
    manual_stock_stock_index = 0;
    manual_stock_snapshot = city;
    manual_stock_target_snapshot = city.random_magic_item_stock.at(0);
    manual_stock_settlement_id = city.id;
    manual_stock_spell_profile = kingdom.spell_item_source_profile;
    manual_stock_document_generation = document_generation;
    manual_stock_document_path = current_path;
    manual_stock_document_snapshot = pkkm::serialize_kingdom(kingdom);
    manual_stock_preview_context_ready = true;
    capture_settlement_apply_baseline();
    refresh_magic_stock_list(settlement_window);
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
}

static void dispatch_belt_preview(HWND dialog, int tier_index, int roll) {
    const HWND tier = GetDlgItem(dialog, kBeltTierTestId);
    const HWND edit = GetDlgItem(dialog, kBeltRollTestId);
    const HWND button = GetDlgItem(dialog, kBeltPreviewTestId);
    assert(tier && edit && button);
    SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static void assert_belt_status_matches(HWND dialog, const nlohmann::json& expected) {
    const auto text = manager_text(dialog, kBeltStatusTestId);
    const auto expect = [&](const std::string& value) {
        assert(text.find(widen(value)) != std::wstring::npos);
    };
    expect(expected.at("variant").get<std::string>());
    expect(expected.at("status").get<std::string>());
    expect(expected.at("caption").get<std::string>());
    expect(expected.at("anchor").get<std::string>());
    expect(expected.at("source_url").get<std::string>());
    expect(expected.at("source_response_sha256").get<std::string>());
    expect(expected.at("inventory_sha256").get<std::string>());
    expect(expected.at("cell_matrix_sha256").get<std::string>());
    assert(text.find(std::to_wstring(expected.at("table_index").get<int>())) != std::wstring::npos);
    assert(text.find(L"roll " + std::to_wstring(expected.at("roll").get<int>())) != std::wstring::npos);
    const auto& cells = expected.at("row").at("cells");
    assert(cells.size() == 3);
    for (const auto& cell : cells) expect(cell.at("text").get<std::string>());
    const auto& links = cells.at(1).at("links");
    assert(links.is_array() && !links.empty());
    for (const auto& link : links) {
        expect(link.at("url").get<std::string>());
        const auto link_status = link.at("status").get<std::string>();
        expect(link_status);
        if (link_status == "unverified_target")
            assert(text.find(L"destination not verified") != std::wstring::npos);
    }
    assert(text.find(L"GM manual") != std::wstring::npos);
    assert(text.find(L"not stock routing") != std::wstring::npos);
    assert(text.find(L"No stock or audit changed") != std::wstring::npos);
}

static void dispatch_body_preview(HWND dialog, int tier_index, int roll) {
    const HWND tier = GetDlgItem(dialog, kBodyTierTestId);
    const HWND edit = GetDlgItem(dialog, kBodyRollTestId);
    const HWND button = GetDlgItem(dialog, kBodyPreviewTestId);
    assert(tier && edit && button);
    SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static void assert_body_status_matches(HWND dialog, const nlohmann::json& expected) {
    const auto text = manager_text(dialog, kBodyStatusTestId);
    const auto expect = [&](const std::string& value) {
        assert(text.find(widen(value)) != std::wstring::npos);
    };
    for (const char* field : {"tier", "status", "caption", "anchor", "source_url",
            "source_response_sha256", "inventory_sha256", "cell_matrix_sha256"})
        expect(expected.at(field).get<std::string>());
    assert(text.find(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>()))
        != std::wstring::npos);
    assert(text.find(L"roll " + std::to_wstring(expected.at("roll").get<int>())) != std::wstring::npos);
    const auto& cells = expected.at("row").at("cells");
    assert(cells.is_array() && cells.size() == 3);
    for (const auto& cell : cells) expect(cell.at("text").get<std::string>());
    const auto& links = cells.at(1).value("links", nlohmann::json::array());
    for (const auto& link : links) {
        expect(link.value("url", link.value("href", std::string{})));
        const auto status = link.value("status", std::string("unknown"));
        expect(status);
        if (status == "unverified_target")
            assert(text.find(L"destination not verified") != std::wstring::npos);
    }
    assert(text.find(L"not stock routing") != std::wstring::npos);
    assert(text.find(L"No stock or audit changed") != std::wstring::npos);
}

template<class Mutate, class Restore>
static void assert_body_timer_invalidates(HWND dialog, Mutate mutate, Restore restore) {
    dispatch_body_preview(dialog, 0, 1);
    mutate();
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, kBodyStatusTestId).find(L"Preview invalidated") != std::wstring::npos);
    restore();
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);
}

static void test_wondrous_body_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND tier = GetDlgItem(dialog, kBodyTierTestId);
    const HWND roll_edit = GetDlgItem(dialog, kBodyRollTestId);
    const HWND preview_button = GetDlgItem(dialog, kBodyPreviewTestId);
    const HWND status = GetDlgItem(dialog, kBodyStatusTestId);
    if (!tier || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Body preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    wchar_t combo_text[80]{};
    int maximum_tier_width = 0;
    const HDC tier_dc = GetDC(tier);
    assert(tier_dc);
    const auto tier_font = reinterpret_cast<HFONT>(SendMessageW(tier, WM_GETFONT, 0, 0));
    const auto old_tier_font = tier_font ? SelectObject(tier_dc, tier_font) : nullptr;
    for (int index = 0; index < 6; ++index) {
        assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(combo_text)) >= 0);
        assert(std::wstring(combo_text) == labels[index]);
        SIZE extent{};
        assert(GetTextExtentPoint32W(tier_dc, labels[index], static_cast<int>(std::wcslen(labels[index])), &extent));
        maximum_tier_width = std::max(maximum_tier_width, static_cast<int>(extent.cx));
    }
    if (old_tier_font) SelectObject(tier_dc, old_tier_font);
    ReleaseDC(tier, tier_dc);
    RECT tier_rect{}, button_rect{};
    assert(GetWindowRect(tier, &tier_rect) && GetWindowRect(preview_button, &button_rect));
    assert(tier_rect.right - tier_rect.left >= maximum_tier_width + 32);
    const HDC button_dc = GetDC(preview_button);
    assert(button_dc);
    const auto button_font = reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0));
    const auto old_button_font = button_font ? SelectObject(button_dc, button_font) : nullptr;
    SIZE button_text{};
    const wchar_t* button_label = L"Preview Body table";
    assert(GetTextExtentPoint32W(button_dc, button_label, static_cast<int>(std::wcslen(button_label)), &button_text));
    if (old_button_font) SelectObject(button_dc, old_button_font);
    ReleaseDC(preview_button, button_dc);
    std::fprintf(stderr, "Wondrous Body button required=%ld available=%ld\n",
        button_text.cx + 16, button_rect.right - button_rect.left);
    assert(button_rect.right - button_rect.left >= button_text.cx + 16);

    long maximum_status_height = 0;
    long available_status_height = 0;
    for (int tier_index = 0; tier_index < 6; ++tier_index) {
        for (int roll = 1; roll <= 100; ++roll) {
            const auto expected = pkkm::wondrous_body_reference(tiers[tier_index], roll);
            dispatch_body_preview(dialog, tier_index, roll);
            assert_body_status_matches(dialog, expected);
            RECT status_client{}, measured_text{0, 0, 0, 0};
            assert(GetClientRect(status, &status_client));
            measured_text.right = status_client.right;
            const auto status_text = manager_text(dialog, kBodyStatusTestId);
            const HDC status_dc = GetDC(status);
            assert(status_dc);
            const auto status_font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
            const auto old_status_font = status_font ? SelectObject(status_dc, status_font) : nullptr;
            assert(DrawTextW(status_dc, status_text.c_str(), static_cast<int>(status_text.size()),
                &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
            if (old_status_font) SelectObject(status_dc, old_status_font);
            ReleaseDC(status, status_dc);
            maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
            available_status_height = status_client.bottom;
        }
    }
    std::fprintf(stderr, "Wondrous Body status required=%ld available=%ld\n",
        maximum_status_height, available_status_height);
    assert(maximum_status_height + 48 <= available_status_height);

    for (const wchar_t* invalid : {L"", L"abc", L"0", L"101"}) {
        SetWindowTextW(roll_edit, invalid);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kBodyStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    }
    for (const wchar_t* malformed : {L"abc", L"999999999999999999999999999999"}) {
        SetWindowTextW(roll_edit, malformed);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kBodyStatusTestId).find(
            L"Preview unavailable: Enter a whole-number d100 from 1 to 100.") != std::wstring::npos);
    }
    SendMessageW(tier, CB_SETCURSEL, -1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kBodyStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    dispatch_body_preview(dialog, 0, 1);
    SetWindowTextW(roll_edit, L"2");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBodyRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, kBodyStatusTestId).find(L"Inputs changed") != std::wstring::npos);

    const auto baseline_city = kingdom.settlements[0];
    const auto check_guard = [&](pkkm::SettlementMagicItemStock changed) {
        auto city = baseline_city;
        city.random_magic_item_stock[0] = std::move(changed);
        synchronize_type_guard_context(city);
        dispatch_body_preview(dialog, 0, 1);
        assert(manager_text(dialog, kBodyStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    };
    auto missing_audit = baseline_city.random_magic_item_stock[0];
    missing_audit.audit.reset();
    check_guard(missing_audit);
    auto wrong_category = baseline_city.random_magic_item_stock[0];
    wrong_category.audit->category_roll = 82;
    wrong_category.audit->category = "Wands";
    check_guard(wrong_category);
    auto non_pending = baseline_city.random_magic_item_stock[0];
    non_pending.state = "generated";
    non_pending.item_name = "TEST ONLY - non-pending Body guard";
    check_guard(non_pending);

    const auto old_form_name = manager_text(settlement_window, kSettlementName);
    assert_body_timer_invalidates(dialog,
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - stale Body context"); },
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), old_form_name.c_str()); });
    const HWND original_owner = settlement_window;
    assert(alternate_settlement_owner_for_type_test);
    assert_body_timer_invalidates(dialog,
        [&] { settlement_window = alternate_settlement_owner_for_type_test; },
        [&] { settlement_window = original_owner; });
    const auto original_settlement_index = settlement_active_index;
    assert_body_timer_invalidates(dialog,
        [&] { settlement_active_index = -1; },
        [&] { settlement_active_index = original_settlement_index; });
    const HWND stock_list = GetDlgItem(settlement_window, kMagicStockList);
    assert(stock_list);
    assert_body_timer_invalidates(dialog,
        [&] { SendMessageW(stock_list, LB_SETCURSEL, -1, 0); },
        [&] { SendMessageW(stock_list, LB_SETCURSEL, 0, 0); });
    const auto original_generation = document_generation;
    assert_body_timer_invalidates(dialog,
        [&] { ++document_generation; },
        [&] { document_generation = original_generation; });
    const auto original_path = current_path;
    assert_body_timer_invalidates(dialog,
        [&] { current_path = L"C:\\TEST-ONLY-different-document.json"; },
        [&] { current_path = original_path; });
    assert_body_timer_invalidates(dialog,
        [&] { kingdom.settlements[0].name = "TEST ONLY - changed Body document"; },
        [&] { kingdom.settlements[0] = baseline_city; });
    assert_body_timer_invalidates(dialog,
        [&] { settlement_draft[0].random_magic_item_stock[0].price_gp = 777; },
        [&] { settlement_draft[0] = draft_baseline.settlements[0]; });
    assert_live_and_draft_unchanged(live_before, draft_before);

    const HWND belt_status = GetDlgItem(dialog, kBeltStatusTestId);
    const HWND eyes_tier = GetDlgItem(dialog, kManualStockEyesTier);
    const HWND eyes_status = GetDlgItem(dialog, kManualStockEyesStatus);
    const HWND item_name = GetDlgItem(dialog, kManualStockName);
    const HWND stage = GetDlgItem(dialog, kManualStockCommit);
    const HWND cancel = GetDlgItem(dialog, kManualStockCancel);
    assert(belt_status && eyes_tier && eyes_status && item_name && stage && cancel);
    RECT belt_rect_client{}, body_rect_client{}, eyes_rect{}, eyes_status_rect{}, item_rect{}, client{};
    assert(GetClientRect(dialog, &client) && GetWindowRect(belt_status, &belt_rect_client)
        && GetWindowRect(status, &body_rect_client) && GetWindowRect(eyes_tier, &eyes_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect) && GetWindowRect(item_name, &item_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&belt_rect_client), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&body_rect_client), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&tier_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_status_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&item_rect), 2);
    assert(belt_rect_client.bottom <= tier_rect.top && body_rect_client.bottom <= eyes_rect.top
        && eyes_status_rect.bottom <= item_rect.top);
    MINMAXINFO minmax{};
    SendMessageW(dialog, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&minmax));
    assert(minmax.ptMinTrackSize.x >= 680);
    SCROLLINFO scroll{sizeof(scroll), SIF_RANGE | SIF_PAGE | SIF_POS};
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nMax + 1 > static_cast<int>(scroll.nPage));
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    RECT stage_rect{}, cancel_rect{};
    assert(GetClientRect(dialog, &client) && GetWindowRect(stage, &stage_rect)
        && GetWindowRect(cancel, &cancel_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&cancel_rect), 2);
    assert(stage_rect.top >= 0 && stage_rect.bottom <= client.bottom
        && cancel_rect.top >= 0 && cancel_rect.bottom <= client.bottom);
    SetWindowPos(dialog, nullptr, 0, 0, 680, 720, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
    assert_live_and_draft_unchanged(live_before, draft_before);
}

static void dispatch_chest_preview(HWND dialog, int tier_index, int roll) {
    const HWND tier = GetDlgItem(dialog, kChestTierTestId);
    const HWND edit = GetDlgItem(dialog, kChestRollTestId);
    const HWND button = GetDlgItem(dialog, kChestPreviewTestId);
    assert(tier && edit && button);
    SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static void assert_chest_status_matches(HWND dialog, const nlohmann::json& expected) {
    const auto text = manager_text(dialog, kChestStatusTestId);
    const auto expect_labeled = [&](const std::string& label, const std::string& value) {
        const auto expected_text = widen(label) + widen(value);
        if (text.find(expected_text) == std::wstring::npos) {
            std::fprintf(stderr, "Chest status missing field label/value: %s%s\n", label.c_str(), value.c_str());
            std::fwprintf(stderr, L"Chest status was: %ls\n", text.c_str());
        }
        assert(text.find(expected_text) != std::wstring::npos);
    };
    expect_labeled("Selection: ", expected.at("selection").get<std::string>());
    expect_labeled("Tier: ", expected.at("tier").get<std::string>());
    expect_labeled("Lookup status: ", expected.at("status").get<std::string>());
    expect_labeled("Table: ", expected.at("caption").get<std::string>());
    expect_labeled("Anchor: #", expected.at("anchor").get<std::string>());
    expect_labeled("Source URL: ", expected.at("source_url").get<std::string>());
    expect_labeled("Capture response SHA-256: ", expected.at("source_response_sha256").get<std::string>());
    expect_labeled("Inventory SHA-256: ", expected.at("inventory_sha256").get<std::string>());
    expect_labeled("Table matrix SHA-256: ", expected.at("cell_matrix_sha256").get<std::string>());
    expect_labeled("Table links SHA-256: ", expected.at("cell_links_sha256").get<std::string>());
    assert(text.find(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>()))
        != std::wstring::npos);
    assert(text.find(L"Roll: " + std::to_wstring(expected.at("roll").get<int>())) != std::wstring::npos);
    assert(text.find(L"Manual reference only; not stock routing.") != std::wstring::npos);
    assert(text.find(L"No stock or audit changed.") != std::wstring::npos);
    if (expected.at("row").is_null()) {
        assert(text.find(L"Unresolved source gap") != std::wstring::npos);
        return;
    }
    const auto& cells = expected.at("row").at("cells");
    assert(cells.is_array() && cells.size() == 3);
    expect_labeled("Range: ", cells.at(0).at("text").get<std::string>());
    expect_labeled("Item: ", cells.at(1).at("text").get<std::string>());
    expect_labeled("Price: ", cells.at(2).at("text").get<std::string>());
    const auto& links = cells.at(1).value("links", nlohmann::json::array());
    if (!links.is_array() || links.empty()) {
        assert(text.find(L"Item link: no captured target.") != std::wstring::npos);
    } else {
        for (const auto& link : links) {
            expect_labeled("Item link text: ", link.value("text", std::string{}));
            expect_labeled("Item link target: ", link.value("href", link.value("url", std::string{})));
            const auto status = link.value("status", std::string("unknown"));
            expect_labeled("Item link status: ", status);
            if (status == "unverified_target")
                assert(text.find(L"destination not verified") != std::wstring::npos);
        }
    }
}

template<class Mutate, class Restore>
static void assert_chest_timer_invalidates(HWND dialog, Mutate mutate, Restore restore) {
    dispatch_chest_preview(dialog, 0, 1);
    mutate();
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, kChestStatusTestId).find(L"Preview invalidated") != std::wstring::npos);
    restore();
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);
}

static void test_wondrous_chest_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND tier = GetDlgItem(dialog, kChestTierTestId);
    const HWND roll_edit = GetDlgItem(dialog, kChestRollTestId);
    const HWND preview_button = GetDlgItem(dialog, kChestPreviewTestId);
    const HWND status = GetDlgItem(dialog, kChestStatusTestId);
    if (!tier || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Chest preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    assert(SendMessageW(tier, CB_GETCURSEL, 0, 0) == CB_ERR);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestPreviewTestId, BN_CLICKED),
        reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kChestStatusTestId).find(
        L"Preview unavailable: Choose one of the six explicit Chest tables.") != std::wstring::npos);
    assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    wchar_t combo_text[80]{};
    int maximum_tier_width = 0;
    const HDC tier_dc = GetDC(tier);
    assert(tier_dc);
    const auto tier_font = reinterpret_cast<HFONT>(SendMessageW(tier, WM_GETFONT, 0, 0));
    const auto old_tier_font = tier_font ? SelectObject(tier_dc, tier_font) : nullptr;
    for (int index = 0; index < 6; ++index) {
        assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(combo_text)) >= 0);
        assert(std::wstring(combo_text) == labels[index]);
        SIZE extent{};
        assert(GetTextExtentPoint32W(tier_dc, labels[index], static_cast<int>(std::wcslen(labels[index])), &extent));
        maximum_tier_width = std::max(maximum_tier_width, static_cast<int>(extent.cx));
    }
    if (old_tier_font) SelectObject(tier_dc, old_tier_font);
    ReleaseDC(tier, tier_dc);
    RECT tier_rect{}, button_rect{};
    assert(GetWindowRect(tier, &tier_rect) && GetWindowRect(preview_button, &button_rect));
    assert(tier_rect.right - tier_rect.left >= maximum_tier_width + 32);
    const HDC button_dc = GetDC(preview_button);
    assert(button_dc);
    const auto button_font = reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0));
    const auto old_button_font = button_font ? SelectObject(button_dc, button_font) : nullptr;
    SIZE button_text{};
    const wchar_t* button_label = L"Preview Chest table";
    assert(GetTextExtentPoint32W(button_dc, button_label, static_cast<int>(std::wcslen(button_label)), &button_text));
    if (old_button_font) SelectObject(button_dc, old_button_font);
    ReleaseDC(preview_button, button_dc);
    assert(button_rect.right - button_rect.left >= button_text.cx + 16);

    long maximum_status_height = 0;
    long available_status_height = 0;
    for (int tier_index = 0; tier_index < 6; ++tier_index) {
        for (int roll = 1; roll <= 100; ++roll) {
            const auto expected = pkkm::wondrous_chest_reference(tiers[tier_index], roll);
            dispatch_chest_preview(dialog, tier_index, roll);
            assert_chest_status_matches(dialog, expected);
            RECT status_client{}, measured_text{0, 0, 0, 0};
            assert(GetClientRect(status, &status_client));
            measured_text.right = status_client.right;
            const auto status_text = manager_text(dialog, kChestStatusTestId);
            const HDC status_dc = GetDC(status);
            assert(status_dc);
            const auto status_font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
            const auto old_status_font = status_font ? SelectObject(status_dc, status_font) : nullptr;
            assert(DrawTextW(status_dc, status_text.c_str(), static_cast<int>(status_text.size()),
                &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
            if (old_status_font) SelectObject(status_dc, old_status_font);
            ReleaseDC(status, status_dc);
            maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
            available_status_height = status_client.bottom;
        }
    }
    std::fprintf(stderr, "Wondrous Chest status required=%ld available=%ld\n",
        maximum_status_height, available_status_height);
    assert(maximum_status_height + 48 <= available_status_height);
    dispatch_chest_preview(dialog, 5, 1);
    assert_chest_status_matches(dialog, pkkm::wondrous_chest_reference("greater-major", 1));
    assert(manager_text(dialog, kChestStatusTestId).find(L"Greater Major Chest Item") != std::wstring::npos);

    for (const wchar_t* invalid : {L"", L"abc", L"0", L"101"}) {
        SetWindowTextW(roll_edit, invalid);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kChestStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    }
    for (const wchar_t* malformed : {L"abc", L"999999999999999999999999999999"}) {
        SetWindowTextW(roll_edit, malformed);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kChestStatusTestId).find(
            L"Preview unavailable: Enter a whole-number d100 from 1 to 100.") != std::wstring::npos);
    }
    SendMessageW(tier, CB_SETCURSEL, -1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kChestStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    dispatch_chest_preview(dialog, 0, 1);
    SetWindowTextW(roll_edit, L"2");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, kChestStatusTestId).find(L"Inputs changed") != std::wstring::npos);
    dispatch_chest_preview(dialog, 0, 1);
    SendMessageW(tier, CB_SETCURSEL, 1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kChestTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    assert(manager_text(dialog, kChestStatusTestId).find(L"Inputs changed") != std::wstring::npos);

    const auto baseline_city = kingdom.settlements[0];
    const auto check_guard = [&](pkkm::SettlementMagicItemStock changed) {
        auto city = baseline_city;
        city.random_magic_item_stock[0] = std::move(changed);
        synchronize_type_guard_context(city);
        dispatch_chest_preview(dialog, 0, 1);
        assert(manager_text(dialog, kChestStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    };
    auto missing_audit = baseline_city.random_magic_item_stock[0];
    missing_audit.audit.reset();
    check_guard(missing_audit);
    auto wrong_category = baseline_city.random_magic_item_stock[0];
    wrong_category.audit->category_roll = 82;
    wrong_category.audit->category = "Wands";
    check_guard(wrong_category);
    auto non_pending = baseline_city.random_magic_item_stock[0];
    non_pending.state = "generated";
    non_pending.item_name = "TEST ONLY - non-pending Chest guard";
    check_guard(non_pending);

    const auto old_form_name = manager_text(settlement_window, kSettlementName);
    assert_chest_timer_invalidates(dialog,
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - stale Chest context"); },
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), old_form_name.c_str()); });
    const HWND original_owner = settlement_window;
    assert(alternate_settlement_owner_for_type_test);
    assert_chest_timer_invalidates(dialog,
        [&] { settlement_window = alternate_settlement_owner_for_type_test; },
        [&] { settlement_window = original_owner; });
    const auto original_settlement_index = settlement_active_index;
    assert_chest_timer_invalidates(dialog,
        [&] { settlement_active_index = -1; },
        [&] { settlement_active_index = original_settlement_index; });
    const HWND stock_list = GetDlgItem(settlement_window, kMagicStockList);
    assert(stock_list);
    assert_chest_timer_invalidates(dialog,
        [&] { SendMessageW(stock_list, LB_SETCURSEL, -1, 0); },
        [&] { SendMessageW(stock_list, LB_SETCURSEL, 0, 0); });
    const auto original_generation = document_generation;
    assert_chest_timer_invalidates(dialog,
        [&] { ++document_generation; },
        [&] { document_generation = original_generation; });
    const auto original_path = current_path;
    assert_chest_timer_invalidates(dialog,
        [&] { current_path = L"C:\\TEST-ONLY-different-document.json"; },
        [&] { current_path = original_path; });
    assert_chest_timer_invalidates(dialog,
        [&] { kingdom.settlements[0].name = "TEST ONLY - changed Chest document"; },
        [&] { kingdom.settlements[0] = baseline_city; });
    assert_chest_timer_invalidates(dialog,
        [&] { settlement_draft[0].random_magic_item_stock[0].price_gp = 777; },
        [&] { settlement_draft[0] = draft_baseline.settlements[0]; });
    assert_live_and_draft_unchanged(live_before, draft_before);

    const HWND body_status = GetDlgItem(dialog, kManualStockBodyStatus);
    const HWND eyes_tier = GetDlgItem(dialog, kManualStockEyesTier);
    const HWND eyes_status = GetDlgItem(dialog, kManualStockEyesStatus);
    const HWND item_name = GetDlgItem(dialog, kManualStockName);
    assert(body_status && eyes_tier && eyes_status && item_name);
    RECT body_rect{}, chest_tier_rect{}, chest_status_rect{}, eyes_tier_rect{}, eyes_status_rect{}, item_rect{};
    assert(GetWindowRect(body_status, &body_rect) && GetWindowRect(tier, &chest_tier_rect)
        && GetWindowRect(status, &chest_status_rect) && GetWindowRect(eyes_tier, &eyes_tier_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect) && GetWindowRect(item_name, &item_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&body_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&chest_tier_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&chest_status_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_tier_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_status_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&item_rect), 2);
    assert(body_rect.bottom <= chest_tier_rect.top && chest_status_rect.bottom <= eyes_tier_rect.top
        && eyes_status_rect.bottom <= item_rect.top);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    const HWND stage = GetDlgItem(dialog, kManualStockCommit);
    const HWND cancel = GetDlgItem(dialog, kManualStockCancel);
    RECT client{}, stage_rect{}, cancel_rect{};
    assert(stage && cancel && GetClientRect(dialog, &client)
        && GetWindowRect(stage, &stage_rect) && GetWindowRect(cancel, &cancel_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&cancel_rect), 2);
    SCROLLINFO scroll{sizeof(scroll), SIF_RANGE | SIF_PAGE | SIF_POS};
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nMax + 1 > static_cast<int>(scroll.nPage));
    assert(stage_rect.bottom <= client.bottom && cancel_rect.bottom <= client.bottom);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
}

static void dispatch_head_preview(HWND dialog, int tier_index, int roll) {
    const HWND tier = GetDlgItem(dialog, kHeadTierTestId);
    const HWND edit = GetDlgItem(dialog, kHeadRollTestId);
    const HWND button = GetDlgItem(dialog, kHeadPreviewTestId);
    assert(tier && edit && button);
    SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static bool head_status_has_exact_line(const std::wstring& text, const std::wstring& expected) {
    size_t position = text.find(expected);
    while (position != std::wstring::npos) {
        const bool line_start = position == 0 || text[position - 1] == L'\n';
        const size_t end = position + expected.size();
        const bool line_end = end == text.size() || text[end] == L'\n'
            || (text[end] == L'\r' && end + 1 < text.size() && text[end + 1] == L'\n');
        if (line_start && line_end) return true;
        position = text.find(expected, position + 1);
    }
    return false;
}

static void assert_head_status_matches(HWND dialog, const nlohmann::json& expected) {
    const auto text = manager_text(dialog, kHeadStatusTestId);
    const auto expect_line = [&](const std::wstring& line) {
        if (!head_status_has_exact_line(text, line)) {
            std::fwprintf(stderr, L"Head status missing exact line: %ls\n", line.c_str());
            std::fwprintf(stderr, L"Head status was: %ls\n", text.c_str());
        }
        assert(head_status_has_exact_line(text, line));
    };
    expect_line(L"Selection: " + widen(expected.at("selection").get<std::string>()));
    expect_line(L"Tier: " + widen(expected.at("tier").get<std::string>()));
    expect_line(L"Roll: " + std::to_wstring(expected.at("roll").get<int>()));
    expect_line(L"Lookup status: " + widen(expected.at("status").get<std::string>()));
    expect_line(L"Table: " + widen(expected.at("caption").get<std::string>()));
    expect_line(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>()));
    expect_line(L"Anchor: #" + widen(expected.at("anchor").get<std::string>()));
    expect_line(L"Source URL: " + widen(expected.at("source_url").get<std::string>()));
    expect_line(L"Capture response SHA-256: " + widen(expected.at("source_response_sha256").get<std::string>()));
    expect_line(L"Inventory SHA-256: " + widen(expected.at("inventory_sha256").get<std::string>()));
    expect_line(L"Table matrix SHA-256: " + widen(expected.at("cell_matrix_sha256").get<std::string>()));
    expect_line(L"Table links SHA-256: " + widen(expected.at("cell_links_sha256").get<std::string>()));
    expect_line(L"Manual reference only; not stock routing.");
    expect_line(L"No stock or audit changed.");
    const auto& row = expected.at("row");
    if (row.is_null()) {
        expect_line(L"Unresolved source gap: no captured row exists for this roll.");
        return;
    }
    const auto& cells = row.at("cells");
    assert(cells.is_array() && cells.size() == 3);
    expect_line(L"Range: " + widen(cells.at(0).at("text").get<std::string>()));
    expect_line(L"Item: " + widen(cells.at(1).at("text").get<std::string>()));
    expect_line(L"Price: " + widen(cells.at(2).at("text").get<std::string>()));
    const auto& links = cells.at(1).value("links", nlohmann::json::array());
    if (!links.is_array() || links.empty()) {
        expect_line(L"Item link: no captured target.");
        return;
    }
    for (const auto& link : links) {
        const auto link_text = widen(link.value("text", std::string{}));
        const auto target = widen(link.value("href", link.value("url", std::string{})));
        const auto link_status = link.value("status", std::string("unknown"));
        std::wstring block = L"Item link text: " + link_text
            + L"\r\nItem link target: " + target
            + L"\r\nItem link status: " + widen(link_status);
        if (link_status == "unverified_target") block += L" (destination not verified)";
        assert(text.find(block) != std::wstring::npos);
    }
}

template<class Mutate, class Restore>
static void assert_head_timer_invalidates(HWND dialog, Mutate mutate, Restore restore) {
    dispatch_head_preview(dialog, 0, 1);
    mutate();
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, kHeadStatusTestId).find(L"Preview invalidated") != std::wstring::npos);
    restore();
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);
}

static void test_wondrous_head_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND tier = GetDlgItem(dialog, kHeadTierTestId);
    const HWND roll_edit = GetDlgItem(dialog, kHeadRollTestId);
    const HWND preview_button = GetDlgItem(dialog, kHeadPreviewTestId);
    const HWND status = GetDlgItem(dialog, kHeadStatusTestId);
    if (!tier || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Head preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    assert(SendMessageW(tier, CB_GETCURSEL, 0, 0) == CB_ERR);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadPreviewTestId, BN_CLICKED),
        reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kHeadStatusTestId).find(
        L"Preview unavailable: Choose one of the six explicit Head tables.") != std::wstring::npos);
    assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    wchar_t combo_text[80]{};
    int maximum_tier_width = 0;
    const HDC tier_dc = GetDC(tier);
    assert(tier_dc);
    const auto tier_font = reinterpret_cast<HFONT>(SendMessageW(tier, WM_GETFONT, 0, 0));
    const auto old_tier_font = tier_font ? SelectObject(tier_dc, tier_font) : nullptr;
    for (int index = 0; index < 6; ++index) {
        assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(combo_text)) >= 0);
        assert(std::wstring(combo_text) == labels[index]);
        SIZE extent{};
        assert(GetTextExtentPoint32W(tier_dc, labels[index], static_cast<int>(std::wcslen(labels[index])), &extent));
        maximum_tier_width = std::max(maximum_tier_width, static_cast<int>(extent.cx));
    }
    if (old_tier_font) SelectObject(tier_dc, old_tier_font);
    ReleaseDC(tier, tier_dc);
    RECT tier_rect{}, button_rect{};
    assert(GetWindowRect(tier, &tier_rect) && GetWindowRect(preview_button, &button_rect));
    assert(tier_rect.right - tier_rect.left >= maximum_tier_width + 32);
    const HDC button_dc = GetDC(preview_button);
    assert(button_dc);
    const auto button_font = reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0));
    const auto old_button_font = button_font ? SelectObject(button_dc, button_font) : nullptr;
    SIZE button_text{};
    const wchar_t* button_label = L"Preview Head table";
    assert(GetTextExtentPoint32W(button_dc, button_label, static_cast<int>(std::wcslen(button_label)), &button_text));
    if (old_button_font) SelectObject(button_dc, old_button_font);
    ReleaseDC(preview_button, button_dc);
    assert(button_rect.right - button_rect.left >= button_text.cx + 16);

    long maximum_status_height = 0;
    long available_status_height = 0;
    for (int tier_index = 0; tier_index < 6; ++tier_index) {
        for (int roll = 1; roll <= 100; ++roll) {
            const auto expected = pkkm::wondrous_head_reference(tiers[tier_index], roll);
            dispatch_head_preview(dialog, tier_index, roll);
            assert_head_status_matches(dialog, expected);
            RECT status_client{}, measured_text{0, 0, 0, 0};
            assert(GetClientRect(status, &status_client));
            measured_text.right = status_client.right;
            const auto status_text = manager_text(dialog, kHeadStatusTestId);
            const HDC status_dc = GetDC(status);
            assert(status_dc);
            const auto status_font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
            const auto old_status_font = status_font ? SelectObject(status_dc, status_font) : nullptr;
            assert(DrawTextW(status_dc, status_text.c_str(), static_cast<int>(status_text.size()),
                &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
            if (old_status_font) SelectObject(status_dc, old_status_font);
            ReleaseDC(status, status_dc);
            maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
            available_status_height = status_client.bottom;
        }
    }
    std::fprintf(stderr, "Wondrous Head status required=%ld available=%ld\n",
        maximum_status_height, available_status_height);
    assert(maximum_status_height + 48 <= available_status_height);
    assert(kManualStockWondrousContentHeight >= 2560);
    dispatch_head_preview(dialog, 5, 1);
    assert_head_status_matches(dialog, pkkm::wondrous_head_reference("greater-major", 1));
    assert(head_status_has_exact_line(manager_text(dialog, kHeadStatusTestId), L"Table: Greater Major Head Item"));

    for (const wchar_t* invalid : {L"", L"abc", L"0", L"101"}) {
        SetWindowTextW(roll_edit, invalid);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kHeadStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    }
    for (const wchar_t* malformed : {L"abc", L"999999999999999999999999999999"}) {
        SetWindowTextW(roll_edit, malformed);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kHeadStatusTestId).find(
            L"Preview unavailable: Enter a whole-number d100 from 1 to 100.") != std::wstring::npos);
    }
    SendMessageW(tier, CB_SETCURSEL, -1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kHeadStatusTestId).find(
        L"Preview unavailable: Choose one of the six explicit Head tables.") != std::wstring::npos);
    dispatch_head_preview(dialog, 0, 1);
    SetWindowTextW(roll_edit, L"2");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, kHeadStatusTestId).find(L"Inputs changed") != std::wstring::npos);
    dispatch_head_preview(dialog, 0, 1);
    SendMessageW(tier, CB_SETCURSEL, 1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kHeadTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    assert(manager_text(dialog, kHeadStatusTestId).find(L"Inputs changed") != std::wstring::npos);

    const auto baseline_city = kingdom.settlements[0];
    const auto check_guard = [&](pkkm::SettlementMagicItemStock changed) {
        auto city = baseline_city;
        city.random_magic_item_stock[0] = std::move(changed);
        synchronize_type_guard_context(city);
        dispatch_head_preview(dialog, 0, 1);
        assert(manager_text(dialog, kHeadStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    };
    auto missing_audit = baseline_city.random_magic_item_stock[0];
    missing_audit.audit.reset();
    check_guard(missing_audit);
    auto wrong_category = baseline_city.random_magic_item_stock[0];
    wrong_category.audit->category_roll = 82;
    wrong_category.audit->category = "Wands";
    check_guard(wrong_category);
    auto non_pending = baseline_city.random_magic_item_stock[0];
    non_pending.state = "generated";
    non_pending.item_name = "TEST ONLY - non-pending Head guard";
    check_guard(non_pending);

    const auto old_form_name = manager_text(settlement_window, kSettlementName);
    assert_head_timer_invalidates(dialog,
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - stale Head context"); },
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), old_form_name.c_str()); });
    const HWND original_owner = settlement_window;
    assert(alternate_settlement_owner_for_type_test);
    assert_head_timer_invalidates(dialog,
        [&] { settlement_window = alternate_settlement_owner_for_type_test; },
        [&] { settlement_window = original_owner; });
    const auto original_settlement_index = settlement_active_index;
    assert_head_timer_invalidates(dialog,
        [&] { settlement_active_index = -1; },
        [&] { settlement_active_index = original_settlement_index; });
    const HWND stock_list = GetDlgItem(settlement_window, kMagicStockList);
    assert(stock_list);
    assert_head_timer_invalidates(dialog,
        [&] { SendMessageW(stock_list, LB_SETCURSEL, -1, 0); },
        [&] { SendMessageW(stock_list, LB_SETCURSEL, 0, 0); });
    const auto original_generation = document_generation;
    assert_head_timer_invalidates(dialog,
        [&] { ++document_generation; },
        [&] { document_generation = original_generation; });
    const auto original_path = current_path;
    assert_head_timer_invalidates(dialog,
        [&] { current_path = L"C:\\TEST-ONLY-different-head-document.json"; },
        [&] { current_path = original_path; });
    assert_head_timer_invalidates(dialog,
        [&] { kingdom.settlements[0].name = "TEST ONLY - changed Head document"; },
        [&] { kingdom.settlements[0] = baseline_city; });
    assert_head_timer_invalidates(dialog,
        [&] { settlement_draft[0].random_magic_item_stock[0].price_gp = 778; },
        [&] { settlement_draft[0] = draft_baseline.settlements[0]; });
    assert_live_and_draft_unchanged(live_before, draft_before);

    const HWND chest_status = GetDlgItem(dialog, kChestStatusTestId);
    const HWND eyes_tier = GetDlgItem(dialog, kManualStockEyesTier);
    const HWND eyes_status = GetDlgItem(dialog, kManualStockEyesStatus);
    const HWND item_name = GetDlgItem(dialog, kManualStockName);
    assert(chest_status && eyes_tier && eyes_status && item_name);
    RECT chest_status_rect{}, head_tier_rect{}, head_roll_rect{}, head_button_rect{}, head_status_rect{};
    RECT eyes_tier_rect{}, eyes_status_rect{}, item_rect{};
    assert(GetWindowRect(chest_status, &chest_status_rect) && GetWindowRect(tier, &head_tier_rect)
        && GetWindowRect(roll_edit, &head_roll_rect) && GetWindowRect(preview_button, &head_button_rect)
        && GetWindowRect(status, &head_status_rect) && GetWindowRect(eyes_tier, &eyes_tier_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect) && GetWindowRect(item_name, &item_rect));
    for (RECT* rect : {&chest_status_rect, &head_tier_rect, &head_roll_rect, &head_button_rect,
            &head_status_rect, &eyes_tier_rect, &eyes_status_rect, &item_rect})
        MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(rect), 2);
    assert(chest_status_rect.bottom <= head_tier_rect.top
        && head_tier_rect.right <= head_roll_rect.left && head_roll_rect.right <= head_button_rect.left
        && head_status_rect.top >= head_button_rect.bottom && head_status_rect.bottom <= eyes_tier_rect.top
        && eyes_status_rect.bottom <= item_rect.top);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    const HWND stage = GetDlgItem(dialog, kManualStockCommit);
    const HWND cancel = GetDlgItem(dialog, kManualStockCancel);
    RECT client{}, stage_rect{}, cancel_rect{};
    assert(stage && cancel && GetClientRect(dialog, &client)
        && GetWindowRect(stage, &stage_rect) && GetWindowRect(cancel, &cancel_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&cancel_rect), 2);
    assert(stage_rect.bottom <= client.bottom && cancel_rect.bottom <= client.bottom);
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    assert(settlement_state_matches(settlement_draft[0], draft_baseline.settlements[0]));
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
}

static void dispatch_feet_preview(HWND dialog, int tier_index, int roll) {
    const HWND tier = GetDlgItem(dialog, kFeetTierTestId);
    const HWND edit = GetDlgItem(dialog, kFeetRollTestId);
    const HWND button = GetDlgItem(dialog, kFeetPreviewTestId);
    assert(tier && edit && button);
    SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(edit, std::to_wstring(roll).c_str());
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(button));
}

static bool feet_status_has_exact_line(const std::wstring& text, const std::wstring& expected) {
    size_t position = text.find(expected);
    while (position != std::wstring::npos) {
        const bool line_start = position == 0 || text[position - 1] == L'\n';
        const size_t end = position + expected.size();
        const bool line_end = end == text.size() || text[end] == L'\n'
            || (text[end] == L'\r' && end + 1 < text.size() && text[end + 1] == L'\n');
        if (line_start && line_end) return true;
        position = text.find(expected, position + 1);
    }
    return false;
}

static void assert_feet_status_matches(HWND dialog, const nlohmann::json& expected) {
    const auto text = manager_text(dialog, kFeetStatusTestId);
    const auto expect_line = [&](const std::wstring& line) {
        if (!feet_status_has_exact_line(text, line)) {
            std::fwprintf(stderr, L"Feet status missing exact line: %ls\n", line.c_str());
            std::fwprintf(stderr, L"Feet status was: %ls\n", text.c_str());
        }
        assert(feet_status_has_exact_line(text, line));
    };
    expect_line(L"Selection: " + widen(expected.at("selection").get<std::string>()));
    expect_line(L"Tier: " + widen(expected.at("tier").get<std::string>()));
    expect_line(L"Roll: " + std::to_wstring(expected.at("roll").get<int>()));
    expect_line(L"Lookup status: " + widen(expected.at("status").get<std::string>()));
    expect_line(L"Table: " + widen(expected.at("caption").get<std::string>()));
    expect_line(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>()));
    expect_line(L"Anchor: #" + widen(expected.at("anchor").get<std::string>()));
    expect_line(L"Source URL: " + widen(expected.at("source_url").get<std::string>()));
    expect_line(L"Capture response SHA-256: " + widen(expected.at("source_response_sha256").get<std::string>()));
    expect_line(L"Inventory SHA-256: " + widen(expected.at("inventory_sha256").get<std::string>()));
    expect_line(L"Table matrix SHA-256: " + widen(expected.at("cell_matrix_sha256").get<std::string>()));
    expect_line(L"Table links SHA-256: " + widen(expected.at("cell_links_sha256").get<std::string>()));
    expect_line(L"Manual reference only; not stock routing.");
    expect_line(L"No stock or audit changed.");
    const auto& row = expected.at("row");
    if (row.is_null()) {
        expect_line(L"Unresolved source gap: no captured row exists for this roll.");
        return;
    }
    const auto& cells = row.at("cells");
    assert(cells.is_array() && cells.size() == 3);
    expect_line(L"Range: " + widen(cells.at(0).at("text").get<std::string>()));
    expect_line(L"Item: " + widen(cells.at(1).at("text").get<std::string>()));
    expect_line(L"Price: " + widen(cells.at(2).at("text").get<std::string>()));
    const auto& links = cells.at(1).value("links", nlohmann::json::array());
    if (!links.is_array() || links.empty()) {
        expect_line(L"Item link: no captured target.");
        return;
    }
    for (const auto& link : links) {
        const auto link_text = widen(link.value("text", std::string{}));
        const auto target = widen(link.value("href", link.value("url", std::string{})));
        const auto link_status = link.value("status", std::string("unknown"));
        std::wstring block = L"Item link text: " + link_text
            + L"\r\nItem link target: " + target
            + L"\r\nItem link status: " + widen(link_status);
        if (link_status == "unverified_target") block += L" (destination not verified)";
        assert(text.find(block) != std::wstring::npos);
    }
}

template<class Mutate, class Restore>
static void assert_feet_timer_invalidates(HWND dialog, Mutate mutate, Restore restore) {
    dispatch_feet_preview(dialog, 0, 1);
    mutate();
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, kFeetStatusTestId).find(L"Preview invalidated") != std::wstring::npos);
    restore();
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);
}

static void test_wondrous_feet_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND tier = GetDlgItem(dialog, kFeetTierTestId);
    const HWND roll_edit = GetDlgItem(dialog, kFeetRollTestId);
    const HWND preview_button = GetDlgItem(dialog, kFeetPreviewTestId);
    const HWND status = GetDlgItem(dialog, kFeetStatusTestId);
    if (!tier || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Feet preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    assert(SendMessageW(tier, CB_GETCURSEL, 0, 0) == CB_ERR);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED),
        reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kFeetStatusTestId).find(
        L"Preview unavailable: Choose one of the six explicit Feet tables.") != std::wstring::npos);
    set_manager_text(dialog, kFeetStatusTestId, L"Wrong sender ignored.");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED), 0);
    assert(manager_text(dialog, kFeetStatusTestId) == L"Wrong sender ignored.");
    assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    wchar_t combo_text[80]{};
    int maximum_tier_width = 0;
    const HDC tier_dc = GetDC(tier);
    assert(tier_dc);
    const auto tier_font = reinterpret_cast<HFONT>(SendMessageW(tier, WM_GETFONT, 0, 0));
    const auto old_tier_font = tier_font ? SelectObject(tier_dc, tier_font) : nullptr;
    for (int index = 0; index < 6; ++index) {
        assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(combo_text)) >= 0);
        assert(std::wstring(combo_text) == labels[index]);
        SIZE extent{};
        assert(GetTextExtentPoint32W(tier_dc, labels[index], static_cast<int>(std::wcslen(labels[index])), &extent));
        maximum_tier_width = std::max(maximum_tier_width, static_cast<int>(extent.cx));
    }
    if (old_tier_font) SelectObject(tier_dc, old_tier_font);
    ReleaseDC(tier, tier_dc);
    RECT tier_rect{}, button_rect{};
    assert(GetWindowRect(tier, &tier_rect) && GetWindowRect(preview_button, &button_rect));
    assert(tier_rect.right - tier_rect.left >= maximum_tier_width + 32);
    const HDC button_dc = GetDC(preview_button);
    assert(button_dc);
    const auto button_font = reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0));
    const auto old_button_font = button_font ? SelectObject(button_dc, button_font) : nullptr;
    SIZE button_text{};
    const wchar_t* button_label = L"Preview Feet table";
    assert(GetTextExtentPoint32W(button_dc, button_label, static_cast<int>(std::wcslen(button_label)), &button_text));
    if (old_button_font) SelectObject(button_dc, old_button_font);
    ReleaseDC(preview_button, button_dc);
    assert(button_rect.right - button_rect.left >= button_text.cx + 16);

    long maximum_status_height = 0;
    long available_status_height = 0;
    int source_gaps = 0;
    for (int tier_index = 0; tier_index < 6; ++tier_index) {
        for (int roll = 1; roll <= 100; ++roll) {
            const auto expected = pkkm::wondrous_feet_reference(tiers[tier_index], roll);
            dispatch_feet_preview(dialog, tier_index, roll);
            assert_feet_status_matches(dialog, expected);
            if (expected.at("status") == "pending_source_gap") ++source_gaps;
            RECT status_client{}, measured_text{0, 0, 0, 0};
            assert(GetClientRect(status, &status_client));
            measured_text.right = status_client.right;
            const auto status_text = manager_text(dialog, kFeetStatusTestId);
            const HDC status_dc = GetDC(status);
            assert(status_dc);
            const auto status_font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
            const auto old_status_font = status_font ? SelectObject(status_dc, status_font) : nullptr;
            assert(DrawTextW(status_dc, status_text.c_str(), static_cast<int>(status_text.size()),
                &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
            if (old_status_font) SelectObject(status_dc, old_status_font);
            ReleaseDC(status, status_dc);
            maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
            available_status_height = status_client.bottom;
        }
    }
    std::fprintf(stderr, "Wondrous Feet status required=%ld available=%ld gaps=%d\n",
        maximum_status_height, available_status_height, source_gaps);
    assert(source_gaps == 0);
    assert(maximum_status_height + 48 <= available_status_height);
    assert(kManualStockWondrousContentHeight >= 3320);
    const auto daredevil = pkkm::wondrous_feet_reference("lesser-minor", 12);
    const auto& daredevil_link = daredevil.at("row").at("cells").at(1).at("links").at(0);
    assert(daredevil_link.at("text") == "Daredevil boots");
    assert(daredevil_link.at("href").get<std::string>().find("daredevil-softpaws") != std::string::npos);
    assert(daredevil_link.at("status") == "unverified_target");
    dispatch_feet_preview(dialog, 0, 12);
    assert_feet_status_matches(dialog, daredevil);
    assert(manager_text(dialog, kFeetStatusTestId).find(L"daredevil-softpaws") != std::wstring::npos);
    assert(manager_text(dialog, kFeetStatusTestId).find(L"destination not verified") != std::wstring::npos);

    for (const wchar_t* invalid : {L"", L"abc", L"0", L"101"}) {
        SetWindowTextW(roll_edit, invalid);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kFeetStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    }
    for (const wchar_t* malformed : {L"abc", L"999999999999999999999999999999"}) {
        SetWindowTextW(roll_edit, malformed);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kFeetStatusTestId).find(
            L"Preview unavailable: Enter a whole-number d100 from 1 to 100.") != std::wstring::npos);
    }
    SendMessageW(tier, CB_SETCURSEL, -1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kFeetStatusTestId).find(
        L"Preview unavailable: Choose one of the six explicit Feet tables.") != std::wstring::npos);
    dispatch_feet_preview(dialog, 0, 1);
    SetWindowTextW(roll_edit, L"2");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, kFeetStatusTestId).find(L"Inputs changed") != std::wstring::npos);
    dispatch_feet_preview(dialog, 0, 1);
    SendMessageW(tier, CB_SETCURSEL, 1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kFeetTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    assert(manager_text(dialog, kFeetStatusTestId).find(L"Inputs changed") != std::wstring::npos);

    const auto baseline_city = kingdom.settlements[0];
    const auto check_guard = [&](pkkm::SettlementMagicItemStock changed) {
        auto city = baseline_city;
        city.random_magic_item_stock[0] = std::move(changed);
        synchronize_type_guard_context(city);
        dispatch_feet_preview(dialog, 0, 1);
        assert(manager_text(dialog, kFeetStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    };
    auto missing_audit = baseline_city.random_magic_item_stock[0];
    missing_audit.audit.reset();
    check_guard(missing_audit);
    auto wrong_category = baseline_city.random_magic_item_stock[0];
    wrong_category.audit->category_roll = 82;
    wrong_category.audit->category = "Wands";
    check_guard(wrong_category);
    auto non_pending = baseline_city.random_magic_item_stock[0];
    non_pending.state = "generated";
    non_pending.item_name = "TEST ONLY - non-pending Feet guard";
    check_guard(non_pending);

    const auto old_form_name = manager_text(settlement_window, kSettlementName);
    assert_feet_timer_invalidates(dialog,
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - stale Feet context"); },
        [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), old_form_name.c_str()); });
    const HWND original_owner = settlement_window;
    assert(alternate_settlement_owner_for_type_test);
    assert_feet_timer_invalidates(dialog,
        [&] { settlement_window = alternate_settlement_owner_for_type_test; },
        [&] { settlement_window = original_owner; });
    const auto original_settlement_index = settlement_active_index;
    assert_feet_timer_invalidates(dialog,
        [&] { settlement_active_index = -1; },
        [&] { settlement_active_index = original_settlement_index; });
    const HWND stock_list = GetDlgItem(settlement_window, kMagicStockList);
    assert(stock_list);
    assert_feet_timer_invalidates(dialog,
        [&] { SendMessageW(stock_list, LB_SETCURSEL, -1, 0); },
        [&] { SendMessageW(stock_list, LB_SETCURSEL, 0, 0); });
    const auto original_generation = document_generation;
    assert_feet_timer_invalidates(dialog,
        [&] { ++document_generation; },
        [&] { document_generation = original_generation; });
    const auto original_path = current_path;
    assert_feet_timer_invalidates(dialog,
        [&] { current_path = L"C:\\TEST-ONLY-different-feet-document.json"; },
        [&] { current_path = original_path; });
    assert_feet_timer_invalidates(dialog,
        [&] { kingdom.settlements[0].name = "TEST ONLY - changed Feet document"; },
        [&] { kingdom.settlements[0] = baseline_city; });
    assert_feet_timer_invalidates(dialog,
        [&] { settlement_draft[0].random_magic_item_stock[0].price_gp = 779; },
        [&] { settlement_draft[0] = draft_baseline.settlements[0]; });
    assert_live_and_draft_unchanged(live_before, draft_before);

    const HWND head_status = GetDlgItem(dialog, kHeadStatusTestId);
    const HWND eyes_tier = GetDlgItem(dialog, kManualStockEyesTier);
    const HWND eyes_status = GetDlgItem(dialog, kManualStockEyesStatus);
    const HWND item_name = GetDlgItem(dialog, kManualStockName);
    assert(head_status && eyes_tier && eyes_status && item_name);
    RECT head_status_rect{}, feet_tier_rect{}, feet_roll_rect{}, feet_button_rect{}, feet_status_rect{};
    RECT eyes_tier_rect{}, eyes_status_rect{}, item_rect{};
    assert(GetWindowRect(head_status, &head_status_rect) && GetWindowRect(tier, &feet_tier_rect)
        && GetWindowRect(roll_edit, &feet_roll_rect) && GetWindowRect(preview_button, &feet_button_rect)
        && GetWindowRect(status, &feet_status_rect) && GetWindowRect(eyes_tier, &eyes_tier_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect) && GetWindowRect(item_name, &item_rect));
    for (RECT* rect : {&head_status_rect, &feet_tier_rect, &feet_roll_rect, &feet_button_rect,
            &feet_status_rect, &eyes_tier_rect, &eyes_status_rect, &item_rect})
        MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(rect), 2);
    assert(head_status_rect.bottom <= feet_tier_rect.top
        && feet_tier_rect.right <= feet_roll_rect.left && feet_roll_rect.right <= feet_button_rect.left
        && feet_status_rect.top >= feet_button_rect.bottom && feet_status_rect.bottom <= eyes_tier_rect.top
        && eyes_status_rect.bottom <= item_rect.top);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    const HWND stage = GetDlgItem(dialog, kManualStockCommit);
    const HWND cancel = GetDlgItem(dialog, kManualStockCancel);
    RECT client{}, stage_rect{}, cancel_rect{};
    assert(stage && cancel && GetClientRect(dialog, &client)
        && GetWindowRect(stage, &stage_rect) && GetWindowRect(cancel, &cancel_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&cancel_rect), 2);
    SCROLLINFO scroll{sizeof(scroll), SIF_RANGE | SIF_PAGE | SIF_POS};
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nMax + 1 > static_cast<int>(scroll.nPage));
    assert(stage_rect.bottom <= client.bottom && cancel_rect.bottom <= client.bottom);
    assert_live_and_draft_unchanged(live_before, draft_before);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
}

static void test_wondrous_neck_and_shoulders_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    const auto exercise = [&](int tier_id, int roll_id, int preview_id, int status_id,
            const char* slot, auto reference) {
        const HWND tier = GetDlgItem(dialog, tier_id);
        const HWND roll_edit = GetDlgItem(dialog, roll_id);
        const HWND preview = GetDlgItem(dialog, preview_id);
        const HWND status = GetDlgItem(dialog, status_id);
        if (!tier || !roll_edit || !preview || !status) {
            std::fprintf(stderr, "FAIL: missing Wondrous %s preview controls\n", slot);
            std::exit(1);
        }
        assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
            && IsWindowVisible(preview) && IsWindowVisible(status));
        assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
        assert(SendMessageW(tier, CB_GETCURSEL, 0, 0) == CB_ERR);
        for (int index = 0; index < 6; ++index) {
            wchar_t value[80]{};
            assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(value)) >= 0);
            assert(std::wstring(value) == labels[index]);
        }
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
        assert(manager_text(dialog, status_id).find(L"Choose one of the six explicit") != std::wstring::npos);
        for (int tier_index = 0; tier_index < 6; ++tier_index) {
            SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(tier_id, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
            for (int roll = 1; roll <= 100; ++roll) {
                SetWindowTextW(roll_edit, std::to_wstring(roll).c_str());
                SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(roll_id, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
                SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
                const auto expected = reference(tiers[tier_index], roll);
                const auto text = manager_text(dialog, status_id);
                for (const char* field : {"caption", "anchor", "source_url", "status"})
                    assert(text.find(widen(expected.at(field).get<std::string>())) != std::wstring::npos);
                assert(text.find(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>())) != std::wstring::npos);
                if (expected.at("row").is_null())
                    assert(text.find(L"Unresolved source gap") != std::wstring::npos);
                else for (const auto& cell : expected.at("row").at("cells"))
                    assert(text.find(widen(cell.at("text").get<std::string>())) != std::wstring::npos);
                assert(text.find(L"not stock routing") != std::wstring::npos);
                assert(text.find(L"No stock or audit changed") != std::wstring::npos);
            }
        }
        for (const wchar_t* invalid : {L"", L"abc", L"0", L"101", L"999999999999999999999999999999"}) {
            SetWindowTextW(roll_edit, invalid);
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(roll_id, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
            assert(manager_text(dialog, status_id).find(L"Preview unavailable") != std::wstring::npos);
        }
    };
    exercise(kNeckTierTestId, kNeckRollTestId, kNeckPreviewTestId, kNeckStatusTestId,
        "Neck", [](const std::string& tier, int roll) { return pkkm::wondrous_neck_reference(tier, roll); });
    exercise(kShouldersTierTestId, kShouldersRollTestId, kShouldersPreviewTestId, kShouldersStatusTestId,
        "Shoulders", [](const std::string& tier, int roll) { return pkkm::wondrous_shoulders_reference(tier, roll); });
    assert_live_and_draft_unchanged(live_before, draft_before);
}

static void test_wondrous_hand_and_wrists_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const wchar_t* labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    const auto exercise = [&](int tier_id, int roll_id, int preview_id, int status_id,
            const char* slot, auto reference) {
        const HWND tier = GetDlgItem(dialog, tier_id);
        const HWND roll_edit = GetDlgItem(dialog, roll_id);
        const HWND preview = GetDlgItem(dialog, preview_id);
        const HWND status = GetDlgItem(dialog, status_id);
        if (!tier || !roll_edit || !preview || !status) {
            std::fprintf(stderr, "FAIL: missing Wondrous %s preview controls\n", slot);
            std::exit(1);
        }
        assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
            && IsWindowVisible(preview) && IsWindowVisible(status));
        assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
        assert(SendMessageW(tier, CB_GETCURSEL, 0, 0) == CB_ERR);
        for (int index = 0; index < 6; ++index) {
            wchar_t value[80]{};
            assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(value)) >= 0);
            assert(std::wstring(value) == labels[index]);
        }
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
        assert(manager_text(dialog, status_id).find(L"Choose one of the six explicit") != std::wstring::npos);
        for (int tier_index = 0; tier_index < 6; ++tier_index) {
            SendMessageW(tier, CB_SETCURSEL, tier_index, 0);
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(tier_id, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
            for (int roll = 1; roll <= 100; ++roll) {
                SetWindowTextW(roll_edit, std::to_wstring(roll).c_str());
                SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(roll_id, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
                SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
                const auto expected = reference(tiers[tier_index], roll);
                const auto text = manager_text(dialog, status_id);
                for (const char* field : {"caption", "anchor", "source_url", "status"})
                    assert(text.find(widen(expected.at(field).get<std::string>())) != std::wstring::npos);
                assert(text.find(L"Table index: " + std::to_wstring(expected.at("table_index").get<int>())) != std::wstring::npos);
                if (expected.at("row").is_null())
                    assert(text.find(L"Unresolved source gap") != std::wstring::npos);
                else for (const auto& cell : expected.at("row").at("cells"))
                    assert(text.find(widen(cell.at("text").get<std::string>())) != std::wstring::npos);
                assert(text.find(L"not stock routing") != std::wstring::npos);
                assert(text.find(L"No stock or audit changed") != std::wstring::npos);
            }
        }
        for (const wchar_t* invalid : {L"", L"abc", L"0", L"101", L"999999999999999999999999999999"}) {
            SetWindowTextW(roll_edit, invalid);
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(roll_id, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(preview_id, BN_CLICKED), reinterpret_cast<LPARAM>(preview));
            assert(manager_text(dialog, status_id).find(L"Preview unavailable") != std::wstring::npos);
        }
    };
    exercise(kHandTierTestId, kHandRollTestId, kHandPreviewTestId, kHandStatusTestId,
        "Hand", [](const std::string& tier, int roll) { return pkkm::wondrous_hand_reference(tier, roll); });
    exercise(kWristsTierTestId, kWristsRollTestId, kWristsPreviewTestId, kWristsStatusTestId,
        "Wrists", [](const std::string& tier, int roll) { return pkkm::wondrous_wrists_reference(tier, roll); });
    exercise(kSlotlessTierTestId, kSlotlessRollTestId, kSlotlessPreviewTestId, kSlotlessStatusTestId,
        "Slotless", [](const std::string& tier, int roll) { return pkkm::wondrous_slotless_reference(tier, roll); });
    assert_live_and_draft_unchanged(live_before, draft_before);
}

static void test_wondrous_belt_preview(HWND dialog) {
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND tier = GetDlgItem(dialog, kBeltTierTestId);
    const HWND roll_edit = GetDlgItem(dialog, kBeltRollTestId);
    const HWND preview_button = GetDlgItem(dialog, kBeltPreviewTestId);
    const HWND status = GetDlgItem(dialog, kBeltStatusTestId);
    if (!tier || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Belt preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(tier) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    assert(SendMessageW(tier, CB_GETCOUNT, 0, 0) == 6);
    const wchar_t* tier_labels[] = {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
        L"Greater Medium", L"Lesser Major", L"Greater Major"};
    const char* tier_keys[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    wchar_t combo_text[80]{};
    for (int index = 0; index < 6; ++index) {
        assert(SendMessageW(tier, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(combo_text)) >= 0);
        assert(std::wstring(combo_text) == tier_labels[index]);
    }

    long maximum_status_height = 0;
    long available_status_height = 0;
    for (int tier_index = 0; tier_index < 6; ++tier_index) {
        for (int roll = 1; roll <= 100; ++roll) {
            const auto expected = pkkm::wondrous_belt_reference(tier_keys[tier_index], roll);
            dispatch_belt_preview(dialog, tier_index, roll);
            assert_belt_status_matches(dialog, expected);
            RECT status_client{}, measured_text{0, 0, 0, 0};
            assert(GetClientRect(status, &status_client));
            measured_text.right = status_client.right;
            const auto status_text = manager_text(dialog, kBeltStatusTestId);
            const HDC dc = GetDC(status);
            assert(dc);
            const auto font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
            const auto old_font = font ? SelectObject(dc, font) : nullptr;
            assert(DrawTextW(dc, status_text.c_str(), static_cast<int>(status_text.size()),
                &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
            if (old_font) SelectObject(dc, old_font);
            ReleaseDC(status, dc);
            maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
            available_status_height = status_client.bottom;
        }
    }
    std::fprintf(stderr, "Wondrous Belt status required=%ld available=%ld\n",
        maximum_status_height, available_status_height);
    assert(maximum_status_height + 48 <= available_status_height);

    for (const wchar_t* invalid : {L"", L"abc", L"0", L"101"}) {
        SetWindowTextW(roll_edit, invalid);
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
        SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        assert(manager_text(dialog, kBeltStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    }
    SendMessageW(tier, CB_SETCURSEL, -1, 0);
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltTierTestId, CBN_SELCHANGE), reinterpret_cast<LPARAM>(tier));
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltPreviewTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
    assert(manager_text(dialog, kBeltStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
    dispatch_belt_preview(dialog, 0, 1);
    SetWindowTextW(roll_edit, L"2");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kBeltRollTestId, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, kBeltStatusTestId).find(L"Inputs changed") != std::wstring::npos);

    const auto saved_form_name = manager_text(settlement_window, kSettlementName);
    dispatch_belt_preview(dialog, 0, 1);
    SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - stale Belt context");
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, kBeltStatusTestId).find(L"Preview invalidated") != std::wstring::npos);
    SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), saved_form_name.c_str());
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);

    const auto baseline_city = kingdom.settlements.at(0);
    for (int invalid_context = 0; invalid_context < 3; ++invalid_context) {
        auto changed_city = baseline_city;
        auto& stock = changed_city.random_magic_item_stock.at(0);
        if (invalid_context == 0) stock.audit.reset();
        else if (invalid_context == 1) {
            assert(stock.audit.has_value());
            stock.audit->category_roll = 82;
            stock.audit->category = "Wands";
        }
        else {
            stock.state = "generated";
            stock.item_name = "TEST ONLY - non-pending Belt guard";
        }
        synchronize_type_guard_context(changed_city);
        dispatch_belt_preview(dialog, 0, 1);
        assert(manager_text(dialog, kBeltStatusTestId).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    }
    assert_live_and_draft_unchanged(live_before, draft_before);

    const HWND type_status = GetDlgItem(dialog, 6772);
    const HWND eyes_tier = GetDlgItem(dialog, 6760);
    const HWND eyes_status = GetDlgItem(dialog, 6763);
    const HWND item_name = GetDlgItem(dialog, kManualStockName);
    const HWND stage = GetDlgItem(dialog, kManualStockCommit);
    const HWND cancel = GetDlgItem(dialog, kManualStockCancel);
    assert(type_status && eyes_tier && eyes_status && item_name && stage && cancel);
    RECT type_rect{}, belt_rect{}, eyes_rect{}, eyes_status_rect{}, item_rect{}, client{};
    assert(GetClientRect(dialog, &client) && GetWindowRect(type_status, &type_rect)
        && GetWindowRect(status, &belt_rect) && GetWindowRect(eyes_tier, &eyes_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect) && GetWindowRect(item_name, &item_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&type_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&belt_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&eyes_status_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&item_rect), 2);
    assert(type_rect.bottom <= belt_rect.top && belt_rect.bottom <= eyes_rect.top
        && eyes_status_rect.bottom <= item_rect.top);

    MINMAXINFO minmax{};
    SendMessageW(dialog, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&minmax));
    assert(minmax.ptMinTrackSize.x >= 680);
    assert((GetWindowLongPtrW(dialog, GWL_STYLE) & WS_VSCROLL) != 0);
    SCROLLINFO scroll{sizeof(scroll), SIF_RANGE | SIF_PAGE | SIF_POS};
    assert(GetScrollInfo(dialog, SB_VERT, &scroll));
    assert(scroll.nMax + 1 > static_cast<int>(scroll.nPage));
    const UINT initial_page = scroll.nPage;
    RECT type_before{}, type_after{};
    assert(GetWindowRect(type_status, &type_before));
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_PAGEDOWN, 0), 0);
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nPos > 0);
    assert(GetWindowRect(type_status, &type_after) && type_after.top < type_before.top);
    const int page_down_position = scroll.nPos;
    SendMessageW(dialog, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<short>(WHEEL_DELTA)), 0);
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nPos < page_down_position);
    SetWindowPos(dialog, nullptr, 0, 0, 700, 500, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    assert(GetScrollInfo(dialog, SB_VERT, &scroll) && scroll.nMax + 1 > static_cast<int>(scroll.nPage)
        && scroll.nPage < initial_page);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    assert(GetScrollInfo(dialog, SB_VERT, &scroll));
    RECT stage_rect{}, cancel_rect{};
    assert(GetClientRect(dialog, &client) && GetWindowRect(stage, &stage_rect)
        && GetWindowRect(cancel, &cancel_rect));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_rect), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&cancel_rect), 2);
    assert(stage_rect.top >= 0 && stage_rect.bottom <= client.bottom
        && cancel_rect.top >= 0 && cancel_rect.bottom <= client.bottom);
    SetWindowPos(dialog, nullptr, 0, 0, 680, 720, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    SendMessageW(dialog, WM_VSCROLL, MAKEWPARAM(SB_TOP, 0), 0);
    assert_live_and_draft_unchanged(live_before, draft_before);
}

static void test_wondrous_type_preview(HWND dialog) {
    const auto rejected_live = pkkm::serialize_kingdom(kingdom);
    const auto rejected_draft = settlement_draft;
    SetWindowTextW(GetDlgItem(dialog, kManualStockName), L"QA rejected input");
    SetWindowTextW(GetDlgItem(dialog, kManualStockPrice), L"1000junk");
    SetWindowTextW(GetDlgItem(dialog, kManualStockProvenance), L"QA provenance");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(dialog, kManualStockCommit)));
    const HWND rejection = GetDlgItem(dialog, kManualStockSpellStatus);
    assert(IsWindow(dialog));
    assert(manager_text(dialog, kManualStockSpellStatus).find(L"Not staged:") == 0);
    assert(IsWindowVisible(rejection));
    RECT rejection_client{}, rejection_bounds{}, stage_bounds{};
    assert(GetClientRect(dialog, &rejection_client));
    assert(GetWindowRect(rejection, &rejection_bounds));
    assert(GetWindowRect(GetDlgItem(dialog, kManualStockCommit), &stage_bounds));
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&rejection_bounds), 2);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&stage_bounds), 2);
    assert(rejection_bounds.top >= stage_bounds.bottom);
    assert(rejection_bounds.top >= 0 && rejection_bounds.bottom <= rejection_client.bottom);
    assert(manager_text(dialog, kManualStockName) == L"QA rejected input");
    assert(manager_text(dialog, kManualStockPrice) == L"1000junk");
    assert(manager_text(dialog, kManualStockProvenance) == L"QA provenance");
    assert(pkkm::serialize_kingdom(kingdom) == rejected_live);
    assert(rejected_draft.size() == settlement_draft.size());
    for (std::size_t i = 0; i < rejected_draft.size(); ++i)
        assert(settlement_state_matches(rejected_draft[i], settlement_draft[i]));
    for (int id : {kManualStockName, kManualStockPrice, kManualStockProvenance})
        SetWindowTextW(GetDlgItem(dialog, id), L"");
    // The minimum outer width must reserve the real DPI-scaled frame and
    // vertical scrollbar, not clip the fixed-width reference controls.
    MINMAXINFO reference_limits{};
    SendMessageW(dialog, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&reference_limits));
    assert(SetWindowPos(dialog, nullptr, 0, 0, reference_limits.ptMinTrackSize.x, 720,
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
    RECT reference_client{};
    assert(GetClientRect(dialog, &reference_client));
    assert(reference_client.right >= 720);
    for (int id : {kManualStockWondrousStatus, kManualStockBeltStatus,
            kManualStockBodyStatus, kManualStockChestStatus, kManualStockHeadStatus,
            kManualStockFeetStatus, kManualStockNeckStatus, kManualStockShouldersStatus,
            kManualStockHandStatus, kManualStockWristsStatus, kManualStockSlotlessStatus,
            kManualStockEyesStatus}) {
        const HWND status = GetDlgItem(dialog, id);
        wchar_t class_name[16]{};
        GetClassNameW(status, class_name, 16);
        if (std::wstring(class_name) != L"Edit") {
            std::fprintf(stderr, "FAIL: reference status %d cannot wrap long provenance tokens\n", id);
            std::exit(1);
        }
        const auto style = GetWindowLongPtrW(status, GWL_STYLE);
        assert((style & (ES_MULTILINE | ES_READONLY)) == (ES_MULTILINE | ES_READONLY));
        assert((style & ES_AUTOHSCROLL) == 0);
        const std::wstring long_token(180, L'W');
        set_manager_text(dialog, id, L"First\nSecond\r\n" + long_token);
        assert(manager_text(dialog, id) == L"First\r\nSecond\r\n" + long_token);
        assert(SendMessageW(status, EM_GETLINECOUNT, 0, 0) > 3);
    }
    for (int id : {kManualStockWondrousPreview, kManualStockBeltPreview,
            kManualStockBodyPreview, kManualStockChestPreview, kManualStockHeadPreview,
            kManualStockFeetPreview, kManualStockNeckPreview, kManualStockShouldersPreview,
            kManualStockHandPreview, kManualStockWristsPreview, kManualStockSlotlessPreview,
            kManualStockEyesPreview}) {
        RECT control{};
        assert(GetWindowRect(GetDlgItem(dialog, id), &control));
        MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&control), 2);
        if (control.left < 0 || control.right + 12 > reference_client.right) {
            std::fprintf(stderr, "FAIL: reference button %d clipped: right=%ld client=%ld\n",
                id, control.right, reference_client.right);
            std::exit(1);
        }
    }
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto draft_before = pkkm::serialize_kingdom(draft_baseline);
    const HWND label = GetDlgItem(dialog, 6773);
    const HWND roll_edit = GetDlgItem(dialog, 6770);
    const HWND preview_button = GetDlgItem(dialog, 6771);
    const HWND status = GetDlgItem(dialog, 6772);
    if (!label || !roll_edit || !preview_button || !status) {
        std::fputs("FAIL: missing Wondrous Type preview controls\n", stderr);
        std::fflush(stderr);
        std::exit(1);
    }
    assert(IsWindowVisible(label) && IsWindowVisible(roll_edit)
        && IsWindowVisible(preview_button) && IsWindowVisible(status));
    RECT preview_button_client{};
    assert(GetClientRect(preview_button, &preview_button_client));
    const HDC preview_button_dc = GetDC(preview_button);
    assert(preview_button_dc);
    const auto preview_button_font = reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0));
    const auto old_preview_button_font = preview_button_font
        ? SelectObject(preview_button_dc, preview_button_font) : nullptr;
    SIZE preview_button_text{};
    const wchar_t* preview_button_label = L"Preview Wondrous Type";
    assert(GetTextExtentPoint32W(preview_button_dc, preview_button_label,
        static_cast<int>(std::wcslen(preview_button_label)), &preview_button_text));
    if (old_preview_button_font) SelectObject(preview_button_dc, old_preview_button_font);
    ReleaseDC(preview_button, preview_button_dc);
    std::fprintf(stderr, "Wondrous Type button required=%ld available=%ld\n",
        preview_button_text.cx + 16, preview_button_client.right - preview_button_client.left);
    assert(preview_button_client.right - preview_button_client.left >= preview_button_text.cx + 16);

    for (int roll = 1; roll <= 100; ++roll) {
        const auto expected = pkkm::wondrous_type_reference(roll);
        dispatch_type_preview(dialog, roll);
        assert_type_status_matches(dialog, expected);
    }
    SetWindowTextW(roll_edit, L"1");
    SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(6770, EN_CHANGE), reinterpret_cast<LPARAM>(roll_edit));
    assert(manager_text(dialog, 6772).find(L"Inputs changed") != std::wstring::npos);
    assert_type_preview_rejected(dialog, L"");
    assert_type_preview_rejected(dialog, L"not-a-roll");
    assert_type_preview_rejected(dialog, L"0");
    assert_type_preview_rejected(dialog, L"101");

    long maximum_status_height = 0;
    long available_status_height = 0;
    for (int roll = 1; roll <= 100; ++roll) {
        dispatch_type_preview(dialog, roll);
        RECT status_client{}, measured_text{0, 0, 0, 0};
        assert(GetClientRect(status, &status_client));
        measured_text.right = status_client.right;
        const auto status_text = manager_text(dialog, 6772);
        const HDC status_dc = GetDC(status);
        assert(status_dc);
        const auto status_font = reinterpret_cast<HFONT>(SendMessageW(status, WM_GETFONT, 0, 0));
        const auto old_status_font = status_font ? SelectObject(status_dc, status_font) : nullptr;
        assert(DrawTextW(status_dc, status_text.c_str(), static_cast<int>(status_text.size()),
            &measured_text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX));
        if (old_status_font) SelectObject(status_dc, old_status_font);
        ReleaseDC(status, status_dc);
        maximum_status_height = std::max(maximum_status_height, measured_text.bottom);
        available_status_height = status_client.bottom;
    }
    std::fprintf(stderr, "Wondrous Type status required=%ld available=%ld\n",
        maximum_status_height, available_status_height);
    assert(maximum_status_height + 48 <= available_status_height);

    RECT client{}, type_label{}, type_roll{}, type_button{}, type_status{};
    RECT belt_tier{}, belt_roll{}, belt_button{}, belt_status{};
    RECT eyes_tier{}, eyes_roll{}, eyes_button{}, eyes_status{}, item_name{};
    assert(GetClientRect(dialog, &client) && GetWindowRect(label, &type_label)
        && GetWindowRect(roll_edit, &type_roll) && GetWindowRect(preview_button, &type_button)
        && GetWindowRect(status, &type_status));
    const HWND eyes_tier_hwnd = GetDlgItem(dialog, kManualStockEyesTier);
    const HWND eyes_roll_hwnd = GetDlgItem(dialog, kManualStockEyesRoll);
    const HWND eyes_button_hwnd = GetDlgItem(dialog, kManualStockEyesPreview);
    const HWND eyes_status_hwnd = GetDlgItem(dialog, kManualStockEyesStatus);
    const HWND belt_tier_hwnd = GetDlgItem(dialog, kBeltTierTestId);
    const HWND belt_roll_hwnd = GetDlgItem(dialog, kBeltRollTestId);
    const HWND belt_button_hwnd = GetDlgItem(dialog, kBeltPreviewTestId);
    const HWND belt_status_hwnd = GetDlgItem(dialog, kBeltStatusTestId);
    const HWND item_name_hwnd = GetDlgItem(dialog, kManualStockName);
    assert(eyes_tier_hwnd && eyes_roll_hwnd && eyes_button_hwnd && eyes_status_hwnd
        && belt_tier_hwnd && belt_roll_hwnd && belt_button_hwnd && belt_status_hwnd && item_name_hwnd);
    assert(GetWindowRect(eyes_tier_hwnd, &eyes_tier) && GetWindowRect(eyes_roll_hwnd, &eyes_roll)
        && GetWindowRect(eyes_button_hwnd, &eyes_button) && GetWindowRect(eyes_status_hwnd, &eyes_status)
        && GetWindowRect(belt_tier_hwnd, &belt_tier) && GetWindowRect(belt_roll_hwnd, &belt_roll)
        && GetWindowRect(belt_button_hwnd, &belt_button) && GetWindowRect(belt_status_hwnd, &belt_status)
        && GetWindowRect(item_name_hwnd, &item_name));
    for (RECT* rect : {&type_label, &type_roll, &type_button, &type_status, &eyes_tier,
            &eyes_roll, &eyes_button, &eyes_status, &belt_tier, &belt_roll, &belt_button,
            &belt_status, &item_name})
        MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(rect), 2);
    assert(type_label.right <= type_roll.left && type_roll.right <= type_button.left
        && type_status.top >= type_button.bottom && type_status.bottom <= belt_tier.top);
    assert(belt_tier.right <= belt_roll.left && belt_roll.right <= belt_button.left
        && belt_status.top >= belt_button.bottom && belt_status.bottom <= eyes_tier.top);
    assert(eyes_tier.right <= eyes_roll.left && eyes_roll.right <= eyes_button.left
        && eyes_status.top >= eyes_button.bottom && eyes_status.bottom <= item_name.top);
    assert_live_and_draft_unchanged(live_before, draft_before);
}

template<class Mutate, class Restore>
static void assert_type_timer_invalidates(HWND dialog, Mutate mutate, Restore restore) {
    dispatch_type_preview(dialog, 1);
    mutate();
    SendMessageW(dialog, WM_TIMER, 1, 0);
    assert(manager_text(dialog, 6772).find(L"Preview invalidated") != std::wstring::npos);
    restore();
    manual_stock_preview_context_ready = true;
    SetTimer(dialog, 1, 500, nullptr);
}

static void test_wondrous_type_preview_guards(HWND dialog) {
    const auto baseline_city = kingdom.settlements[0];
    const auto baseline_draft = settlement_draft[0];
    const auto baseline_live = pkkm::serialize_kingdom(kingdom);
    auto draft_baseline = kingdom;
    draft_baseline.settlements = settlement_draft;
    const auto baseline_draft_json = pkkm::serialize_kingdom(draft_baseline);
    const auto check_guard = [&](pkkm::SettlementMagicItemStock changed) {
        auto city = baseline_city;
        city.random_magic_item_stock[0] = std::move(changed);
        synchronize_type_guard_context(city);
        dispatch_type_preview(dialog, 1);
        assert(manager_text(dialog, 6772).find(L"Preview unavailable") != std::wstring::npos);
        synchronize_type_guard_context(baseline_city);
    };

    auto missing_audit = baseline_city.random_magic_item_stock[0];
    missing_audit.audit.reset();
    check_guard(missing_audit);
    auto wrong_category = baseline_city.random_magic_item_stock[0];
    wrong_category.audit->category_roll = 82;
    wrong_category.audit->category = "Wands";
    check_guard(wrong_category);
    auto non_pending = baseline_city.random_magic_item_stock[0];
    non_pending.state = "generated";
    non_pending.item_name = "TEST ONLY - non-pending guard";
    check_guard(non_pending);

    const auto old_selection = settlement_active_index;
    assert_type_timer_invalidates(dialog, [&] { settlement_active_index = -1; },
        [&] { settlement_active_index = old_selection; });
    const HWND stock_list = GetDlgItem(settlement_window, kMagicStockList);
    assert(stock_list);
    assert_type_timer_invalidates(dialog, [&] { SendMessageW(stock_list, LB_SETCURSEL, -1, 0); },
        [&] { SendMessageW(stock_list, LB_SETCURSEL, 0, 0); });
    const auto old_generation = document_generation;
    assert_type_timer_invalidates(dialog, [&] { ++document_generation; },
        [&] { document_generation = old_generation; });
    const auto old_path = current_path;
    assert_type_timer_invalidates(dialog, [&] { current_path = L"C:\\TEST-ONLY-different-document.json"; },
        [&] { current_path = old_path; });
    const auto old_form_name = manager_text(settlement_window, kSettlementName);
    assert_type_timer_invalidates(dialog, [&] {
        SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), L"TEST ONLY - unsaved name");
    }, [&] { SetWindowTextW(GetDlgItem(settlement_window, kSettlementName), old_form_name.c_str()); });
    const HWND original_owner = settlement_window;
    alternate_settlement_owner_for_type_test = CreateWindowW(L"PKKMManualStageOwnerTest",
        L"Alternate settlement owner test", WS_OVERLAPPEDWINDOW, 80, 80, 1100, 800,
        nullptr, nullptr, app_instance, nullptr);
    assert(alternate_settlement_owner_for_type_test);
    refresh_settlement_form(alternate_settlement_owner_for_type_test);
    const HWND alternate_stock_list = GetDlgItem(alternate_settlement_owner_for_type_test, kMagicStockList);
    assert(alternate_stock_list);
    SendMessageW(alternate_stock_list, LB_SETCURSEL, 0, 0);
    assert_type_timer_invalidates(dialog,
        [&] { settlement_window = alternate_settlement_owner_for_type_test; },
        [&] { settlement_window = original_owner; });
    assert_type_timer_invalidates(dialog, [&] {
        settlement_draft[0].random_magic_item_stock[0].price_gp = 777;
    }, [&] { settlement_draft[0] = baseline_draft; });
    assert_live_and_draft_unchanged(baseline_live, baseline_draft_json);
}

int main(int argc, char** argv) {
#ifdef _MSC_VER
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
        assert(AreDpiAwarenessContextsEqual(GetThreadDpiAwarenessContext(),
            DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2));
    assert(argc == 2 || argc == 3 || argc == 4); app_instance = GetModuleHandleW(nullptr);
    const auto catalog = pkkm::load_random_magic_item_catalog(argv[1]);
    pkkm::Settlement city; city.name = "Manual fixture"; city.id = "manual.fixture";
    pkkm::SettlementMagicItemPreview slots{}; slots.minor_slots = 1;
    for (std::uint64_t seed = 1; seed < 1000; ++seed) {
        city.random_magic_item_stock.clear();
        pkkm::apply_random_magic_item_upkeep(city, slots, catalog, seed, 1);
        if (city.random_magic_item_stock[0].state == "manual_resolution") break;
    }
    assert(city.random_magic_item_stock[0].state == "manual_resolution");
    auto other = city.random_magic_item_stock[0]; other.slot_index = 2;
    // A nested-audit-only edit must invalidate the same-stock snapshot.
    auto nested_left = other;
    nested_left.audit->metamagic_rod = pkkm::MetamagicRodAudit{1, 4, "Bouncing spell",
        {"d20pfsrd-magic-item-tables-v1", "capture-unverified", "PRG:UE", "https://www.d20pfsrd.com/magic-items/rods/"}};
    auto nested_right = nested_left;
    assert(stock_snapshot_matches(nested_left, nested_right));
    nested_right.audit->metamagic_rod->roll = 5;
    assert(!stock_snapshot_matches(nested_left, nested_right));
    // Synthetic nested facts exercise preservation; they are not a generated item.
    city.random_magic_item_stock[0].audit->metamagic_rod = nested_left.audit->metamagic_rod;
    const auto nested_expected = city.random_magic_item_stock[0].audit->metamagic_rod;
    city.random_magic_item_stock.push_back(other);
    kingdom = {}; kingdom.settlements = {city}; settlement_draft = kingdom.settlements;
    WNDCLASSW owner_cls{}; owner_cls.hInstance = app_instance; owner_cls.lpfnWndProc = settlement_manager_proc;
    owner_cls.lpszClassName = L"PKKMManualStageOwnerTest"; assert(RegisterClassW(&owner_cls));
    WNDCLASSW stock_cls{}; stock_cls.hInstance = app_instance; stock_cls.lpfnWndProc = manual_stock_proc;
    stock_cls.lpszClassName = L"PKKMManualStockPreview"; assert(RegisterClassW(&stock_cls));
    settlement_window = CreateWindowW(owner_cls.lpszClassName, L"Settlement", WS_OVERLAPPEDWINDOW,
        80, 80, 1100, 800, nullptr, nullptr, app_instance, nullptr); assert(settlement_window);

    {
        const auto saved_kingdom = kingdom;
        const auto saved_draft = settlement_draft;
        const int saved_active_index = settlement_active_index;
        const bool saved_dirty = dirty;
        pkkm::Settlement availability_city;
        availability_city.id = "availability.city";
        availability_city.name = "Availability";
        pkkm::SettlementMagicItemStock priced;
        priced.tier = "minor"; priced.slot_index = 1; priced.state = "generated";
        priced.item_name = "Known-price item"; priced.price_gp = 500; priced.price_known = true;
        pkkm::SettlementMagicItemStock unpriced = priced;
        unpriced.slot_index = 2; unpriced.item_name = "Unknown-price item";
        unpriced.price_known = false;
        availability_city.random_magic_item_stock = {priced, unpriced};
        kingdom = {}; kingdom.turn = 1; kingdom.settlements = {availability_city};
        settlement_draft = kingdom.settlements;
        settlement_active_index = 0;
        capture_settlement_apply_baseline();
        refresh_settlement_form(settlement_window);
        SetWindowTextW(GetDlgItem(settlement_window, kMagicAvailabilityBase), L"1000");
        SetWindowTextW(GetDlgItem(settlement_window, kMagicAvailabilitySeed), L"42");
        SendMessageW(settlement_window, WM_COMMAND,
            MAKEWPARAM(kMagicAvailabilityPreview, BN_CLICKED),
            reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kMagicAvailabilityPreview)));
        wchar_t availability_text[512]{};
        GetWindowTextW(GetDlgItem(settlement_window, kMagicAvailabilityStatus),
            availability_text, static_cast<int>(std::size(availability_text)));
        assert(std::wstring(availability_text).find(L"Unknown: 1") != std::wstring::npos);
        kingdom = saved_kingdom;
        settlement_draft = saved_draft;
        settlement_active_index = saved_active_index;
        dirty = saved_dirty;
        capture_settlement_apply_baseline();
        refresh_settlement_form(settlement_window);
    }

    // Opening a pending armor row exposes a read-only reference preview.
    {
        const auto armor_live_before_test = kingdom;
        const auto armor_draft_before_test = settlement_draft;
        const bool armor_dirty_before_test = dirty;
        auto armor_stock = other;
        armor_stock.tier = "minor";
        armor_stock.slot_index = 3;
        armor_stock.state = "manual_resolution";
        armor_stock.source_table = "Armor and shields";
        armor_stock.audit = pkkm::SettlementMagicItemAudit{42, 1, "Armor and shields", "lesser", 81,
            "d20pfsrd-all-captured", "mt19937_64-std-uniform-int-distribution-two-stream-v1"};
        kingdom.settlements[0].random_magic_item_stock.push_back(armor_stock);
        settlement_draft = kingdom.settlements;
        settlement_active_index = 0;
        capture_settlement_apply_baseline();
        refresh_settlement_form(settlement_window);
        refresh_magic_stock_list(settlement_window);
        HWND armor_list = GetDlgItem(settlement_window, kMagicStockList);
        assert(armor_list);
        const int armor_index = static_cast<int>(SendMessageW(armor_list, LB_GETCOUNT, 0, 0)) - 1;
        assert(armor_index >= 0);
        SendMessageW(armor_list, LB_SETCURSEL, static_cast<WPARAM>(armor_index), 0);
        const auto live_before_armor_preview = pkkm::serialize_kingdom(kingdom);
        auto draft_before_armor_preview = kingdom;
        draft_before_armor_preview.settlements = settlement_draft;
        const auto draft_before_armor_preview_json = pkkm::serialize_kingdom(draft_before_armor_preview);
        SendMessageW(settlement_window, WM_COMMAND,
            MAKEWPARAM(kPreviewManualStockSpell, BN_CLICKED),
            reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kPreviewManualStockSpell)));
        HWND armor_dialog = manual_stock_window;
        assert(armor_dialog && IsWindow(armor_dialog));
        wchar_t armor_title[256]{};
        GetWindowTextW(armor_dialog, armor_title, static_cast<int>(std::size(armor_title)));
        assert(std::wstring(armor_title).find(L"Manual fixture") != std::wstring::npos);
        assert(std::wstring(armor_title).find(L"minor") != std::wstring::npos);
        assert(std::wstring(armor_title).find(L"slot index 3") != std::wstring::npos);
        HWND choice = GetDlgItem(armor_dialog, kArmorChoiceControlTestId);
        HWND nested_roll = GetDlgItem(armor_dialog, kArmorRollControlTestId);
        HWND preview_button = GetDlgItem(armor_dialog, kArmorPreviewControlTestId);
        HWND status = GetDlgItem(armor_dialog, kArmorStatusControlTestId);
        assert(choice && nested_roll && preview_button && status);
        assert(SendMessageW(choice, CB_GETCOUNT, 0, 0) == 2);
        SendMessageW(choice, CB_SETCURSEL, 0, 0);
        SetWindowTextW(nested_roll, L"1");
        SendMessageW(armor_dialog, WM_COMMAND,
            MAKEWPARAM(kArmorRollControlTestId, EN_CHANGE), reinterpret_cast<LPARAM>(nested_roll));
        SendMessageW(armor_dialog, WM_COMMAND,
            MAKEWPARAM(kArmorPreviewControlTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        auto read_armor_status = [&] {
            const int length = GetWindowTextLengthW(status);
            std::wstring text(static_cast<size_t>(length) + 1, L'\0');
            GetWindowTextW(status, text.data(), length + 1);
            text.resize(static_cast<size_t>(length));
            return text;
        };
        const auto armor_details = read_armor_status();
        assert(armor_details.find(L"Saved parent d100: 81") != std::wstring::npos);
        assert(armor_details.find(L"Mithral shirt") != std::wstring::npos);
        assert(armor_details.find(L"Source price: 1,100 gp") != std::wstring::npos);
        assert(armor_details.find(L"Copyable price (gp): 1100") != std::wstring::npos);
        assert(armor_details.find(L"Read-only preview") != std::wstring::npos);
        assert(pkkm::serialize_kingdom(kingdom) == live_before_armor_preview);
        auto draft_after_armor_preview = kingdom;
        draft_after_armor_preview.settlements = settlement_draft;
        assert(pkkm::serialize_kingdom(draft_after_armor_preview) == draft_before_armor_preview_json);

        SetWindowTextW(nested_roll, L"51");
        SendMessageW(armor_dialog, WM_COMMAND,
            MAKEWPARAM(kArmorRollControlTestId, EN_CHANGE), reinterpret_cast<LPARAM>(nested_roll));
        SendMessageW(armor_dialog, WM_COMMAND,
            MAKEWPARAM(kArmorPreviewControlTestId, BN_CLICKED), reinterpret_cast<LPARAM>(preview_button));
        const auto unpriced_armor_details = read_armor_status();
        assert(unpriced_armor_details.find(L"Source price: varies") != std::wstring::npos);
        assert(unpriced_armor_details.find(L"Copyable price (gp): unavailable - verify source") != std::wstring::npos);
        assert(pkkm::serialize_kingdom(kingdom) == live_before_armor_preview);
        auto draft_after_unpriced_preview = kingdom;
        draft_after_unpriced_preview.settlements = settlement_draft;
        assert(pkkm::serialize_kingdom(draft_after_unpriced_preview) == draft_before_armor_preview_json);

        const auto armor_style = GetWindowLongPtrW(armor_dialog, GWL_STYLE);
        assert((armor_style & WS_THICKFRAME) != 0);
        MINMAXINFO armor_limits{};
        SendMessageW(armor_dialog, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&armor_limits));
        assert(armor_limits.ptMinTrackSize.x == 680 && armor_limits.ptMinTrackSize.y == 420);
        assert(SetWindowPos(armor_dialog, nullptr, 80, 80, 680, 420,
            SWP_NOZORDER | SWP_NOACTIVATE));
        assert((GetWindowLongPtrW(armor_dialog, GWL_STYLE) & WS_VSCROLL) != 0);
        SCROLLINFO armor_scroll{sizeof(armor_scroll), SIF_ALL};
        assert(GetScrollInfo(armor_dialog, SB_VERT, &armor_scroll));
        assert(armor_scroll.nMax + 1 > static_cast<int>(armor_scroll.nPage));
        SendMessageW(armor_dialog, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
        assert(GetScrollInfo(armor_dialog, SB_VERT, &armor_scroll));
        RECT armor_client{}, armor_cancel_rect{};
        assert(GetClientRect(armor_dialog, &armor_client)
            && GetWindowRect(GetDlgItem(armor_dialog, kManualStockCancel), &armor_cancel_rect));
        MapWindowPoints(nullptr, armor_dialog, reinterpret_cast<POINT*>(&armor_cancel_rect), 2);
        assert(manual_stock_scroll_y == std::max(0,
            armor_scroll.nMax - static_cast<int>(armor_scroll.nPage) + 1));
        assert(armor_cancel_rect.top >= 0 && armor_cancel_rect.bottom <= armor_client.bottom);

        settlement_draft[0].name = "TEST ONLY - stale armor preview context";
        SetWindowTextW(nested_roll, L"2");
        SendMessageW(armor_dialog, WM_COMMAND,
            MAKEWPARAM(kArmorRollControlTestId, EN_CHANGE), reinterpret_cast<LPARAM>(nested_roll));
        const auto stale_armor_details = read_armor_status();
        assert(stale_armor_details.find(L"Preview unavailable:") != std::wstring::npos);
        assert(pkkm::serialize_kingdom(kingdom) == live_before_armor_preview);
        assert(settlement_draft[0].name == "TEST ONLY - stale armor preview context");
        SendMessageW(armor_dialog, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
            reinterpret_cast<LPARAM>(GetDlgItem(armor_dialog, kManualStockCancel)));
        assert(!IsWindow(armor_dialog));
        kingdom = armor_live_before_test;
        settlement_draft = armor_draft_before_test;
        dirty = armor_dirty_before_test;
        settlement_active_index = 0;
        capture_settlement_apply_baseline();
        refresh_settlement_form(settlement_window);
    }

    // Removing the category from the rendered pending row must fail this check.
    auto& displayed = settlement_draft[0].random_magic_item_stock;
    displayed[0].audit->category = "Wondrous items";
    displayed[0].source_table = "Wondrous items";
    displayed[1].audit.reset();
    refresh_magic_stock_list(settlement_window);
    wchar_t row[512]{};
    HWND list = GetDlgItem(settlement_window, kMagicStockList);
    RECT stock_rect{}, description_rect{}, remove_rect{}, footer_rect{}, client_rect{};
    GetWindowRect(list, &stock_rect);
    GetWindowRect(GetDlgItem(settlement_window, kInventoryDescription), &description_rect);
    GetWindowRect(GetDlgItem(settlement_window, kRemoveMagicStock), &remove_rect);
    GetWindowRect(GetDlgItem(settlement_window, kApplySettlements), &footer_rect);
    GetClientRect(list, &client_rect);
    const auto row_height = SendMessageW(list, LB_GETITEMHEIGHT, 0, 0);
    std::printf("stock client height=%ld row height=%lld\n", client_rect.bottom, static_cast<long long>(row_height));
    assert(row_height > 0 && client_rect.bottom >= 4 * row_height);
    assert(description_rect.bottom < stock_rect.top && stock_rect.bottom < remove_rect.top
        && remove_rect.bottom < footer_rect.top);
    SendMessageW(list, LB_GETTEXT, 0, reinterpret_cast<LPARAM>(row));
    std::printf("audited pending row: %ls\n", row);
    assert(std::wstring(row).find(L"Wondrous items") != std::wstring::npos);
    SendMessageW(list, LB_GETTEXT, 1, reinterpret_cast<LPARAM>(row));
    std::printf("legacy pending row: %ls\n", row);
    assert(std::wstring(row).find(L"category unknown") != std::wstring::npos);
    // An existing audit with an empty category must be just as explicit, without mutating it.
    displayed[1].audit = other.audit;
    displayed[1].audit->category.clear();
    const auto before_empty_category = displayed[1];
    const auto live_before_display = pkkm::serialize_kingdom(kingdom);
    refresh_magic_stock_list(settlement_window);
    SendMessageW(list, LB_GETTEXT, 1, reinterpret_cast<LPARAM>(row));
    assert(std::wstring(row).find(L"category unknown") != std::wstring::npos);
    assert(stock_snapshot_matches(displayed[1], before_empty_category));
    assert(pkkm::serialize_kingdom(kingdom) == live_before_display);
    displayed[1].audit.reset();

    // The stock list must distinguish an unknown price from a known zero price.
    const auto original_price_display_stock = displayed[1];
    displayed[1].state = "generated";
    displayed[1].item_name = "TEST ONLY - unknown price";
    displayed[1].price_known = false;
    displayed[1].price_gp = 0;
    const auto unknown_price_display_stock = displayed[1];
    refresh_magic_stock_list(settlement_window);
    SendMessageW(list, LB_GETTEXT, 1, reinterpret_cast<LPARAM>(row));
    assert(std::wstring(row).find(L"price unknown") != std::wstring::npos);
    assert(stock_snapshot_matches(displayed[1], unknown_price_display_stock));
    assert(pkkm::serialize_kingdom(kingdom) == live_before_display);

    displayed[1].item_name = "TEST ONLY - zero price";
    displayed[1].price_known = true;
    const auto zero_price_display_stock = displayed[1];
    refresh_magic_stock_list(settlement_window);
    SendMessageW(list, LB_GETTEXT, 1, reinterpret_cast<LPARAM>(row));
    assert(std::wstring(row).find(L"0 gp") != std::wstring::npos);
    assert(std::wstring(row).find(L"price unknown") == std::wstring::npos);
    assert(stock_snapshot_matches(displayed[1], zero_price_display_stock));
    assert(pkkm::serialize_kingdom(kingdom) == live_before_display);
    displayed[1] = original_price_display_stock;
    refresh_magic_stock_list(settlement_window);


    // A legacy settlement must be applied once so its stable ID is created
    // before the pending-stock resolver captures a target context.
    const auto saved_legacy_guard_kingdom = kingdom;
    const auto saved_legacy_guard_draft = settlement_draft;
    const bool saved_legacy_guard_dirty = dirty;
    kingdom.settlements[0].id.clear();
    settlement_draft = kingdom.settlements;
    settlement_active_index = 0;
    capture_settlement_apply_baseline();
    refresh_settlement_form(settlement_window);
    SendMessageW(list, LB_SETCURSEL, 0, 0);
    const auto legacy_before_preview = pkkm::serialize_kingdom(kingdom);
    HHOOK legacy_guard_hook = SetWindowsHookExW(WH_CBT, close_legacy_guard_message_box,
        nullptr, GetCurrentThreadId());
    assert(legacy_guard_hook);
    SendMessageW(settlement_window, WM_COMMAND,
        MAKEWPARAM(kPreviewManualStockSpell, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kPreviewManualStockSpell)));
    UnhookWindowsHookEx(legacy_guard_hook);
    assert(legacy_guard_message_box_text.find(L"Apply") != std::wstring::npos);
    assert(!manual_stock_window);
    assert(pkkm::serialize_kingdom(kingdom) == legacy_before_preview);
    assert(stock_snapshot_matches(kingdom.settlements[0].random_magic_item_stock[0],
        settlement_draft[0].random_magic_item_stock[0]));

    SendMessageW(settlement_window, WM_COMMAND,
        MAKEWPARAM(kApplySettlements, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kApplySettlements)));
    assert(!kingdom.settlements[0].id.empty());
    SendMessageW(list, LB_SETCURSEL, 0, 0);
    SendMessageW(settlement_window, WM_COMMAND,
        MAKEWPARAM(kPreviewManualStockSpell, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kPreviewManualStockSpell)));
    HWND legacy_guard_dialog = manual_stock_window;
    assert(legacy_guard_dialog && IsWindow(legacy_guard_dialog));
    SendMessageW(legacy_guard_dialog, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(legacy_guard_dialog, kManualStockCancel)));
    assert(!IsWindow(legacy_guard_dialog));

    kingdom = saved_legacy_guard_kingdom;
    settlement_draft = saved_legacy_guard_draft;
    dirty = saved_legacy_guard_dirty;
    settlement_active_index = 0;
    capture_settlement_apply_baseline();
    refresh_settlement_form(settlement_window);
    if (argc >= 3) {
        const auto saved_kingdom = kingdom;
        const auto saved_draft = settlement_draft;
        const auto loaded = pkkm::load(argv[2]);
        kingdom = loaded;
        settlement_draft = loaded.settlements;
        auto found = std::find_if(settlement_draft.begin(), settlement_draft.end(),
            [](const auto& entry) { return entry.name == "Dushnozl"; });
        assert(found != settlement_draft.end());
        settlement_active_index = static_cast<int>(found - settlement_draft.begin());
        refresh_magic_stock_list(settlement_window);
        const auto before = pkkm::serialize_kingdom(kingdom);
        bool seen = false;
        for (size_t i = 0; i < found->random_magic_item_stock.size(); ++i) {
            const auto& entry = found->random_magic_item_stock[i];
            if (entry.tier == "medium" && entry.slot_index == 1) {
                assert(entry.audit && entry.audit->category == "Wondrous items");
                SendMessageW(list, LB_GETTEXT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(row));
                std::printf("Dushnozl saved row: %ls\n", row);
                assert(std::wstring(row).find(L"Wondrous items") != std::wstring::npos);
                seen = true;
            }
        }
        assert(seen && pkkm::serialize_kingdom(kingdom) == before);
        if (argc == 4) try {
            std::fprintf(stderr, "fixture: begin\n");
            const size_t city_index = static_cast<size_t>(settlement_active_index);
            const auto& original_city = loaded.settlements[city_index];
            const auto target_it = std::find_if(original_city.random_magic_item_stock.begin(),
                original_city.random_magic_item_stock.end(), [](const auto& entry) {
                    return entry.tier == "medium" && entry.slot_index == 1;
                });
            const size_t target_index = static_cast<size_t>(target_it - original_city.random_magic_item_stock.begin());
            assert(target_it != original_city.random_magic_item_stock.end() && target_it->audit);
            const auto audit = *target_it->audit;
            std::fprintf(stderr, "fixture: refresh form\n");
            refresh_settlement_form(settlement_window);
            std::fprintf(stderr, "fixture: open resolution\n");
            SendMessageW(list, LB_SETCURSEL, static_cast<WPARAM>(target_index), 0);
            open_pending_spell_preview(settlement_window);
            HWND dialog = manual_stock_window; assert(dialog);
            std::fprintf(stderr, "fixture: opened\n");
            SetWindowTextW(GetDlgItem(dialog, kManualStockName), L"TEST ONLY - manual item");
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
                reinterpret_cast<LPARAM>(GetDlgItem(dialog, kManualStockCancel)));
            std::fprintf(stderr, "fixture: cancelled dialog\n");
            assert(!IsWindow(dialog) && pkkm::serialize_kingdom(kingdom) == before);
            assert(settlement_state_matches(settlement_draft[city_index], original_city));
            std::fprintf(stderr, "fixture: reopen for stage\n");
            open_pending_spell_preview(settlement_window);
            dialog = manual_stock_window; assert(dialog);
            SetWindowTextW(GetDlgItem(dialog, kManualStockName), L"TEST ONLY - manual item");
            SetWindowTextW(GetDlgItem(dialog, kManualStockPrice), L"1234");
            SetWindowTextW(GetDlgItem(dialog, kManualStockProvenance), L"TEST ONLY - GM supplied");
            std::fprintf(stderr, "fixture: dispatch stage\n");
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED),
                reinterpret_cast<LPARAM>(GetDlgItem(dialog, kManualStockCommit)));
            std::fprintf(stderr, "fixture: stage dispatched\n");
            assert(!IsWindow(dialog) && pkkm::serialize_kingdom(kingdom) == before);
            const auto& staged = settlement_draft[city_index].random_magic_item_stock[target_index];
            assert(staged.state == "generated" && staged.item_name == "TEST ONLY - manual item");
            cancel_settlement_manager(settlement_window);
            assert(pkkm::serialize_kingdom(kingdom) == before);
            auto discarded_draft = kingdom;
            discarded_draft.settlements = settlement_draft;
            assert(pkkm::serialize_kingdom(discarded_draft) == before);
            SendMessageW(list, LB_SETCURSEL, static_cast<WPARAM>(target_index), 0);
            open_pending_spell_preview(settlement_window);
            dialog = manual_stock_window; assert(dialog);
            SetWindowTextW(GetDlgItem(dialog, kManualStockName), L"TEST ONLY - manual item");
            SetWindowTextW(GetDlgItem(dialog, kManualStockPrice), L"1234");
            SetWindowTextW(GetDlgItem(dialog, kManualStockProvenance), L"TEST ONLY - GM supplied");
            std::fprintf(stderr, "fixture: dispatch stage\n");
            SendMessageW(dialog, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED),
                reinterpret_cast<LPARAM>(GetDlgItem(dialog, kManualStockCommit)));
            std::fprintf(stderr, "fixture: stage dispatched\n");
            assert(!IsWindow(dialog) && pkkm::serialize_kingdom(kingdom) == before);
            std::fprintf(stderr, "fixture: dispatch apply\n");
            SendMessageW(settlement_window, WM_COMMAND, MAKEWPARAM(kApplySettlements, BN_CLICKED),
                reinterpret_cast<LPARAM>(GetDlgItem(settlement_window, kApplySettlements)));
            std::fprintf(stderr, "fixture: apply dispatched\n");
            std::fprintf(stderr, "fixture: check applied item and audit\n");
            const auto& applied = kingdom.settlements[city_index].random_magic_item_stock[target_index];
            assert(applied.state == "generated" && applied.item_name == "TEST ONLY - manual item");
            assert(applied.price_known && applied.price_gp == 1234 && applied.resolution_kind == "manual");
            assert(applied.resolution_provenance == "TEST ONLY - GM supplied");
            assert(applied.audit && applied.audit->seed == audit.seed && applied.audit->category == audit.category
                && applied.audit->category_roll == audit.category_roll && applied.audit->item_roll == audit.item_roll
                && applied.audit->source_profile == audit.source_profile && applied.audit->variant == audit.variant);
            assert(kingdom.settlements[city_index].random_magic_item_history.size() ==
                original_city.random_magic_item_history.size() + 1);
            // Compare the full serialized document, not the intentionally partial UI comparator.
            auto expected_json = nlohmann::json::parse(before);
            auto& expected_city = expected_json["settlements"][city_index];
            auto& expected_stock = expected_city["random_magic_item_stock"][target_index];
            expected_city["random_magic_item_history"].push_back(expected_stock);
            expected_stock["state"] = "generated";
            expected_stock["item_name"] = "TEST ONLY - manual item";
            expected_stock["price_gp"] = 1234;
            expected_stock["resolution_kind"] = "manual";
            expected_stock["resolution_provenance"] = "TEST ONLY - GM supplied";
            expected_stock["last_changed_turn"] = expected_json["turn"];
            const auto actual_json = nlohmann::json::parse(pkkm::serialize_kingdom(kingdom));
            if (actual_json != expected_json)
                std::fprintf(stderr, "fixture full document diff: %s\n", nlohmann::json::diff(expected_json, actual_json).dump().c_str());
            assert(actual_json == expected_json);
            std::fprintf(stderr, "fixture: check untouched stock\n");
            for (size_t i = 0; i < original_city.random_magic_item_stock.size(); ++i)
                if (i != target_index) assert(stock_snapshot_matches(original_city.random_magic_item_stock[i],
                    kingdom.settlements[city_index].random_magic_item_stock[i]));
            assert(std::string(argv[2]) != std::string(argv[3]));
            std::fprintf(stderr, "fixture: save and reload\n");
            pkkm::save(kingdom, argv[3]);
            std::fprintf(stderr, "fixture: saved, loading\n");
            const auto reloaded = pkkm::load(argv[3]);
            std::fprintf(stderr, "fixture: loaded, comparing\n");
            const auto roundtrip = pkkm::serialize_kingdom(reloaded);
            std::fprintf(stderr, "fixture: reloaded serialization complete\n");
            const auto applied_bytes = pkkm::serialize_kingdom(kingdom);
            std::fprintf(stderr, "fixture: live serialization complete\n");
            if (roundtrip != applied_bytes) {
                const auto pos = std::mismatch(roundtrip.begin(), roundtrip.end(), applied_bytes.begin(), applied_bytes.end());
                const auto n = static_cast<size_t>(pos.first - roundtrip.begin());
                std::fprintf(stderr, "roundtrip mismatch at %zu: before %.180s | after %.180s\n", n,
                    applied_bytes.c_str() + std::min(n, applied_bytes.size()), roundtrip.c_str() + std::min(n, roundtrip.size()));
                return 2;
            }
            std::puts("PASS: saved fixture cancel, stage, apply and file reload; audit and other stocks preserved");
        } catch (const std::exception& error) {
            std::fprintf(stderr, "saved fixture exception: %s\n", error.what());
            return 1;
        }
        kingdom = saved_kingdom;
        settlement_draft = saved_draft;
        settlement_active_index = 0;
        refresh_settlement_form(settlement_window);
    }

    settlement_draft[0] = city;
    refresh_magic_stock_list(settlement_window);
    SendMessageW(list, LB_SETCURSEL, 0, 0);
    open_pending_spell_preview(settlement_window); assert(manual_stock_window);
    HWND stage = nullptr;
    EnumChildWindows(manual_stock_window, find_stage, reinterpret_cast<LPARAM>(&stage));
    std::printf("manual stock Stage Resolution present=%d\n", stage != nullptr);
    if (!stage) { DestroyWindow(manual_stock_window); DestroyWindow(settlement_window); return 1; }
    HWND stock = manual_stock_window;
    HWND cancel = GetDlgItem(stock, kManualStockCancel);
    assert(cancel && GetDlgItem(stock, kManualStockName) && GetDlgItem(stock, kManualStockPrice)
        && GetDlgItem(stock, kManualStockProvenance));
    for (int id : {kManualStockName, kManualStockPrice, kManualStockProvenance})
        assert((GetWindowLongPtrW(GetDlgItem(stock, id), GWL_STYLE) & WS_TABSTOP) != 0);
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"GM item");
    SetWindowTextW(GetDlgItem(stock, kManualStockPrice), L"1000");
    SetWindowTextW(GetDlgItem(stock, kManualStockProvenance), L"GM supplied");
    const auto live_before = pkkm::serialize_kingdom(kingdom);
    // Invalid user input must remain editable without staging any changes.
    const auto assert_rejected_input = [&](const wchar_t* name, const wchar_t* price, const wchar_t* provenance) {
        SetWindowTextW(GetDlgItem(stock, kManualStockName), name);
        SetWindowTextW(GetDlgItem(stock, kManualStockPrice), price);
        SetWindowTextW(GetDlgItem(stock, kManualStockProvenance), provenance);
        SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
        assert(IsWindow(stock) && manager_text(stock, kManualStockSpellStatus).find(L"Not staged:") == 0);
        assert(manager_text(stock, kManualStockName) == name && manager_text(stock, kManualStockPrice) == price
            && manager_text(stock, kManualStockProvenance) == provenance);
        assert(settlement_state_matches(settlement_draft[0], city) && pkkm::serialize_kingdom(kingdom) == live_before);
    };
    assert_rejected_input(L"GM item", L"1000junk", L"GM supplied");
    assert_rejected_input(L"GM item", L"-1", L"GM supplied");
    assert_rejected_input(L"GM item", L"1000", L"");
    assert_rejected_input(L"", L"1000", L"GM supplied");
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"GM item");
    SetWindowTextW(GetDlgItem(stock, kManualStockPrice), L"1000");
    SetWindowTextW(GetDlgItem(stock, kManualStockProvenance), L"GM supplied");
    // Simulate a document replacement with identical content, then a path change.
    const auto original_generation = document_generation;
    ++document_generation;
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution");
    assert(manager_text(stock, kManualStockName) == L"GM item" && pkkm::serialize_kingdom(kingdom) == live_before);
    document_generation = original_generation;
    const auto original_path = current_path;
    current_path = L"C:\\TEST-ONLY-different-document.json";
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution");
    assert(manager_text(stock, kManualStockName) == L"GM item" && pkkm::serialize_kingdom(kingdom) == live_before);
    current_path = original_path;
    const auto original_name = kingdom.name;
    kingdom.name = "TEST ONLY - changed live document";
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && kingdom.name == "TEST ONLY - changed live document");
    assert(settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution"
        && manager_text(stock, kManualStockName) == L"GM item");
    kingdom.name = original_name;
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, EN_CHANGE), reinterpret_cast<LPARAM>(stage));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(cancel));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED), 0);
    assert(IsWindow(stock) && settlement_state_matches(settlement_draft[0], city));
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    SetWindowTextW(GetDlgItem(settlement_window, kSettlementDistricts), L"0junk");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && settlement_state_matches(settlement_draft[0], city));
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    SetWindowTextW(GetDlgItem(settlement_window, kSettlementDistricts), L"0");
    settlement_draft[0].random_magic_item_stock[1].audit->seed++;
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && settlement_draft[0].random_magic_item_stock[1].audit->seed == other.audit->seed + 1);
    assert(settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution");
    settlement_draft[0] = city;
    settlement_draft[0].random_magic_item_history.push_back(other);
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && !settlement_draft[0].random_magic_item_history.empty());
    settlement_draft[0] = city;
    kingdom.settlements[0].random_magic_item_stock[1].audit->seed++;
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && kingdom.settlements[0].random_magic_item_stock[1].audit->seed == other.audit->seed + 1);
    kingdom.settlements[0] = city;
    settlement_draft[0].population = 7;
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(IsWindow(stock) && settlement_draft[0].population == 7);
    assert(settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution");
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    settlement_draft[0] = city;
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED), reinterpret_cast<LPARAM>(cancel));
    assert(!IsWindow(stock) && settlement_state_matches(settlement_draft[0], city));
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    open_pending_spell_preview(settlement_window); stock = manual_stock_window; assert(stock);
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"GM item");
    SetWindowTextW(GetDlgItem(stock, kManualStockPrice), L"1000");
    SetWindowTextW(GetDlgItem(stock, kManualStockProvenance), L"GM supplied");
    stage = GetDlgItem(stock, kManualStockCommit);
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(!IsWindow(stock));
    const auto& resolved = settlement_draft[0].random_magic_item_stock[0];
    assert(resolved.state == "generated" && resolved.item_name == "GM item" && resolved.price_gp == 1000);
    assert(resolved.resolution_kind == "manual" && resolved.resolution_provenance == "GM supplied");
    assert(resolved.audit && resolved.audit->metamagic_rod == nested_expected
        && !settlement_draft[0].random_magic_item_history.empty()
        && settlement_draft[0].random_magic_item_history.back().audit->metamagic_rod == nested_expected);
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    cancel_settlement_manager(settlement_window);
    assert(settlement_state_matches(settlement_draft[0], city));
    assert(pkkm::serialize_kingdom(kingdom) == live_before);
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
    open_pending_spell_preview(settlement_window); stock = manual_stock_window; assert(stock);
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"Applied item");
    SetWindowTextW(GetDlgItem(stock, kManualStockProvenance), L"GM supplied");
    stage = GetDlgItem(stock, kManualStockCommit);
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED), reinterpret_cast<LPARAM>(stage));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == live_before);
    assert(apply_settlement_manager(settlement_window));
    assert(kingdom.settlements[0].random_magic_item_stock[0].item_name == "Applied item");
    assert(!kingdom.settlements[0].random_magic_item_stock[0].price_known);
    assert(kingdom.settlements[0].random_magic_item_stock[0].audit->metamagic_rod == nested_expected);
    assert(kingdom.settlements[0].random_magic_item_history.back().audit->metamagic_rod == nested_expected);
    const auto nested_save = std::filesystem::current_path() /
        ("pkkm-nested-stage-test-" + std::to_string(GetCurrentProcessId()) + ".json");
    assert(!std::filesystem::exists(nested_save));
    pkkm::save(kingdom, nested_save.u8string());
    const auto nested_reloaded = pkkm::load(nested_save.u8string());
    assert(pkkm::serialize_kingdom(nested_reloaded) == pkkm::serialize_kingdom(kingdom));
    assert(nested_reloaded.settlements[0].random_magic_item_stock[0].audit->metamagic_rod == nested_expected);
    assert(nested_reloaded.settlements[0].random_magic_item_history.back().audit->metamagic_rod == nested_expected);
    assert(std::filesystem::remove(nested_save));
    // Exercise a real major-tier Wand preview through the native control path.

    pkkm::Settlement major_city; major_city.name = "Major preview fixture"; major_city.id = "major.preview";
    pkkm::SettlementMagicItemPreview major_slots{}; major_slots.major_slots = 1;
    pkkm::RandomMagicItemCatalogReference captured; captured.source_profile = "d20pfsrd-all-captured";
    std::uint64_t major_seed = 0;
    for (std::uint64_t seed = 1; seed < 10000; ++seed) {
        major_city.random_magic_item_stock.clear();
        pkkm::apply_random_magic_item_upkeep(major_city, major_slots, captured, seed, 1);
        const auto& entry = major_city.random_magic_item_stock.at(0);
        if (entry.state == "manual_resolution" && entry.audit && entry.audit->category == "Wands") {
            major_seed = seed; break;
        }
    }
    assert(major_seed != 0);
    kingdom = {}; kingdom.spell_item_source_profile = pkkm::SpellItemProfile::D20PFSRD;
    kingdom.settlements = {major_city}; settlement_draft = kingdom.settlements;
    settlement_active_index = 0; refresh_settlement_form(settlement_window);
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
    const auto major_before = pkkm::serialize_kingdom(kingdom);
    if (const char* fixture_path = std::getenv("PKKM_MAJOR_PREVIEW_FIXTURE")) {
        assert(!std::filesystem::exists(std::filesystem::u8path(fixture_path)));
        pkkm::save(kingdom, fixture_path);
        assert(pkkm::serialize_kingdom(pkkm::load(fixture_path)) == major_before);
        std::printf("major fixture saved: %s\n", fixture_path);
    }
    const auto major_draft_before = settlement_draft[0];
    open_pending_spell_preview(settlement_window);
    stock = manual_stock_window; assert(stock);
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"100");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    const auto preview = manager_text(stock, kManualStockSpellPreview);
    const auto source = manager_text(stock, kManualStockSpellStatus);
    std::printf("major wand seed=%llu preview=%ls source=%ls\n",
        static_cast<unsigned long long>(major_seed), preview.c_str(), source.c_str());
    assert(preview.find(L"Spell level 4") != std::wstring::npos
        && preview.find(L"spell_selection_required") != std::wstring::npos);
    assert(source == L"https://www.d20pfsrd.com/magic-items/wands/");
    assert(manager_text(stock, kManualStockName).empty() && manager_text(stock, kManualStockPrice).empty()
        && manager_text(stock, kManualStockProvenance).empty());
    assert(pkkm::serialize_kingdom(kingdom) == major_before
        && settlement_state_matches(settlement_draft[0], major_draft_before));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCancel)));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == major_before);
    // Exercise the same native preview control with a real pending rod parent.
    const auto rod_tables = pkkm::load_magic_item_tables();
    const auto nested_tables = pkkm::load_metamagic_rod_tables();
    pkkm::Settlement rod_city; rod_city.name = "Rod preview fixture"; rod_city.id = "rod.preview";
    pkkm::SettlementMagicItemPreview rod_slots{}; rod_slots.medium_slots = 1;
    bool rod_found = false;
    for (std::uint64_t seed = 1; seed < 10000 && !rod_found; ++seed) {
        rod_city.random_magic_item_stock.clear();
        pkkm::apply_capture_magic_item_upkeep(rod_city, rod_slots, rod_tables, "d20pfsrd-magic-item-tables-v1", seed, 1);
        const auto& item = rod_city.random_magic_item_stock[0];
        rod_found = item.state == "manual_resolution" && item.audit && item.audit->capture
            && item.audit->category == "Rods" && pkkm::preview_metamagic_rod(rod_tables, nested_tables,
                item.audit->capture->profile, item.audit->variant + "-medium", item.audit->item_roll, 4).has_value();
    }
    assert(rod_found);
    assert(manager_text(settlement_window, kPreviewManualStockSpell) == L"Resolve Pending...");
    kingdom = {}; kingdom.settlements = {rod_city}; settlement_draft = kingdom.settlements;
    settlement_active_index = 0; refresh_settlement_form(settlement_window);
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
    const auto rod_before = pkkm::serialize_kingdom(kingdom);
    if (const char* fixture_path = std::getenv("PKKM_ROD_PREVIEW_FIXTURE")) {
        assert(!std::filesystem::exists(std::filesystem::u8path(fixture_path)));
        pkkm::save(kingdom, fixture_path);
        assert(pkkm::serialize_kingdom(pkkm::load(fixture_path)) == rod_before);
        std::printf("rod fixture saved: %s\n", fixture_path);
    }
    const auto rod_draft_before = settlement_draft[0];
    const auto& parent_audit = *rod_city.random_magic_item_stock[0].audit;
    const auto expected = pkkm::preview_metamagic_rod(rod_tables, nested_tables, parent_audit.capture->profile,
        parent_audit.variant + "-medium", parent_audit.item_roll, 4);
    assert(expected);
    open_pending_spell_preview(settlement_window); stock = manual_stock_window; assert(stock);
    RECT source_rect{}, item_rect{};
    GetWindowRect(GetDlgItem(stock, kManualStockSpellStatus), &source_rect);
    GetWindowRect(GetDlgItem(stock, kManualStockName), &item_rect);
    assert(source_rect.bottom - source_rect.top >= 42 && source_rect.bottom < item_rect.top);
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"4");
    assert(manager_text(stock, kManualStockSpellRun) == L"Preview d100");
    const HWND preview_button = GetDlgItem(stock, kManualStockSpellRun);
    RECT preview_client{}; GetClientRect(preview_button, &preview_client);
    const HDC preview_dc = GetDC(preview_button);
    const auto old_font = SelectObject(preview_dc, reinterpret_cast<HFONT>(SendMessageW(preview_button, WM_GETFONT, 0, 0)));
    SIZE label_size{}; assert(GetTextExtentPoint32W(preview_dc, L"Preview d100", 12, &label_size));
    SelectObject(preview_dc, old_font); ReleaseDC(preview_button, preview_dc);
    assert(preview_client.right - preview_client.left >= label_size.cx + 16);
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    const auto rod_preview = manager_text(stock, kManualStockSpellPreview);
    const auto rod_source = manager_text(stock, kManualStockSpellStatus);
    assert(rod_preview.find(widen(expected->nested.name)) != std::wstring::npos);
    assert(rod_preview.find(L"pending") != std::wstring::npos);
    assert(rod_source.find(L"capture-unverified") != std::wstring::npos);
    assert(rod_source.find(widen(expected->nested_source_url)) != std::wstring::npos);
    const HWND stage_roll = GetDlgItem(stock, 6755);
    assert(stage_roll && manager_text(stock, 6755) == L"Stage Roll");
    RECT stage_client{}; assert(GetClientRect(stage_roll, &stage_client));
    const HDC stage_dc = GetDC(stage_roll);
    const auto old_stage_font = SelectObject(stage_dc, reinterpret_cast<HFONT>(SendMessageW(stage_roll, WM_GETFONT, 0, 0)));
    SIZE stage_size{}; assert(GetTextExtentPoint32W(stage_dc, L"Stage Roll", 10, &stage_size));
    SelectObject(stage_dc, old_stage_font); ReleaseDC(stage_roll, stage_dc);
    assert(stage_client.right - stage_client.left >= stage_size.cx + 16);
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"5");
    assert(manager_text(stock, kManualStockSpellPreview) == L"Roll changed; preview again.");
    assert(manager_text(stock, kManualStockSpellStatus).empty());
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    assert(manager_text(stock, kManualStockSpellPreview).find(L"pending") != std::wstring::npos);
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"Keep typed name");
    const auto original_rod_kingdom_name = kingdom.name;
    kingdom.name = "TEST ONLY - concurrent live change";
    const auto drifted_before = pkkm::serialize_kingdom(kingdom);
    SendMessageW(stock, WM_TIMER, 1, 0);
    assert(manager_text(stock, kManualStockSpellPreview) == L"Preview invalidated.");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCommit, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCommit)));
    assert(IsWindow(stock) && manager_text(stock, kManualStockName) == L"Keep typed name");
    assert(pkkm::serialize_kingdom(kingdom) == drifted_before && settlement_state_matches(settlement_draft[0], rod_draft_before));
    kingdom.name = original_rod_kingdom_name;
    assert(pkkm::serialize_kingdom(kingdom) == rod_before && settlement_state_matches(settlement_draft[0], rod_draft_before));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCancel)));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == rod_before);
    // Stage a roll, cancel the parent draft, then stage/apply and round-trip.
    auto open_rod = [&]() {
        SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
        open_pending_spell_preview(settlement_window);
        assert(manual_stock_window && IsWindow(manual_stock_window));
        return manual_stock_window;
    };
    const bool dirty_before_rod_stage = dirty;
    stock = open_rod();
    assert(!GetDlgItem(stock, kChestTierTestId) && !GetDlgItem(stock, kHeadTierTestId)
        && !GetDlgItem(stock, kFeetTierTestId));
    RECT rod_window_rect{};
    assert(GetWindowRect(stock, &rod_window_rect));
    assert(rod_window_rect.right - rod_window_rect.left == 520
        && rod_window_rect.bottom - rod_window_rect.top == 370);
    assert((GetWindowLongPtrW(stock, GWL_STYLE) & WS_VSCROLL) == 0);
    HWND roll_button = GetDlgItem(stock, 6755); assert(roll_button);
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"4");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == rod_before);
    assert(settlement_state_matches(settlement_draft[0], rod_draft_before));
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"101");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(!IsWindowEnabled(roll_button));
    assert(settlement_state_matches(settlement_draft[0], rod_draft_before));
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"4");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    assert(IsWindowEnabled(roll_button));
    kingdom.name += " drift";
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(IsWindow(stock) && settlement_state_matches(settlement_draft[0], rod_draft_before));
    kingdom.name = original_rod_kingdom_name;
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"5");
    assert(!IsWindowEnabled(roll_button));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(IsWindow(stock) && settlement_state_matches(settlement_draft[0], rod_draft_before));
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"4");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"typed but not staged");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(IsWindow(stock) && manager_text(stock, kManualStockName) == L"typed but not staged");
    assert(settlement_state_matches(settlement_draft[0], rod_draft_before));
    SetWindowTextW(GetDlgItem(stock, kManualStockName), L"");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCommit)));
    assert(IsWindow(stock) && settlement_state_matches(settlement_draft[0], rod_draft_before));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(roll_button));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == rod_before);
    assert(dirty == dirty_before_rod_stage);
    wchar_t staged_title[256]{}; GetWindowTextW(settlement_window, staged_title, 256);
    assert(std::wstring(staged_title).find(L"Roll staged; Apply, then Save") != std::wstring::npos);
    wchar_t stock_row[512]{};
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_GETTEXT, 0, reinterpret_cast<LPARAM>(stock_row));
    assert(std::wstring(stock_row).find(L"roll staged: Apply") != std::wstring::npos);
    auto assert_indicator_visible = [&](const wchar_t* indicator) {
        const std::wstring row(stock_row);
        const auto pos = row.find(indicator); assert(pos != std::wstring::npos);
        const auto category = row.find(L"category:");
        assert(category != std::wstring::npos && pos < category);
        const auto pending = row.find(L"pending"); assert(pending != std::wstring::npos && pending < pos);
        const auto visible_prefix = row.substr(0, pos + std::wcslen(indicator));
        HWND list = GetDlgItem(settlement_window, kMagicStockList);
        RECT bounds{}; assert(GetClientRect(list, &bounds));
        HDC dc = GetDC(list); assert(dc);
        const auto font = reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0));
        const auto old = font ? SelectObject(dc, font) : nullptr;
        SIZE text{}; assert(GetTextExtentPoint32W(dc, visible_prefix.c_str(), static_cast<int>(visible_prefix.size()), &text));
        if (old) SelectObject(dc, old);
        ReleaseDC(list, dc);
        assert(text.cx + 16 <= bounds.right - bounds.left);
    };
    assert_indicator_visible(L"roll staged: Apply");
    const auto staged_audit = settlement_draft[0].random_magic_item_stock[0].audit->metamagic_rod;
    assert(staged_audit && staged_audit->roll == 4 && staged_audit->outcome == expected->nested.name);
    auto expected_rod_draft = rod_draft_before;
    expected_rod_draft.random_magic_item_stock[0].audit->metamagic_rod = staged_audit;
    assert(settlement_state_matches(settlement_draft[0], expected_rod_draft));
    assert(settlement_draft[0].random_magic_item_stock[0].state == "manual_resolution");
    cancel_settlement_manager(settlement_window);
    assert(settlement_state_matches(settlement_draft[0], rod_draft_before));
    assert(pkkm::serialize_kingdom(kingdom) == rod_before);
    stock = open_rod();
    SetWindowTextW(GetDlgItem(stock, kManualStockSpellRoll), L"4");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockSpellRun, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockSpellRun)));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6755, BN_CLICKED), reinterpret_cast<LPARAM>(GetDlgItem(stock, 6755)));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == rod_before);
    assert(apply_settlement_manager(settlement_window));
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_GETTEXT, 0, reinterpret_cast<LPARAM>(stock_row));
    assert_indicator_visible(L"roll recorded");
    assert(kingdom.settlements[0].random_magic_item_stock[0].audit->metamagic_rod == staged_audit);
    const auto rod_save = std::filesystem::current_path() /
        ("pkkm-staged-rod-" + std::to_string(GetCurrentProcessId()) + ".json");
    assert(!std::filesystem::exists(rod_save));
    pkkm::save(kingdom, rod_save.u8string());
    const auto restored_rod = pkkm::load(rod_save.u8string());
    assert(pkkm::serialize_kingdom(restored_rod) == pkkm::serialize_kingdom(kingdom));
    assert(restored_rod.settlements[0].random_magic_item_stock[0].audit->metamagic_rod == staged_audit);
    assert(std::filesystem::remove(rod_save));
    stock = open_rod();
    assert(manager_text(stock, kManualStockSpellPreview).find(L"Recorded:") != std::wstring::npos);
    assert(!IsWindowEnabled(GetDlgItem(stock, 6755)));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCancel)));
    // Explicit eye-table lookup is read-only and leaves pending stock untouched.

    pkkm::Settlement eyes_city; eyes_city.name = "Eyes preview fixture"; eyes_city.id = "eyes.preview";
    bool eyes_pending_found = false;
    for (std::uint64_t seed = 1; seed < 10000 && !eyes_pending_found; ++seed) {
        eyes_city.random_magic_item_stock.clear();
        pkkm::apply_random_magic_item_upkeep(eyes_city, slots, catalog, seed, 1);
        const auto& candidate = eyes_city.random_magic_item_stock.at(0);
        eyes_pending_found = candidate.state == "manual_resolution" && candidate.audit
            && candidate.audit->category == "Wondrous items";
    }
    assert(eyes_pending_found);
    kingdom = {};
    kingdom.settlements = {eyes_city};
    settlement_draft = kingdom.settlements;
    settlement_active_index = 0;
    capture_settlement_apply_baseline();
    refresh_settlement_form(settlement_window);
    SendMessageW(GetDlgItem(settlement_window, kMagicStockList), LB_SETCURSEL, 0, 0);
    const auto eyes_live_before = pkkm::serialize_kingdom(kingdom);
    const auto eyes_draft_before = settlement_draft[0];
    open_pending_spell_preview(settlement_window);
    stock = manual_stock_window; assert(stock);
    const HWND eyes_tier = GetDlgItem(stock, 6760);
    const HWND eyes_roll = GetDlgItem(stock, 6761);
    const HWND eyes_preview_button = GetDlgItem(stock, 6762);
    const HWND eyes_status = GetDlgItem(stock, 6763);
    if (!eyes_tier || !eyes_roll || !eyes_preview_button || !eyes_status) {
        std::fputs("missing eyes reference controls\n", stderr);
        return 1;
    }
    const HWND hand_preview = GetDlgItem(stock, kManualStockHandPreview);
    const HWND wrists_tier_control = GetDlgItem(stock, kManualStockWristsTier);
    assert(hand_preview && wrists_tier_control);
    SetFocus(hand_preview);
    assert(GetFocus() == hand_preview);
    MSG tab_message{};
    tab_message.hwnd = hand_preview;
    tab_message.message = WM_KEYDOWN;
    tab_message.wParam = VK_TAB;
    assert(IsDialogMessageW(stock, &tab_message));
    manual_stock_ensure_focus_visible(stock);
    assert(GetFocus() == wrists_tier_control);
    RECT focus_client{}, focused_control{};
    assert(GetClientRect(stock, &focus_client) && GetWindowRect(wrists_tier_control, &focused_control));
    MapWindowPoints(nullptr, stock, reinterpret_cast<POINT*>(&focused_control), 2);
    assert(focused_control.top >= focus_client.top && focused_control.bottom <= focus_client.bottom);
    assert(SendMessageW(eyes_tier, CB_GETCOUNT, 0, 0) == 6);
    assert(!IsWindowVisible(GetDlgItem(stock, kManualStockSpellRollLabel)));
    const char* eyes_tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
        "greater-medium", "lesser-major", "greater-major"};
    for (int tier = 0; tier < 6; ++tier) {
        SendMessageW(eyes_tier, CB_SETCURSEL, tier, 0);
        for (int roll = 1; roll <= 100; ++roll) {
            SetWindowTextW(eyes_roll, std::to_wstring(roll).c_str());
            SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6762, BN_CLICKED), reinterpret_cast<LPARAM>(eyes_preview_button));
            const auto expected = pkkm::wondrous_eyes_reference(eyes_tiers[tier], roll);
            const auto eyes_text = manager_text(stock, 6763);
            assert(eyes_text.find(widen(expected.at("caption").get<std::string>())) != std::wstring::npos);
            assert(eyes_text.find(widen(expected.at("anchor").get<std::string>())) != std::wstring::npos);
            assert(eyes_text.find(widen(expected.at("source_url").get<std::string>())) != std::wstring::npos);
            assert(eyes_text.find(L"not stock routing") != std::wstring::npos);
            assert(eyes_text.find(L"No stock or audit changed") != std::wstring::npos);
            if (expected.at("row").is_null())
                assert(eyes_text.find(L"Unresolved source gap") != std::wstring::npos);
            else for (const auto& cell : expected.at("row").at("cells"))
                assert(eyes_text.find(widen(cell.at("text").get<std::string>())) != std::wstring::npos);
        }
    }
    for (const wchar_t* invalid_roll : {L"", L"0", L"101", L"abc"}) {
        SetWindowTextW(eyes_roll, invalid_roll);
        SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6762, BN_CLICKED), reinterpret_cast<LPARAM>(eyes_preview_button));
        assert(manager_text(stock, 6763).find(L"Preview unavailable") != std::wstring::npos);
    }
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6760, CBN_SELCHANGE), reinterpret_cast<LPARAM>(eyes_tier));
    assert(manager_text(stock, 6763).find(L"Inputs changed") != std::wstring::npos);
    test_wondrous_belt_preview(stock);
    test_wondrous_type_preview(stock);
    test_wondrous_type_preview_guards(stock);
    test_wondrous_body_preview(stock);
    test_wondrous_chest_preview(stock);
    test_wondrous_head_preview(stock);
    test_wondrous_feet_preview(stock);
    test_wondrous_neck_and_shoulders_preview(stock);
    test_wondrous_hand_and_wrists_preview(stock);
    manual_stock_preview_context_ready = false;
    SetWindowTextW(eyes_roll, L"1");
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(6762, BN_CLICKED), reinterpret_cast<LPARAM>(eyes_preview_button));
    assert(manager_text(stock, 6763).find(L"Preview unavailable") != std::wstring::npos);
    SendMessageW(stock, WM_VSCROLL, MAKEWPARAM(SB_BOTTOM, 0), 0);
    RECT eyes_client{}, eyes_tier_rect{}, eyes_roll_rect{}, eyes_button_rect{}, eyes_status_rect{};
    assert(GetClientRect(stock, &eyes_client) && GetWindowRect(eyes_tier, &eyes_tier_rect)
        && GetWindowRect(eyes_roll, &eyes_roll_rect) && GetWindowRect(eyes_preview_button, &eyes_button_rect)
        && GetWindowRect(eyes_status, &eyes_status_rect));
    MapWindowPoints(nullptr, stock, reinterpret_cast<POINT*>(&eyes_tier_rect), 2);
    MapWindowPoints(nullptr, stock, reinterpret_cast<POINT*>(&eyes_roll_rect), 2);
    MapWindowPoints(nullptr, stock, reinterpret_cast<POINT*>(&eyes_button_rect), 2);
    MapWindowPoints(nullptr, stock, reinterpret_cast<POINT*>(&eyes_status_rect), 2);
    SCROLLINFO scroll_measure{sizeof(scroll_measure), SIF_PAGE};
    assert(GetScrollInfo(stock, SB_VERT, &scroll_measure));
    std::fprintf(stderr, "Eyes at scroll bottom client=%ld tier=[%ld,%ld] roll=[%ld,%ld] button=[%ld,%ld] status=[%ld,%ld] scroll=%d page=%u\n",
        eyes_client.bottom, eyes_tier_rect.left, eyes_tier_rect.right, eyes_roll_rect.left, eyes_roll_rect.right,
        eyes_button_rect.left, eyes_button_rect.right, eyes_status_rect.top, eyes_status_rect.bottom,
        manual_stock_scroll_y, scroll_measure.nPage);
    assert(eyes_tier_rect.right <= eyes_roll_rect.left && eyes_roll_rect.right <= eyes_button_rect.left
        && eyes_status_rect.top >= eyes_button_rect.bottom && eyes_status_rect.top >= eyes_tier_rect.bottom
        && eyes_status_rect.bottom <= eyes_client.bottom);
    assert(pkkm::serialize_kingdom(kingdom) == eyes_live_before);
    assert(settlement_state_matches(settlement_draft[0], eyes_draft_before));
    SendMessageW(stock, WM_COMMAND, MAKEWPARAM(kManualStockCancel, BN_CLICKED),
        reinterpret_cast<LPARAM>(GetDlgItem(stock, kManualStockCancel)));
    assert(!IsWindow(stock) && pkkm::serialize_kingdom(kingdom) == eyes_live_before);
    open_pending_spell_preview(settlement_window);
    const HWND escape_window = manual_stock_window;
    assert(escape_window && IsWindow(escape_window));
    const HWND escape_target = GetDlgItem(escape_window, kManualStockName);
    assert(escape_target);
    SetFocus(escape_target);
    assert(GetFocus() == escape_target);
    MSG escape_message{};
    escape_message.hwnd = escape_target;
    escape_message.message = WM_KEYDOWN;
    escape_message.wParam = VK_ESCAPE;
    assert(IsDialogMessageW(escape_window, &escape_message));
    assert(!IsWindow(escape_window));
    assert(pkkm::serialize_kingdom(kingdom) == eyes_live_before);
    assert(settlement_state_matches(settlement_draft[0], eyes_draft_before));
    if (alternate_settlement_owner_for_type_test) {
        DestroyWindow(alternate_settlement_owner_for_type_test);
        alternate_settlement_owner_for_type_test = nullptr;
    }
    DestroyWindow(settlement_window);
    UnregisterClassW(stock_cls.lpszClassName, app_instance); UnregisterClassW(owner_cls.lpszClassName, app_instance);
    std::puts("PASS: Stage routing, stale rejection, draft-only resolution and cancel");
    return 0;
}
