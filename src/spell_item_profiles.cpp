#include "pkkm/spell_item_profiles.hpp"
#include <stdexcept>

namespace pkkm {
namespace { constexpr const char* field = "spell_item_source_profile"; }

std::string spell_item_profile_name(SpellItemProfile profile) {
    switch (profile) {
    case SpellItemProfile::LegacyUnspecified: return "legacy-unspecified";
    case SpellItemProfile::D20PFSRD: return "d20pfsrd";
    case SpellItemProfile::UltimateEquipment: return "ultimate-equipment";
    }
    throw std::invalid_argument("Invalid spell-item source profile");
}
SpellItemProfile spell_item_profile_from_name(const std::string& name) {
    if (name == "legacy-unspecified") return SpellItemProfile::LegacyUnspecified;
    if (name == "d20pfsrd") return SpellItemProfile::D20PFSRD;
    if (name == "ultimate-equipment") return SpellItemProfile::UltimateEquipment;
    throw std::invalid_argument("Unknown spell-item source profile: " + name);
}
SpellItemProfile read_spell_item_profile(const nlohmann::json& root) {
    if (!root.is_object()) throw std::invalid_argument("Save root must be an object");
    const auto it = root.find(field);
    if (it == root.end()) return SpellItemProfile::LegacyUnspecified;
    if (!it->is_string()) throw std::invalid_argument("Spell-item source profile must be a string");
    return spell_item_profile_from_name(it->get<std::string>());
}
void write_spell_item_profile(nlohmann::json& root, SpellItemProfile profile) {
    if (!root.is_object()) throw std::invalid_argument("Save root must be an object");
    const auto name = spell_item_profile_name(profile);
    root[field] = name;
}
} // namespace pkkm
