#include "pkkm/pending_weapon_preview.hpp"
#include <nlohmann/json.hpp>
#include <stdexcept>
namespace pkkm {
WeaponPreview preview_pending_weapon(const SettlementMagicItemStock& stock, std::optional<int> nested_roll) {
    if (stock.state != "manual_resolution" || !stock.audit ||
        !((stock.tier == "minor" && (stock.audit->variant == "lesser" || stock.audit->variant == "greater")) ||
          (stock.tier == "medium" && (stock.audit->variant == "lesser" || stock.audit->variant == "greater")) ||
          (stock.tier == "major" && (stock.audit->variant == "lesser" || stock.audit->variant == "greater"))) ||
        stock.source_table != "Weapons" || stock.audit->category != "Weapons" ||
        stock.audit->source_profile != "d20pfsrd-all-captured" ||
        stock.audit->item_roll < 1 || stock.audit->item_roll > 100)
        throw std::invalid_argument("stock is not a supported audited pending weapon");
    validate_random_magic_item_audit_category(stock.tier, *stock.audit);
    if (nested_roll && (*nested_roll < 1 || *nested_roll > 100)) throw std::invalid_argument("invalid nested roll");
    static const auto tables = [] {
        const char* chunks[] = {
#include "lesser_minor_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    static const auto greater_tables = [] {
        const char* chunks[] = {
#include "greater_minor_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    static const auto medium_tables = [] {
        const char* chunks[] = {
#include "lesser_medium_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    static const auto greater_medium_tables = [] {
        const char* chunks[] = {
#include "greater_medium_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    static const auto major_tables = [] {
        const char* chunks[] = {
#include "lesser_major_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    static const auto greater_major_tables = [] {
        const char* chunks[] = {
#include "greater_major_weapon_data.inc"
        };
        std::string text;
        for (const auto* chunk : chunks) text += chunk;
        return nlohmann::json::parse(text);
    }();
    const auto& selected_tables = stock.tier == "major" ? (stock.audit->variant == "greater" ? greater_major_tables : major_tables) : stock.tier == "medium" ? (stock.audit->variant == "greater" ? greater_medium_tables : medium_tables) : (stock.audit->variant == "greater" ? greater_tables : tables);
    const auto& parent = selected_tables.at(0);
    std::size_t parent_index = 0;
    for (std::size_t i = 1; i < parent.at("rows").size(); ++i) {
        const auto range = parent.at("rows").at(i).at("cells").at(0).at("text").get<std::string>();
        const auto sep = range.find("\xE2\x80\x94");
        if (sep == std::string::npos) continue;
        if (stock.audit->item_roll >= std::stoi(range.substr(0, sep)) && stock.audit->item_roll <= std::stoi(range.substr(sep + 3))) { parent_index = i; break; }
    }
    if (!parent_index) throw std::logic_error("captured weapon parent table has no matching row");
    const auto anchor = "#" + selected_tables.at(1).at("binding").at("anchor_name").get<std::string>();
    bool specific = false;
    for (const auto& cell : parent.at("rows").at(parent_index).at("cells"))
        for (const auto& link : cell.at("links"))
            if (link.at("href") == anchor) specific = true;
    auto provenance = parent; provenance.erase("rows");
    WeaponPreview result{specific ? WeaponPreviewStatus::requires_specific_roll : WeaponPreviewStatus::unresolved_base_weapon,
        std::nullopt, parent.at("rows").at(parent_index).dump(), {}, provenance.dump(), {},
        specific ? "specific_weapon_roll" : "base_weapon_choice_and_properties"};
    if (!specific) {
        if (nested_roll) throw std::invalid_argument("nested roll does not apply to base weapon branch");
        return result;
    }
    if (!nested_roll) return result;
    const auto& table = selected_tables.at(1);
    for (std::size_t i = 1; i < table.at("rows").size(); ++i) {
        const auto& row = table.at("rows").at(i);
        const auto range = row.at("cells").at(0).at("text").get<std::string>();
        const auto sep = range.find("\xE2\x80\x94");
        if (sep == std::string::npos) continue;
        int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
        if (*nested_roll < lo || *nested_roll > hi) continue;
        auto nested_provenance = table; nested_provenance.erase("rows");
        result.status = WeaponPreviewStatus::specific_weapon; result.nested_roll = nested_roll;
        result.item_row_json = row.dump(); result.nested_provenance_json = nested_provenance.dump();
        result.unresolved = "item_definition_validation_and_gm_price";
        return result;
    }
    if (stock.tier == "medium" && *nested_roll >= 40 && *nested_roll <= 44) {
        auto nested_provenance = table; nested_provenance.erase("rows");
        result.status = WeaponPreviewStatus::unresolved_source_gap;
        result.nested_roll = nested_roll;
        result.nested_provenance_json = nested_provenance.dump();
        result.unresolved = "captured_specific_weapon_source_gap_40_44";
        return result;
    }
    throw std::logic_error("captured weapon table has no matching row");
}
}
