#include "pkkm/pending_spell_preview.hpp"
#include "pkkm/potion_reference.hpp"
#include "pkkm/scroll_reference.hpp"
#include "pkkm/wand_reference.hpp"
#include <stdexcept>

namespace pkkm {
namespace {
template<class Tier> Tier tier_from_string(const std::string& tier) {
    if (tier == "minor") return Tier::Minor;
    if (tier == "medium") return Tier::Medium;
    if (tier == "major") return Tier::Major;
    throw std::invalid_argument("invalid pending spell item tier");
}
}
PendingSpellLevelPreview preview_pending_spell_level(const SettlementMagicItemStock& stock,
                                                     SpellItemProfile profile, int level_roll) {
    if (profile == SpellItemProfile::UltimateEquipment)
        throw std::invalid_argument("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD");
    if (profile != SpellItemProfile::D20PFSRD)
        throw std::invalid_argument("spell item profile unsupported");
    if (level_roll < 1 || level_roll > 100)
        throw std::invalid_argument("spell level roll must be 1-100");
    if (stock.state != "manual_resolution" || !stock.audit ||
        stock.source_table != stock.audit->category || stock.audit->source_profile != "d20pfsrd-all-captured" ||
        stock.audit->category_roll < 1 || stock.audit->category_roll > 100 ||
        stock.audit->item_roll < 1 || stock.audit->item_roll > 100 ||
        (stock.audit->variant != "lesser" && stock.audit->variant != "greater"))
        throw std::invalid_argument("stock is not an audited pending category");
    validate_random_magic_item_audit_category(stock.tier, *stock.audit);
    const auto& category = stock.audit->category;
    if (category == "Potions") {
        const auto r = resolve_potion_spell_level(profile, tier_from_string<PotionTier>(stock.tier), level_roll);
        return {profile, level_roll, r.spell_level, r.caster_level, r.spell_selection_required, r.source_url};
    }
    if (category == "Scrolls") {
        const auto r = resolve_scroll_spell_level(profile, tier_from_string<ScrollTier>(stock.tier), level_roll);
        return {profile, level_roll, r.spell_level, std::nullopt, r.spell_selection_required, r.source_url};
    }
    if (category == "Wands") {
        const auto r = resolve_wand_spell_level(profile, tier_from_string<WandTier>(stock.tier), level_roll);
        return {profile, level_roll, r.spell_level, std::nullopt, r.spell_selection_required, r.source_url};
    }
    throw std::invalid_argument("pending category is not a spell item");
}
} // namespace pkkm
