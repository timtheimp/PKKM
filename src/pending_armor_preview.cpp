#include "pkkm/pending_armor_preview.hpp"
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace pkkm {
static ArmorResolution preview_pending_armor_impl(const SettlementMagicItemStock& stock, ArmorChoice choice,
                                      std::optional<int> item_roll) {
    if (stock.state != "manual_resolution" || !stock.audit ||
        stock.source_table != "Armor and shields" || stock.audit->category != stock.source_table ||
        stock.audit->source_profile != "d20pfsrd-all-captured" ||
        stock.audit->category_roll < 1 || stock.audit->category_roll > 100 ||
        stock.audit->item_roll < 1 || stock.audit->item_roll > 100)
        throw std::invalid_argument("stock is not audited pending armor");
    validate_random_magic_item_audit_category(stock.tier, *stock.audit);
    ArmorTier tier;
    if (stock.tier == "minor") tier = ArmorTier::minor;
    else if (stock.tier == "medium") tier = ArmorTier::medium;
    else if (stock.tier == "major") tier = ArmorTier::major;
    else throw std::invalid_argument("unsupported armor tier");
    ArmorVariant variant;
    if (stock.audit->variant == "lesser") variant = ArmorVariant::lesser;
    else if (stock.audit->variant == "greater") variant = ArmorVariant::greater;
    else throw std::invalid_argument("unsupported armor variant");
    if (choice != ArmorChoice::armor && choice != ArmorChoice::shield)
        throw std::invalid_argument("invalid armor choice");
    const auto parent = lookup_armor_parent(tier, variant, stock.audit->item_roll);
    if (tier == ArmorTier::major && variant == ArmorVariant::greater)
        return resolve_greater_major_armor(stock.audit->item_roll, choice, item_roll);
    const bool lesser_minor = tier == ArmorTier::minor && variant == ArmorVariant::lesser;
    if (lesser_minor && stock.audit->item_roll >= 81 && choice == ArmorChoice::shield) {
        if (item_roll) throw std::invalid_argument("lesser minor shield route is unresolved");
        return {choice, ArmorResolutionStatus::unresolved_specific_shield, parent.row, {}, parent.provenance_json, "unverified_lesser_minor_shield_route"};
    }
    if (tier == ArmorTier::minor ||
        tier == ArmorTier::medium || (tier == ArmorTier::major && variant == ArmorVariant::lesser)) {
        if (item_roll && (*item_roll < 1 || *item_roll > 100)) throw std::invalid_argument("invalid specific item roll");
        if (stock.audit->item_roll < 81) {
            if (item_roll) throw std::invalid_argument("specific item roll does not apply to this path");
            return {choice, ArmorResolutionStatus::unresolved_other_branch, parent.row, {}, parent.provenance_json, "armor_or_shield_base_type_and_special_abilities"};
        }
        ArmorResolution result{choice, choice == ArmorChoice::armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll,
                               parent.row, {}, parent.provenance_json, choice == ArmorChoice::armor ? "specific_armor_roll" : "specific_shield_roll"};
        if (!item_roll) return result;
        static const auto tables = nlohmann::json::parse(
#include "greater_minor_specific_data.inc"
        );
        static const auto medium_tables = nlohmann::json::parse(
#include "lesser_medium_specific_data.inc"
        );
        static const auto greater_medium_tables = nlohmann::json::parse(
#include "greater_medium_specific_data.inc"
        );
        static const auto lesser_major_tables = nlohmann::json::parse(
#include "lesser_major_specific_data.inc"
        );
        static const auto lesser_minor_table = nlohmann::json::parse(
#include "lesser_minor_specific_data.inc"
        );
        const auto& selected = tier == ArmorTier::major ? lesser_major_tables : tier != ArmorTier::medium ? tables : variant == ArmorVariant::greater ? greater_medium_tables : medium_tables;
        const auto& source = lesser_minor ? lesser_minor_table : selected.at(choice == ArmorChoice::armor ? 0 : 1);
        const auto& rows = source.at("rows");
        for (std::size_t i = 1; i < rows.size(); ++i) {
            const auto& cells = rows.at(i).at("cells");
            if (cells.size() < (lesser_minor ? 3u : 4u)) continue;
            const auto range = cells.at(0).at("text").get<std::string>();
            const auto sep = range.find("\xE2\x80\x94");
            if (sep == std::string::npos) continue;
            const int lo = std::stoi(range.substr(0, sep)), hi = std::stoi(range.substr(sep + 3));
            if (*item_roll < lo || *item_roll > hi) continue;
            result.status = choice == ArmorChoice::armor ? ArmorResolutionStatus::specific_armor : ArmorResolutionStatus::specific_shield;
            result.item = {lo, hi, static_cast<int>(i), *item_roll, cells.at(1).at("text").get<std::string>(), cells.at(2).at("text").get<std::string>(), lesser_minor ? "" : cells.at(3).at("text").get<std::string>(), rows.at(i).dump()};
            auto provenance = source; provenance.erase("rows");
            result.provenance_json = provenance.dump();
            result.unresolved = lesser_minor && i == 2 ? "armor_choice_and_variable_price_and_item_definition_validation" : "item_definition_validation";
            return result;
        }
        throw std::logic_error("incomplete greater minor specific item table");
    }
    if (item_roll) throw std::invalid_argument("nested armor path is unresolved");
    return {choice, ArmorResolutionStatus::unresolved_other_branch, parent.row, {},
            parent.provenance_json, "nested_armor_or_shield_resolution"};
}
ArmorResolution preview_pending_armor(const SettlementMagicItemStock& stock, ArmorChoice choice, std::optional<int> item_roll) {
    auto result = preview_pending_armor_impl(stock, choice, item_roll);
    const auto tier = stock.tier == "minor" ? ArmorTier::minor : stock.tier == "medium" ? ArmorTier::medium : ArmorTier::major;
    const auto variant = stock.audit->variant == "lesser" ? ArmorVariant::lesser : ArmorVariant::greater;
    result.parent_provenance_json = lookup_armor_parent(tier, variant, stock.audit->item_roll).provenance_json;
    if (!result.item.name.empty()) result.nested_provenance_json = result.provenance_json;
    return result;
}
PreparedArmorResolution prepare_pending_armor_resolution(const std::string& settlement_id, const SettlementMagicItemStock& stock,
    ArmorChoice choice, int nested_roll, const std::string& item_name, std::optional<int> price_gp) {
    if (settlement_id.empty()) throw std::invalid_argument("Settlement requires a stable ID");
    if (item_name.find_first_not_of(" \t\r\n\f\v") == std::string::npos || (price_gp && *price_gp < 0))
        throw std::invalid_argument("GM item name and nonnegative price are required");
    const auto result = preview_pending_armor(stock, choice, nested_roll);
    if ((result.status != ArmorResolutionStatus::specific_armor && result.status != ArmorResolutionStatus::specific_shield)
        || result.item.name.empty() || result.parent_provenance_json.empty() || result.nested_provenance_json.empty())
        throw std::invalid_argument("Only a sourced specific-item preview can be prepared");
    return {choice, nested_roll, item_name, price_gp, result.parent, result.item,
        stock.audit->source_profile, result.parent_provenance_json, result.nested_provenance_json, stock, settlement_id};
}
Kingdom confirm_pending_armor_resolution(const Kingdom& kingdom, std::size_t settlement_index,
    std::size_t stock_index, const PreparedArmorResolution& prepared) {
    validate(kingdom);
    if (settlement_index >= kingdom.settlements.size() || stock_index >= kingdom.settlements[settlement_index].random_magic_item_stock.size())
        throw std::invalid_argument("Stock target no longer exists");
    std::size_t matching_ids = 0;
    for (const auto& city : kingdom.settlements) if (city.id == prepared.settlement_id) ++matching_ids;
    if (prepared.settlement_id.empty() || matching_ids != 1 || kingdom.settlements[settlement_index].id != prepared.settlement_id)
        throw std::invalid_argument("Prepared armor settlement has changed");
    const auto& current = kingdom.settlements[settlement_index].random_magic_item_stock[stock_index];
    const auto& original = prepared.source_stock;
    if (!current.audit || !original.audit || current.tier != original.tier || current.slot_index != original.slot_index
        || current.state != original.state || current.source_table != original.source_table || current.source_url != original.source_url
        || current.generated_turn != original.generated_turn || current.last_changed_turn != original.last_changed_turn
        || current.removal_turn != original.removal_turn || current.resolution_kind != original.resolution_kind
        || current.resolution_provenance != original.resolution_provenance
        || current.item_name != original.item_name || current.price_gp != original.price_gp || current.price_known != original.price_known
        || current.audit->seed != original.audit->seed || current.audit->category_roll != original.audit->category_roll
        || current.audit->category != original.audit->category || current.audit->variant != original.audit->variant
        || current.audit->item_roll != original.audit->item_roll || current.audit->source_profile != original.audit->source_profile
        || current.audit->algorithm != original.audit->algorithm || !(current.audit->capture == original.audit->capture))
        throw std::invalid_argument("Prepared armor source has changed");
    const auto fresh = prepare_pending_armor_resolution(prepared.settlement_id, current, prepared.choice, prepared.nested_roll, prepared.item_name, prepared.price_gp);
    auto same_row = [](const ArmorReferenceRow& a, const ArmorReferenceRow& b) {
        return a.minimum == b.minimum && a.maximum == b.maximum && a.row_index == b.row_index && a.roll == b.roll
            && a.name == b.name && a.price_gp == b.price_gp && a.source_code == b.source_code && a.provenance_json == b.provenance_json;
    };
    if (!same_row(fresh.parent_row, prepared.parent_row) || !same_row(fresh.selected_row, prepared.selected_row)
        || fresh.source_profile != prepared.source_profile || fresh.parent_provenance_json != prepared.parent_provenance_json
        || fresh.nested_provenance_json != prepared.nested_provenance_json)
        throw std::invalid_argument("Prepared armor resolution no longer matches stock");
    auto candidate = kingdom;
    auto& city = candidate.settlements[settlement_index];
    auto& stock = city.random_magic_item_stock[stock_index];
    auto previous = stock; previous.removal_turn = kingdom.turn;
    previous.source_validation_identity = "armor-source-category-v1";
    city.random_magic_item_history.push_back(std::move(previous));
    stock.state = "generated"; stock.item_name = fresh.item_name;
    stock.price_known = fresh.price_gp.has_value(); stock.price_gp = fresh.price_gp.value_or(0);
    stock.last_changed_turn = kingdom.turn; stock.resolution_kind = "armor_confirmed";
    stock.resolution_provenance.clear();
    stock.armor_resolution = ConfirmedArmorResolution{fresh.choice, fresh.nested_roll, fresh.parent_row, fresh.selected_row,
        fresh.source_profile, fresh.parent_provenance_json, fresh.nested_provenance_json,
        "armor-capture-v1-001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66"};
    validate(candidate);
    return candidate;
}
std::string format_pending_armor_provenance(const ArmorResolution& result) {
    using nlohmann::json;
    auto table = [](const std::string& text, const char* node) -> std::string {
        if (text.empty()) return "unavailable";
        const auto data = json::parse(text);
        if (data.contains("binding")) return "inventory table " + std::to_string(data.at("binding").at("inventory_table_index").get<int>());
        if (data.contains("nodes")) for (const auto& n : data.at("nodes"))
            if (n.at("id") == node) return "inventory table " + std::to_string(n.at("source").at("table_index").get<int>());
        return "unavailable";
    };
    std::string text = " Parent source: " + table(result.parent_provenance_json, "greater-major-armor-or-shield") + "; references/magic-item-link-inventory.json.";
    if (!result.nested_provenance_json.empty())
        text += " Nested source: " + table(result.nested_provenance_json, "greater-major-specific-armor") + "; " +
            (result.nested_provenance_json.find("\"binding\"") != std::string::npos ? "references/magic-item-specific-armor-shield-bindings.json." : "references/magic-item-armor-review.json.");
    return text + " Table bindings independently observed; captured bytes and book parity not proven.";
}
}
