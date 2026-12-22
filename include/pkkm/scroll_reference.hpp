#pragma once

#include "pkkm/spell_item_profiles.hpp"
#include <string>

namespace pkkm {

enum class ScrollTier { Minor, Medium, Major };
struct ScrollSpellLevelResult {
    int spell_level;
    bool spell_selection_required;
    std::string source_url;
};

// Pure table lookup only; never selects a spell, determines a price, or changes stock.
// Throws std::invalid_argument for unsupported profiles, tiers, or d100 rolls.
ScrollSpellLevelResult resolve_scroll_spell_level(SpellItemProfile profile, ScrollTier tier, int roll);

} // namespace pkkm
