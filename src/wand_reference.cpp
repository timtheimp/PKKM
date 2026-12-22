#include "pkkm/wand_reference.hpp"
#include <stdexcept>

namespace pkkm {
namespace {
struct Row { int last; int level; };
// d20PFSRD Table: Wands, captured in references/magic-item-link-inventory.json.
constexpr Row minor[] = {{5, 0}, {60, 1}, {100, 2}};
constexpr Row medium[] = {{60, 2}, {100, 3}};
constexpr Row major[] = {{60, 3}, {100, 4}};

template <size_t N> int lookup(const Row (&rows)[N], int roll, const char* url) {
    for (const auto& row : rows) if (roll <= row.last) return row.level;
    throw std::logic_error("incomplete wand table");
}
}
WandSpellLevelResult resolve_wand_spell_level(SpellItemProfile profile, WandTier tier, int roll) {
    if (profile == SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD");
    if (profile != SpellItemProfile::D20PFSRD && profile != SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("wand table profile unsupported");
    if (roll < 1 || roll > 100) throw std::invalid_argument("wand roll must be 1-100");
    const char* url = profile == SpellItemProfile::UltimateEquipment
        ? "https://www.opengamingstore.com/products/pathfinder-roleplaying-game-ultimate-equipment"
        : "https://www.d20pfsrd.com/magic-items/wands/";
    int level;
    switch (tier) {
        case WandTier::Minor: level = lookup(minor, roll, url); break;
        case WandTier::Medium: level = lookup(medium, roll, url); break;
        case WandTier::Major: level = lookup(major, roll, url); break;
        default: throw std::invalid_argument("invalid wand tier");
    }
    return {level, true, url};
}
} // namespace pkkm
