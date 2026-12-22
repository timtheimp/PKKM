#pragma once
#include "pkkm/spell_item_profiles.hpp"
#include <string>
#include <optional>

namespace pkkm {

enum class RingTable { LesserMinor, GreaterMinor, LesserMedium, GreaterMedium, LesserMajor, GreaterMajor };

struct RingReference {
    SpellItemProfile profile;
    int roll;
    std::string item_name;
    std::string price_gp;
    std::string source_code;
    std::string source_url;
    std::string provenance_json;
};

// GM-selected d100 ring lookup; no stock, no price selection
RingReference resolve_ring_reference(SpellItemProfile profile, RingTable table, int roll);

} // namespace pkkm