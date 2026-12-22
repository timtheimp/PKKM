#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pkkm/buildings.hpp"
#include "pkkm/kingdom.hpp"
#include "pkkm/magic_item_tables.hpp"
#include <nlohmann/json.hpp>
#include <cassert>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <tuple>

using namespace pkkm;

int main(int argc, char** argv) {
    assert(argc == 2);
    const auto buildings = load_building_catalog(argv[1]);
    RandomMagicItemCatalogReference catalog;
    catalog.source_profile = "d20pfsrd-all-captured";
    catalog.record_count = 1;
    catalog.records.push_back({"rings", "minor", "lesser", "Lesser Minor Rings", 1, 100,
        "Ring of counterspells", 4000, "https://www.d20pfsrd.com/magic-items/rings"});
    Kingdom initial;
    assert(initial.magic_item_upkeep_source == "legacy-catalog");
    initial.auto_generate_city_magic_items = true;
    Settlement city{"Tiered Magic",0,0,0,0,0,0,{{"Black Market (2H)",2}}};
    city.id = "test.city";
    initial.settlements = {city};
    GreenbeltHex hex; hex.claimed = true; hex.claim_turn = 1; hex.settlement_id = city.id;
    initial.greenbelt_map.hexes = {hex};
    set_turn_checklist_step(initial, 1, "upkeep.stability", true);
    set_turn_checklist_step(initial, 1, "upkeep.consumption", true);
    auto bypass = initial;
    assert(!complete_current_turn_checklist_step(bypass, 1, "upkeep.magic_items"));
    assert(turn_checklist_status(bypass, 1).next_step_id == "upkeep.magic_items");
    assert(bypass.settlements[0].random_magic_item_stock.empty());
    auto automatic = initial;
    complete_magic_item_upkeep(automatic, buildings, catalog, 42);
    assert(automatic.settlements[0].magic_item_upkeep_turn == 1);
    assert(!automatic.settlements[0].random_magic_item_stock.empty());
    assert(turn_checklist_status(automatic, 1).next_step_id != "upkeep.magic_items");
    const auto save_path = std::filesystem::path(argv[0]).parent_path() /
        ("upkeep-regression-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    save(automatic, save_path.string());
    const auto reloaded = load(save_path.string());
    std::filesystem::remove(save_path);
    assert(reloaded.auto_generate_city_magic_items);
    assert(reloaded.settlements[0].magic_item_upkeep_turn == 1);
    assert(turn_checklist_status(reloaded, 1).next_step_id == turn_checklist_status(automatic, 1).next_step_id);
    const auto& original_stock = automatic.settlements[0].random_magic_item_stock;
    const auto& restored_stock = reloaded.settlements[0].random_magic_item_stock;
    assert(restored_stock.size() == original_stock.size());
    assert(restored_stock[0].audit && !restored_stock[0].audit->capture.has_value());
    assert(std::any_of(original_stock.begin(), original_stock.end(), [](const auto& item) {
        return item.state == "manual_resolution";
    }));
    for (std::size_t i = 0; i < original_stock.size(); ++i) {
        assert(restored_stock[i].state == original_stock[i].state);
        assert(restored_stock[i].resolution_kind == original_stock[i].resolution_kind);
        assert(restored_stock[i].item_name == original_stock[i].item_name);
        assert(restored_stock[i].audit.has_value() == original_stock[i].audit.has_value());
        if (original_stock[i].audit) assert(restored_stock[i].audit->seed == original_stock[i].audit->seed);
    }
    auto provenance_fixture = automatic;
    auto& provenance_audit = *provenance_fixture.settlements[0].random_magic_item_stock[0].audit;
    provenance_audit.capture = MagicItemCaptureProvenance{
        "d20pfsrd-magic-item-tables-v1", "capture-unverified", "PRG:UE", "https://example.invalid/fixture"};
    provenance_fixture.settlements[0].random_magic_item_history.push_back(
        provenance_fixture.settlements[0].random_magic_item_stock[0]);
    save(provenance_fixture, save_path.string());
    const auto provenance_loaded = load(save_path.string());
    std::filesystem::remove(save_path);
    const auto& capture = provenance_loaded.settlements[0].random_magic_item_stock[0].audit->capture;
    assert(capture && capture->profile == "d20pfsrd-magic-item-tables-v1");
    assert(capture->verification_status == "capture-unverified" && capture->source_code == "PRG:UE");
    assert(capture->source_url == "https://example.invalid/fixture");
    assert(provenance_loaded.settlements[0].random_magic_item_history[0].audit->capture == capture);
    auto invalid_json = nlohmann::json::parse(serialize_kingdom(provenance_fixture));
    invalid_json["settlements"][0]["random_magic_item_stock"][0]["audit"]["capture"].erase("source_code");
    { std::ofstream output(save_path); output << invalid_json.dump(); }
    try { (void)load(save_path.string()); assert(false); } catch (const std::exception&) {}
    std::filesystem::remove(save_path);
    auto legacy_json = nlohmann::json::parse(serialize_kingdom(automatic));
    legacy_json.erase("magic_item_upkeep_source");
    legacy_json["settlements"][0]["random_magic_item_stock"][0].erase("audit");
    { std::ofstream output(save_path); output << legacy_json.dump(); }
    const auto no_audit_legacy = load(save_path.string());
    std::filesystem::remove(save_path);
    assert(!no_audit_legacy.settlements[0].random_magic_item_stock[0].audit);
    assert(no_audit_legacy.magic_item_upkeep_source == "legacy-catalog");
    auto source_option = initial; source_option.magic_item_upkeep_source = "capture-tables";
    const auto source_before = serialize_kingdom(source_option);
    try { complete_magic_item_upkeep(source_option, buildings, catalog, 42); assert(false); }
    catch (const std::invalid_argument&) {}
    assert(serialize_kingdom(source_option) == source_before);
    save(source_option, save_path.string());
    assert(load(save_path.string()).magic_item_upkeep_source == "capture-tables");
    std::filesystem::remove(save_path);
    source_option.magic_item_upkeep_source = "unknown";
    try { validate(source_option); assert(false); } catch (const std::invalid_argument&) {}
    try { generate_city_magic_items_upkeep(source_option, "test.city", buildings, catalog, 42, false, false); assert(false); }
    catch (const std::invalid_argument&) {}
    assert(source_option.settlements[0].random_magic_item_stock.empty());
    provenance_fixture.settlements[0].random_magic_item_stock[0].audit->capture->source_code.clear();
    try { validate(provenance_fixture); assert(false); } catch (const std::invalid_argument&) {}
    auto reloaded_retry = reloaded;
    try { complete_magic_item_upkeep(reloaded_retry, buildings, catalog, 42); assert(false); } catch (const std::logic_error&) {}
    assert(reloaded_retry.settlements[0].random_magic_item_stock.size() == restored_stock.size());
    const auto prior_size = automatic.settlements[0].random_magic_item_stock.size();
    try { complete_magic_item_upkeep(automatic, buildings, catalog, 42); assert(false); } catch (const std::logic_error&) {}
    assert(automatic.settlements[0].random_magic_item_stock.size() == prior_size);
    auto manual = initial; manual.auto_generate_city_magic_items = false;
    complete_magic_item_upkeep(manual, buildings, {}, 42);
    assert(manual.settlements[0].magic_item_upkeep_turn == 0);
    assert(manual.settlements[0].random_magic_item_stock.empty());
    assert(turn_checklist_status(manual, 1).next_step_id != "upkeep.magic_items");
    save(manual, save_path.string());
    const auto manual_reloaded = load(save_path.string());
    std::filesystem::remove(save_path);
    assert(!manual_reloaded.auto_generate_city_magic_items);
    assert(manual_reloaded.settlements[0].magic_item_upkeep_turn == 0);
    assert(manual_reloaded.settlements[0].random_magic_item_stock.empty());
    assert(turn_checklist_status(manual_reloaded, 1).next_step_id == turn_checklist_status(manual, 1).next_step_id);
    auto failure = initial;
    try { complete_magic_item_upkeep(failure, buildings, {}, 42); assert(false); } catch (const std::invalid_argument&) {}
    assert(failure.settlements[0].magic_item_upkeep_turn == 0);
    assert(failure.settlements[0].random_magic_item_stock.empty());
    assert(turn_checklist_status(failure, 1).next_step_id == "upkeep.magic_items");
    // No claimed hexes skip city generation even if capture data is unavailable.
    auto no_hex_capture = initial; no_hex_capture.greenbelt_map.hexes.clear();
    no_hex_capture.magic_item_upkeep_source = "capture-tables";
    complete_magic_item_upkeep(no_hex_capture, buildings, {}, 42);
    assert(no_hex_capture.settlements[0].random_magic_item_stock.empty());
    assert(no_hex_capture.settlements[0].magic_item_upkeep_turn == 0);
    assert(turn_checklist_status(no_hex_capture, 1).next_step_id != "upkeep.magic_items");
    auto blocker = initial; blocker.greenbelt_map.hexes[0].settlement_id.clear();
    try { complete_magic_item_upkeep(blocker, buildings, catalog, 42); assert(false); } catch (const std::logic_error&) {}
    assert(blocker.settlements[0].random_magic_item_stock.empty());
    assert(turn_checklist_status(blocker, 1).next_step_id == "upkeep.magic_items");
    // The ready first city must not be committed when a later city blocks progress.
    auto mixed = initial;
    auto unlinked_city = city;
    unlinked_city.id = "test.unlinked";
    mixed.settlements.push_back(unlinked_city);
    auto staged_mixed = mixed;
    const auto staged_result = generate_kingdom_magic_items_upkeep(staged_mixed, buildings, catalog, 42);
    assert(staged_result.cities[0].status == CityUpkeepStatus::Processed);
    assert(!staged_mixed.settlements[0].random_magic_item_stock.empty());
    assert(staged_result.cities[1].status == CityUpkeepStatus::Unlinked);
    try { complete_magic_item_upkeep(mixed, buildings, catalog, 42); assert(false); } catch (const std::logic_error&) {}
    assert(mixed.settlements[0].magic_item_upkeep_turn == 0);
    assert(mixed.settlements[0].random_magic_item_stock.empty());
    assert(mixed.settlements[1].random_magic_item_stock.empty());
    assert(turn_checklist_status(mixed, 1).next_step_id == "upkeep.magic_items");
    const auto captured_tables = load_magic_item_tables();
    SettlementMagicItemPreview one_slot{}; one_slot.minor_slots = 1;
    std::uint64_t ring_seed = 0;
    for (std::uint64_t seed = 1; seed < 10000; ++seed) {
        const auto preview = preview_settlement_random_magic_items(one_slot, seed);
        if (preview.candidates[0].category == "Rings" && preview.candidates[0].variant == "lesser") {
            ring_seed = seed; break;
        }
    }
    assert(ring_seed != 0);
    auto automatic_capture = initial; automatic_capture.magic_item_upkeep_source = "capture-tables";
    complete_magic_item_upkeep(automatic_capture, buildings, {}, ring_seed, &captured_tables);
    assert(automatic_capture.settlements[0].magic_item_upkeep_turn == 1);
    auto switch_source = automatic_capture; switch_source.magic_item_upkeep_source = "legacy-catalog";
    try { validate_city_stock_option_change(automatic_capture, switch_source); assert(false); }
    catch (const std::invalid_argument&) {}
    assert(turn_checklist_status(automatic_capture, 1).next_step_id != "upkeep.magic_items");
    assert(std::any_of(automatic_capture.settlements[0].random_magic_item_stock.begin(),
        automatic_capture.settlements[0].random_magic_item_stock.end(), [](const auto& item) {
            return item.audit && item.audit->capture && item.audit->capture->profile == "d20pfsrd-magic-item-tables-v1";
        }));
    auto manual_capture = initial; manual_capture.magic_item_upkeep_source = "capture-tables";
    manual_capture.auto_generate_city_magic_items = false;
    generate_city_magic_items_upkeep(manual_capture, "test.city", buildings, {}, ring_seed, false, false, &captured_tables);
    assert(manual_capture.settlements[0].magic_item_upkeep_turn == 1);
    assert(turn_checklist_status(manual_capture, 1).next_step_id == "upkeep.magic_items");
    Settlement capture_city; capture_city.name = "Capture fixture"; capture_city.id = "capture.fixture";
    assert(apply_capture_magic_item_upkeep(capture_city, one_slot, captured_tables,
        "d20pfsrd-magic-item-tables-v1", ring_seed, 1) == 1);
    const auto& captured_stock = capture_city.random_magic_item_stock[0];
    assert(captured_stock.state == "generated" && captured_stock.audit && captured_stock.audit->capture);
    assert(captured_stock.audit->capture->profile == "d20pfsrd-magic-item-tables-v1");
    assert(captured_stock.audit->capture->verification_status == "capture-unverified");
    assert(captured_stock.audit->capture->source_code == "PRG:UE");
    const auto source = lookup_source_aware_magic_item_roll(captured_tables, "d20pfsrd-magic-item-tables-v1",
        MagicItemTableType::Ring, "lesser-minor", captured_stock.audit->item_roll);
    assert(source && captured_stock.item_name == source->entry.name);
    Kingdom capture_document; capture_document.settlements = {capture_city};
    save(capture_document, save_path.string());
    const auto capture_loaded = load(save_path.string());
    std::filesystem::remove(save_path);
    assert(capture_loaded.settlements[0].random_magic_item_stock[0].audit->capture == captured_stock.audit->capture);
    const auto original_name = captured_stock.item_name;
    assert(apply_capture_magic_item_upkeep(capture_city, one_slot, captured_tables,
        "d20pfsrd-magic-item-tables-v1", ring_seed, 1) == 0);
    assert(capture_city.random_magic_item_stock[0].item_name == original_name);
    // A real generated pending parent: recording an explicit nested roll must
    // preserve every other field and must never replace an earlier roll.
    const auto nested_tables = load_metamagic_rod_tables();
    SettlementMagicItemPreview rod_slot{}; rod_slot.medium_slots = 1;
    Settlement pending_rod; pending_rod.name = "Pending rod"; pending_rod.id = "pending.rod";
    bool found_pending = false;
    for (std::uint64_t seed = 1; seed < 10000 && !found_pending; ++seed) {
        Settlement probe = pending_rod;
        apply_capture_magic_item_upkeep(probe, rod_slot, captured_tables, "d20pfsrd-magic-item-tables-v1", seed, 1);
        const auto& item = probe.random_magic_item_stock[0];
        if (item.state == "manual_resolution" && item.audit && item.audit->category == "Rods"
            && item.audit->capture && preview_metamagic_rod(captured_tables, nested_tables,
                item.audit->capture->profile, item.audit->variant + "-" + item.tier, item.audit->item_roll, 4)) {
            pending_rod = std::move(probe); found_pending = true;
        }
    }
    assert(found_pending);
    Kingdom rod_document; rod_document.settlements = {pending_rod};
    const auto before_rod = nlohmann::json::parse(serialize_kingdom(rod_document));
    const auto expected_rod = preview_metamagic_rod(captured_tables, nested_tables,
        pending_rod.random_magic_item_stock[0].audit->capture->profile,
        pending_rod.random_magic_item_stock[0].audit->variant + "-medium",
        pending_rod.random_magic_item_stock[0].audit->item_roll, 4);
    auto rejected_rod = [&](Kingdom input, const std::vector<MagicItemTable>& parents,
                            const std::vector<MetamagicRodTable>& nested, int roll) {
        const auto before = serialize_kingdom(input);
        try { record_metamagic_rod_roll(input, "pending.rod", "medium", 1, parents, nested, roll, before); assert(false); }
        catch (const std::exception&) {}
        assert(serialize_kingdom(input) == before);
    };
    rejected_rod(rod_document, captured_tables, nested_tables, 0);
    rejected_rod(rod_document, captured_tables, nested_tables, 101);
    auto bad_nested = nested_tables;
    const auto selected_nested = std::find_if(nested_tables.begin(), nested_tables.end(),
        [&](const auto& table) { return table.spell_level == expected_rod->spell_level; });
    assert(selected_nested != nested_tables.end());
    bad_nested.push_back(*selected_nested);
    rejected_rod(rod_document, captured_tables, bad_nested, 4);
    auto wrong_parent = rod_document;
    wrong_parent.settlements[0].random_magic_item_stock[0].audit->category = "Rings";
    wrong_parent.settlements[0].random_magic_item_stock[0].audit->algorithm = "legacy-test";
    rejected_rod(wrong_parent, captured_tables, nested_tables, 4);
    auto wrong_source = rod_document;
    wrong_source.settlements[0].random_magic_item_stock[0].source_url = "https://example.invalid/";
    rejected_rod(wrong_source, captured_tables, nested_tables, 4);
    auto missing_audit = rod_document;
    missing_audit.settlements[0].random_magic_item_stock[0].audit.reset();
    rejected_rod(missing_audit, captured_tables, nested_tables, 4);
    auto wrong_profile = rod_document;
    wrong_profile.settlements[0].random_magic_item_stock[0].audit->source_profile = "other";
    rejected_rod(wrong_profile, captured_tables, nested_tables, 4);
    auto wrong_table = rod_document;
    wrong_table.settlements[0].random_magic_item_stock[0].source_table = "rods/other";
    rejected_rod(wrong_table, captured_tables, nested_tables, 4);
    const auto before_missing = serialize_kingdom(rod_document);
    try { record_metamagic_rod_roll(rod_document, "missing.city", "medium", 1, captured_tables, nested_tables, 4, before_missing); assert(false); }
    catch (const std::exception&) {}
    assert(serialize_kingdom(rod_document) == before_missing);
    try { record_metamagic_rod_roll(rod_document, "pending.rod", "medium", 99, captured_tables, nested_tables, 4, before_missing); assert(false); }
    catch (const std::exception&) {}
    assert(serialize_kingdom(rod_document) == before_missing);
    // A kingdom-wide snapshot cannot authorize another slot after the first write.
    auto two_rods = rod_document;
    auto second_rod = two_rods.settlements[0].random_magic_item_stock[0];
    second_rod.slot_index = 2;
    two_rods.settlements[0].random_magic_item_stock.push_back(second_rod);
    const auto shared_snapshot = serialize_kingdom(two_rods);
    record_metamagic_rod_roll(two_rods, "pending.rod", "medium", 1, captured_tables, nested_tables, 4, shared_snapshot);
    const auto after_first = serialize_kingdom(two_rods);
    try { record_metamagic_rod_roll(two_rods, "pending.rod", "medium", 2, captured_tables, nested_tables, 4, shared_snapshot); assert(false); }
    catch (const std::exception&) {}
    assert(serialize_kingdom(two_rods) == after_first);
    assert(!two_rods.settlements[0].random_magic_item_stock[1].audit->metamagic_rod);
    const auto rod_snapshot = serialize_kingdom(rod_document);
    try { record_metamagic_rod_roll(rod_document, "pending.rod", "medium", 1, captured_tables, nested_tables, 4, "stale"); assert(false); }
    catch (const std::exception&) {}
    assert(serialize_kingdom(rod_document) == rod_snapshot);
    try { record_metamagic_rod_roll(rod_document, "pending.rod", "medium", 1, captured_tables, nested_tables, 4, rod_snapshot); }
    catch (const std::exception& e) { std::cerr << "record metamagic failed: " << e.what() << std::endl; throw; }
    const auto& recorded_rod = rod_document.settlements[0].random_magic_item_stock[0];
    assert(recorded_rod.state == "manual_resolution" && recorded_rod.item_name.empty() && !recorded_rod.price_known);
    assert(recorded_rod.audit->metamagic_rod && recorded_rod.audit->metamagic_rod->roll == 4);
    assert(recorded_rod.audit->metamagic_rod->spell_level == expected_rod->spell_level);
    assert(recorded_rod.audit->metamagic_rod->outcome == expected_rod->nested.name);
    assert(recorded_rod.audit->metamagic_rod->capture.source_code == expected_rod->nested.source_code);
    auto after_rod = nlohmann::json::parse(serialize_kingdom(rod_document));
    after_rod["settlements"][0]["random_magic_item_stock"][0]["audit"].erase("metamagic_rod");
    assert(after_rod == before_rod);
    rejected_rod(rod_document, captured_tables, nested_tables, 4);
    rejected_rod(rod_document, captured_tables, nested_tables, 5);
    save(rod_document, save_path.string());
    const auto rod_loaded = load(save_path.string());
    std::filesystem::remove(save_path);
    assert(serialize_kingdom(rod_loaded) == serialize_kingdom(rod_document));

    auto ambiguous_tables = captured_tables;
    const auto ring_table = std::find_if(captured_tables.begin(), captured_tables.end(), [](const auto& table) {
        return table.type == MagicItemTableType::Ring && table.tier_label == "lesser-minor";
    });
    assert(ring_table != captured_tables.end());
    ambiguous_tables.push_back(*ring_table);
    Settlement ambiguous_city; ambiguous_city.name = "Ambiguous";
    assert(apply_capture_magic_item_upkeep(ambiguous_city, one_slot, ambiguous_tables,
        "d20pfsrd-magic-item-tables-v1", ring_seed, 1) == 1);
    assert(ambiguous_city.random_magic_item_stock[0].state == "manual_resolution"
        && !ambiguous_city.random_magic_item_stock[0].price_known);
    assert(!ambiguous_city.random_magic_item_stock[0].audit->capture);
    for (const auto& spec : {std::tuple<const char*, const char*, const char*, MagicItemTableType>{"medium", "Rods", "lesser", MagicItemTableType::Rod},
                             {"major", "Rods", "greater", MagicItemTableType::Rod},
                             {"major", "Staves", "lesser", MagicItemTableType::Staff}}) {
        const auto& [tier, category, variant, type] = spec;
        SettlementMagicItemPreview slot{};
        if (std::string(tier) == "medium") slot.medium_slots = 1; else slot.major_slots = 1;
        std::uint64_t seed = 0;
        for (std::uint64_t n = 1; n < 10000; ++n) {
            const auto preview = preview_settlement_random_magic_items(slot, n);
            if (preview.candidates[0].category == category && preview.candidates[0].variant == variant) { seed = n; break; }
        }
        assert(seed);
        Settlement result; result.name = "Capture fixture";
        assert(apply_capture_magic_item_upkeep(result, slot, captured_tables, "d20pfsrd-magic-item-tables-v1", seed, 1) == 1);
        const auto& item = result.random_magic_item_stock[0];
        const auto match = lookup_source_aware_magic_item_roll(captured_tables, "d20pfsrd-magic-item-tables-v1",
            type, std::string(variant) + "-" + tier, item.audit->item_roll);
        assert(match);
        if (match->entry.name.rfind("Metamagic (+", 0) == 0)
            assert(item.state == "manual_resolution" && item.item_name.empty());
        else
            assert(item.state == "generated" && item.item_name == match->entry.name);
        assert(item.audit->capture && item.audit->capture->source_code == match->entry.source_code);
    }
    for (const auto& spec : {std::tuple<const char*, const char*, const char*, MagicItemTableType>{"minor", "Rings", "greater", MagicItemTableType::Ring},
                             {"medium", "Rings", "lesser", MagicItemTableType::Ring},
                             {"medium", "Rings", "greater", MagicItemTableType::Ring},
                             {"major", "Rings", "lesser", MagicItemTableType::Ring},
                             {"major", "Rings", "greater", MagicItemTableType::Ring},
                             {"medium", "Rods", "greater", MagicItemTableType::Rod},
                             {"major", "Rods", "lesser", MagicItemTableType::Rod},
                             {"medium", "Staves", "lesser", MagicItemTableType::Staff},
                             {"medium", "Staves", "greater", MagicItemTableType::Staff},
                             {"major", "Staves", "greater", MagicItemTableType::Staff}}) {
        const auto& [tier, category, variant, type] = spec;
        SettlementMagicItemPreview slot{};
        if (std::string(tier) == "minor") slot.minor_slots = 1;
        else if (std::string(tier) == "medium") slot.medium_slots = 1;
        else slot.major_slots = 1;
        std::uint64_t seed = 0;
        for (std::uint64_t n = 1; n < 10000; ++n) {
            const auto preview = preview_settlement_random_magic_items(slot, n);
            if (preview.candidates[0].category == category && preview.candidates[0].variant == variant) { seed = n; break; }
        }
        assert(seed);
        Settlement result; result.name = "Capture tier fixture";
        assert(apply_capture_magic_item_upkeep(result, slot, captured_tables, "d20pfsrd-magic-item-tables-v1", seed, 1) == 1);
        const auto& item = result.random_magic_item_stock[0];
        const auto match = lookup_source_aware_magic_item_roll(captured_tables, "d20pfsrd-magic-item-tables-v1",
            type, std::string(variant) + "-" + tier, item.audit->item_roll);
        assert(match && item.audit->capture && item.audit->capture->source_code == match->entry.source_code);
        if (match->entry.name.rfind("Metamagic (+", 0) == 0)
            assert(item.state == "manual_resolution" && item.item_name.empty());
        else
            assert(item.state == "generated" && item.item_name == match->entry.name);
    }
    bool found_family = false;
    SettlementMagicItemPreview medium_slot{}; medium_slot.medium_slots = 1;
    for (std::uint64_t seed = 1; seed < 10000 && !found_family; ++seed) {
        const auto preview = preview_settlement_random_magic_items(medium_slot, seed);
        if (preview.candidates[0].category != "Rods" || preview.candidates[0].variant != "lesser") continue;
        Settlement result; result.name = "Family fixture";
        apply_capture_magic_item_upkeep(result, medium_slot, captured_tables, "d20pfsrd-magic-item-tables-v1", seed, 1);
        const auto& item = result.random_magic_item_stock[0];
        const auto match = lookup_source_aware_magic_item_roll(captured_tables, "d20pfsrd-magic-item-tables-v1",
            MagicItemTableType::Rod, "lesser-medium", item.audit->item_roll);
        if (!match || match->entry.name.rfind("Metamagic (+", 0) != 0) continue;
        found_family = true;
        assert(item.state == "manual_resolution" && item.item_name.empty() && !item.price_known && item.audit->capture);
    }
    assert(found_family);
    auto unsupported_city = Settlement{}; unsupported_city.name = "Unsupported";
    try {
        apply_capture_magic_item_upkeep(unsupported_city, one_slot, captured_tables,
            "unsupported-profile", ring_seed, 1);
        assert(false);
    } catch (const std::invalid_argument&) {}
    assert(unsupported_city.random_magic_item_stock.empty());
    std::cout << "PASS: atomic magic upkeep completion\n";
}
