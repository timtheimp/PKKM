#include "pkkm/pending_armor_preview.hpp"
#include "pkkm/buildings.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <stdexcept>
using namespace pkkm;
#include "pkkm/frozen_armor.hpp"
static void require(bool ok) { if (!ok) throw std::runtime_error("pending armor preview failure"); }
template<class F> static void invalid(F f) { try { f(); } catch (const std::invalid_argument&) { return; } throw std::runtime_error("expected invalid_argument"); }
static SettlementMagicItemStock fixture() {
    SettlementMagicItemStock s;
    s.tier = "major"; s.state = "manual_resolution"; s.source_table = "Armor and shields";
    s.audit = SettlementMagicItemAudit{42, 1, "Armor and shields", "greater", 81, "d20pfsrd-all-captured", "mt19937_64-std-uniform-int-distribution-two-stream-v1"};
    return s;
}
static void same(const ArmorResolution& a, const ArmorResolution& b) {
    require(a.choice == b.choice && a.status == b.status && a.unresolved == b.unresolved && a.provenance_json == b.provenance_json);
    const auto check = [](const ArmorReferenceRow& x, const ArmorReferenceRow& y) {
        require(x.minimum == y.minimum && x.maximum == y.maximum && x.row_index == y.row_index && x.roll == y.roll && x.name == y.name && x.price_gp == y.price_gp && x.source_code == y.source_code && x.provenance_json == y.provenance_json);
    };
    check(a.parent, b.parent); check(a.item, b.item);
}
static std::string contents(const std::filesystem::path& path) { std::ifstream f(path, std::ios::binary); require(f.good()); return {std::istreambuf_iterator<char>(f), {}}; }

// Atomic creation ensures this test never reuses or removes an existing directory.
struct ScratchDirectory {
    std::filesystem::path path;
    ScratchDirectory() {
        std::random_device random;
        const auto root = std::filesystem::temp_directory_path();
        for (int attempt = 0; attempt < 100; ++attempt) {
            auto candidate = root / ("pkkm-pending-armor-" + std::to_string(random()) + "-" + std::to_string(random()));
            std::error_code ec;
            if (std::filesystem::create_directory(candidate, ec)) { path = candidate; return; }
            if (ec) throw std::filesystem::filesystem_error("create scratch directory", candidate, ec);
        }
        throw std::runtime_error("unable to create unique scratch directory");
    }
    ~ScratchDirectory() { if (!path.empty()) { std::error_code ec; std::filesystem::remove_all(path, ec); } }
};

static void captured_source_oracle() {
    using nlohmann::json;
    const auto source = std::filesystem::path(__FILE__).parent_path().parent_path() / "references/magic-item-armor-review.json";
    std::ifstream file(source);
    require(file.good());
    const auto capture = json::parse(file);
    require(capture.at("schema_version") == 1);
    auto stock = fixture();
    require(stock.audit->source_profile == "d20pfsrd-all-captured");
    int seen = 0;
    for (const auto& node : capture.at("nodes")) {
        const auto id = node.at("id").get<std::string>();
        if (id != "greater-major-armor-or-shield" && id != "greater-major-specific-armor") continue;
        ++seen;
        int next = 1;
        for (const auto& row : node.at("rows")) {
            const auto& condition = row.at("condition");
            if (condition.at("type") != "d100") continue;
            const int lo = condition.at("min"), hi = condition.at("max");
            require(lo == next && hi >= lo && hi <= 100);
            const auto& cells = row.at("source_row").at("cells");
            for (int roll = lo; roll <= hi; ++roll) {
                stock.audit->item_roll = id == "greater-major-armor-or-shield" ? roll : 81;
                const auto preview = id == "greater-major-armor-or-shield"
                    ? preview_pending_armor(stock, ArmorChoice::armor)
                    : preview_pending_armor(stock, ArmorChoice::armor, roll);
                const auto reference = id == "greater-major-armor-or-shield"
                    ? resolve_greater_major_armor(roll, ArmorChoice::armor)
                    : resolve_greater_major_armor(81, ArmorChoice::armor, roll);
                for (const auto* actual : {id == "greater-major-armor-or-shield" ? &preview.parent : &preview.item,
                                           id == "greater-major-armor-or-shield" ? &reference.parent : &reference.item}) {
                    require(actual->minimum == lo && actual->maximum == hi && actual->roll == roll);
                    require(actual->row_index == row.at("row_index").get<int>());
                    require(actual->name == cells.at(1).at("text").get<std::string>());
                    if (id == "greater-major-specific-armor") {
                        require(actual->price_gp == cells.at(2).at("text").get<std::string>());
                        require(actual->source_code == cells.at(3).at("text").get<std::string>());
                        require(preview.status == ArmorResolutionStatus::specific_armor);
                    }
                }
            }
            next = hi + 1;
        }
        require(next == 101);
    }
    require(seen == 2);
}

