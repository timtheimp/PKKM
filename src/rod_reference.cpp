#include "pkkm/rod_reference.hpp"
#include "pkkm/magic_item_tables.hpp"
#include <stdexcept>

namespace pkkm {

RodReference resolve_rod_reference(SpellItemProfile profile, RodTable table, int roll) {
    if (profile != SpellItemProfile::D20PFSRD)
        throw std::invalid_argument("rod reference unsupported for this profile");
    if (roll < 1 || roll > 100)
        throw std::invalid_argument("rod roll must be 1-100");

    static const auto tables = load_magic_item_tables();

    std::string tier_label;
    switch (table) {
        case RodTable::LesserMedium:  tier_label = "lesser-medium"; break;
        case RodTable::GreaterMedium: tier_label = "greater-medium"; break;
        case RodTable::LesserMajor:   tier_label = "lesser-major"; break;
        case RodTable::GreaterMajor:  tier_label = "greater-major"; break;  // uses staves table
        default: throw std::invalid_argument("rod table not yet implemented");
    }

    const auto entry = lookup_magic_item_roll(tables, MagicItemTableType::Rod, tier_label, roll);

    return RodReference{
        profile, roll, 0, std::nullopt,
        entry.name, entry.price_gp, entry.source_code,
        "https://www.d20pfsrd.com/magic-items/rods/"
    };
}

} // namespace pkkm
