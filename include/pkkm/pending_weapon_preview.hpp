#pragma once
#include "pkkm/kingdom.hpp"
#include <optional>
#include <string>
namespace pkkm {
enum class WeaponPreviewStatus { unresolved_base_weapon, requires_specific_roll, specific_weapon, unresolved_source_gap };
struct WeaponPreview {
    WeaponPreviewStatus status;
    std::optional<int> nested_roll;
    std::string parent_row_json, item_row_json;
    std::string parent_provenance_json, nested_provenance_json;
    std::string unresolved;
};
// Audited lesser/greater minor, medium and major weapons; read-only, never assigns stock or price.
WeaponPreview preview_pending_weapon(const SettlementMagicItemStock& stock, std::optional<int> nested_roll = std::nullopt);
}
