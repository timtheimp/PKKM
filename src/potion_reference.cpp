#include "pkkm/potion_reference.hpp"
#include <stdexcept>

namespace pkkm {
namespace {
struct Row { int last; int spell_level; int caster_level; };
// Potions table captured in references/magic-item-link-inventory.json.
constexpr Row minor[] = {{20, 0, 1}, {60, 1, 1}, {100, 2, 3}};
constexpr Row medium[] = {{20, 1, 1}, {60, 2, 3}, {100, 3, 5}};
constexpr Row major[] = {{20, 2, 3}, {100, 3, 5}};

template <size_t N> PotionSpellLevelResult lookup(const Row (&rows)[N], int roll, const char* url) {
    for (const auto& row : rows) if (roll <= row.last) return {row.spell_level, row.caster_level, true, url};
    throw std::logic_error("incomplete potion table");
}
}
PotionSpellLevelResult resolve_potion_spell_level(SpellItemProfile profile, PotionTier tier, int roll) {
    if (profile == SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD");
    if (profile != SpellItemProfile::D20PFSRD && profile != SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("potion table profile unsupported");
    if (roll < 1 || roll > 100) throw std::invalid_argument("potion roll must be 1-100");
    const char* url = profile == SpellItemProfile::UltimateEquipment
        ? "https://www.opengamingstore.com/products/pathfinder-roleplaying-game-ultimate-equipment"
        : "https://www.d20pfsrd.com/magic-items/potions/";
    switch (tier) {
        case PotionTier::Minor: return lookup(minor, roll, url);
        case PotionTier::Medium: return lookup(medium, roll, url);
        case PotionTier::Major: return lookup(major, roll, url);
        default: throw std::invalid_argument("invalid potion tier");
    }
}
} // namespace pkkm