static void shield_inventory_oracle() {
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream input(root / "references/magic-item-link-inventory.json");
    std::ifstream binding_input(root / "references/magic-item-specific-armor-shield-bindings.json");
    require(input.good() && binding_input.good());
    const auto inventory = nlohmann::json::parse(input);
    const auto bindings = nlohmann::json::parse(binding_input);
    const auto& binding = bindings.at("bindings").at(11);
    require(binding.at("inventory_table_index") == 31);
    const auto& rows = inventory.at("pages").at(8).at("tables").at(31).at("rows");
    require(rows.size() == binding.at("row_count"));
    auto stock = fixture();
    for (int parent : {81, 100}) for (int roll = 1; roll <= 100; ++roll) {
        stock.audit->item_roll = parent;
        int matches = 0;
        for (std::size_t i = 1; i < rows.size(); ++i) {
            const auto& cells = rows.at(i).at("cells");
            const auto range = cells.at(0).at("text").get<std::string>();
            const auto sep = range.find("—");
            if (sep == std::string::npos) continue;
            const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
            if (roll < lo || roll > hi) continue;
            ++matches;
            const auto result = preview_pending_armor(stock, ArmorChoice::shield, roll);
            require(result.status == ArmorResolutionStatus::specific_shield);
            same(result, resolve_greater_major_armor(parent, ArmorChoice::shield, roll));
            const auto provenance = nlohmann::json::parse(result.provenance_json);
            require(nlohmann::json::parse(result.parent_provenance_json).at("binding").at("inventory_table_index") == 8);
            require(nlohmann::json::parse(result.nested_provenance_json) == provenance);
            require(format_pending_armor_provenance(result).find("inventory table 31") != std::string::npos);
            require(provenance.at("binding") == binding && provenance.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
            require(result.item.minimum == lo && result.item.maximum == hi && result.item.roll == roll);
            require(result.item.row_index == static_cast<int>(i));
            require(result.item.name == cells.at(1).at("text") && result.item.price_gp == cells.at(2).at("text") && result.item.source_code == cells.at(3).at("text"));
            require(nlohmann::json::parse(result.item.provenance_json) == rows.at(i));
            require(!result.unresolved.empty());
        }
        require(matches == 1);
    }
}

static void greater_minor_inventory_oracle() {
    using nlohmann::json;
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream in(root / "references/magic-item-link-inventory.json");
    std::ifstream bin(root / "references/magic-item-specific-armor-shield-bindings.json");
    require(in.good() && bin.good());
    const auto inventory = json::parse(in), bindings = json::parse(bin);
    auto stock = fixture(); stock.tier = "minor";
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
        const int table = choice == ArmorChoice::armor ? 16 : 27;
        const auto& rows = inventory.at("pages").at(8).at("tables").at(table).at("rows");
        for (int parent : {81, 100}) for (int roll = 1; roll <= 100; ++roll) {
            stock.audit->item_roll = parent;
            int matches = 0;
            for (std::size_t i = 1; i < rows.size(); ++i) {
                const auto& cells = rows.at(i).at("cells");
                if (cells.size() < 4) continue;
                const auto range = cells.at(0).at("text").get<std::string>();
                const auto sep = range.find("—");
                if (sep == std::string::npos) continue;
                const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
                if (roll < lo || roll > hi) continue;
                ++matches;
                const auto result = preview_pending_armor(stock, choice, roll);
                require(result.status == (choice == ArmorChoice::armor ? ArmorResolutionStatus::specific_armor : ArmorResolutionStatus::specific_shield));
                require(result.item.minimum == lo && result.item.maximum == hi && result.item.roll == roll && result.item.row_index == static_cast<int>(i));
                require(result.item.name == cells.at(1).at("text") && result.item.price_gp == cells.at(2).at("text") && result.item.source_code == cells.at(3).at("text"));
                require(json::parse(result.item.provenance_json) == rows.at(i));
                const auto provenance = json::parse(result.provenance_json);
                require(provenance.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
                require(provenance.at("binding") == bindings.at("bindings").at(choice == ArmorChoice::armor ? 1 : 7));
                require(json::parse(result.parent.provenance_json) == inventory.at("pages").at(8).at("tables").at(4).at("rows").at(4));
                require(!result.unresolved.empty());
            }
            require(matches == 1);
        }
        stock.audit->item_roll = 81;
        require(preview_pending_armor(stock, choice).status == (choice == ArmorChoice::armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll));
        for (int roll : {0, 101}) invalid([&]{ preview_pending_armor(stock, choice, roll); });
        stock.audit->item_roll = 80;
        require(preview_pending_armor(stock, choice).status == ArmorResolutionStatus::unresolved_other_branch);
        invalid([&]{ preview_pending_armor(stock, choice, 1); });
    }
}

static void medium_inventory_oracle(bool greater) {
    using nlohmann::json;
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream in(root / "references/magic-item-link-inventory.json");
    std::ifstream bin(root / "references/magic-item-specific-armor-shield-bindings.json");
    require(in.good() && bin.good());
    const auto inventory = json::parse(in), bindings = json::parse(bin);
    auto stock = fixture(); stock.tier = "medium"; stock.audit->variant = greater ? "greater" : "lesser";
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
        const int table = (choice == ArmorChoice::armor ? 17 : 28) + (greater ? 1 : 0);
        const auto& rows = inventory.at("pages").at(8).at("tables").at(table).at("rows");
        const auto& binding = bindings.at("bindings").at((choice == ArmorChoice::armor ? 2 : 8) + (greater ? 1 : 0));
        require(binding.at("inventory_table_index") == table);
        for (int parent : {81, 100}) for (int roll = 1; roll <= 100; ++roll) {
            stock.audit->item_roll = parent; int matches = 0;
            for (std::size_t i = 1; i < rows.size(); ++i) {
                const auto& cells = rows.at(i).at("cells");
                if (cells.size() < 4) continue;
                const auto range = cells.at(0).at("text").get<std::string>();
                const auto sep = range.find("—");
                if (sep == std::string::npos) continue;
                const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
                if (roll < lo || roll > hi) continue;
                ++matches;
                const auto result = preview_pending_armor(stock, choice, roll);
                require(result.status == (choice == ArmorChoice::armor ? ArmorResolutionStatus::specific_armor : ArmorResolutionStatus::specific_shield));
                require(result.item.minimum == lo && result.item.maximum == hi && result.item.roll == roll && result.item.row_index == static_cast<int>(i));
                require(result.item.name == cells.at(1).at("text") && result.item.price_gp == cells.at(2).at("text") && result.item.source_code == cells.at(3).at("text"));
                require(json::parse(result.item.provenance_json) == rows.at(i));
                require(json::parse(result.parent_provenance_json).at("binding").at("inventory_table_index") == (greater ? 6 : 5));
                require(json::parse(result.parent.provenance_json) == inventory.at("pages").at(8).at("tables").at(greater ? 6 : 5).at("rows").at(8));
                const auto nested = json::parse(result.nested_provenance_json);
                require(nested.at("binding") == binding && nested.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
                if (choice == ArmorChoice::armor) require(nested.at("preserved_non_rolled_rows").at(0) == rows.at(greater ? 2 : 3));
                require(!result.unresolved.empty());
            }
            require(matches == 1);
        }
        stock.audit->item_roll = 81;
        require(preview_pending_armor(stock, choice).status == (choice == ArmorChoice::armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll));
        for (int roll : {0, 101}) invalid([&]{ preview_pending_armor(stock, choice, roll); });
        stock.audit->item_roll = 80;
        require(preview_pending_armor(stock, choice).status == ArmorResolutionStatus::unresolved_other_branch);
        invalid([&]{ preview_pending_armor(stock, choice, 1); });
    }
    bool found = false;
    for (const auto& row : inventory.at("pages").at(8).at("tables").at(greater ? 18 : 17).at("rows"))
        if (row.dump().find(greater ? "Breastplate of the planes" : "All-seeing armor") != std::string::npos) { require(row.at("cells").at(0).at("text") == "–"); found = true; }
    require(found);
}

static void lesser_major_inventory_oracle() {
    using nlohmann::json;
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream in(root / "references/magic-item-link-inventory.json"), bin(root / "references/magic-item-specific-armor-shield-bindings.json");
    require(in.good() && bin.good());
    const auto inventory = json::parse(in), bindings = json::parse(bin);
    auto stock = fixture(); stock.audit->variant = "lesser";
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
        const bool armor = choice == ArmorChoice::armor;
        const auto& rows = inventory.at("pages").at(8).at("tables").at(armor ? 19 : 30).at("rows");
        const auto& binding = bindings.at("bindings").at(armor ? 4 : 10);
        for (int parent : {81, 100}) for (int roll = 1; roll <= 100; ++roll) {
            stock.audit->item_roll = parent; int matches = 0;
            for (std::size_t i = 1; i < rows.size(); ++i) {
                const auto& cells = rows.at(i).at("cells");
                const auto range = cells.at(0).at("text").get<std::string>();
                const auto sep = range.find("—");
                if (sep == std::string::npos) continue;
                const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
                if (roll < lo || roll > hi) continue;
                ++matches; const auto result = preview_pending_armor(stock, choice, roll);
                require(result.status == (armor ? ArmorResolutionStatus::specific_armor : ArmorResolutionStatus::specific_shield));
                require(result.item.minimum == lo && result.item.maximum == hi && result.item.roll == roll && result.item.row_index == static_cast<int>(i));
                require(result.item.name == cells.at(1).at("text") && result.item.price_gp == cells.at(2).at("text") && result.item.source_code == cells.at(3).at("text"));
                require(json::parse(result.item.provenance_json) == rows.at(i));
                require(json::parse(result.parent.provenance_json) == inventory.at("pages").at(8).at("tables").at(7).at("rows").at(8));
                require(json::parse(result.parent_provenance_json).at("binding").at("inventory_table_index") == 7);
                const auto nested = json::parse(result.nested_provenance_json);
                require(nested.at("binding") == binding && nested.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
                if (armor) { require(nested.at("preserved_non_rolled_rows").at(0) == rows.at(7)); require(nested.at("preserved_non_rolled_rows").at(1) == rows.at(9)); }
                require(!result.unresolved.empty());
            }
            require(matches == 1);
        }
        stock.audit->item_roll = 81;
        require(preview_pending_armor(stock, choice).status == (armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll));
        for (int roll : {0, 101}) invalid([&]{ preview_pending_armor(stock, choice, roll); });
        stock.audit->item_roll = 80;
        require(preview_pending_armor(stock, choice).status == ArmorResolutionStatus::unresolved_other_branch);
        invalid([&]{ preview_pending_armor(stock, choice, 1); });
    }
}

static void lesser_minor_armor_oracle() {
    using nlohmann::json;
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream in(root / "references/magic-item-link-inventory.json"), bin(root / "references/magic-item-specific-armor-shield-bindings.json");
    require(in.good() && bin.good());
    const auto inventory = json::parse(in), bindings = json::parse(bin);
    const auto& rows = inventory.at("pages").at(8).at("tables").at(15).at("rows");
    auto s = fixture(); s.tier = "minor"; s.audit->variant = "lesser";
    for (int parent : {81, 100}) for (int roll = 1; roll <= 100; ++roll) {
        s.audit->item_roll = parent; int matches = 0;
        for (std::size_t i = 1; i < rows.size(); ++i) {
            const auto& cells = rows.at(i).at("cells");
            const auto range = cells.at(0).at("text").get<std::string>();
            const auto sep = range.find("—");
            const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
            if (roll < lo || roll > hi) continue;
            ++matches;
            const auto result = preview_pending_armor(s, ArmorChoice::armor, roll);
            require(result.status == ArmorResolutionStatus::specific_armor);
            require(result.item.minimum == lo && result.item.maximum == hi && result.item.roll == roll && result.item.row_index == static_cast<int>(i));
            require(result.item.name == cells.at(1).at("text") && result.item.price_gp == cells.at(2).at("text") && result.item.source_code.empty());
            require(json::parse(result.item.provenance_json) == rows.at(i));
            require(json::parse(result.parent_provenance_json).at("binding").at("inventory_table_index") == 3);
            require(json::parse(result.parent.provenance_json) == inventory.at("pages").at(8).at("tables").at(3).at("rows").at(2));
            const auto nested = json::parse(result.nested_provenance_json);
            require(nested.at("binding") == bindings.at("bindings").at(0));
            require(nested.at("inventory_file_sha256") == bindings.at("inventory_file_sha256"));
            require(!result.unresolved.empty());
            if (roll >= 51) require(result.unresolved.find("choice") != std::string::npos && result.unresolved.find("price") != std::string::npos);
        }
        require(matches == 1);
    }
    s.audit->item_roll = 81;
    require(preview_pending_armor(s, ArmorChoice::armor).status == ArmorResolutionStatus::requires_specific_armor_roll);
    for (int roll : {0, 101}) invalid([&]{ preview_pending_armor(s, ArmorChoice::armor, roll); });
    require(preview_pending_armor(s, ArmorChoice::shield).status == ArmorResolutionStatus::unresolved_specific_shield);
    invalid([&]{ preview_pending_armor(s, ArmorChoice::shield, 1); });
    s.audit->item_roll = 80;
    require(preview_pending_armor(s, ArmorChoice::armor).status == ArmorResolutionStatus::unresolved_other_branch);
    invalid([&]{ preview_pending_armor(s, ArmorChoice::armor, 1); });
}

static void run_tests() {
    lesser_minor_armor_oracle();
    lesser_major_inventory_oracle();
    medium_inventory_oracle(true);
    medium_inventory_oracle(false);
    {
        auto s = fixture(); s.tier = "minor";
        for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
            const auto before = preview_pending_armor(s, choice);
            const auto after = preview_pending_armor(s, choice, 1);
            require(nlohmann::json::parse(after.parent_provenance_json) == nlohmann::json::parse(before.parent_provenance_json));
            require(nlohmann::json::parse(after.parent_provenance_json).at("binding").at("inventory_table_index") == 4);
            require(nlohmann::json::parse(after.nested_provenance_json).at("binding").at("inventory_table_index") == (choice == ArmorChoice::armor ? 16 : 27));
            require(format_pending_armor_provenance(after).find(choice == ArmorChoice::armor ? "table 16" : "table 27") != std::string::npos);
        }
    }
    greater_minor_inventory_oracle();
    shield_inventory_oracle();
    captured_source_oracle();
    // Compare every roll independently with the captured parent tables, including boundaries.
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream input(root / "references/magic-item-link-inventory.json");
    require(input.good());
    const auto raw = nlohmann::json::parse(input);
    const char* tiers[] = {"minor", "minor", "medium", "medium", "major", "major"};
    const char* variants[] = {"lesser", "greater", "lesser", "greater", "lesser", "greater"};
    for (int t = 0; t < 6; ++t) {
        auto s = fixture(); s.tier = tiers[t]; s.audit->variant = variants[t];
        const auto& rows = raw.at("pages").at(8).at("tables").at(t + 3).at("rows");
        for (int roll = 1; roll <= 100; ++roll) {
            s.audit->item_roll = roll;
            int matched = 0;
            for (std::size_t i = 1; i < rows.size(); ++i) {
                const auto& cells = rows.at(i).at("cells");
                if (cells.size() < 2) continue;
                const auto range = cells.at(0).at("text").get<std::string>();
                const auto sep = range.find("—");
                if (sep == std::string::npos) continue;
                const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
                if (roll < lo || roll > hi) continue;
                ++matched;
                for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
                    const auto result = preview_pending_armor(s, choice);
                    require(result.parent.minimum == lo && result.parent.maximum == hi && result.parent.roll == roll);
                    require(result.parent.row_index == static_cast<int>(i) && result.parent.name == cells.at(1).at("text"));
                    require(!result.unresolved.empty());
                    const auto parent_meta = nlohmann::json::parse(result.parent_provenance_json);
                    require(parent_meta.at("binding").at("inventory_table_index") == t + 3);
                    require(result.nested_provenance_json.empty());
                    require(format_pending_armor_provenance(result).find("inventory table " + std::to_string(t + 3)) != std::string::npos);
                    if (t != 5) {
                        require(nlohmann::json::parse(result.parent.provenance_json) == rows.at(i));
                        if (t == 0 && roll >= 81 && choice == ArmorChoice::shield) {
                            require(result.status == ArmorResolutionStatus::unresolved_specific_shield);
                            invalid([&]{ preview_pending_armor(s, choice, 1); });
                        } else if ((t == 0 || t == 1 || t == 2 || t == 3 || t == 4) && roll >= 81) {
                            require(result.status == (choice == ArmorChoice::armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll));
                        } else {
                            require(result.status == ArmorResolutionStatus::unresolved_other_branch && result.item.name.empty());
                            invalid([&]{ preview_pending_armor(s, choice, 1); });
                        }
                    }
                }
            }
            require(matched == 1);
        }
    }
    auto stock = fixture();
    for (int parent = 1; parent <= 100; ++parent) {
        stock.audit->item_roll = parent;
        for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
            auto result = preview_pending_armor(stock, choice);
            same(result, resolve_greater_major_armor(parent, choice));
            require(result.parent.roll == parent && !result.unresolved.empty());
            require(result.status == (parent < 81 ? ArmorResolutionStatus::unresolved_other_branch : choice == ArmorChoice::shield ? ArmorResolutionStatus::requires_specific_shield_roll : ArmorResolutionStatus::requires_specific_armor_roll));
        }
    }
    for (int parent : {81,100}) for (int roll = 1; roll <= 100; ++roll) {
        stock.audit->item_roll = parent;
        auto result = preview_pending_armor(stock, ArmorChoice::armor, roll);
        same(result, resolve_greater_major_armor(parent, ArmorChoice::armor, roll));
        require(result.status == ArmorResolutionStatus::specific_armor && result.item.roll == roll && !result.unresolved.empty());
        require(nlohmann::json::parse(result.parent_provenance_json).at("binding").at("inventory_table_index") == 8);
        require(nlohmann::json::parse(result.nested_provenance_json) == nlohmann::json::parse(result.provenance_json));
        require(format_pending_armor_provenance(result).find("inventory table 20") != std::string::npos);
    }
    stock = fixture();
    const auto prepared = prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 1, "Breastplate of command", 25000);
    require(prepared.choice == ArmorChoice::armor && prepared.nested_roll == 1);
    require(prepared.item_name == "Breastplate of command" && prepared.price_gp == 25000);
    require(prepared.selected_row.name == "Breastplate of command" && !prepared.parent_provenance_json.empty() && !prepared.nested_provenance_json.empty());
    require(stock.state == "manual_resolution");
    invalid([&]{ prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 0, "x", 1); });
    invalid([&]{ prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 1, " ", 1); });
    invalid([&]{ prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 1, "x", -1); });
    stock.audit->item_roll = 80;
    invalid([&]{ prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 1, "x", 1); });
    stock = fixture(); stock.tier = "minor"; stock.audit->variant = "lesser";
    invalid([&]{ prepare_pending_armor_resolution("city-one", stock, ArmorChoice::shield, 1, "x", 1); });
    stock = fixture();
    require(preview_pending_armor(stock, ArmorChoice::armor, 1).item.name == "Breastplate of command");
    invalid([&]{ preview_pending_armor(stock, static_cast<ArmorChoice>(99)); });
    for (int roll : {0,101}) invalid([&]{ preview_pending_armor(stock, ArmorChoice::armor, roll); });
    for (int roll : {0,101}) invalid([&]{ preview_pending_armor(stock, ArmorChoice::shield, roll); });
    stock.audit->item_roll = 80; invalid([&]{ preview_pending_armor(stock, ArmorChoice::shield, 1); });
    stock.audit->item_roll = 80; invalid([&]{ preview_pending_armor(stock, ArmorChoice::armor, 1); });
    auto bad = fixture(); bad.state = "generated"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.state = "sold"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.audit.reset(); invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.tier = "invalid"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    for (const char* variant : {"", "invalid"}) { bad = fixture(); bad.audit->variant = variant; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); }); }
    for (const char* tier : {"minor", "medium", "major"}) { bad = fixture(); bad.tier = tier; bad.audit->category_roll = 21; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); }); }
    for (const char* profile : {"", "historical-unknown", "ultimate-equipment"}) { bad = fixture(); bad.audit->source_profile = profile; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); }); }
    bad = fixture(); bad.audit->algorithm = "legacy-unknown"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.source_table = "Weapons"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.audit->category = "Weapons"; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    bad = fixture(); bad.audit->category_roll = 11; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    for (int roll : {0,101}) {
        bad = fixture(); bad.audit->category_roll = roll; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
        bad = fixture(); bad.audit->item_roll = roll; invalid([&]{ preview_pending_armor(bad, ArmorChoice::armor); });
    }
    SettlementMagicItemPreview slots; slots.major_slots = 1;
    std::uint64_t seed = 0;
    for (;; ++seed) {
        auto candidate = preview_settlement_random_magic_items(slots, seed).candidates.at(0);
        if (candidate.category == "Armor and shields" && candidate.variant == "greater") break;
        require(seed < 100000);
    }
    RandomMagicItemCatalogReference catalog; catalog.source_profile = "d20pfsrd-all-captured";
    Kingdom k; Settlement city; city.name = "Armor preview";
    require(apply_random_magic_item_upkeep(city, slots, catalog, seed, 1) == 1);
    k.settlements.push_back(city);
    ScratchDirectory scratch;
    const auto before = scratch.path / "before.json"; const auto after = scratch.path / "after.json";
    save(k, before.string()); auto loaded = load(before.string());
    auto& persisted = loaded.settlements.at(0).random_magic_item_stock.at(0);
    auto expected = resolve_greater_major_armor(persisted.audit->item_roll, ArmorChoice::armor);
    same(preview_pending_armor(persisted, ArmorChoice::armor), expected);
    persisted.audit->item_roll = 81;
    save(loaded, before.string());
    for (int roll = 1; roll <= 100; ++roll) {
        const auto result = preview_pending_armor(persisted, ArmorChoice::shield, roll);
        require(result.status == ArmorResolutionStatus::specific_shield);
    }
    save(loaded, after.string()); require(contents(before) == contents(after));
    persisted.tier = "minor"; persisted.audit->category_roll = 1;
    save(loaded, before.string());
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield})
        for (int roll = 1; roll <= 100; ++roll) preview_pending_armor(persisted, choice, roll);
    save(loaded, after.string()); require(contents(before) == contents(after));
    persisted.tier = "medium"; persisted.audit->variant = "lesser";
    save(loaded, before.string());
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield})
        for (int roll = 1; roll <= 100; ++roll) preview_pending_armor(persisted, choice, roll);
    save(loaded, after.string()); require(contents(before) == contents(after));
    persisted.audit->variant = "greater";
    save(loaded, before.string());
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield})
        for (int roll = 1; roll <= 100; ++roll) preview_pending_armor(persisted, choice, roll);
    save(loaded, after.string()); require(contents(before) == contents(after));
    persisted.tier = "minor"; persisted.audit->variant = "lesser";
    save(loaded, before.string());
    for (int roll = 1; roll <= 100; ++roll) preview_pending_armor(persisted, ArmorChoice::armor, roll);
    preview_pending_armor(persisted, ArmorChoice::shield);
    save(loaded, after.string()); require(contents(before) == contents(after));
    persisted.tier = "major"; persisted.audit->variant = "lesser";
    save(loaded, before.string());
    for (auto choice : {ArmorChoice::armor, ArmorChoice::shield})
        for (int roll = 1; roll <= 100; ++roll) preview_pending_armor(persisted, choice, roll);
    save(loaded, after.string()); require(contents(before) == contents(after));
    std::cout << "pending armor preview tests passed\n";
}
static void confirmed_resolution_roundtrip() {
    Kingdom k; Settlement city; city.name = "Confirm";
    auto stock = fixture(); stock.slot_index = 1; stock.generated_turn = 1; stock.last_changed_turn = 1;
    city.random_magic_item_stock.push_back(stock); k.settlements.push_back(city);
    auto prepared = prepare_pending_armor_resolution("city-one", stock, ArmorChoice::armor, 1, "GM item", std::nullopt);
    city.id = "city-one";
    auto other = city; other.id = "city-two";
    k.settlements[0] = city; k.settlements.push_back(other);
    invalid([&]{ confirm_pending_armor_resolution(k, 1, 0, prepared); });
    auto candidate = confirm_pending_armor_resolution(k, 0, 0, prepared);
    require(k.settlements[0].random_magic_item_stock[0].state == "manual_resolution");
    require(candidate.settlements[0].random_magic_item_stock[0].state == "generated");
    require(!candidate.settlements[0].random_magic_item_stock[0].price_known);
    ScratchDirectory scratch; auto file = scratch.path / "confirmed.json"; save(candidate, file.string());
    auto loaded = load(file.string());
    auto& out = loaded.settlements[0].random_magic_item_stock[0];
    require(out.armor_resolution && out.armor_resolution->nested_roll == 1);
    require(out.armor_resolution->selected_row.name == prepared.selected_row.name);
    require(!out.price_known && out.item_name == "GM item");
    require(loaded.settlements[0].random_magic_item_history.size() == 1);
    require(loaded.settlements[0].random_magic_item_history[0].state == "manual_resolution");
    require(nlohmann::json::parse(serialize_kingdom(loaded))["settlements"][0]["random_magic_item_history"][0].at("source_validation_identity") == "armor-source-category-v1");
    for (int mutation = 0; mutation < 5; ++mutation) {
        auto altered = loaded;
        auto& historical = altered.settlements[0].random_magic_item_history[0];
        if (mutation == 0) historical.audit->category_roll = 11;
        if (mutation == 1) historical.audit->category = "Weapons";
        if (mutation == 2) historical.audit->algorithm = "unknown";
        if (mutation == 3) historical.source_validation_identity = "unknown";
        if (mutation == 4) historical.audit.reset();
        invalid([&]{ validate(altered); });
    }
    auto legacy_source = loaded;
    legacy_source.settlements[0].random_magic_item_history[0].source_validation_identity.clear();
    validate(legacy_source);
    legacy_source.settlements[0].random_magic_item_history[0].audit->category_roll = 11;
    invalid([&]{ validate(legacy_source); });
    auto removed = candidate;
    remove_random_magic_item_stock(removed.settlements[0], stock.tier, stock.slot_index, k.turn);
    validate(removed);
    require(!removed.settlements[0].random_magic_item_stock[0].armor_resolution);
    require(removed.settlements[0].random_magic_item_history.back().armor_resolution.has_value());
    save(removed, file.string());
    require(load(file.string()).settlements[0].random_magic_item_history.back().armor_resolution.has_value());
    auto json = nlohmann::json::parse(serialize_kingdom(candidate));
    auto& saved = json["settlements"][0]["random_magic_item_stock"][0];
    require(saved["price_gp"].is_null());
    require(saved["armor_resolution"]["parent_row"].is_object());
    require(saved["armor_resolution"]["nested_provenance"].is_object());
    require(saved["armor_resolution"]["source_identity"].get<std::string>().find("armor-capture-v1-") == 0);
    auto with_history = candidate;
    auto archived = with_history.settlements[0].random_magic_item_stock[0];
    archived.removal_turn = k.turn;
    with_history.settlements[0].random_magic_item_history.push_back(archived);
    save(with_history, file.string());
    auto history_roundtrip = load(file.string());
    require(history_roundtrip.settlements[0].random_magic_item_history.back().armor_resolution->nested_roll == 1);
    auto stale_fields = k; stale_fields.settlements[0].random_magic_item_stock[0].removal_turn = 1;
    invalid([&]{ confirm_pending_armor_resolution(stale_fields, 0, 0, prepared); });
    stale_fields = k; stale_fields.settlements[0].random_magic_item_stock[0].resolution_kind = "manual";
    stale_fields.settlements[0].random_magic_item_stock[0].resolution_provenance = "changed";
    invalid([&]{ confirm_pending_armor_resolution(stale_fields, 0, 0, prepared); });
    auto forged = nlohmann::json::parse(serialize_kingdom(with_history));
    auto legacy = forged;
    for (const char* collection : {"random_magic_item_stock", "random_magic_item_history"}) {
        auto& entries = legacy["settlements"][0][collection];
        auto& entry = collection == std::string("random_magic_item_stock") ? entries[0] : entries[entries.size() - 1];
        entry.erase("armor_resolution"); entry.erase("resolution_kind");
    }
    { std::ofstream f(file); f << legacy.dump(); }
    require(!load(file.string()).settlements[0].random_magic_item_stock[0].armor_resolution);
    auto unknown = forged;
    unknown["settlements"][0]["random_magic_item_stock"][0]["armor_resolution"]["source_identity"] = "unknown-version";
    { std::ofstream f(file); f << unknown.dump(); }
    bool unknown_rejected = false; try { load(file.string()); } catch (const std::exception&) { unknown_rejected = true; }
    require(unknown_rejected);
    auto missing = forged;
    missing["settlements"][0]["random_magic_item_stock"][0]["armor_resolution"].erase("source_identity");
    { std::ofstream f(file); f << missing.dump(); }
    bool missing_rejected = false; try { load(file.string()); } catch (const std::exception&) { missing_rejected = true; }
    require(missing_rejected);
    for (const char* collection : {"random_magic_item_stock", "random_magic_item_history"}) {
        auto bad_json = forged;
        auto& entries = bad_json["settlements"][0][collection];
        auto& entry = collection == std::string("random_magic_item_stock") ? entries[0] : entries[entries.size() - 1];
        entry["armor_resolution"]["selected_row"]["name"] = "forged item";
        { std::ofstream f(file); f << bad_json.dump(); }
        bool failed = false; try { load(file.string()); } catch (const std::exception&) { failed = true; }
        require(failed);
    }
    saved["armor_resolution"]["nested_roll"] = 0;
    { std::ofstream f(file); f << json.dump(); }
    bool rejected = false;
    try { load(file.string()); } catch (const std::exception&) { rejected = true; }
    require(rejected);
    auto corrupt = candidate;
    corrupt.settlements[0].random_magic_item_stock[0].armor_resolution->nested_roll = 0;
    invalid([&]{ validate(corrupt); });
    auto stale = k; stale.settlements[0].random_magic_item_stock[0].audit->seed++;
    invalid([&]{ confirm_pending_armor_resolution(stale, 0, 0, prepared); });
    auto tampered = prepared; tampered.nested_roll = 2;
    invalid([&]{ confirm_pending_armor_resolution(k, 0, 0, tampered); });
}

