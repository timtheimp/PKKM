#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace pkkm {

// This selection does not describe existing stock or enable a generation table.
enum class SpellItemProfile { LegacyUnspecified, D20PFSRD, UltimateEquipment };

std::string spell_item_profile_name(SpellItemProfile profile);
SpellItemProfile spell_item_profile_from_name(const std::string& name);
// Missing field is a legacy save; a present but malformed field is an error.
SpellItemProfile read_spell_item_profile(const nlohmann::json& root);
// Changes only the selection field; never updates stock or its audit records.
void write_spell_item_profile(nlohmann::json& root, SpellItemProfile profile);

} // namespace pkkm
