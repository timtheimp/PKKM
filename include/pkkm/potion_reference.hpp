#pragma once

#include "pkkm/spell_item_profiles.hpp"
#include <string>

namespace pkkm {

enum class PotionTier { Minor, Medium, Major };
struct PotionSpellLevelResult {
    int spell_level;
    int caster_level;
    bool spell_selection_required;
    std::string source_url;
};

// Pure d20PFSRD potion/oil table lookup; no spell, stock, or price selection.
// Throws std::invalid_argument for unsupported profiles, tiers, or d100 rolls.
PotionSpellLevelResult resolve_potion_spell_level(SpellItemProfile profile, PotionTier tier, int roll);

} // namespace pkkm
