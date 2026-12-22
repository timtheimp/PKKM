#include "pkkm/pending_weapon_preview.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <iostream>
using namespace pkkm;
using nlohmann::json;
static void require(bool b) { if (!b) throw std::runtime_error("weapon oracle failed"); }
template<class F> static void invalid(F f) { try { f(); } catch (const std::invalid_argument&) { return; } throw std::runtime_error("expected invalid argument"); }
int main() try {
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream in(root / "references/magic-item-link-inventory.json"), bind(root / "references/magic-item-lesser-minor-weapon-bindings.json");
    require(in.good() && bind.good());
    const auto inventory = json::parse(in), bindings = json::parse(bind);
    const auto& tables = inventory.at("pages").at(12).at("tables");
    SettlementMagicItemStock s; s.tier = "minor"; s.state = "manual_resolution"; s.source_table = "Weapons";
    s.audit = SettlementMagicItemAudit{42, 5, "Weapons", "lesser", 81, "d20pfsrd-all-captured", "mt19937_64-std-uniform-int-distribution-two-stream-v1"};
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        auto p = preview_pending_weapon(s);
        const auto& parentrow = tables.at(3).at("rows").at(parent <= 80 ? 1 : 2);
        require(json::parse(p.parent_row_json) == parentrow);
        require(json::parse(p.parent_provenance_json).at("binding") == bindings.at("bindings").at(0));
        require(p.status == (parent <= 80 ? WeaponPreviewStatus::unresolved_base_weapon : WeaponPreviewStatus::requires_specific_roll));
        if (parent <= 80) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
        for (int roll = 1; roll <= 100; ++roll) {
            int matches = 0;
            const auto& rows = tables.at(19).at("rows");
            for (std::size_t i = 1; i < rows.size(); ++i) {
                const auto range = rows.at(i).at("cells").at(0).at("text").get<std::string>();
                const auto sep = range.find("\xE2\x80\x94"); if (sep == std::string::npos) continue;
                int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
                if (roll < lo || roll > hi) continue;
                ++matches; auto r = preview_pending_weapon(s, roll);
                require(r.status == WeaponPreviewStatus::specific_weapon && r.nested_roll == roll);
                require(json::parse(r.parent_row_json) == parentrow && json::parse(r.item_row_json) == rows.at(i));
                auto provenance = json::parse(r.nested_provenance_json);
                require(provenance.at("binding") == bindings.at("bindings").at(1));
                require(provenance.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
                require(provenance.at("preserved_non_rolled_rows").at(0) == rows.at(4));
                require(!r.unresolved.empty());
            }
            require(matches == 1);
        }
    }
    // Independently match every greater-minor parent and nested roll against the captured inventory.
    std::ifstream greater_bind(root / "references/magic-item-other-weapon-bindings.json");
    require(greater_bind.good());
    const auto greater_binding = json::parse(greater_bind).at("pairs").at(0);
    s.audit->variant = "greater";
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        int parent_matches = 0;
        for (std::size_t i = 1; i < tables.at(4).at("rows").size(); ++i) {
            const auto& row = tables.at(4).at("rows").at(i);
            const auto range = row.at("cells").at(0).at("text").get<std::string>();
            const auto sep = range.find("\xE2\x80\x94");
            if (sep == std::string::npos || parent < std::stoi(range.substr(0, sep)) || parent > std::stoi(range.substr(sep + 3))) continue;
            ++parent_matches;
            auto p = preview_pending_weapon(s);
            require(json::parse(p.parent_row_json) == row);
            require(json::parse(p.parent_provenance_json).at("binding") == greater_binding.at("parent"));
            const bool specific = row.at("cells").at(1).at("text") == "Greater minor specific weapon";
            require(p.status == (specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon));
            if (!specific) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
            for (int roll = 1; roll <= 100; ++roll) {
                int matches = 0;
                for (std::size_t j = 1; j < tables.at(20).at("rows").size(); ++j) {
                    const auto& nested = tables.at(20).at("rows").at(j);
                    const auto r = nested.at("cells").at(0).at("text").get<std::string>();
                    const auto dash = r.find("\xE2\x80\x94");
                    if (dash == std::string::npos || roll < std::stoi(r.substr(0, dash)) || roll > std::stoi(r.substr(dash + 3))) continue;
                    ++matches;
                    const auto result = preview_pending_weapon(s, roll);
                    require(result.status == WeaponPreviewStatus::specific_weapon && result.nested_roll == roll);
                    require(json::parse(result.parent_row_json) == row && json::parse(result.item_row_json) == nested);
                    require(json::parse(result.nested_provenance_json).at("binding") == greater_binding.at("specific"));
                    require(!result.unresolved.empty());
                }
                require(matches == 1);
            }
        }
        require(parent_matches == 1);
    }
    // Exhaustive independent inventory oracle for lesser-medium parent and specific tables.
    std::ifstream other_bind(root / "references/magic-item-other-weapon-bindings.json");
    const auto other_bindings = json::parse(other_bind);
    const auto medium_binding = other_bindings.at("pairs").at(1);
    s.tier = "medium"; s.audit->variant = "lesser"; s.audit->category_roll = 11;
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        int parent_matches = 0;
        for (const auto& row : tables.at(5).at("rows")) {
            const auto range = row.at("cells").at(0).at("text").get<std::string>();
            const auto dash = range.find("\xE2\x80\x94");
            if (dash == std::string::npos || parent < std::stoi(range.substr(0, dash)) || parent > std::stoi(range.substr(dash + 3))) continue;
            ++parent_matches;
            const bool specific = parent >= 81;
            const auto p = preview_pending_weapon(s);
            require(json::parse(p.parent_row_json) == row);
            require(json::parse(p.parent_provenance_json).at("binding") == medium_binding.at("parent"));
            require(p.status == (specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon));
            if (!specific) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
            for (int roll = 1; roll <= 100; ++roll) {
                int matches = 0;
                const auto result = preview_pending_weapon(s, roll);
                require(result.nested_roll == roll && json::parse(result.parent_row_json) == row);
                auto provenance = json::parse(result.nested_provenance_json);
                require(provenance.at("binding") == medium_binding.at("specific"));
                require(provenance.at("inventory_file_sha256") == other_bindings.at("inventory_file_sha256"));
                require(provenance.at("preserved_non_rolled_rows").empty());
                for (const auto& nested : tables.at(21).at("rows")) {
                    const auto r = nested.at("cells").at(0).at("text").get<std::string>();
                    const auto d = r.find("\xE2\x80\x94");
                    if (d == std::string::npos || roll < std::stoi(r.substr(0, d)) || roll > std::stoi(r.substr(d + 3))) continue;
                    ++matches;
                    require(result.status == WeaponPreviewStatus::specific_weapon && json::parse(result.item_row_json) == nested);
                }
                if (roll >= 40 && roll <= 44) {
                    require(matches == 0 && result.status == WeaponPreviewStatus::unresolved_source_gap);
                    require(result.item_row_json.empty() && result.unresolved == "captured_specific_weapon_source_gap_40_44");
                } else require(matches == 1 && !result.unresolved.empty());
            }
        }
        require(parent_matches == 1);
    }
    // Greater-medium: compare every parent and nested roll to independently captured rows.
    const auto gm_binding = other_bindings.at("pairs").at(2);
    s.tier = "medium"; s.audit->variant = "greater"; s.audit->category_roll = 11;
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        int parent_matches = 0;
        for (const auto& row : tables.at(6).at("rows")) {
            const auto range = row.at("cells").at(0).at("text").get<std::string>();
            const auto dash = range.find("\xE2\x80\x94");
            if (dash == std::string::npos || parent < std::stoi(range.substr(0, dash)) || parent > std::stoi(range.substr(dash + 3))) continue;
            ++parent_matches;
            const bool specific = row.at("cells").at(1).at("text") == "Greater medium specific weapon";
            const auto p = preview_pending_weapon(s);
            require(json::parse(p.parent_row_json) == row);
            require(json::parse(p.parent_provenance_json).at("binding") == gm_binding.at("parent"));
            require(p.status == (specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon));
            if (!specific) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
            for (int roll = 1; roll <= 100; ++roll) {
                int matches = 0;
                const auto result = preview_pending_weapon(s, roll);
                require(result.nested_roll == roll && json::parse(result.parent_row_json) == row);
                const auto provenance = json::parse(result.nested_provenance_json);
                require(provenance.at("binding") == gm_binding.at("specific"));
                require(provenance.at("inventory_file_sha256") == other_bindings.at("inventory_file_sha256"));
                require(provenance.at("preserved_non_rolled_rows") == json::array({tables.at(22).at("rows").at(5), tables.at(22).at("rows").at(17)}));
                for (const auto& nested : tables.at(22).at("rows")) {
                    const auto r = nested.at("cells").at(0).at("text").get<std::string>();
                    const auto d = r.find("\xE2\x80\x94");
                    if (d == std::string::npos || roll < std::stoi(r.substr(0, d)) || roll > std::stoi(r.substr(d + 3))) continue;
                    ++matches;
                    require(result.status == WeaponPreviewStatus::specific_weapon && json::parse(result.item_row_json) == nested && !result.unresolved.empty());
                }
                require(matches == 1);
            }
        }
        require(parent_matches == 1);
    }
    // Exhaustive lesser-major oracle uses the independent captured inventory and bindings.
    const auto major_binding = other_bindings.at("pairs").at(3);
    s.tier = "major"; s.audit->variant = "lesser"; s.audit->category_roll = 11;
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        int parent_matches = 0;
        for (const auto& row : tables.at(7).at("rows")) {
            const auto range = row.at("cells").at(0).at("text").get<std::string>();
            const auto dash = range.find("\xE2\x80\x94");
            if (dash == std::string::npos || parent < std::stoi(range.substr(0, dash)) || parent > std::stoi(range.substr(dash + 3))) continue;
            ++parent_matches;
            const bool specific = row.at("cells").at(1).at("text") == "Lesser major specific weapon";
            const auto p = preview_pending_weapon(s);
            require(json::parse(p.parent_row_json) == row && json::parse(p.parent_provenance_json).at("binding") == major_binding.at("parent"));
            require(p.status == (specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon));
            if (!specific) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
            require(!p.nested_roll && p.item_row_json.empty());
            for (int roll = 1; roll <= 100; ++roll) {
                int matches = 0;
                const auto result = preview_pending_weapon(s, roll);
                require(result.nested_roll == roll && json::parse(result.parent_row_json) == row);
                const auto provenance = json::parse(result.nested_provenance_json);
                require(provenance.at("binding") == major_binding.at("specific") && provenance.at("inventory_file_sha256") == other_bindings.at("inventory_file_sha256"));
                for (const auto& nested : tables.at(23).at("rows")) {
                    const auto r = nested.at("cells").at(0).at("text").get<std::string>();
                    const auto d = r.find("\xE2\x80\x94");
                    if (d == std::string::npos || roll < std::stoi(r.substr(0, d)) || roll > std::stoi(r.substr(d + 3))) continue;
                    ++matches;
                    require(result.status == WeaponPreviewStatus::specific_weapon && json::parse(result.item_row_json) == nested && !result.unresolved.empty());
                }
                require(matches == 1);
            }
        }
        require(parent_matches == 1);
    }
    // Greater-major oracle: literal parent and nested rows from the independent capture.
    const auto greater_major_binding = other_bindings.at("pairs").at(4);
    s.tier = "major"; s.audit->variant = "greater"; s.audit->category_roll = 11;
    for (int parent = 1; parent <= 100; ++parent) {
        s.audit->item_roll = parent;
        int parent_matches = 0;
        for (const auto& row : tables.at(8).at("rows")) {
            const auto range = row.at("cells").at(0).at("text").get<std::string>();
            const auto dash = range.find("\xE2\x80\x94");
            if (dash == std::string::npos || parent < std::stoi(range.substr(0, dash)) || parent > std::stoi(range.substr(dash + 3))) continue;
            ++parent_matches;
            const bool specific = row.at("cells").at(1).at("text") == "Greater major specific weapon";
            const auto p = preview_pending_weapon(s);
            require(json::parse(p.parent_row_json) == row && json::parse(p.parent_provenance_json).at("binding") == greater_major_binding.at("parent"));
            require(p.status == (specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon));
            if (!specific) { invalid([&]{ preview_pending_weapon(s, 1); }); continue; }
            require(!p.nested_roll && p.item_row_json.empty());
            for (int roll = 1; roll <= 100; ++roll) {
                int matches = 0;
                const auto result = preview_pending_weapon(s, roll);
                require(result.nested_roll == roll && json::parse(result.parent_row_json) == row);
                const auto provenance = json::parse(result.nested_provenance_json);
                require(provenance.at("binding") == greater_major_binding.at("specific") && provenance.at("inventory_file_sha256") == other_bindings.at("inventory_file_sha256"));
                require(provenance.at("preserved_non_rolled_rows").empty());
                for (const auto& nested : tables.at(24).at("rows")) {
                    const auto r = nested.at("cells").at(0).at("text").get<std::string>();
                    const auto d = r.find("\xE2\x80\x94");
                    if (d == std::string::npos || roll < std::stoi(r.substr(0, d)) || roll > std::stoi(r.substr(d + 3))) continue;
                    ++matches;
                    require(result.status == WeaponPreviewStatus::specific_weapon && json::parse(result.item_row_json) == nested && !result.unresolved.empty());
                }
                require(matches == 1);
            }
        }
        require(parent_matches == 1);
    }
    s.tier = "minor"; s.audit->category_roll = 5;
    s.audit->variant = "lesser"; s.audit->item_roll = 81;
    for (int roll : {0, 101}) invalid([&]{ preview_pending_weapon(s, roll); });
    auto bad = s; bad.audit->category_roll = 1; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->source_profile = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->variant = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.tier = "medium"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.state = "generated"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit.reset(); invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->algorithm = "unknown"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.source_table = "Armor and shields"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->category = "Armor and shields"; invalid([&]{ preview_pending_weapon(bad); });
    for (int roll : {0, 101}) {
        bad = s; bad.audit->item_roll = roll; invalid([&]{ preview_pending_weapon(bad); });
        bad = s; bad.audit->category_roll = roll; invalid([&]{ preview_pending_weapon(bad); });
    }
    Kingdom k; Settlement city; city.name = "Weapon preview"; s.slot_index = 1; s.generated_turn = 1; s.last_changed_turn = 1; city.random_magic_item_stock.push_back(s); k.settlements.push_back(city);
    const auto before = serialize_kingdom(k); preview_pending_weapon(k.settlements[0].random_magic_item_stock[0], 1); require(before == serialize_kingdom(k));
    k.settlements[0].random_magic_item_stock[0].audit->variant = "greater";
    const auto greater_before = serialize_kingdom(k);
    preview_pending_weapon(k.settlements[0].random_magic_item_stock[0]);
    preview_pending_weapon(k.settlements[0].random_magic_item_stock[0], 100);
    for (int roll : {0, 101}) invalid([&]{ preview_pending_weapon(k.settlements[0].random_magic_item_stock[0], roll); });
    require(greater_before == serialize_kingdom(k));
    s.tier = "medium"; s.audit->category_roll = 11; s.audit->item_roll = 81;
    for (int category : {11, 20}) { s.audit->category_roll = category; require(preview_pending_weapon(s, 1).status == WeaponPreviewStatus::specific_weapon); }
    for (int category : {10, 21}) { bad = s; bad.audit->category_roll = category; invalid([&]{ preview_pending_weapon(bad); }); }
    for (int roll : {0, 101}) { invalid([&]{ preview_pending_weapon(s, roll); }); bad = s; bad.audit->item_roll = roll; invalid([&]{ preview_pending_weapon(bad); }); }
    bad = s; bad.tier = "major"; bad.audit->variant = "unknown"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->source_profile = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->algorithm = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit.reset(); invalid([&]{ preview_pending_weapon(bad); });
    k.settlements[0].random_magic_item_stock[0] = s;
    const auto medium_before = serialize_kingdom(k);
    for (int roll : {1, 39, 40, 44, 45, 100}) preview_pending_weapon(k.settlements[0].random_magic_item_stock[0], roll);
    preview_pending_weapon(k.settlements[0].random_magic_item_stock[0]);
    invalid([&]{ preview_pending_weapon(k.settlements[0].random_magic_item_stock[0], 101); });
    require(medium_before == serialize_kingdom(k));
    s.audit->variant = "greater"; s.audit->category_roll = 11; s.audit->item_roll = 81;
    for (int category : {11, 20}) { s.audit->category_roll = category; require(preview_pending_weapon(s, 1).status == WeaponPreviewStatus::specific_weapon); }
    for (int category : {10, 21}) { bad = s; bad.audit->category_roll = category; invalid([&]{ preview_pending_weapon(bad); }); }
    for (int roll : {0, 101}) { invalid([&]{ preview_pending_weapon(s, roll); }); bad = s; bad.audit->item_roll = roll; invalid([&]{ preview_pending_weapon(bad); }); }
    bad = s; bad.tier = "major"; bad.audit->variant = "unknown"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->source_profile = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->algorithm = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit.reset(); invalid([&]{ preview_pending_weapon(bad); });
    k.settlements[0].random_magic_item_stock[0] = s;
    auto& gm_stock = k.settlements[0].random_magic_item_stock[0];
    const auto gm_before = serialize_kingdom(k);
    preview_pending_weapon(gm_stock);
    for (int roll : {1, 29, 30, 95, 96, 100}) preview_pending_weapon(gm_stock, roll);
    invalid([&]{ preview_pending_weapon(gm_stock, 101); });
    require(gm_before == serialize_kingdom(k));
    gm_stock.audit->item_roll = 80;
    const auto base_before = serialize_kingdom(k);
    invalid([&]{ preview_pending_weapon(gm_stock, 1); });
    require(base_before == serialize_kingdom(k));
    s.tier = "major"; s.audit->variant = "lesser"; s.audit->item_roll = 81;
    for (int category : {11, 20}) { s.audit->category_roll = category; require(preview_pending_weapon(s, 1).status == WeaponPreviewStatus::specific_weapon); }
    for (int category : {10, 21}) { bad = s; bad.audit->category_roll = category; invalid([&]{ preview_pending_weapon(bad); }); }
    for (int roll : {0, 101}) { invalid([&]{ preview_pending_weapon(s, roll); }); bad = s; bad.audit->item_roll = roll; invalid([&]{ preview_pending_weapon(bad); }); }
    bad = s; bad.audit->variant = "unknown"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->source_profile = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit->algorithm = "other"; invalid([&]{ preview_pending_weapon(bad); });
    bad = s; bad.audit.reset(); invalid([&]{ preview_pending_weapon(bad); });
    k.settlements[0].random_magic_item_stock[0] = s;
    auto& major_stock = k.settlements[0].random_magic_item_stock[0];
    const auto major_before = serialize_kingdom(k);
    preview_pending_weapon(major_stock);
    for (int roll : {1, 12, 13, 100}) preview_pending_weapon(major_stock, roll);
    invalid([&]{ preview_pending_weapon(major_stock, 101); });
    require(major_before == serialize_kingdom(k));
    major_stock.audit->item_roll = 80;
    const auto major_base_before = serialize_kingdom(k);
    invalid([&]{ preview_pending_weapon(major_stock, 1); });
    require(major_base_before == serialize_kingdom(k));
    s.audit->variant = "greater"; s.audit->item_roll = 81; s.audit->category_roll = 11;
    for (int category : {11, 20}) { s.audit->category_roll = category; require(preview_pending_weapon(s, 1).status == WeaponPreviewStatus::specific_weapon); }
    for (int category : {10, 21}) { bad = s; bad.audit->category_roll = category; invalid([&]{ preview_pending_weapon(bad); }); }
    s.audit->category_roll = 11;
    k.settlements[0].random_magic_item_stock[0] = s;
    auto& greater_major_stock = k.settlements[0].random_magic_item_stock[0];
    const auto greater_major_before = serialize_kingdom(k);
    preview_pending_weapon(greater_major_stock);
    for (int roll : {1, 2, 3, 100}) preview_pending_weapon(greater_major_stock, roll);
    for (int roll : {0, 101}) invalid([&]{ preview_pending_weapon(greater_major_stock, roll); });
    require(greater_major_before == serialize_kingdom(k));
    greater_major_stock.audit->item_roll = 80;
    const auto greater_major_base_before = serialize_kingdom(k);
    invalid([&]{ preview_pending_weapon(greater_major_stock, 1); });
    require(greater_major_base_before == serialize_kingdom(k));
} catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
