#pragma once
#include "pkkm/spell_item_profiles.hpp"
#include <string>
#include <optional>

namespace pkkm {

enum class RodTable { Rod, Metamagic1, Metamagic2, Metamagic3, LesserMedium, GreaterMedium, LesserMajor, GreaterMajor };

struct RodReference {
    SpellItemProfile profile;
    int roll;
    int spell_level;
    std::optional<int> enhancement;  // for metamagic rods: +1, +2, +3 spell level
    std::string item_name;
    std::string price_gp;
    std::string source_code;
    std::string source_url;
    std::string provenance_json;
};

// GM-selected d100 rod lookup; no stock, no price selection, no spell selection
// Throws for unsupported profiles, tiers, or rolls
RodReference resolve_rod_reference(SpellItemProfile profile, RodTable table, int roll);

} // namespace pkkm