static void frozen_v1_exhaustive() {
    const std::string identity = "armor-capture-v1-001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66";
    invalid([&]{ resolve_frozen_armor("unknown", fixture(), ArmorChoice::armor, 1); });
    for (const char* tier : {"minor", "medium", "major"}) for (const char* variant : {"lesser", "greater"}) {
        auto stock = fixture(); stock.tier = tier; stock.audit->variant = variant; stock.slot_index = 1;
        for (auto choice : {ArmorChoice::armor, ArmorChoice::shield}) {
            for (int parent = 1; parent <= 100; ++parent) {
                stock.audit->item_roll = parent;
                const auto active = preview_pending_armor(stock, choice);
                const auto frozen = resolve_frozen_armor(identity, stock, choice, std::nullopt);
                same(active, frozen);
                require(active.parent_provenance_json == frozen.parent_provenance_json && active.nested_provenance_json == frozen.nested_provenance_json);
            }
            stock.audit->item_roll = 81;
            auto first = preview_pending_armor(stock, choice);
            if (first.status != ArmorResolutionStatus::requires_specific_armor_roll && first.status != ArmorResolutionStatus::requires_specific_shield_roll) continue;
            for (int roll = 1; roll <= 100; ++roll) {
                const auto active = preview_pending_armor(stock, choice, roll);
                const auto frozen = resolve_frozen_armor(identity, stock, choice, roll);
                same(active, frozen);
                require(active.parent_provenance_json == frozen.parent_provenance_json && active.nested_provenance_json == frozen.nested_provenance_json);
                Kingdom k; Settlement city; city.id = "city"; city.name = "City";
                auto confirmed = stock; confirmed.state = "generated"; confirmed.item_name = "GM item";
                confirmed.resolution_kind = "armor_confirmed";
                confirmed.armor_resolution = ConfirmedArmorResolution{choice, roll, active.parent, active.item, stock.audit->source_profile, active.parent_provenance_json, active.nested_provenance_json, identity};
                city.random_magic_item_stock.push_back(confirmed);
                city.random_magic_item_history.push_back(confirmed);
                k.settlements.push_back(city);
                validate(k);
                auto bad = k; bad.settlements[0].random_magic_item_stock[0].armor_resolution->selected_row.name = "forged";
                invalid([&]{ validate(bad); });
                bad = k; bad.settlements[0].random_magic_item_history[0].armor_resolution->selected_row.name = "forged";
                invalid([&]{ validate(bad); });
            }
        }
    }
}
int main() {
    frozen_v1_exhaustive();
    confirmed_resolution_roundtrip();
    try { run_tests(); }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
