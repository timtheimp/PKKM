#include "pkkm/ring_reference.hpp"
#include "pkkm/magic_item_tables.hpp"
#include <stdexcept>

namespace pkkm {

RingReference resolve_ring_reference(SpellItemProfile profile, RingTable table, int roll) {
    if (profile != SpellItemProfile::D20PFSRD)
        throw std::invalid_argument("ring reference unsupported for this profile");
    if (roll < 1 || roll > 100)
        throw std::invalid_argument("ring roll must be 1-100");

    static const auto tables = load_magic_item_tables();

    std::string tier_label;
    switch (table) {
        case RingTable::LesserMinor:   tier_label = "lesser-minor"; break;
        case RingTable::GreaterMinor:  tier_label = "greater-minor"; break;
        case RingTable::LesserMedium:  tier_label = "lesser-medium"; break;
        case RingTable::GreaterMedium: tier_label = "greater-medium"; break;
        case RingTable::LesserMajor:   tier_label = "lesser-major"; break;
        case RingTable::GreaterMajor:  tier_label = "greater-major"; break;
        default: throw std::invalid_argument("invalid ring table");
    }

    const auto entry = lookup_magic_item_roll(tables, MagicItemTableType::Ring, tier_label, roll);

    return RingReference{
        profile, roll, entry.name, entry.price_gp, entry.source_code,
        "https://www.d20pfsrd.com/magic-items/rings/"
    };
}

} // namespace pkkm