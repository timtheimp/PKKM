#include "pkkm/staff_reference.hpp"
#include "pkkm/magic_item_tables.hpp"
#include <stdexcept>

namespace pkkm {

StaffReference resolve_staff_reference(SpellItemProfile profile, StaffTable table, int roll) {
    if (profile != SpellItemProfile::D20PFSRD)
        throw std::invalid_argument("staff reference unsupported for this profile");
    if (roll < 1 || roll > 100)
        throw std::invalid_argument("staff roll must be 1-100");

    static const auto tables = load_magic_item_tables();

    std::string tier_label;
    switch (table) {
        case StaffTable::LesserMedium:  tier_label = "lesser-medium"; break;
        case StaffTable::GreaterMedium: tier_label = "greater-medium"; break;
        case StaffTable::LesserMajor:   tier_label = "lesser-major"; break;
        case StaffTable::GreaterMajor:  tier_label = "greater-major"; break;
        default: throw std::invalid_argument("invalid staff table");
    }

    const auto entry = lookup_magic_item_roll(tables, MagicItemTableType::Staff, tier_label, roll);

    return StaffReference{
        profile, roll, entry.name, entry.price_gp, entry.source_code,
        "https://www.d20pfsrd.com/magic-items/staves/"
    };
}

} // namespace pkkm