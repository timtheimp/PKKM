#include "pkkm/pending_spell_preview.hpp"
#include "pkkm/buildings.hpp"
#include "pkkm/potion_reference.hpp"
#include "pkkm/scroll_reference.hpp"
#include "pkkm/wand_reference.hpp"
#include <stdexcept>
#include <string>
#include <iostream>
#include <cstdio>

static void require(bool ok) { if (!ok) throw std::runtime_error("pending spell preview failure"); }
template<class F> static void invalid(F f) { try { f(); } catch (const std::invalid_argument&) { return; } throw std::runtime_error("expected invalid_argument"); }
int main() {
    using namespace pkkm;
    SettlementMagicItemStock stock;
    stock.tier = "minor"; stock.slot_index = 1; stock.state = "manual_resolution";
    stock.source_table = "Potions";
    stock.audit = SettlementMagicItemAudit{42, 10, "Potions", "lesser", 72, "d20pfsrd-all-captured", "mt19937_64-std-uniform-int-distribution-two-stream-v1"};
    auto contradictory = stock; contradictory.audit->category_roll = 5;
    invalid([&]{ preview_pending_spell_level(contradictory, SpellItemProfile::D20PFSRD, 20); });
    auto mismatched_source = stock; mismatched_source.audit->source_profile = "ultimate-equipment";
    invalid([&]{ preview_pending_spell_level(mismatched_source, SpellItemProfile::D20PFSRD, 20); });
    auto unknown_source = stock; unknown_source.audit->source_profile = "historical-unknown";
    invalid([&]{ preview_pending_spell_level(unknown_source, SpellItemProfile::D20PFSRD, 20); });
    Kingdom historical;
    Settlement historical_city; historical_city.name = "Historical";
    historical_city.random_magic_item_stock.push_back(unknown_source);
    historical.settlements.push_back(historical_city);
    const std::string historical_path = "pending_spell_historical_test.json";
    save(historical, historical_path);
    const auto loaded_historical = load(historical_path);
    std::remove(historical_path.c_str());
    const auto& historical_stock = loaded_historical.settlements.at(0).random_magic_item_stock.at(0);
    require(historical_stock.audit && historical_stock.audit->source_profile == "historical-unknown");
    invalid([&]{ preview_pending_spell_level(historical_stock, SpellItemProfile::D20PFSRD, 20); });
    auto unsupported = stock; unsupported.audit->algorithm = "legacy-unknown";
    invalid([&]{ preview_pending_spell_level(unsupported, SpellItemProfile::D20PFSRD, 20); });
    const auto potion = preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 20);
    require(potion.spell_level == 0 && potion.caster_level && *potion.caster_level == 1);
    require(potion.source_url == "https://www.d20pfsrd.com/magic-items/potions/" && potion.profile == SpellItemProfile::D20PFSRD);
    require(potion.level_roll == 20 && potion.spell_selection_required && stock.audit->item_roll == 72 && stock.state == "manual_resolution");
    stock.source_table = "Scrolls"; stock.audit->category = "Scrolls"; stock.audit->category_roll = 47;
    auto scroll = preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 100);
    require(scroll.spell_level == 3 && !scroll.caster_level && scroll.source_url == "https://www.d20pfsrd.com/magic-items/scrolls/");
    stock.source_table = "Wands"; stock.audit->category = "Wands"; stock.tier = "major"; stock.audit->category_roll = 76;
    auto wand = preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 100);
    require(wand.spell_level == 4 && !wand.caster_level && wand.source_url == "https://www.d20pfsrd.com/magic-items/wands/");
    invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::LegacyUnspecified, 1); });
    invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 0); });
    invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 101); });
    stock.state = "generated"; invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 1); });
    stock.state = "manual_resolution"; stock.tier = "invalid"; invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 1); });
    stock.tier = "minor"; stock.audit->category = "Potions"; invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 1); });
    stock.audit.reset(); invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 1); });
    for (const auto& wanted : {std::string("Potions"), std::string("Scrolls"), std::string("Wands")}) {
        SettlementMagicItemPreview slots; slots.minor_slots = 1;
        std::uint64_t seed = 0;
        while (preview_settlement_random_magic_items(slots, seed).candidates[0].category != wanted) ++seed;
        RandomMagicItemCatalogReference catalog; catalog.source_profile = "d20pfsrd-all-captured";
        Settlement city;
        require(apply_random_magic_item_upkeep(city, slots, catalog, seed, 1) == 1);
        const auto before = city.random_magic_item_stock.at(0);
        const auto result = preview_pending_spell_level(city.random_magic_item_stock.at(0), SpellItemProfile::D20PFSRD, 1);
        try { preview_pending_spell_level(city.random_magic_item_stock.at(0), SpellItemProfile::UltimateEquipment, 1); require(false); }
        catch (const std::invalid_argument& e) { require(std::string(e.what()).find("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD") != std::string::npos); }
        const auto& after = city.random_magic_item_stock.at(0);
        require(result.spell_selection_required && after.tier == before.tier && after.slot_index == before.slot_index
            && after.state == before.state && after.item_name == before.item_name && after.price_gp == before.price_gp
            && after.source_table == before.source_table && after.source_url == before.source_url
            && after.generated_turn == before.generated_turn && after.last_changed_turn == before.last_changed_turn
            && after.removal_turn == before.removal_turn && after.price_known == before.price_known
            && after.resolution_kind == before.resolution_kind && after.resolution_provenance == before.resolution_provenance
            && after.audit && before.audit && after.audit->seed == before.audit->seed
            && after.audit->category_roll == before.audit->category_roll && after.audit->category == before.audit->category
            && after.audit->variant == before.audit->variant && after.audit->item_roll == before.audit->item_roll
            && after.audit->source_profile == before.audit->source_profile && after.audit->algorithm == before.audit->algorithm);
        auto malformed = before; malformed.audit->source_profile.clear();
        invalid([&]{ preview_pending_spell_level(malformed, SpellItemProfile::D20PFSRD, 1); });
        malformed = before; malformed.audit->item_roll = 0;
        invalid([&]{ preview_pending_spell_level(malformed, SpellItemProfile::D20PFSRD, 1); });
        malformed = before; malformed.audit->category_roll = 101;
        invalid([&]{ preview_pending_spell_level(malformed, SpellItemProfile::D20PFSRD, 1); });
        malformed = before; malformed.audit->variant = "bad";
        invalid([&]{ preview_pending_spell_level(malformed, SpellItemProfile::D20PFSRD, 1); });
    }
    stock.audit = SettlementMagicItemAudit{}; stock.audit->category = "Rings"; stock.source_table = "Rings";
    invalid([&]{ preview_pending_spell_level(stock, SpellItemProfile::D20PFSRD, 1); });
    std::cout << "pending spell preview tests passed\n";
}
