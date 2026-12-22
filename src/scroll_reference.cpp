#include "pkkm/scroll_reference.hpp"
#include <stdexcept>

namespace pkkm {
namespace {
struct Row { int last; int level; };
// d20PFSRD, Table: Scrolls, captured in references/magic-item-link-inventory.json:
// https://www.d20pfsrd.com/magic-items/scrolls/#TOC-Table:-Scrolls
constexpr Row minor[] = {{5, 0}, {50, 1}, {95, 2}, {100, 3}};
constexpr Row medium[] = {{5, 2}, {65, 3}, {95, 4}, {100, 5}};
constexpr Row major[] = {{5, 4}, {50, 5}, {70, 6}, {85, 7}, {95, 8}, {100, 9}};

template <size_t N> int lookup(const Row (&rows)[N], int roll, const char* url) {
    for (const auto& row : rows) if (roll <= row.last) return row.level;
    throw std::logic_error("incomplete scroll table");
}
}
ScrollSpellLevelResult resolve_scroll_spell_level(SpellItemProfile profile, ScrollTier tier, int roll) {
    if (profile == SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD");
    if (profile != SpellItemProfile::D20PFSRD && profile != SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("scroll table profile unsupported");
    if (roll < 1 || roll > 100) throw std::invalid_argument("scroll roll must be 1-100");
    const char* url = profile == SpellItemProfile::UltimateEquipment
        ? "https://www.opengamingstore.com/products/pathfinder-roleplaying-game-ultimate-equipment"
        : "https://www.d20pfsrd.com/magic-items/scrolls/";
    int level;
    switch (tier) {
        case ScrollTier::Minor: level = lookup(minor, roll, url); break;
        case ScrollTier::Medium: level = lookup(medium, roll, url); break;
        case ScrollTier::Major: level = lookup(major, roll, url); break;
        default: throw std::invalid_argument("invalid scroll tier");
    }
    return {level, true, url};
}
} // namespace pkkm
