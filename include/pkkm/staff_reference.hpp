#pragma once
#include "pkkm/spell_item_profiles.hpp"
#include <string>
#include <optional>

namespace pkkm {

enum class StaffTable { LesserMedium, GreaterMedium, LesserMajor, GreaterMajor };

struct StaffReference {
    SpellItemProfile profile;
    int roll;
    std::string item_name;
    std::string price_gp;
    std::string source_code;
    std::string source_url;
    std::string provenance_json;
};

// GM-selected d100 staff lookup; no stock, no price selection
StaffReference resolve_staff_reference(SpellItemProfile profile, StaffTable table, int roll);

} // namespace pkkm