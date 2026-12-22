#pragma once
#include "pkkm/kingdom.hpp"
#include <optional>
#include <string>
#include <vector>
namespace pkkm {
enum class WeaponAbilityCategory { melee, ranged, ammunition };
enum class WeaponAbilityStatus { pending_unsupported, pending_weapon_category, pending_unverified_route, pending_nested_roll, conditional_result, pending_source_gap, pending_ability_selection, pending_missing_plus4_fragment };
struct WeaponAbilityPreview {
 WeaponAbilityStatus status;
 std::optional<WeaponAbilityCategory> category;
 std::optional<int> roll;
 std::string parent_row_json, parent_provenance_json, ability_row_json, nested_provenance_json;
 std::string unresolved;
 bool routing_unverified = false;
 std::vector<int> available_bonuses;
 int selected_bonus = 0;
};
// Caller choice and rolls only; conditional source reference, never stock generation.
WeaponAbilityPreview preview_weapon_ability(const SettlementMagicItemStock&, std::optional<WeaponAbilityCategory> = {}, std::optional<int> = {});
}