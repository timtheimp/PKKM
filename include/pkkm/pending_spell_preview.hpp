#pragma once

#include "pkkm/kingdom.hpp"
#include <optional>
#include <string>

namespace pkkm {

struct PendingSpellLevelPreview {
    SpellItemProfile profile;
    int level_roll;
    int spell_level;
    std::optional<int> caster_level;
    bool spell_selection_required;
    std::string source_url;
};

// Read-only lookup. Throws invalid_argument for ineligible stock, unsupported
// profiles (other than D20PFSRD and Ultimate Equipment), and invalid caller-supplied rolls.
// Does not choose a spell, price, or resolve the stock entry.
PendingSpellLevelPreview preview_pending_spell_level(const SettlementMagicItemStock& stock,
                                                     SpellItemProfile profile, int level_roll);

} // namespace pkkm
