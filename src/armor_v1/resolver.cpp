#include "pkkm/frozen_armor.hpp"
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace pkkm::armor_v1 {
ArmorParentReference lookup_armor_parent(ArmorTier, ArmorVariant, int);
ArmorResolution resolve_greater_major_armor(int, ArmorChoice, std::optional<int>);
static ArmorResolution frozen_impl(const SettlementMagicItemStock& stock, ArmorChoice choice,
                                      std::optional<int> item_roll) {
    if (stock.state != "manual_resolution" || !stock.audit ||
        stock.source_table != "Armor and shields" || stock.audit->category != stock.source_table ||
        stock.audit->source_profile != "d20pfsrd-all-captured" ||
        stock.audit->category_roll < 1 || stock.audit->category_roll > 100 ||
        stock.audit->item_roll < 1 || stock.audit->item_roll > 100)
        throw std::invalid_argument("stock is not audited pending armor");
    if (stock.audit->algorithm != "mt19937_64-std-uniform-int-distribution-two-stream-v1" || stock.audit->category_roll > (stock.tier == "minor" ? 4 : 10)) throw std::invalid_argument("Invalid v1 armor category audit");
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
    const auto parent = armor_v1::lookup_armor_parent(tier, variant, stock.audit->item_roll);
    if (tier == ArmorTier::major && variant == ArmorVariant::greater)
        return armor_v1::resolve_greater_major_armor(stock.audit->item_roll, choice, item_roll);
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
ArmorResolution resolve(const SettlementMagicItemStock& stock, ArmorChoice choice, std::optional<int> item_roll) {
    auto result = frozen_impl(stock, choice, item_roll);
    const auto tier = stock.tier == "minor" ? ArmorTier::minor : stock.tier == "medium" ? ArmorTier::medium : ArmorTier::major;
    const auto variant = stock.audit->variant == "lesser" ? ArmorVariant::lesser : ArmorVariant::greater;
    result.parent_provenance_json = armor_v1::lookup_armor_parent(tier, variant, stock.audit->item_roll).provenance_json;
    if (!result.item.name.empty()) result.nested_provenance_json = result.provenance_json;
    return result;
}
}
namespace pkkm {
ArmorResolution resolve_frozen_armor(const std::string& identity, const SettlementMagicItemStock& stock, ArmorChoice choice, std::optional<int> roll) {
 if (identity != "armor-capture-v1-001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66") throw std::invalid_argument("Unknown or missing armor source identity");
 return armor_v1::resolve(stock, choice, roll);
}
}
