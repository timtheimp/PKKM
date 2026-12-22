#pragma once

#include "pkkm/spell_item_profiles.hpp"
#include <string>

namespace pkkm {

enum class WandTier { Minor, Medium, Major };
struct WandSpellLevelResult {
    int spell_level;
    bool spell_selection_required;
    std::string source_url;
};

// Pure snapshot lookup; never selects a spell, determines price, or changes stock.
// Throws std::invalid_argument for unsupported profiles, tiers, or d100 rolls.
WandSpellLevelResult resolve_wand_spell_level(SpellItemProfile profile, WandTier tier, int roll);

} // namespace pkkm
