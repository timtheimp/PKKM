#pragma once
#include "pkkm/kingdom.hpp"
#include "pkkm/magic_armor_reference.hpp"

namespace pkkm {
// A non-mutating preparation only: it does not approve an item, modify stock,
// or persist an audit. The GM supplies the item name and price explicitly.
struct PreparedArmorResolution {
    ArmorChoice choice;
    int nested_roll;
    std::string item_name;
    std::optional<int> price_gp;
    ArmorReferenceRow parent_row, selected_row;
    std::string source_profile, parent_provenance_json, nested_provenance_json;
    SettlementMagicItemStock source_stock;
    std::string settlement_id;
};
PreparedArmorResolution prepare_pending_armor_resolution(const std::string& settlement_id, const SettlementMagicItemStock& stock,
    ArmorChoice choice, int nested_roll, const std::string& item_name, std::optional<int> price_gp);
Kingdom confirm_pending_armor_resolution(const Kingdom& kingdom, std::size_t settlement_index,
    std::size_t stock_index, const PreparedArmorResolution& prepared);
std::string format_pending_armor_provenance(const ArmorResolution& result);
// Read-only parent preview for all tier/variant tables using the saved audit roll.
// item_roll applies to supported specific paths; lesser-minor supports explicit armor only.
// Its shield link is unresolved, and all other unsupported nested paths remain manual.
ArmorResolution preview_pending_armor(const SettlementMagicItemStock& stock, ArmorChoice choice,
                                      std::optional<int> item_roll = std::nullopt);
}
