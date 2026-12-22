#include "pkkm/kingdom.hpp"
#include "pkkm/buildings.hpp"
#include "pkkm/greenbelt.hpp"
#include <nlohmann/json.hpp>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <fstream>
#include <filesystem>
#include <thread>
#include <vector>
#include <iterator>
#include <limits>
#include <string>
#include <algorithm>
static std::string contents(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void put(const std::string& p,const std::string& s){std::ofstream f(p,std::ios::binary|std::ios::trunc);f<<s;}
void must(bool condition,const char* message){if(!condition){std::cerr<<"FAIL: "<<message<<"\n";throw std::runtime_error(message);}}
template<class F> static void must_reject(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}must(rejected,"expected rejection");}
int main(int argc, char** argv) {
 try {
 pkkm::Kingdom k; k.name="Test Realm"; k.turn=4; k.treasury_bp=120; k.unrest=2;
 must(!k.auto_generate_city_magic_items, "automatic city generation defaults off");
 k.auto_generate_city_magic_items=true;
 const std::string auto_option_path="pkkm_test_auto_city_option.json";
 pkkm::save(k, auto_option_path);
 must(pkkm::load(auto_option_path).auto_generate_city_magic_items, "automatic city generation option persists");
 auto option_json=nlohmann::json::parse(contents(auto_option_path));
 option_json.erase("auto_generate_city_magic_items");
 put(auto_option_path,option_json.dump());
 must(!pkkm::load(auto_option_path).auto_generate_city_magic_items, "legacy saves default automatic generation off");
 option_json["auto_generate_city_magic_items"]="yes";
 put(auto_option_path,option_json.dump());
 must_reject([&]{ (void)pkkm::load(auto_option_path); });
 std::remove(auto_option_path.c_str());
 must(k.rule_profile==pkkm::RuleProfile::Pdf,
      "new kingdoms default to the supplied PDF rule profile");
 must(pkkm::resolve_item_deposit_bp(k.rule_profile, 8000)==2,
      "PDF item deposits use 4,000 gp per BP");
 k.turn_progress = {{4,{"upkeep.stability","income.deposit_gold"}},
                     {5,{"events.roll_d100"}, {"upkeep.loyalty_check"}}};
 k.calendar_notes = {{"calendar.row.2", "", "", "", "Opening month"},
                     {"calendar.row.14", "Founding festival", "Build the bridge", "Dragon sighting", ""}};
 k.settlements.push_back({"Oak", 1200, 2, 3, -1, 4, 7});
 k.settlements[0].id="settlement.oak";
 k.settlements[0].apply_catalog_stat_effects=true;
 k.settlements[0].building_inventory.push_back({"Academy", 2, "Oak's scholarly center"});
 k.settlements[0].map = {8, 8, {{"Castle", 5, 5, 2, 2}}};
 k.settlements[0].city_layout.north = pkkm::CityBoundarySurface::Water;
 k.settlements[0].city_layout.east = pkkm::CityBoundarySurface::Water;
 k.settlements[0].city_layout.base_value = 500;
 k.settlements[0].random_magic_item_stock.push_back({"minor", 1, "generated",
     "Ring of counterspells", 4000, "Greater Minor Rings",
     "https://www.d20pfsrd.com/magic-items/rings", 4, 4});
 {
  const std::string profile_path="pkkm_test_spell_profile.json";
  must(k.spell_item_source_profile==pkkm::SpellItemProfile::UltimateEquipment, "new profile defaults to Ultimate Equipment");
  pkkm::save(k, profile_path);
  auto baseline=nlohmann::json::parse(contents(profile_path));
  baseline.erase("spell_item_source_profile");
  put(profile_path, baseline.dump());
  auto legacy=pkkm::load(profile_path);
  must(legacy.spell_item_source_profile==pkkm::SpellItemProfile::LegacyUnspecified, "old saves remain unspecified");
  for (auto profile : {pkkm::SpellItemProfile::D20PFSRD, pkkm::SpellItemProfile::UltimateEquipment}) {
   legacy.spell_item_source_profile=profile;
   pkkm::save(legacy, profile_path);
   auto saved=nlohmann::json::parse(contents(profile_path));
   must(saved.at("spell_item_source_profile")==pkkm::spell_item_profile_name(profile), "distinct profile persisted");
   saved.erase("spell_item_source_profile");
   must(saved==baseline, "profile selection changes no other saved state or stock");
   const auto reloaded_profile=pkkm::load(profile_path).spell_item_source_profile;
   if (reloaded_profile!=profile)
    throw std::runtime_error("profile roundtrip: expected " + pkkm::spell_item_profile_name(profile) +
                             ", got " + pkkm::spell_item_profile_name(reloaded_profile));
  }
  for (auto bad : {nlohmann::json(nullptr), nlohmann::json(3), nlohmann::json("unknown")}) {
   auto malformed=baseline; malformed["spell_item_source_profile"]=bad; put(profile_path,malformed.dump());
   must_reject([&]{ (void)pkkm::load(profile_path); });
  }
  legacy.spell_item_source_profile=static_cast<pkkm::SpellItemProfile>(99);
  must_reject([&]{ pkkm::validate(legacy); });
  std::remove(profile_path.c_str());
 }
 k.settlements[0].city_layout.item_columns[0] = {"Cloak of Resistance +1"};
 k.settlements[0].city_layout.item_columns[2] = {"Wand of Cure Light Wounds", "Ring of Protection +1"};
 k.greenbelt_map.asset_path="Kingmaker-Greenbelt-Map.jpg";
 k.greenbelt_map.image_width=7865; k.greenbelt_map.image_height=2610;
 k.greenbelt_map.calibration={120.0, 40.0, 46.0, 40.0, 1.0};
 k.greenbelt_map.hexes.push_back({3, -2, "plains", true, 4, "settlement.oak", {"farm"}});
 k.greenbelt_map.hexes[0].terrain_notes="Seasonal river crossing; verify after spring thaw.";
 k.greenbelt_map.special_terrain.push_back({4, -1, "river", "North Fork", "Manual waterway record"});
 k.greenbelt_map.custom_improvements.push_back({"custom.greenhouse", "Greenhouse",
     "Manual effect preview", "Manual cost", true,
     {"Provides a sheltered growing area.", "Adds a manual seasonal bonus."},
     {"Reduced by an adjacent Farm.", "Requires a river crossing."}});
 k.greenbelt_map.custom_improvements[0].bp_cost=3;
 k.greenbelt_map.custom_improvements[0].stat_effects={{"Consumption", -1}, {"Economy", 2}};
 const std::string structured_effects_path="pkkm_test_structured_effects.json";
 pkkm::save(k, structured_effects_path);
 const auto snapshot = pkkm::serialize_kingdom(k);
 must(snapshot == contents(structured_effects_path), "snapshot exactly matches save bytes");
 must(snapshot == pkkm::serialize_kingdom(k), "snapshot is deterministic");
 auto changed_snapshot = k;
 changed_snapshot.settlements[0].random_magic_item_stock[0].item_name = "Different ring";
 must(snapshot != pkkm::serialize_kingdom(changed_snapshot), "snapshot detects nested stock change");
 changed_snapshot = k;
 changed_snapshot.greenbelt_map.hexes[0].terrain_notes = "Changed notes";
 must(snapshot != pkkm::serialize_kingdom(changed_snapshot), "snapshot detects nested map change");
 changed_snapshot = k;
 changed_snapshot.auto_generate_city_magic_items = false;
 must(snapshot != pkkm::serialize_kingdom(changed_snapshot), "snapshot detects option change");
 auto invalid_snapshot = k;
 invalid_snapshot.turn = -1;
 must_reject([&]{ (void)pkkm::serialize_kingdom(invalid_snapshot); });
 const auto structured_effects_roundtrip = pkkm::load(structured_effects_path);
 must(structured_effects_roundtrip.greenbelt_map.custom_improvements[0].stat_effects.size() == 2
      && structured_effects_roundtrip.greenbelt_map.custom_improvements[0].stat_effects[0].stat == "Consumption"
      && structured_effects_roundtrip.greenbelt_map.custom_improvements[0].stat_effects[0].delta == -1,
      "structured custom stat effects roundtrip through JSON");
 std::remove(structured_effects_path.c_str());
 auto invalid_structured_effect = k;
 invalid_structured_effect.greenbelt_map.custom_improvements[0].stat_effects={{"Economy", 0}};
 must_reject([&]{ pkkm::validate(invalid_structured_effect); });
 auto too_many_custom_effects=k;
 too_many_custom_effects.greenbelt_map.custom_improvements[0].effects={"1","2","3","4","5","6"};
 must_reject([&]{ pkkm::validate(too_many_custom_effects); });
 k.buildings.push_back({"Granary", 2});
 const std::string path="pkkm_test_roundtrip.json";
 k.rule_inputs.alignment = "CE";
 k.rule_inputs.laws = {pkkm::PromotionLaw::Aggressive, true, pkkm::TaxationLaw::Heavy, true, 12};
 k.rule_inputs.leadership.magister = {true, 2};
 k.rule_inputs.leadership.marshal = {true, 1};
 k.rule_inputs.leadership.treasurer = {true, 3};
 k.rule_inputs.leadership.spymaster = {true, 4};
 k.rule_inputs.leadership.spymaster_benefit = pkkm::KingdomStatFocus::Stability;
 k.rule_inputs.economy = {1, 2, 3};
 k.rule_inputs.kingdom_size = 24; k.rule_inputs.total_city_districts = 7;
 k.rule_inputs.city_count = 3; k.rule_inputs.total_city_population = 3250;
 must(pkkm::calculate_leadership({}).economy_vacancy == 16,
      "Economy vacancy penalty includes a vacant Spymaster");
 pkkm::GreenbeltMap economy_map;
 economy_map.hexes = {{0, 0, "resource", true, 1, "", {"mine"}},
                      {1, 0, "plains", true, 1, "", {}},
                      {2, 0, "plains", true, 1, "", {}},
                      {3, 0, "plains", true, 1, "", {"farm"}},
                      {4, 0, "resource", false, 0, "", {"mine"}}};
 economy_map.special_terrain = {{0, 0, "river", "River 1", ""},
                                {1, 0, "road", "Road 2", ""},
                                {2, 0, "highway", "Highway 3", ""},
                                {3, 0, "river", "River 4", ""}};
 const auto economy_without_terrain = pkkm::calculate_kingdom_summary(
     0, k.rule_inputs, {}, nullptr);
 const auto economy_with_terrain = pkkm::calculate_kingdom_summary(
     0, k.rule_inputs, {}, nullptr, &economy_map);
 must(economy_with_terrain.economy_terrain == 4
      && economy_with_terrain.economy.total == economy_without_terrain.economy.total + 4,
      "Economy score includes Mine, Resource, and four qualifying River/Road/Highway hexes");
 auto income_kingdom = k;
 income_kingdom.settlements[0].apply_catalog_stat_effects = false;
 std::vector<std::string> economy_preceding_completed;
 std::vector<std::string> economy_preceding_skipped;
 for (const auto& step : pkkm::turn_checklist_steps()) {
     if (step.id == "income.economy_check") break;
     if (step.optional) economy_preceding_skipped.push_back(step.id);
     else economy_preceding_completed.push_back(step.id);
 }
 income_kingdom.turn_progress = {{income_kingdom.turn, economy_preceding_completed,
     economy_preceding_skipped}};
 const auto summary_before_income = pkkm::calculate_kingdom_summary(
     income_kingdom.unrest, income_kingdom.rule_inputs, income_kingdom.settlements, nullptr);
 const auto economy_preview = pkkm::preview_economy_check(income_kingdom, 20, 8);
 const auto economy_failure_preview = pkkm::preview_economy_check(income_kingdom, 1, 0);
 must(economy_preview.economy_score == summary_before_income.economy.total + k.unrest
      && economy_preview.check_modifier == economy_preview.economy_score - k.unrest + 8
      && economy_preview.roll_total == 20 + economy_preview.check_modifier
      && economy_preview.command_dc == summary_before_income.control_dc
      && economy_preview.success,
      "Economy Check uses the stated score-minus-Unrest formula and caller modifiers");
 must(!economy_failure_preview.success && economy_failure_preview.treasury_delta == 0,
      "Economy Check failure records no generated BP");
 pkkm::apply_economy_check(income_kingdom, 20, 8);
 must(income_kingdom.economy_checks.size() == 1
      && income_kingdom.economy_checks[0].economy_score == economy_preview.economy_score
      && income_kingdom.economy_checks[0].treasury_delta == economy_preview.treasury_delta
      && income_kingdom.treasury_bp == k.treasury_bp + economy_preview.treasury_delta
      && pkkm::turn_checklist_status(income_kingdom, income_kingdom.turn).next_step_id
          == "income.taxes",
      "Economy Check records and applies generated BP income");
 const std::string economy_path="pkkm_test_economy_check.json";
 pkkm::save(income_kingdom, economy_path);
 const auto income_roundtrip = pkkm::load(economy_path);
 must(income_roundtrip.economy_checks.size() == 1
      && income_roundtrip.economy_checks[0].roll_total == economy_preview.roll_total
      && income_roundtrip.economy_checks[0].treasury_delta == economy_preview.treasury_delta,
      "Economy Check history roundtrips through JSON persistence");
 std::remove(economy_path.c_str());
 pkkm::save(k,path); const auto r=pkkm::load(path);
 must(r.name==k.name && r.turn==4 && r.treasury_bp==120 && r.unrest==2,"roundtrip scalar fields");
 pkkm::ArmyCreationRequest army_request;
 army_request.name = "Regular Army";
 army_request.unit_description = "Humans (fighter 2)";
 army_request.size_category = "gargantuan";
 army_request.individual_cr = 1;
 army_request.hd_average_tenths = 55;
 army_request.improved_weapons = 1;
 army_request.improved_armor = 1;
 army_request.ranged_weapons = 1;
 army_request.mount_cr = 2;
 army_request.tactics = {"Hold the line", "Protect the banner"};
 army_request.special_abilities = {"Shield wall"};
 army_request.prerequisites = {"GM approval"};
 army_request.notes = "Manual source note";
 auto army_kingdom = k;
 pkkm::apply_army_creation(army_kingdom, army_request);
 must(army_kingdom.armies.size() == 1 && army_kingdom.armies[0].soldiers == 1000
      && army_kingdom.armies[0].army_cr == 7 && army_kingdom.armies[0].hit_points == 38
      && army_kingdom.armies[0].defense_value == 20 && army_kingdom.armies[0].offense_modifier == 10
      && army_kingdom.armies[0].weekly_consumption == 3 && army_kingdom.armies[0].bp_cost == 12,
      "army creation derives source-defined statistics and resource cost");
 pkkm::save(army_kingdom,path);
 const auto army_roundtrip = pkkm::load(path);
 must(army_roundtrip.armies.size() == 1 && army_roundtrip.armies[0].request.name == "Regular Army"
      && army_roundtrip.armies[0].army_cr == 7 && army_roundtrip.armies[0].bp_cost == 12
      && army_roundtrip.armies[0].request.mount_cr == 2
      && army_roundtrip.armies[0].request.tactics.size() == 2
      && army_roundtrip.armies[0].request.special_abilities.front() == "Shield wall"
      && army_roundtrip.armies[0].request.prerequisites.front() == "GM approval"
      && army_roundtrip.armies[0].request.notes == "Manual source note",
      "army worksheet record round-trips through JSON");
 must(r.turn_progress.size() == 2 && r.turn_progress[1].skipped_step_ids.size() == 1
      && r.turn_progress[1].skipped_step_ids.front() == "upkeep.loyalty_check",
      "turn checklist skipped-step state round-trips through JSON");
 auto checklist_status = pkkm::turn_checklist_status(r, 4);
 must(checklist_status.turn == 4 && checklist_status.steps.size() == pkkm::turn_checklist_steps().size(),
      "turn checklist status preserves source step order");
 must(checklist_status.completed_step_ids.size() == 2
       && checklist_status.completed_step_ids[0] == "upkeep.stability"
       && checklist_status.completed_step_ids[1] == "income.deposit_gold"
       && checklist_status.next_step_id == "upkeep.consumption",
       "turn checklist status canonicalizes completed steps and finds the next step");
  must(std::string(pkkm::turn_action_checklist_step(pkkm::TurnAction::ClaimHex)) == "edicts.claim_hexes"
       && std::string(pkkm::turn_action_checklist_step(pkkm::TurnAction::AbandonHex)) == "edicts.abandon_hexes"
       && std::string(pkkm::turn_action_checklist_step(pkkm::TurnAction::AbandonCity)) == "edicts.city",
       "turn actions map to their source checklist steps");
  const auto* optional_loyalty = pkkm::find_turn_checklist_step("upkeep.loyalty_check");
  const auto* required_taxes = pkkm::find_turn_checklist_step("income.taxes");
  must(optional_loyalty != nullptr && optional_loyalty->optional
       && required_taxes != nullptr && !required_taxes->optional
       && pkkm::find_turn_checklist_step("missing.step") == nullptr,
       "turn action workflow can resolve checklist steps by stable ID and preserve optionality");
  auto guarded_workflow = r;
  must(pkkm::complete_current_turn_checklist_step(guarded_workflow, 6, "upkeep.stability"),
       "current checklist step can be completed through the guarded workflow helper");
  must(!pkkm::complete_current_turn_checklist_step(guarded_workflow, 6, "income.taxes"),
       "guarded workflow rejects completion of a non-current checklist step");
  must(pkkm::complete_current_turn_checklist_step(guarded_workflow, 6, "upkeep.consumption")
       && pkkm::complete_current_turn_checklist_step(guarded_workflow, 6, "upkeep.magic_items")
       && pkkm::complete_current_turn_checklist_step(guarded_workflow, 6, "upkeep.modify_unrest"),
       "guarded workflow advances required steps in source order");
  must(pkkm::skip_current_turn_checklist_step(guarded_workflow, 6, "upkeep.loyalty_check"),
       "guarded workflow can skip the current optional checklist step");
  must(!pkkm::skip_current_turn_checklist_step(guarded_workflow, 6, "income.taxes"),
       "guarded workflow rejects skipping a required checklist step");
 auto empty_checklist_status = pkkm::turn_checklist_status(r, 6);
 must(empty_checklist_status.completed_step_ids.empty()
       && empty_checklist_status.next_step_id == "upkeep.stability",
       "turn checklist status starts an untracked turn at the first step");
  auto wizard_state = r;
  pkkm::set_turn_checklist_step(wizard_state, 6, "upkeep.stability", true);
  auto marked_checklist_status = pkkm::turn_checklist_status(wizard_state, 6);
  must(marked_checklist_status.completed_step_ids.size() == 1
       && marked_checklist_status.completed_step_ids.front() == "upkeep.stability"
       && marked_checklist_status.next_step_id == "upkeep.consumption",
       "turn checklist step completion persists in the turn workflow state");
  pkkm::set_turn_checklist_step(wizard_state, 6, "upkeep.stability", false);
  must(pkkm::turn_checklist_status(wizard_state, 6).completed_step_ids.empty(),
         "turn checklist step completion can be explicitly cleared");
    for (const char* step_id : {"upkeep.stability", "upkeep.consumption", "upkeep.magic_items", "upkeep.modify_unrest"})
        pkkm::set_turn_checklist_step(wizard_state, 6, step_id, true);
    pkkm::skip_turn_checklist_step(wizard_state, 6, "upkeep.loyalty_check");
    auto skipped_checklist_status = pkkm::turn_checklist_status(wizard_state, 6);
    must(skipped_checklist_status.skipped_step_ids.size() == 1
         && skipped_checklist_status.skipped_step_ids.front() == "upkeep.loyalty_check"
         && skipped_checklist_status.next_step_id == "edicts.assign_leadership",
         "optional checklist steps require an explicit skip before the wizard advances");
 auto legacy_root_profile=nlohmann::json::parse(contents(path));
 legacy_root_profile.erase("rule_profile");
 const std::string legacy_root_profile_path="pkkm_test_legacy_root_profile.json";
 put(legacy_root_profile_path, legacy_root_profile.dump(2));
 const auto legacy_root_profile_r=pkkm::load(legacy_root_profile_path);
 must(legacy_root_profile_r.rule_profile==pkkm::RuleProfile::Workbook,
      "legacy kingdoms without a root rule profile preserve Workbook semantics");
 std::remove(legacy_root_profile_path.c_str());
 must(r.settlements.size()==1 && r.settlements[0].population==1200 && r.buildings[0].count==2,"roundtrip collections");
 must(r.settlements[0].building_inventory.size()==1
      && r.settlements[0].building_inventory[0].description=="Oak's scholarly center",
      "settlement building descriptions roundtrip through JSON persistence");
 must(r.greenbelt_map.custom_improvements.size()==1
      && r.greenbelt_map.custom_improvements[0].bp_cost==3,
      "custom improvement BP cost roundtrips through JSON persistence");
 must(r.settlements[0].districts==2 && r.settlements[0].economy==3 && r.settlements[0].loyalty==-1
      && r.settlements[0].stability==4 && r.settlements[0].defense==7,
      "roundtrip settlement workbook totals");

 must(r.schema_version==11 && r.settlements[0].id=="settlement.oak"
      && r.settlements[0].apply_catalog_stat_effects
      && r.settlements[0].building_inventory.size()==1
      && r.settlements[0].building_inventory[0].name=="Academy"
      && r.settlements[0].building_inventory[0].count==2,
      "schema 10 roundtrips existing settlement state");
 must(r.settlements[0].city_layout.north==pkkm::CityBoundarySurface::Water
      && r.settlements[0].city_layout.east==pkkm::CityBoundarySurface::Water
      && r.settlements[0].city_layout.base_value==500
      && r.settlements[0].random_magic_item_stock.size()==1
      && r.settlements[0].random_magic_item_stock[0].item_name=="Ring of counterspells"
      && r.settlements[0].random_magic_item_stock[0].price_gp==4000
      && r.settlements[0].city_layout.item_columns[0].size()==1
      && r.settlements[0].city_layout.item_columns[2].size()==2,
      "schema 10 roundtrips manual PDF city worksheet fields");
 must(r.greenbelt_map.asset_path=="Kingmaker-Greenbelt-Map.jpg"
      && r.greenbelt_map.image_width==7865 && r.greenbelt_map.image_height==2610
      && r.greenbelt_map.calibration.origin_x==120.0
      && r.greenbelt_map.hexes.size()==1 && r.greenbelt_map.hexes[0].q==3
      && r.greenbelt_map.hexes[0].r==-2 && r.greenbelt_map.hexes[0].claimed
      && r.greenbelt_map.hexes[0].settlement_id=="settlement.oak"
      && r.greenbelt_map.hexes[0].improvements[0]=="farm"
      && r.greenbelt_map.hexes[0].terrain_notes=="Seasonal river crossing; verify after spring thaw.",
      "schema 10 roundtrips Greenbelt calibration and linked hex state");
 must(r.greenbelt_map.special_terrain.size()==1
      && r.greenbelt_map.special_terrain[0].type=="river"
      && r.greenbelt_map.special_terrain[0].name=="North Fork"
      && r.greenbelt_map.custom_improvements.size()==1
      && r.greenbelt_map.custom_improvements[0].id=="custom.greenhouse"
      && r.greenbelt_map.custom_improvements[0].effects.size()==2
      && r.greenbelt_map.custom_improvements[0].effects[0]=="Provides a sheltered growing area."
      && r.greenbelt_map.custom_improvements[0].effects[1]=="Adds a manual seasonal bonus."
      && r.greenbelt_map.custom_improvements[0].costs.size()==2
      && r.greenbelt_map.custom_improvements[0].costs[0]=="Reduced by an adjacent Farm."
      && r.greenbelt_map.custom_improvements[0].costs[1]=="Requires a river crossing."
      && r.greenbelt_map.custom_improvements[0].manual_only,
      "schema 10 roundtrips special terrain and custom Greenbelt improvements");
 auto legacy_custom_json=nlohmann::json::parse(contents(path));
 legacy_custom_json["greenbelt_map"]["custom_improvements"][0].erase("effects");
 legacy_custom_json["greenbelt_map"]["custom_improvements"][0].erase("costs");
 const std::string legacy_custom_path="pkkm_test_legacy_custom.json";
 put(legacy_custom_path, legacy_custom_json.dump(2));
 const auto legacy_custom=pkkm::load(legacy_custom_path);
 must(legacy_custom.greenbelt_map.custom_improvements[0].effects.size()==1
      && legacy_custom.greenbelt_map.custom_improvements[0].effects[0]=="Manual effect preview"
      && legacy_custom.greenbelt_map.custom_improvements[0].costs.size()==1
      && legacy_custom.greenbelt_map.custom_improvements[0].costs[0]=="Manual cost",
      "legacy custom improvements migrate preview and cost into single entries");
 auto malformed_custom_json=legacy_custom_json;
 malformed_custom_json["greenbelt_map"]["custom_improvements"][0]["effects"]={""};
 const std::string malformed_custom_path="pkkm_test_malformed_custom.json";
 put(malformed_custom_path, malformed_custom_json.dump(2));
 must_reject([&] { pkkm::load(malformed_custom_path); });
 std::remove(legacy_custom_path.c_str());
 std::remove(malformed_custom_path.c_str());

 const auto& greenbelt_catalog=pkkm::greenbelt_improvement_catalog();
 const auto* vineyard=pkkm::find_greenbelt_improvement(greenbelt_catalog,"vineyard");
 must(greenbelt_catalog.size()==14 && vineyard!=nullptr && vineyard->third_party
      && vineyard->terrain_requirement=="hills" && vineyard->cost_bp==3,
      "Greenbelt catalog includes the source-specific Vineyard entry");
 pkkm::GreenbeltMap improvement_map;
 improvement_map.hexes.push_back({2,3,"plains",true,1,"",{},""});
 pkkm::GreenbeltImprovementPreviewFacts improvement_facts;
 improvement_facts.terrain="plains";
 improvement_facts.claimed=true;
 const auto applied_farm=pkkm::apply_greenbelt_improvement(
     improvement_map, greenbelt_catalog, 2, 3, "farm", improvement_facts);
 must(applied_farm.allowed && improvement_map.hexes[0].improvements.size()==1
      && improvement_map.hexes[0].improvements[0]=="farm",
      "Greenbelt improvement application updates hex inventory");
 const auto applied_second_farm=pkkm::apply_greenbelt_improvement(
     improvement_map, greenbelt_catalog, 2, 3, "farm", improvement_facts);
 must(applied_second_farm.allowed && improvement_map.hexes[0].improvements.size()==2,
      "Shareable Greenbelt improvements may be added more than once");
 pkkm::GreenbeltImprovementPreviewFacts road_facts;
 road_facts.terrain="plains";
 road_facts.claimed=true;
 road_facts.connected_road=true;
 road_facts.kingdom_size=26;
 const auto applied_road=pkkm::apply_greenbelt_improvement(
     improvement_map, greenbelt_catalog, 2, 3, "road", road_facts);
 must(applied_road.allowed, "Greenbelt Road application accepts caller-supplied connectivity");
 pkkm::GreenbeltMap river_road_map;
 river_road_map.hexes.push_back({6, 7, "plains", true, 1, "", {}, ""});
 auto river_road_facts=road_facts;
 river_road_facts.river_crossing=true;
 const auto river_road_apply=pkkm::apply_greenbelt_improvement(
     river_road_map, greenbelt_catalog, 6, 7, "road", river_road_facts);
 must(river_road_apply.allowed && river_road_map.hexes[0].improvements[0]=="road"
      && river_road_apply.summary.find("River crossing")!=std::string::npos,
      "Greenbelt Road application preserves river-crossing cost as a manual effect");
 road_facts.requested_upgrade="highway";
 road_facts.route_length=2;
 const auto highway_apply=pkkm::apply_greenbelt_improvement(
     improvement_map, greenbelt_catalog, 2, 3, "highway", road_facts);
 must(highway_apply.allowed
      && std::find(improvement_map.hexes[0].improvements.begin(),
          improvement_map.hexes[0].improvements.end(), "road")
          == improvement_map.hexes[0].improvements.end()
      && std::find(improvement_map.hexes[0].improvements.begin(),
          improvement_map.hexes[0].improvements.end(), "highway")
          != improvement_map.hexes[0].improvements.end(),
      "Greenbelt upgrade replaces the source improvement in hex inventory");
 pkkm::GreenbeltMap fort_map;
 fort_map.hexes.push_back({4, 5, "plains", true, 1, "", {"watchtower"}, ""});
 pkkm::GreenbeltImprovementPreviewFacts fort_apply_facts;
 fort_apply_facts.terrain="plains";
 fort_apply_facts.claimed=true;
 const auto fort_apply=pkkm::apply_greenbelt_improvement(
     fort_map, greenbelt_catalog, 4, 5, "fort", fort_apply_facts);
 must(fort_apply.allowed && fort_map.hexes[0].improvements.size()==1
      && fort_map.hexes[0].improvements[0]=="fort",
      "Greenbelt Fort application infers and validates a Watchtower upgrade");
 auto mismatched_upgrade_facts=fort_apply_facts;
 mismatched_upgrade_facts.requested_upgrade="highway";
 must_reject([&]{ pkkm::apply_greenbelt_improvement(
     fort_map, greenbelt_catalog, 4, 5, "fort", mismatched_upgrade_facts); });
 must(pkkm::kGreenbeltRoadCenterDistanceMiles==12,
      "Greenbelt road distance uses the clarified twelve-mile center spacing");
 const auto farm_preview=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm","plains",true,false);
 must(farm_preview.known && farm_preview.allowed && farm_preview.bp_delta==0
      && farm_preview.manual_effect && farm_preview.summary.find("Consumption")!=std::string::npos,
      "Greenbelt improvement preview records effects without spending BP");
 const auto terrain_tokens=pkkm::greenbelt_terrain_tokens(" Plains, River ");
 must(terrain_tokens.size()==2 && terrain_tokens[0]=="plains" && terrain_tokens[1]=="river",
      "Greenbelt terrain input normalizes comma-separated tokens");
 const auto river_farm_preview=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm","Plains, River",true,false);
 must(river_farm_preview.known && river_farm_preview.allowed,
      "Greenbelt terrain preview accepts a base terrain with a feature token");
 pkkm::GreenbeltImprovementPreviewFacts tokenized_farm_facts;
 tokenized_farm_facts.terrain="Plains, River";
 tokenized_farm_facts.claimed=true;
 const auto tokenized_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",tokenized_farm_facts,false);
 must(tokenized_farm.allowed,
      "Facts-based terrain preview accepts a qualifying descriptor with feature tokens");
 const auto next_hex=pkkm::make_next_greenbelt_hex(k.greenbelt_map.hexes);
 must(next_hex.q==0 && next_hex.r==0 && next_hex.terrain=="unresolved"
      && !next_hex.claimed && next_hex.improvements.empty(),
      "Greenbelt Add Hex supplies a blank first hex");
 pkkm::GreenbeltCalibration calibration;
 calibration.origin_x=100.0;
 calibration.origin_y=80.0;
 calibration.hex_width=40.0;
 calibration.hex_height=34.0;
 calibration.scale=2.0;
 const auto hit_center=pkkm::greenbelt_hex_center(calibration,2,3);
 const auto coordinate=pkkm::greenbelt_hex_at_point(calibration,hit_center.x+1.0,hit_center.y-1.0);
 must(coordinate.q==2 && coordinate.r==3,
      "Greenbelt map hit-testing converts a point back to its axial coordinate");
 const auto rotated_vertices=pkkm::greenbelt_hex_vertices(calibration,0,0);
 must(std::abs(rotated_vertices[0].x-pkkm::greenbelt_hex_center(calibration,0,0).x)<0.001
      && rotated_vertices[0].y<pkkm::greenbelt_hex_center(calibration,0,0).y,
      "Greenbelt overlay uses the map's pointy-top 90-degree orientation");
 must(pkkm::greenbelt_hex_inside_image(calibration, 0, 0, 1000, 1000),
      "Greenbelt alignment accepts a complete hex inside the image bounds");
 must(!pkkm::greenbelt_hex_inside_image(calibration, -4, -4, 1000, 1000),
      "Greenbelt alignment rejects partial hexes outside the image bounds");
 k.greenbelt_map.hexes.push_back(next_hex);
 const auto following_hex=pkkm::make_next_greenbelt_hex(k.greenbelt_map.hexes);
 must(following_hex.q==1 && following_hex.r==0,
      "Greenbelt Add Hex chooses an unused coordinate");
 const auto highway_preview=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"highway","plains",true,false);
 must(highway_preview.known && !highway_preview.allowed
      && !highway_preview.warnings.empty(),
      "Greenbelt preview preserves unmet Highway prerequisites as warnings");
 pkkm::GreenbeltImprovementPreviewFacts desert_farm_facts;
 desert_farm_facts.terrain="desert";
 desert_farm_facts.claimed=true;
 const auto blocked_desert_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",desert_farm_facts,false);
 must(blocked_desert_farm.known && blocked_desert_farm.allowed,
      "Supplemental terrain profile permits a Farm on a qualifying desert descriptor");
 desert_farm_facts.river_adjacent=true;
 const auto allowed_desert_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",desert_farm_facts,false);
 must(allowed_desert_farm.known && allowed_desert_farm.allowed,
      "Terrain preview accepts a desert Farm with river access");
 pkkm::GreenbeltImprovementPreviewFacts isolated_farm_facts;
 isolated_farm_facts.terrain="plains";
 isolated_farm_facts.claimed=true;
 const auto isolated_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",isolated_farm_facts,false);
 must(isolated_farm.allowed && !std::any_of(isolated_farm.warnings.begin(), isolated_farm.warnings.end(),
      [](const auto& warning){ return warning.find("two existing Farms")!=std::string::npos; }),
      "Terrain preview uses a qualifying terrain descriptor as the Farm build condition");
 isolated_farm_facts.neighboring_farms=2;
 const auto adjacent_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",isolated_farm_facts,false);
 must(!std::any_of(adjacent_farm.warnings.begin(), adjacent_farm.warnings.end(),
      [](const auto& warning){ return warning.find("two existing Farms")!=std::string::npos; }),
      "Terrain preview accepts Farm adjacency as an alternative prerequisite");
 pkkm::GreenbeltImprovementPreviewFacts highway_facts;
 highway_facts.terrain="plains";
 highway_facts.claimed=true;
 highway_facts.connected_road=true;
 highway_facts.kingdom_size=25;
 const auto undersized_highway=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"highway",highway_facts,false);
 must(undersized_highway.known && !undersized_highway.allowed
      && !undersized_highway.warnings.empty(),
      "Terrain preview preserves the Highway kingdom-size prerequisite");
 highway_facts.kingdom_size=26;
 highway_facts.requested_upgrade="highway";
 const auto missing_road_upgrade=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"highway",highway_facts,false);
 must(std::any_of(missing_road_upgrade.warnings.begin(), missing_road_upgrade.warnings.end(),
      [](const auto& warning){ return warning.find("existing Road")!=std::string::npos; }),
      "Terrain preview requires an existing Road for a Highway upgrade");
 highway_facts.existing_improvements.push_back("road");
 highway_facts.route_length=3;
 const auto road_upgrade=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"highway",highway_facts,false);
 must(!std::any_of(road_upgrade.warnings.begin(), road_upgrade.warnings.end(),
      [](const auto& warning){ return warning.find("existing Road")!=std::string::npos
          || warning.find("Size 26")!=std::string::npos; }),
      "Terrain preview clears resolved Highway upgrade prerequisites");
 must(road_upgrade.summary.find("Route length 3")!=std::string::npos,
      "Terrain preview reports supplied route length without applying route effects");
 pkkm::GreenbeltImprovementPreviewFacts fort_upgrade_facts;
 fort_upgrade_facts.terrain="plains";
 fort_upgrade_facts.claimed=true;
 fort_upgrade_facts.requested_upgrade="fort";
 const auto missing_watchtower_upgrade=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"fort",fort_upgrade_facts,false);
 must(std::any_of(missing_watchtower_upgrade.warnings.begin(), missing_watchtower_upgrade.warnings.end(),
      [](const auto& warning){ return warning.find("existing Watchtower")!=std::string::npos; }),
      "Terrain preview requires an existing Watchtower for a Fort upgrade");
 fort_upgrade_facts.existing_improvements.push_back("watchtower");
 const auto watchtower_upgrade=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"fort",fort_upgrade_facts,false);
 must(!std::any_of(watchtower_upgrade.warnings.begin(), watchtower_upgrade.warnings.end(),
      [](const auto& warning){ return warning.find("existing Watchtower")!=std::string::npos; }),
      "Terrain preview clears resolved Fort upgrade prerequisites");
 pkkm::GreenbeltImprovementPreviewFacts canal_facts;
 canal_facts.terrain="plains";
 canal_facts.claimed=true;
 const auto plains_canal=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"canal",canal_facts,false);
 must(!std::any_of(plains_canal.warnings.begin(), plains_canal.warnings.end(),
      [](const auto& warning){ return warning.find("Terrain does not meet")!=std::string::npos; }),
      "Terrain preview accepts supplemental Canal terrain");
 canal_facts.terrain="water";
 const auto water_canal=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"canal",canal_facts,false);
 must(std::any_of(water_canal.warnings.begin(), water_canal.warnings.end(),
      [](const auto& warning){ return warning.find("Terrain does not meet")!=std::string::npos; }),
      "Terrain preview rejects a Canal on a water hex");
 pkkm::GreenbeltImprovementPreviewFacts duplicate_facts;
 duplicate_facts.terrain="plains";
 duplicate_facts.claimed=true;
 duplicate_facts.existing_improvements.push_back("aqueduct");
 const auto duplicate_aqueduct=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"aqueduct",duplicate_facts,false);
 must(std::any_of(duplicate_aqueduct.warnings.begin(), duplicate_aqueduct.warnings.end(),
      [](const auto& warning){ return warning.find("not shareable")!=std::string::npos; }),
      "Terrain preview warns when a non-shareable improvement already occupies the hex");
 duplicate_facts.existing_improvements.push_back("farm");
 const auto shareable_farm=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"farm",duplicate_facts,false);
 must(!std::any_of(shareable_farm.warnings.begin(), shareable_farm.warnings.end(),
      [](const auto& warning){ return warning.find("not shareable")!=std::string::npos; }),
      "Terrain preview permits shareable improvement occupancy");
 duplicate_facts.existing_improvements={"fort"};
 const auto fort_watchtower=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"watchtower",duplicate_facts,false);
 must(std::any_of(fort_watchtower.warnings.begin(), fort_watchtower.warnings.end(),
      [](const auto& warning){ return warning.find("Fort or another Watchtower")!=std::string::npos; }),
      "Terrain preview preserves Watchtower and Fort exclusivity");
 duplicate_facts.existing_improvements={"watchtower"};
 const auto watchtower_duplicate=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"watchtower",duplicate_facts,false);
 must(std::any_of(watchtower_duplicate.warnings.begin(), watchtower_duplicate.warnings.end(),
      [](const auto& warning){ return warning.find("Fort or another Watchtower")!=std::string::npos; }),
      "Terrain preview preserves duplicate Watchtower exclusivity");
 pkkm::GreenbeltImprovementPreviewFacts mine_facts;
 mine_facts.terrain="desert";
 mine_facts.claimed=true;
 const auto desert_mine=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"mine",mine_facts,false);
 must(!std::any_of(desert_mine.warnings.begin(), desert_mine.warnings.end(),
      [](const auto& warning){ return warning.find("Terrain does not meet")!=std::string::npos; }),
      "Terrain preview accepts supplemental Mine terrain");
 mine_facts.terrain="cavern";
 const auto cavern_quarry=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"quarry",mine_facts,false);
 must(!std::any_of(cavern_quarry.warnings.begin(), cavern_quarry.warnings.end(),
      [](const auto& warning){ return warning.find("Terrain does not meet")!=std::string::npos; }),
      "Terrain preview accepts supplemental Quarry terrain");
 mine_facts.terrain="jungle";
 const auto jungle_sawmill=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"sawmill",mine_facts,false);
 must(!std::any_of(jungle_sawmill.warnings.begin(), jungle_sawmill.warnings.end(),
      [](const auto& warning){ return warning.find("Terrain does not meet")!=std::string::npos; }),
      "Terrain preview accepts supplemental Sawmill terrain");
 pkkm::GreenbeltImprovementPreviewFacts aqueduct_facts;
 aqueduct_facts.terrain="plains";
 aqueduct_facts.claimed=true;
 const auto incomplete_aqueduct=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"aqueduct",aqueduct_facts,false);
 must(incomplete_aqueduct.summary.find("Rule profile: city_info")!=std::string::npos,
      "Terrain preview records the selected rule profile in its summary");
 must(incomplete_aqueduct.rule_profile==pkkm::RuleProfile::CityInfo,
      "Terrain preview defaults to the supplemental City Info rule profile");
 aqueduct_facts.rule_profile=pkkm::RuleProfile::Workbook;
 const auto workbook_aqueduct=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"aqueduct",aqueduct_facts,false);
 must(workbook_aqueduct.summary.find("Rule profile: workbook")!=std::string::npos
      && workbook_aqueduct.rule_profile==pkkm::RuleProfile::Workbook,
      "Terrain preview preserves an explicit Workbook profile override");
 aqueduct_facts.rule_profile=pkkm::RuleProfile::CityInfo;
 const auto city_info_aqueduct=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"aqueduct",aqueduct_facts,false);
 must(city_info_aqueduct.summary.find("Rule profile: city_info")!=std::string::npos,
      "Terrain preview records the City Info rule profile in its summary");
 must(city_info_aqueduct.rule_profile==pkkm::RuleProfile::CityInfo,
      "Terrain preview returns the City Info rule profile as structured context");
 must(std::any_of(incomplete_aqueduct.warnings.begin(), incomplete_aqueduct.warnings.end(),
      [](const auto& warning){ return warning.find("connected water source")!=std::string::npos; }),
      "Terrain preview warns when an Aqueduct lacks a connected water source");
 must(std::any_of(incomplete_aqueduct.warnings.begin(), incomplete_aqueduct.warnings.end(),
      [](const auto& warning){ return warning.find("settlement endpoint")!=std::string::npos; }),
      "Terrain preview warns when an Aqueduct lacks a settlement endpoint");
 aqueduct_facts.water_adjacent=true;
 aqueduct_facts.settlement_endpoint=true;
 const auto valid_aqueduct=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"aqueduct",aqueduct_facts,false);
 must(!std::any_of(valid_aqueduct.warnings.begin(), valid_aqueduct.warnings.end(),
      [](const auto& warning){ return warning.find("connected water source")!=std::string::npos
          || warning.find("settlement endpoint")!=std::string::npos; }),
      "Terrain preview accepts an Aqueduct with explicit water and settlement facts");
 pkkm::GreenbeltImprovementPreviewFacts crossing_facts;
 crossing_facts.terrain="plains";
 crossing_facts.claimed=true;
 crossing_facts.river_crossing=true;
 const auto crossing_road=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"road",crossing_facts,false);
 must(crossing_road.summary.find("River crossing supplied")!=std::string::npos,
      "Terrain preview reports supplied Road river crossings without applying costs");
 crossing_facts.terrain="river";
 crossing_facts.river_crossing=false;
 const auto incomplete_bridge=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"bridge",crossing_facts,false);
 must(std::any_of(incomplete_bridge.warnings.begin(), incomplete_bridge.warnings.end(),
      [](const auto& warning){ return warning.find("river crossing fact")!=std::string::npos; }),
      "Terrain preview warns when a Bridge lacks an explicit river crossing fact");
 crossing_facts.river_crossing=true;
 const auto valid_bridge=pkkm::preview_greenbelt_improvement(
     greenbelt_catalog,"bridge",crossing_facts,false);
 must(!std::any_of(valid_bridge.warnings.begin(), valid_bridge.warnings.end(),
      [](const auto& warning){ return warning.find("river crossing fact")!=std::string::npos; }),
      "Terrain preview accepts a Bridge with an explicit river crossing fact");
 const auto center=pkkm::greenbelt_hex_center({100.0,50.0,20.0,10.0,1.0},2,4);
 must(center.x==180.0 && center.y==80.0,"Greenbelt calibration projects pointy-top axial coordinates without horizontal gaps");
 const auto left_hex=pkkm::greenbelt_hex_vertices({100.0,50.0,20.0,10.0,1.0},0,0);
 const auto right_hex=pkkm::greenbelt_hex_vertices({100.0,50.0,20.0,10.0,1.0},1,0);
 must(std::any_of(left_hex.begin(),left_hex.end(),[&](const auto& left_point){
     return std::any_of(right_hex.begin(),right_hex.end(),[&](const auto& right_point){
         return std::abs(left_point.x-right_point.x)<0.001
             && std::abs(left_point.y-right_point.y)<0.001;
     });
 }),"Adjacent pointy-top Greenbelt hexes share a border");
 const auto down_hex=pkkm::greenbelt_hex_vertices({100.0,50.0,20.0,10.0,1.0},0,1);
 must(std::any_of(left_hex.begin(),left_hex.end(),[&](const auto& left_point){
     return std::any_of(down_hex.begin(),down_hex.end(),[&](const auto& down_point){
         return std::abs(left_point.x-down_point.x)<0.001
             && std::abs(left_point.y-down_point.y)<0.001;
     });
 }),"Adjacent offset Greenbelt hexes share a border");
 const auto single_perimeter=pkkm::greenbelt_claimed_perimeter({{0,0,"plains",true,1,"",{}}});
 const auto adjacent_perimeter=pkkm::greenbelt_claimed_perimeter({
     {0,0,"plains",true,1,"",{}},{1,0,"plains",true,1,"",{}}});
 must(single_perimeter.size()==6 && adjacent_perimeter.size()==10,
      "Greenbelt perimeter removes shared edges between adjacent claimed hexes");
 const auto rotated_pair = pkkm::greenbelt_claimed_perimeter({
     {0,0,"plains",true,1,"",{}},{0,-1,"plains",true,1,"",{}}});
 const auto has_edge = [](const auto& edges, int q, int r, int side) {
     return std::any_of(edges.begin(), edges.end(), [=](const auto& edge) {
         return edge.q == q && edge.r == r && edge.side == side;
     });
 };
 must(!has_edge(rotated_pair, 0, 0, 5) && !has_edge(rotated_pair, 0, -1, 2),
      "Greenbelt perimeter maps pointy-top north-west shared edges correctly");
 const auto horizontal_pair = pkkm::greenbelt_claimed_perimeter({
     {0,0,"plains",true,1,"",{}},{1,0,"plains",true,1,"",{}}});
 must(!has_edge(horizontal_pair, 0, 0, 1) && !has_edge(horizontal_pair, 1, 0, 4),
      "Greenbelt perimeter maps pointy-top horizontal shared edges correctly");
 must(r.calendar_notes.size()==2 && r.calendar_notes[0].entry_id=="calendar.row.2"
      && r.calendar_notes[0].other=="Opening month"
      && r.calendar_notes[1].entry_id=="calendar.row.14"
      && r.calendar_notes[1].holiday=="Founding festival"
      && r.calendar_notes[1].kingdom_upgrades=="Build the bridge"
      && r.calendar_notes[1].events=="Dragon sighting" && r.calendar_notes[1].other.empty(),
      "schema 10 keeps notes for repeated month names on separate source occurrences");
 must(r.turn_progress.size()==2 && r.turn_progress[0].turn==4
      && r.turn_progress[0].completed_step_ids.size()==2
      && r.turn_progress[0].completed_step_ids[0]=="upkeep.stability"
      && r.turn_progress[1].turn==5
      && r.turn_progress[1].completed_step_ids[0]=="events.roll_d100",
      "schema 8 roundtrips manual checklist completion independently by turn");
 const auto& turn_steps=pkkm::turn_checklist_steps();
 must(turn_steps.size()==20 && turn_steps.front().id=="upkeep.stability"
      && turn_steps.front().phase=="Phase 1 Upkeep"
      && turn_steps[5].phase=="Phase 2 Improvement"
      && turn_steps.front().marker=="Step 1"
      && turn_steps[12].id=="income.withdraw_gold"
      && turn_steps[12].marker=="Step 1"
      && turn_steps[15].id=="income.economy_check"
      && turn_steps[15].marker=="Step 4"
      && !turn_steps[15].optional
      && turn_steps[16].id=="income.taxes"
      && turn_steps[16].marker=="Step 5"
      && !turn_steps[16].optional
      && turn_steps[17].id=="income.buy_magic_item"
      && turn_steps[17].marker=="Optional 1"
      && turn_steps[18].id=="income.buy_for_kingdom"
      && turn_steps[18].marker=="Optional 2"
      && turn_steps.back().id=="events.roll_d100"
      && turn_steps.back().label=="Roll d% for event",
      "manual checklist exposes the 20 source procedure items in phase order");
 must(std::count_if(turn_steps.begin(),turn_steps.end(),[](const auto& step){return step.optional;})==3,
      "manual checklist excludes the redundant optional Economy Check");
 must(pkkm::classify_stability_failure(3)==pkkm::StabilityFailureOutcome::FailByLessThanFour
      && pkkm::classify_stability_failure(5)==pkkm::StabilityFailureOutcome::FailByAtLeastFive,
      "stability failure uses only the supported branches");
 const auto stability_success=pkkm::preview_stability_check(pkkm::RuleProfile::Workbook, true, 0);
 const auto stability_fail=pkkm::preview_stability_check(pkkm::RuleProfile::Workbook, false, 2, 3);

 const auto stability_city_info=pkkm::preview_stability_check(pkkm::RuleProfile::CityInfo, false, 2, 5);
 must(stability_success.outcome.treasury_delta==1 && stability_success.outcome.unrest_delta==0
      && stability_fail.outcome.unrest_delta==1
      && stability_city_info.outcome.unrest_delta==2,
      "stability preview exposes the supported failure branches");
 const auto claim_hex=pkkm::resolve_turn_action(pkkm::TurnAction::ClaimHex);
 const auto abandon_hex=pkkm::resolve_turn_action(pkkm::TurnAction::AbandonHex);
 const auto abandon_city=pkkm::resolve_turn_action(pkkm::TurnAction::AbandonCity);
 must(claim_hex.treasury_delta==-1 && claim_hex.kingdom_size_delta==1 && claim_hex.unrest_delta==0
      && abandon_hex.treasury_delta==0 && abandon_hex.kingdom_size_delta==-1 && abandon_hex.unrest_delta==1
      && abandon_city.treasury_delta==0 && abandon_city.kingdom_size_delta==-1 && abandon_city.unrest_delta==4,
      "explicit Turn hex and city actions preserve workbook deltas");
 pkkm::Kingdom advanced=k; advanced.auto_generate_city_magic_items=false;
 advanced.turn=4;
 advanced.turn_progress={{4,{"upkeep.stability"}}};
 pkkm::advance_turn(advanced);
 must(advanced.turn==5 && advanced.turn_progress.size()==1
      && advanced.turn_progress[0].turn==4
      && advanced.turn_progress[0].completed_step_ids[0]=="upkeep.stability",
      "advancing a turn preserves prior checklist history without inventing outcomes");
 const auto no_event_transition=pkkm::preview_turn_transition(advanced, false);
 const auto prior_event_transition=pkkm::preview_turn_transition(advanced, true);
 must(no_event_transition.current_turn==5 && no_event_transition.next_turn==6
      && no_event_transition.event_trigger_percent==75
      && no_event_transition.event_resolution_manual
      && prior_event_transition.event_trigger_percent==25,
      "turn transition preview exposes the source event cadence without mutation");
      const auto& event_table=pkkm::kingdom_event_definitions();
      must(event_table.size()==17 && event_table.front().d100_min==1
      && event_table.back().d100_max==100
      && pkkm::kingdom_event_from_d100(1).kind==pkkm::KingdomEventKind::AssassinationAttempt
      && pkkm::kingdom_event_from_d100(100).kind==pkkm::KingdomEventKind::VisitingCelebrity
      && pkkm::kingdom_event_from_d100(45).continuous,
      "Kingmaker event table exposes all d100 ranges and continuous events");
      must_reject([&]{ (void)pkkm::kingdom_event_from_d100(0); });
      must_reject([&]{ (void)pkkm::kingdom_event_from_d100(101); });
      auto generated_event = k;
      const auto generated_event_index = pkkm::record_kingdom_event(generated_event, 42);
      must(generated_event_index == 0 && generated_event.kingdom_events.size() == 1
           && generated_event.kingdom_events[0].turn == generated_event.turn
           && generated_event.kingdom_events[0].kind == pkkm::KingdomEventKind::GoodWeather
           && !generated_event.kingdom_events[0].continuous_active
           && !generated_event.kingdom_events[0].consequences_applied,
           "recording an event roll creates an unresolved source-faithful event record");
           must(pkkm::event_consequence_state(generated_event.kingdom_events[0])
                == pkkm::EventConsequenceState::Recorded
                && std::string(pkkm::event_consequence_state_name(
                    pkkm::event_consequence_state(generated_event.kingdom_events[0]))) == "recorded",
                "new event records are classified as recorded before consequence inputs exist");
           must_reject([&]{ (void)pkkm::record_kingdom_event(generated_event, 0); });
  k.kingdom_events.push_back({4, 45, pkkm::KingdomEventKind::MonsterAttack,
      false, true, "Warden", "Oak", "Block 3", "q0,r0",
      "GM applied the source consequence manually", -2, 1, -1, true, false});
  const std::string event_path="pkkm_test_events.json";
  pkkm::save(k, event_path);
  auto event_roundtrip=pkkm::load(event_path);
  must(event_roundtrip.kingdom_events.size()==1
       && event_roundtrip.kingdom_events[0].d100_roll==45
       && event_roundtrip.kingdom_events[0].kind==pkkm::KingdomEventKind::MonsterAttack
       && event_roundtrip.kingdom_events[0].affected_hex=="q0,r0"
       && event_roundtrip.kingdom_events[0].treasury_delta==-2
       && event_roundtrip.kingdom_events[0].hex_loss_confirmed,
       "Kingdom event records roundtrip GM-selected affected entities");
  must(pkkm::event_consequence_state(event_roundtrip.kingdom_events[0])
       == pkkm::EventConsequenceState::ManualResolutionRequired,
       "event records with hex intent remain explicitly manual-resolution required");
  const auto manual_event_preview=pkkm::preview_event_consequence(event_roundtrip, 0);
  must(manual_event_preview.treasury_delta==-2 && manual_event_preview.unrest_delta==1
       && manual_event_preview.projected_treasury==118 && manual_event_preview.projected_unrest==3
       && manual_event_preview.state==pkkm::EventConsequenceState::ManualResolutionRequired
       && !manual_event_preview.can_apply_numeric,
       "manual event preview exposes numeric projection without authorizing unresolved consequences");
  must_reject([&]{ pkkm::apply_manual_event_consequence(event_roundtrip, 0); });
  event_roundtrip.kingdom_events[0].kingdom_size_delta=0;
  event_roundtrip.kingdom_events[0].hex_loss_confirmed=false;
  const auto numeric_event_preview=pkkm::preview_event_consequence(event_roundtrip, 0);
  must(numeric_event_preview.state==pkkm::EventConsequenceState::NumericPending
       && numeric_event_preview.can_apply_numeric,
       "numeric event preview authorizes only the resolved Treasury/Unrest branch");
  pkkm::apply_manual_event_consequence(event_roundtrip, 0);
  must(event_roundtrip.treasury_bp==118 && event_roundtrip.unrest==3
       && event_roundtrip.kingdom_events[0].consequences_applied,
       "Manual event consequence applies only explicit treasury/unrest deltas");
  must(pkkm::event_consequence_state(event_roundtrip.kingdom_events[0])
       == pkkm::EventConsequenceState::Applied,
       "applied event consequences have an auditable applied state");
  must_reject([&]{ pkkm::apply_manual_event_consequence(event_roundtrip, 0); });
  auto invalid_continuous_event=k;
  invalid_continuous_event.kingdom_events.push_back({4, 66, pkkm::KingdomEventKind::PoliticalCalm,
      false, true, "", "", "", "", "", 0, 0, 0, false, false});
  must_reject([&]{ pkkm::validate(invalid_continuous_event); });
  std::remove(event_path.c_str());
 must(advanced.turn==5 && advanced.turn_progress.size()==1,
      "turn transition preview does not mutate turn state or checklist history");
 pkkm::TurnResolutionRequest resolution_request;
 resolution_request.stability_success=true;
 resolution_request.consumption_bp=5;
 resolution_request.royal_assassin_employed=true;
 auto turn_resolution=k; turn_resolution.auto_generate_city_magic_items=false;
 turn_resolution.turn=4;
 turn_resolution.greenbelt_map.hexes.push_back({9,9,"plains",true,1,"",{},""});
 const auto resolution_preview=pkkm::preview_turn_resolution(turn_resolution, resolution_request);
 must(resolution_preview.current_turn==4 && resolution_preview.next_turn==5
      && resolution_preview.upkeep.projected_treasury==115
      && resolution_preview.upkeep.projected_unrest==0,
      "turn resolution preview combines caller-supplied upkeep inputs without mutation");
 pkkm::apply_turn_resolution(turn_resolution, resolution_request);
 must(turn_resolution.turn==5 && turn_resolution.treasury_bp==115
      && turn_resolution.unrest==0 && turn_resolution.stability_checks.size()==1
      && turn_resolution.consumption_actions.size()==1,
      "turn resolution applies defined upkeep outcomes and advances the turn");
 auto threshold_resolution=turn_resolution;
 threshold_resolution.unrest=11;
 pkkm::TurnResolutionRequest threshold_request;
 threshold_request.failure_by=5;
 threshold_request.consumption_bp=1;
 must_reject([&]{ pkkm::apply_turn_resolution(threshold_resolution, threshold_request); });
 auto unpaid_resolution=k; unpaid_resolution.auto_generate_city_magic_items=false;
 unpaid_resolution.treasury_bp=0;
 pkkm::TurnResolutionRequest unpaid_request;
 unpaid_request.stability_success=true;
 unpaid_request.consumption_bp=5;
 const auto unpaid_resolution_preview=pkkm::preview_turn_resolution(unpaid_resolution, unpaid_request);
 must(!unpaid_resolution_preview.upkeep.consumption_paid
      && unpaid_resolution_preview.upkeep.consumption_unrest_delta==2,
      "turn resolution preview records the unpaid Consumption Unrest outcome");
 pkkm::apply_turn_resolution(unpaid_resolution, unpaid_request);
 must(unpaid_resolution.turn==5 && unpaid_resolution.treasury_bp==-5
      && unpaid_resolution.consumption_actions.back().unrest_delta==2,
      "turn resolution applies unpaid Consumption with its required Unrest increase");
 pkkm::Kingdom action_k=k;
 pkkm::apply_turn_action(action_k, pkkm::TurnAction::ClaimHex, 2);
 must(action_k.treasury_bp==118 && action_k.rule_inputs.kingdom_size==26
      && action_k.unrest==2 && action_k.turn_actions.size()==1
      && action_k.turn_actions[0].turn==4 && action_k.turn_actions[0].count==2
      && action_k.turn_actions[0].applied.treasury_delta==-2,
      "Claim Hex applies only its explicit delta and records the action");
 must_reject([&]{ pkkm::apply_turn_action(k, pkkm::TurnAction::AbandonCity,
     std::numeric_limits<int>::max()); });
 const std::string action_path="pkkm_test_turn_actions.json";
 pkkm::save(action_k, action_path);
 const auto action_r=pkkm::load(action_path);
 must(action_r.turn_actions.size()==1
      && action_r.turn_actions[0].action==pkkm::TurnAction::ClaimHex
      && action_r.turn_actions[0].count==2
      && action_r.turn_actions[0].applied.kingdom_size_delta==2,
      "Turn action records roundtrip through JSON persistence");
 std::remove(action_path.c_str());
 pkkm::Kingdom reversal_k=k;
 pkkm::apply_turn_action(reversal_k, pkkm::TurnAction::ClaimHex);
 pkkm::apply_turn_action(reversal_k, pkkm::TurnAction::AbandonCity);
 pkkm::reverse_turn_action(reversal_k, 0);
 must(reversal_k.treasury_bp==120 && reversal_k.rule_inputs.kingdom_size==23
      && reversal_k.unrest==6 && reversal_k.turn_actions.size()==3
      && reversal_k.turn_actions[2].reversal
      && reversal_k.turn_actions[2].reverses_index==0
      && reversal_k.turn_actions[2].applied.treasury_delta==1
      && reversal_k.turn_actions[2].applied.kingdom_size_delta==-1,
      "Selected Turn Action reversal restores explicit state and appends an indexed audit record");
 const std::string reversal_path="pkkm_test_turn_action_reversal.json";
 pkkm::save(reversal_k, reversal_path);
 const auto reversal_r=pkkm::load(reversal_path);
 must(reversal_r.turn_actions.size()==3 && reversal_r.turn_actions[2].reversal
      && reversal_r.turn_actions[2].reverses_index==0,
      "Turn action reversal state roundtrips through JSON persistence");
 std::remove(reversal_path.c_str());
 must_reject([&]{ pkkm::reverse_turn_action(reversal_k, 0); });
 must_reject([&]{ pkkm::reverse_turn_action(reversal_k, 2); });
 const auto size_10=pkkm::kingdom_size_limits(10);
 const auto size_11=pkkm::kingdom_size_limits(11);
 const auto size_26=pkkm::kingdom_size_limits(26);
 const auto size_101=pkkm::kingdom_size_limits(101);
 const auto size_201=pkkm::kingdom_size_limits(201);
 must(size_10.new_settlements==1 && size_10.new_buildings==1 && !size_10.unlimited_new_buildings
      && size_10.improvements_per_hex==2 && size_10.hex_claims==1
      && size_11.new_buildings==2 && size_26.new_buildings==5
      && size_101.new_settlements==3 && size_101.improvements_per_hex==9 && size_101.hex_claims==8
      && size_201.new_settlements==4 && size_201.unlimited_new_buildings
      && size_201.improvements_per_hex==12 && size_201.hex_claims==12,
      "kingdom-size Turn reference boundaries preserve source table values");
 const auto economy_rates=pkkm::turn_economy_rates();
 must(economy_rates.gold_per_withdrawn_bp==2000 && economy_rates.gold_per_deposited_bp==4000
      && economy_rates.item_value_per_bp==4000 && economy_rates.unrest_per_withdrawn_bp==1
      && economy_rates.gold_per_buy_for_kingdom_bp==2000,
      "income Turn reference rates preserve source conversion values");
 must(pkkm::resolve_tax_bp_delta(true, 4, 2)==2
      && pkkm::resolve_tax_bp_delta(false, 99, 2)==2,
      "PDF tax branches preserve success divide-by-five and failure BP outcomes");
 must(pkkm::resolve_tax_bp_delta(pkkm::RuleProfile::CityInfo, true, 10, 2)==4,
      "City Info tax profile divides the economy result by five");
 must_reject([&]{ (void)pkkm::resolve_tax_bp_delta(pkkm::RuleProfile::Pdf, true,
     std::numeric_limits<int>::max(), std::numeric_limits<int>::max()); });
 pkkm::Kingdom tax_k=k;
 pkkm::apply_tax_action(tax_k, true, 4, 2);
 must(tax_k.treasury_bp==122 && tax_k.tax_actions.size()==1
      && tax_k.tax_actions[0].turn==4 && tax_k.tax_actions[0].treasury_delta==2
      && tax_k.tax_actions[0].rule_profile==pkkm::RuleProfile::Pdf,
      "explicit tax action applies only the source-defined BP result and records its branch inputs");
 pkkm::Kingdom tax_overflow_k=k;
 tax_overflow_k.treasury_bp=std::numeric_limits<int>::max();
 must_reject([&]{ pkkm::apply_tax_action(tax_overflow_k, true, 5, 0); });
 const std::string tax_path="pkkm_test_tax_actions.json";
 pkkm::save(tax_k, tax_path);
 const auto tax_r=pkkm::load(tax_path);
 must(tax_r.tax_actions.size()==1 && tax_r.tax_actions[0].economy_check_success
      && tax_r.tax_actions[0].result_input==4
      && tax_r.tax_actions[0].other_bp_gained==2
      && tax_r.tax_actions[0].treasury_delta==2,
      "tax action records roundtrip through JSON persistence");
 auto legacy_tax_json=nlohmann::json::parse(contents(tax_path));
 legacy_tax_json["tax_actions"][0]["result_divided_by_three"]
     = legacy_tax_json["tax_actions"][0]["result_input"];
 legacy_tax_json["tax_actions"][0]["treasury_delta"] = 6;
 legacy_tax_json["tax_actions"][0].erase("rule_profile");
 legacy_tax_json["tax_actions"][0].erase("result_input");
 put(tax_path, legacy_tax_json.dump());
 const auto legacy_tax_r=pkkm::load(tax_path);
 must(legacy_tax_r.tax_actions.size()==1
      && legacy_tax_r.tax_actions[0].result_input==4
      && legacy_tax_r.tax_actions[0].treasury_delta==6
      && legacy_tax_r.tax_actions[0].rule_profile==pkkm::RuleProfile::Workbook,
      "legacy tax records preserve pre-profile Workbook semantics");
 std::remove(tax_path.c_str());
 pkkm::Kingdom withdrawal_k=k;
 pkkm::apply_gold_withdrawal(withdrawal_k, 3, true);
 must(withdrawal_k.treasury_bp==117 && withdrawal_k.unrest==5
      && withdrawal_k.gold_withdrawals.size()==1
      && withdrawal_k.gold_withdrawals[0].gold_received==6000,
      "gold withdrawal applies the explicit BP, gold, and unrest conversion");
 const std::string withdrawal_path="pkkm_test_gold_withdrawal.json";
 pkkm::save(withdrawal_k, withdrawal_path);
 const auto withdrawal_r=pkkm::load(withdrawal_path);
 must(withdrawal_r.gold_withdrawals.size()==1
      && withdrawal_r.gold_withdrawals[0].bp_withdrawn==3
      && withdrawal_r.gold_withdrawals[0].gold_received==6000
      && withdrawal_r.gold_withdrawals[0].treasury_delta==-3
      && withdrawal_r.gold_withdrawals[0].unrest_delta==3,
      "gold withdrawal records roundtrip through JSON persistence");
 std::remove(withdrawal_path.c_str());
 pkkm::Kingdom withdrawal_failure_k=k;
 pkkm::apply_gold_withdrawal(withdrawal_failure_k, 3, false);
 must(withdrawal_failure_k.treasury_bp==117 && withdrawal_failure_k.unrest==8
      && withdrawal_failure_k.gold_withdrawals[0].loyalty_check_success==false
      && withdrawal_failure_k.gold_withdrawals[0].loyalty_failure_unrest_delta==3
      && withdrawal_failure_k.gold_withdrawals[0].unrest_delta==6,
      "failed withdrawal Loyalty Check adds unrest equal to BP withdrawn");
 auto withdrawal_overflow_k=k;
 withdrawal_overflow_k.unrest=std::numeric_limits<int>::max();
 must_reject([&]{ pkkm::apply_gold_withdrawal(withdrawal_overflow_k, 1, false); });
 must(pkkm::resolve_gold_deposit_bp(8000)==2,
      "gold deposit converts exact 4,000 gp units to BP");
 pkkm::Kingdom deposit_k=k;
 pkkm::apply_gold_deposit(deposit_k, 8000);
 must(deposit_k.treasury_bp==122 && deposit_k.gold_deposits.size()==1
      && deposit_k.gold_deposits[0].gold_deposited==8000
      && deposit_k.gold_deposits[0].bp_received==2
      && deposit_k.gold_deposits[0].treasury_delta==2,
      "gold deposit applies only the explicit BP conversion and records it");
 const std::string deposit_path="pkkm_test_gold_deposit.json";
 pkkm::save(deposit_k, deposit_path);
 const auto deposit_r=pkkm::load(deposit_path);
 must(deposit_r.gold_deposits.size()==1 && deposit_r.gold_deposits[0].gold_deposited==8000
      && deposit_r.gold_deposits[0].bp_received==2,
      "gold deposit records roundtrip through JSON persistence");
 std::remove(deposit_path.c_str());
 must_reject([&]{ (void)pkkm::resolve_gold_deposit_bp(4001); });
 must(pkkm::resolve_item_deposit_bp(16000)==4,
      "PDF item deposit converts exact 4,000 gp base-value units to BP");
 must(pkkm::resolve_item_deposit_bp(pkkm::RuleProfile::Workbook, 16000)==2,
      "Workbook item deposit override preserves 8,000 gp units");
 must(pkkm::resolve_item_deposit_bp(pkkm::RuleProfile::CityInfo, 16000)==4,
      "City Info item deposit converts exact 4,000 gp units to BP");
 pkkm::Kingdom item_deposit_k=k;
 pkkm::apply_item_deposit(item_deposit_k, 16000);
 must(item_deposit_k.treasury_bp==124 && item_deposit_k.item_deposits.size()==1
      && item_deposit_k.item_deposits[0].item_value==16000
      && item_deposit_k.item_deposits[0].bp_received==4
      && item_deposit_k.item_deposits[0].treasury_delta==4,
      "item deposit applies only the explicit BP conversion and records it");
 const std::string item_deposit_path="pkkm_test_item_deposit.json";
 pkkm::save(item_deposit_k, item_deposit_path);
 const auto item_deposit_r=pkkm::load(item_deposit_path);
 must(item_deposit_r.item_deposits.size()==1
      && item_deposit_r.item_deposits[0].item_value==16000
      && item_deposit_r.item_deposits[0].bp_received==4,
      "item deposit records roundtrip through JSON persistence");
 auto legacy_item_deposit_json=nlohmann::json::parse(contents(item_deposit_path));
 legacy_item_deposit_json["item_deposits"][0]["bp_received"] = 2;
 legacy_item_deposit_json["item_deposits"][0]["treasury_delta"] = 2;
 legacy_item_deposit_json["item_deposits"][0].erase("rule_profile");
 put(item_deposit_path, legacy_item_deposit_json.dump());
 const auto legacy_item_deposit_r=pkkm::load(item_deposit_path);
 must(legacy_item_deposit_r.item_deposits.size()==1
      && legacy_item_deposit_r.item_deposits[0].bp_received==2
      && legacy_item_deposit_r.item_deposits[0].treasury_delta==2
      && legacy_item_deposit_r.item_deposits[0].rule_profile==pkkm::RuleProfile::Workbook,
      "legacy item deposits preserve pre-profile Workbook semantics");
 std::remove(item_deposit_path.c_str());
 pkkm::Kingdom city_info_item_deposit_k=k;
 city_info_item_deposit_k.rule_profile=pkkm::RuleProfile::CityInfo;
 pkkm::apply_item_deposit(city_info_item_deposit_k, 16000);
 must(city_info_item_deposit_k.treasury_bp==124
      && city_info_item_deposit_k.item_deposits[0].bp_received==4
      && city_info_item_deposit_k.item_deposits[0].rule_profile==pkkm::RuleProfile::CityInfo,
      "City Info item deposit applies its profile conversion");
 must_reject([&]{ (void)pkkm::resolve_item_deposit_bp(8001); });
 pkkm::ValuableItemSaleRequest sale_request;
 sale_request.item_name="Recovered Crown";
 sale_request.city_id="settlement.oak";
 sale_request.district=1;
 sale_request.item_value_gp=12000;
 sale_request.category=pkkm::MagicItemCategory::Medium;
 sale_request.economy_check_result=35;
 pkkm::Kingdom sale_k=k;
 const auto sale_preview=pkkm::preview_valuable_item_sale(sale_k, sale_request);
 must(sale_preview.economy_check_dc==35 && sale_preview.sold
      && sale_preview.bp_received==8 && sale_k.treasury_bp==120
      && sale_k.valuable_item_sales.empty(),
      "valuable item sale preview calculates the result without mutation");
 pkkm::apply_valuable_item_sale(sale_k, sale_request);
 must(sale_k.treasury_bp==128 && sale_k.valuable_item_sales.size()==1
      && sale_k.valuable_item_sales[0].item_name=="Recovered Crown"
      && sale_k.valuable_item_sales[0].city_id=="settlement.oak"
      && sale_k.valuable_item_sales[0].district==1
      && sale_k.valuable_item_sales[0].item_value_gp==12000
      && sale_k.valuable_item_sales[0].economy_check_dc==35
      && sale_k.valuable_item_sales[0].economy_check_result==35
      && sale_k.valuable_item_sales[0].sold
      && sale_k.valuable_item_sales[0].bp_received==8,
      "valuable item sale applies the PDF medium-item result and records its market context");
 auto unknown_city_sale=sale_request;
 unknown_city_sale.city_id="settlement.missing";
 must_reject([&]{ pkkm::apply_valuable_item_sale(sale_k, unknown_city_sale); });
 auto excessive_district_sale=sale_request;
 excessive_district_sale.district=3;
 must_reject([&]{ pkkm::apply_valuable_item_sale(sale_k, excessive_district_sale); });
 const std::string sale_path="pkkm_test_valuable_item_sale.json";
 pkkm::save(sale_k,sale_path);
 const auto sale_r=pkkm::load(sale_path);
 must(sale_r.valuable_item_sales.size()==1
      && sale_r.valuable_item_sales[0].category==pkkm::MagicItemCategory::Medium
      && sale_r.valuable_item_sales[0].sold
      && sale_r.valuable_item_sales[0].bp_received==8,
      "valuable item sale records roundtrip through JSON persistence");
 auto invalid_sale_json=nlohmann::json::parse(contents(sale_path));
 invalid_sale_json["valuable_item_sales"][0]["city_id"]="settlement.missing";
 const std::string invalid_sale_path="pkkm_test_invalid_valuable_item_sale.json";
 put(invalid_sale_path, invalid_sale_json.dump(2));
 must_reject([&]{ (void)pkkm::load(invalid_sale_path); });
 std::remove(invalid_sale_path.c_str());
 std::remove(sale_path.c_str());
 pkkm::Kingdom mapped_sale_k = k;
 mapped_sale_k.settlements[0].districts = 0;
 mapped_sale_k.settlements[0].map = pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::MultiDistrict);
 auto mapped_sale_request = sale_request;
 mapped_sale_request.district = 4;
 pkkm::apply_valuable_item_sale(mapped_sale_k, mapped_sale_request);
 const std::string mapped_sale_path="pkkm_test_mapped_sale_roundtrip.json";
 pkkm::save(mapped_sale_k, mapped_sale_path);
 const auto mapped_sale_loaded = pkkm::load(mapped_sale_path);
 must(mapped_sale_loaded.settlements[0].districts == 0
      && mapped_sale_loaded.settlements[0].map.template_id == "workbook.multi_district"
      && mapped_sale_loaded.valuable_item_sales.size() == 1
      && mapped_sale_loaded.valuable_item_sales[0].district == 4,
      "sale district validation uses map-derived districts while JSON preserves the raw manual count");
 std::remove(mapped_sale_path.c_str());
 must_reject([&]{ pkkm::apply_valuable_item_sale(sale_k, sale_request); });
 sale_request.district=2;
 sale_request.economy_check_result=34;
 pkkm::apply_valuable_item_sale(sale_k, sale_request);
 must(sale_k.treasury_bp==128 && sale_k.valuable_item_sales.size()==2
      && !sale_k.valuable_item_sales[1].sold
      && sale_k.valuable_item_sales[1].bp_received==0,
      "failed valuable item sale records no treasury increase");
 sale_request.district=3;
 sale_request.item_value_gp=4000;
 must_reject([&]{ pkkm::apply_valuable_item_sale(sale_k, sale_request); });
 pkkm::Kingdom loyalty_success_k=k;
 loyalty_success_k.unrest=2;
 pkkm::apply_loyalty_check(loyalty_success_k, true);
 must(loyalty_success_k.unrest==1 && loyalty_success_k.loyalty_checks.size()==1
      && loyalty_success_k.loyalty_checks[0].unrest_delta==-1
      && loyalty_success_k.loyalty_checks[0].loyalty_delta==0,
      "successful Loyalty Check reduces unrest and records its branch");
 pkkm::Kingdom loyalty_failure_k=k;
 const int loyalty_other_before=loyalty_failure_k.rule_inputs.loyalty.other;
 pkkm::apply_loyalty_check(loyalty_failure_k, false);
 must(loyalty_failure_k.rule_inputs.loyalty.other==loyalty_other_before-1
      && loyalty_failure_k.loyalty_checks.size()==1
      && loyalty_failure_k.loyalty_checks[0].loyalty_delta==-1
      && loyalty_failure_k.loyalty_checks[0].unrest_delta==0,
      "failed Loyalty Check applies the permanent Loyalty penalty");
 const std::string loyalty_path="pkkm_test_loyalty_check.json";
 pkkm::save(loyalty_failure_k, loyalty_path);
 const auto loyalty_r=pkkm::load(loyalty_path);
 must(loyalty_r.loyalty_checks.size()==1 && !loyalty_r.loyalty_checks[0].success
      && loyalty_r.loyalty_checks[0].loyalty_delta==-1,
      "Loyalty Check records roundtrip through JSON persistence");
 std::remove(loyalty_path.c_str());
 pkkm::Kingdom commission_k=k;
 commission_k.treasury_bp=10;
 const auto commission_preview=pkkm::preview_commission(
     commission_k, "Minor Commission", "Alyssa", 3, 2);
 must(commission_preview.cost_bp==3 && commission_preview.remaining_treasury_bp==7
      && commission_preview.commission_count_after==1
      && commission_k.treasury_bp==10 && commission_k.commissions.empty(),
      "commission preview calculates remaining BP without mutation");
 pkkm::Kingdom selected_commission_k=commission_k;
 pkkm::apply_commission_selected(selected_commission_k, "Staff of fire", "Alyssa", 3, 2, "Staff of fire");
 must(selected_commission_k.commissions.back().source_assertion.has_value()
      && selected_commission_k.commissions.back().source_assertion->selected_name=="Staff of fire"
      && selected_commission_k.commissions.back().source_assertion->listed_price_gp==18950
      && selected_commission_k.treasury_bp==7, "explicit commission selection captures informational source");
 const std::string selected_path="pkkm_test_selected_commission.json";
 pkkm::save(selected_commission_k, selected_path);
 auto selected_json=nlohmann::json::parse(contents(selected_path));
 const auto original_assertion=selected_json["commissions"][0]["source_assertion"];
 auto selected_loaded=pkkm::load(selected_path);
 must(selected_loaded.commissions[0].source_assertion->page_sha256==original_assertion["page_sha256"]
      && selected_loaded.commissions[0].source_assertion->table_index==original_assertion["table_index"], "selected assertion roundtrips");
 selected_json["commissions"][0]["source_assertion"]["listed_price_gp"]=123;
 selected_json["commissions"][0]["source_assertion"]["page_sha256"]=std::string(64,'a');
 put(selected_path,selected_json.dump());
 selected_loaded=pkkm::load(selected_path);
 pkkm::save(selected_loaded,selected_path);
 must(nlohmann::json::parse(contents(selected_path))["commissions"][0]["source_assertion"]==selected_json["commissions"][0]["source_assertion"], "historical assertion independent of current catalog");
 selected_json["commissions"][0]["item_name"]="Removed historical item";
 selected_json["commissions"][0]["source_assertion"]["selected_name"]="Removed historical item";
 put(selected_path,selected_json.dump());
 selected_loaded=pkkm::load(selected_path);
 must(selected_loaded.commissions[0].source_assertion->selected_name=="Removed historical item", "removed catalog item remains loadable");
 selected_json["commissions"][0]["source_assertion"]["page_sha256"]="bad";
 put(selected_path,selected_json.dump());
 must_reject([&]{(void)pkkm::load(selected_path);});
 selected_json["commissions"][0]["source_assertion"]["page_sha256"]=std::string(64,'a');
 selected_json["commissions"][0]["source_assertion"]["version"]=2;
 put(selected_path,selected_json.dump());
 must_reject([&]{(void)pkkm::load(selected_path);});
 selected_json["commissions"][0]["source_assertion"]=nullptr;
 put(selected_path,selected_json.dump());
 must_reject([&]{(void)pkkm::load(selected_path);});
 selected_json["commissions"][0].erase("source_assertion");
 put(selected_path,selected_json.dump());
 selected_loaded=pkkm::load(selected_path);
 pkkm::save(selected_loaded,selected_path);
 must(!selected_loaded.commissions[0].source_assertion && !nlohmann::json::parse(contents(selected_path))["commissions"][0].contains("source_assertion"), "legacy missing assertion stays absent");
 std::remove(selected_path.c_str());
 const auto selected_before=selected_commission_k;
 must_reject([&]{pkkm::apply_commission_selected(selected_commission_k,"Staff of acid","A",1,2,"Staff of fire");});
 must_reject([&]{pkkm::apply_commission_selected(selected_commission_k,"Unknown","A",1,2,"Unknown");});
 must(selected_commission_k.treasury_bp==selected_before.treasury_bp && selected_commission_k.commissions.size()==selected_before.commissions.size(), "selection rejection atomic");
 pkkm::apply_commission(commission_k, "Minor Commission", "Alyssa", 3, 2);
 pkkm::apply_commission(commission_k, "Medium Commission", "Borin", 2, 2);
 must(commission_k.treasury_bp==5 && commission_k.commissions.size()==2
      && commission_k.commissions[0].item_name=="Minor Commission"
      && commission_k.commissions[0].recipient=="Alyssa",
      "commission records manually entered item and commissioning player");
 must_reject([&]{ pkkm::apply_commission(commission_k, "Third Commission", "Cora", 1, 2); });
 const std::string commission_path="pkkm_test_commissions.json";
 pkkm::save(commission_k, commission_path);
 const auto commission_r=pkkm::load(commission_path);
 must(commission_r.commissions.size()==2 && commission_r.commissions[1].cost_bp==2
      && commission_r.commissions[1].exotic_crafters_available==2,
      "commission records roundtrip through JSON persistence");
 std::remove(commission_path.c_str());
 // Market-price policy charges floor(market_gp / 8000), with a 1 BP minimum,
  // and keeps the market-price facts in the auditable persisted record.
  pkkm::CommissionSourceAssertion matched_source;
  matched_source.selected_name="Source item"; matched_source.listed_price_gp=7999;
  matched_source.page_url="https://example.invalid/item"; matched_source.page_sha256=std::string(64,'a');
  matched_source.captured_at_utc="2026-01-01T00:00:00Z"; matched_source.table_heading="Items";
  matched_source.table_column="Name"; matched_source.book_label="Book";
  pkkm::Kingdom source_bound=k; source_bound.treasury_bp=5;
  const auto source_preview=pkkm::preview_market_price_commission(source_bound,"Source item","Crafter",7999,1,matched_source);
  must(source_preview.cost_bp==1 && source_preview.remaining_treasury_bp==4
       && source_bound.commissions.empty() && source_bound.treasury_bp==5,
       "market commission preview is pure and applies the 1 BP minimum");
  pkkm::apply_market_price_commission(source_bound,"Source item","Crafter",7999,1,matched_source);
  must(source_bound.commissions.back().source_assertion.has_value()
       && source_bound.commissions.back().cost_bp==1 && source_bound.treasury_bp==4,
       "source-bound market commission applies the 1 BP minimum");
  auto bad_source=matched_source; bad_source.selected_name="Other item";
  const auto source_before=source_bound;
  must_reject([&]{pkkm::apply_market_price_commission(source_bound,"Source item","Crafter",7999,1,bad_source);});
  bad_source=matched_source; bad_source.listed_price_gp=8000;
  must_reject([&]{pkkm::apply_market_price_commission(source_bound,"Source item","Crafter",7999,1,bad_source);});
  auto malformed_hash=matched_source; malformed_hash.page_sha256="bad";
  auto malformed_version=matched_source; malformed_version.version=2;
  for (const auto& malformed : std::vector<pkkm::CommissionSourceAssertion>{malformed_hash, malformed_version}) {
    must_reject([&]{pkkm::preview_market_price_commission(source_bound,"Source item","Crafter",7999,1,malformed);});
    must_reject([&]{pkkm::apply_market_price_commission(source_bound,"Source item","Crafter",7999,1,malformed);});
    must(source_bound.treasury_bp==source_before.treasury_bp
         && source_bound.commissions.size()==source_before.commissions.size(),"malformed assertion rejection does not mutate kingdom");
  }
  must(source_bound.treasury_bp==source_before.treasury_bp
       && source_bound.commissions.size()==source_before.commissions.size(),"source assertion mismatch is atomic");
 pkkm::Kingdom market_commission=k;
 market_commission.treasury_bp=20;
 for (const auto& boundary : std::vector<std::pair<int,int>>{{1,1},{7999,1},{8000,1},{15999,1},{16000,2}}) {
   pkkm::apply_market_price_commission(market_commission, "Market Item", "Crafter", boundary.first, 10);
   must(market_commission.commissions.back().cost_bp==boundary.second
        && market_commission.commissions.back().market_price_gp==boundary.first
        && market_commission.unrest==k.unrest,
        "market commission uses floor pricing without unrest");
 }
 const auto market_before=market_commission;
 must_reject([&]{pkkm::apply_market_price_commission(market_commission,"Over limit","Crafter",8000,5);});
 must(market_commission.treasury_bp==market_before.treasury_bp
      && market_commission.commissions.size()==market_before.commissions.size(), "market commission failure rolls back");
 const std::string market_path="pkkm_test_market_commissions.json";
 pkkm::save(market_commission,market_path);
 auto market_json=nlohmann::json::parse(contents(market_path));
 must(market_json["commissions"][0]["market_price_gp"]==1
      && market_json["commissions"][0]["cost_bp"]==1, "market commission audit persists price and minimum charge");
 market_json["commissions"][0]["cost_bp"]=3;
 market_json["commissions"][0].erase("market_price_gp");
 put(market_path,market_json.dump());
 const auto legacy_market=pkkm::load(market_path);
 must(!legacy_market.commissions[0].market_price_gp.has_value()
      && legacy_market.commissions[0].cost_bp==3, "legacy commission without market price remains loadable");
 std::remove(market_path.c_str());
 pkkm::Kingdom unavailable_crafter_k=k;
 must_reject([&]{ pkkm::apply_commission(unavailable_crafter_k, "Unavailable", "Dara", 1, 0); });
 pkkm::Kingdom city_info_profile_k=k;
 city_info_profile_k.rule_profile=pkkm::RuleProfile::CityInfo;
 const std::string profile_path="pkkm_test_rule_profile.json";
 pkkm::save(city_info_profile_k, profile_path);
 const auto profile_r=pkkm::load(profile_path);
 must(profile_r.rule_profile==pkkm::RuleProfile::CityInfo
      && std::string(pkkm::rule_profile_name(profile_r.rule_profile))=="city_info",
      "rule profile selection roundtrips through JSON persistence");
 std::remove(profile_path.c_str());
 must(pkkm::rule_profile_from_name("workbook")==pkkm::RuleProfile::Workbook,
      "workbook rule profile name resolves");
 must_reject([&]{ (void)pkkm::rule_profile_from_name("unknown"); });
 must(pkkm::resolve_stability_check(true, 0).treasury_delta==1,
      "successful stability check at zero unrest yields one BP");
 must(pkkm::resolve_stability_check(true, 3).unrest_delta==-1,
      "successful stability check reduces positive unrest");
 must(pkkm::resolve_stability_check(false, 0, 3).unrest_delta==1,
      "stability failure by less than five yields one unrest");
 must(pkkm::resolve_stability_check(false, 0, 5, 4).unrest_delta==2,
      "stability failure by five or more applies two unrest");
 must(pkkm::resolve_stability_check(pkkm::RuleProfile::CityInfo, false, 0, 5, 4).unrest_delta==2,
      "City Info stability failure by five or more applies two unrest");
 must_reject([&]{ (void)pkkm::resolve_stability_check(false, 0, 4, 0); });
 must(pkkm::resolve_stability_check(false, 0, 5, 5).unrest_delta==2,
      "stability failure ignores the obsolete roll input");
 const auto food=pkkm::preview_food_resource(6, 2, 2);
 const auto surplus_food=pkkm::preview_food_resource(2, 2, 2);
 must(food.effective_consumption==0 && food.surplus_bp==0
      && surplus_food.effective_consumption==-4 && surplus_food.surplus_bp==4
      && pkkm::preview_quarry_income(3)==3,
      "food reductions convert consumption below zero to BP and quarries yield one BP each");
 must_reject([&]{ (void)pkkm::preview_food_resource(0, 1073741823, 2); });
 const auto mine=pkkm::preview_optional_mine_rule(20, 3);
 must(!k.use_optional_mine_rule,
      "optional mine rule is disabled by default");
 must(mine.remaining_bp==17 && mine.player_share_bp==12
      && mine.unresolved_remainder_bp==5 && !mine.exhausted
      && mine.remainder_manual && mine.zero_behavior_manual,
      "optional mine preview reports known depletion and player share while leaving unresolved accounting manual");
 must_reject([&]{ (void)pkkm::preview_optional_mine_rule(-1, 0); });
 must_reject([&]{ (void)pkkm::preview_optional_mine_rule(20, -1); });
 const auto upkeep=pkkm::preview_upkeep(k, false, 5, true, 5);
 must(upkeep.starting_treasury==120 && upkeep.starting_unrest==2
      && !upkeep.skipped_for_no_hexes && upkeep.stability_unrest_delta==2
      && upkeep.consumption_paid && upkeep.projected_treasury==115
      && upkeep.royal_assassin_unrest_delta==-1 && upkeep.projected_unrest==3
      && !upkeep.loses_hex && !upkeep.anarchy
      && k.treasury_bp==120 && k.unrest==2,
      "upkeep preview composes stability, consumption, and Royal Assassin without mutation");
 auto threshold_k=k;
 threshold_k.unrest=11;
 const auto threshold_upkeep=pkkm::preview_upkeep(threshold_k, false, 1, true, 5);
 must(threshold_upkeep.threshold_threat_before_royal_assassin
      && threshold_upkeep.loses_hex
      && threshold_upkeep.projected_unrest==12,
      "upkeep reports threshold threat before end-of-phase Royal Assassin reduction");
 auto unpaid_k=k;
 unpaid_k.treasury_bp=0;
 const auto unpaid_upkeep=pkkm::preview_upkeep(unpaid_k, true, 5, false);
 must(!unpaid_upkeep.consumption_paid && unpaid_upkeep.negative_treasury_threat
      && unpaid_upkeep.consumption_unrest_delta==2
      && unpaid_upkeep.negative_treasury_unrest_delta==2
      && unpaid_upkeep.projected_treasury==-5
      && unpaid_upkeep.projected_unrest==5,
      "upkeep defers negative-treasury Unrest until after Consumption");
 auto empty_kingdom=k;
 empty_kingdom.greenbelt_map.hexes.clear();
 const auto skipped_upkeep=pkkm::preview_upkeep(empty_kingdom, false, 5, true, 5);
 must(skipped_upkeep.skipped_for_no_hexes && skipped_upkeep.projected_treasury==120
      && skipped_upkeep.projected_unrest==2,
      "upkeep preview skips a kingdom with no controlled hexes");
 must_reject([&]{ (void)pkkm::preview_upkeep(k, true, 0, false); });
 pkkm::Kingdom item_outcome_k=k;
 pkkm::apply_magic_item_outcome(item_outcome_k, pkkm::MagicItemCategory::Minor, true);
 pkkm::apply_magic_item_outcome(item_outcome_k, pkkm::MagicItemCategory::Medium, false);
 pkkm::apply_magic_item_outcome(item_outcome_k, pkkm::MagicItemCategory::Major, false, true);
 must_reject([&]{ pkkm::apply_magic_item_outcome(item_outcome_k,
      pkkm::MagicItemCategory::Minor, true, true); });
  auto invalid_magic_record=item_outcome_k;
  invalid_magic_record.magic_item_outcomes.push_back({invalid_magic_record.turn,
      pkkm::MagicItemCategory::Minor, true, true, false, 0});
  must_reject([&]{ pkkm::validate(invalid_magic_record); });
 must(item_outcome_k.treasury_bp==122 && item_outcome_k.magic_item_outcomes.size()==3
      && item_outcome_k.magic_item_outcomes[0].bp_received==2
      && item_outcome_k.magic_item_outcomes[1].lost
      && item_outcome_k.magic_item_outcomes[2].commissioned
      && item_outcome_k.magic_item_outcomes[2].bp_received==0,
      "manual magic-item outcomes calculate sale BP and preserve commissioned exemptions");
 const std::string item_outcome_path="pkkm_test_magic_item_outcomes.json";
 pkkm::save(item_outcome_k, item_outcome_path);
 const auto item_outcome_r=pkkm::load(item_outcome_path);
 must(item_outcome_r.magic_item_outcomes.size()==3
      && item_outcome_r.magic_item_outcomes[1].lost
      && item_outcome_r.magic_item_outcomes[2].commissioned,
      "magic-item outcome records roundtrip through JSON persistence");
 std::remove(item_outcome_path.c_str());
 pkkm::Kingdom stability_k=k;
 stability_k.unrest=0;
 pkkm::apply_stability_check(stability_k, true);
 must(stability_k.treasury_bp==121 && stability_k.stability_checks.size()==1
      && stability_k.stability_checks[0].treasury_delta==1,
      "successful stability check applies the zero-unrest BP branch");
 stability_k.unrest=3;
 pkkm::apply_stability_check(stability_k, true);
 must(stability_k.unrest==2 && stability_k.stability_checks.size()==2,
      "successful stability check applies the positive-unrest branch");
 const std::string stability_path="pkkm_test_stability.json";
 pkkm::save(stability_k, stability_path);
 const auto stability_r=pkkm::load(stability_path);
 must(stability_r.stability_checks.size()==2 && stability_r.stability_checks[1].unrest_delta==-1,
      "stability check records roundtrip through JSON persistence");
 std::remove(stability_path.c_str());
 pkkm::Kingdom consumption_k=k;
 consumption_k.treasury_bp=3;
 consumption_k.unrest=0;
 pkkm::apply_consumption_action(consumption_k, 2);
 must(consumption_k.treasury_bp==1 && consumption_k.unrest==0
      && consumption_k.consumption_actions[0].paid,
      "consumption is paid when treasury covers the caller-supplied amount");
 pkkm::apply_consumption_action(consumption_k, 2);
 must(consumption_k.treasury_bp==-1 && consumption_k.unrest==2
      && !consumption_k.consumption_actions[1].paid,
      "insufficient consumption payment deducts into negative treasury and adds two unrest");
 const std::string consumption_path="pkkm_test_consumption.json";
 pkkm::save(consumption_k, consumption_path);
 const auto consumption_r=pkkm::load(consumption_path);
 must(consumption_r.treasury_bp==-1 && consumption_r.unrest==2
      && consumption_r.consumption_actions.size()==2
      && consumption_r.consumption_actions[1].treasury_delta==-2
      && !consumption_r.consumption_actions[1].paid,
      "negative treasury and consumption records roundtrip through JSON persistence");
 std::remove(consumption_path.c_str());
 auto consumption_overflow_k=k;
 consumption_overflow_k.treasury_bp=0;
 consumption_overflow_k.unrest=std::numeric_limits<int>::max();
 must_reject([&]{ pkkm::apply_consumption_action(consumption_overflow_k, 1); });
 pkkm::Kingdom unrest_k=k;
 unrest_k.unrest=2;
 pkkm::apply_unrest_modification(unrest_k, 3);
 must(unrest_k.unrest==5 && unrest_k.unrest_modifications.size()==1
      && unrest_k.unrest_modifications[0].unrest_delta==3,
      "negative kingdom stat count adds one unrest per stat");
 const std::string unrest_path="pkkm_test_unrest_modification.json";
 pkkm::save(unrest_k, unrest_path);
 const auto unrest_r=pkkm::load(unrest_path);
 must(unrest_r.unrest_modifications.size()==1
      && unrest_r.unrest_modifications[0].negative_stat_count==3,
      "unrest modification records roundtrip through JSON persistence");
 pkkm::Kingdom unrest_preview_k=k;
 const auto unrest_preview_5=pkkm::preview_unrest_modification(unrest_preview_k, 3);
 unrest_preview_k.unrest=8;
 const auto unrest_preview_11=pkkm::preview_unrest_modification(unrest_preview_k, 3);
 unrest_preview_k.unrest=17;
 const auto unrest_preview_20=pkkm::preview_unrest_modification(unrest_preview_k, 3);
 must(unrest_preview_5.projected_unrest==5 && !unrest_preview_5.loses_hex && !unrest_preview_5.anarchy
      && unrest_preview_11.projected_unrest==11 && unrest_preview_11.loses_hex && !unrest_preview_11.anarchy
      && unrest_preview_20.projected_unrest==20 && unrest_preview_20.loses_hex && unrest_preview_20.anarchy
      && unrest_preview_k.unrest==17 && unrest_preview_k.unrest_modifications.empty(),
      "unrest phase preview exposes source thresholds without mutating state");
 must_reject([&]{ (void)pkkm::preview_unrest_modification(unrest_preview_k, -1); });
 std::remove(unrest_path.c_str());
 const auto magic_items=pkkm::magic_item_workflow();
 must(magic_items.buy_item_moves_to_pc && magic_items.success_recycles_item
      && !magic_items.failure_recycles_item && magic_items.excess_checks_economy_delta==-1
      && magic_items.gold_per_buy_for_kingdom_bp==2000 && magic_items.buy_for_kingdom_requires_use,
      "magic-item Turn workflow preserves explicit optional branches");
 const auto event_cadence=pkkm::event_cadence();
 must(event_cadence.no_event_last_month_percent==75
      && event_cadence.event_last_month_percent==25,
      "event Turn cadence preserves explicit source percentages");
 must(pkkm::classify_event_resolution(false)==pkkm::EventResolution::NoEvent
      && pkkm::classify_event_resolution(true)==pkkm::EventResolution::ManualResolutionRequired,
      "event Turn resolution remains an explicit manual boundary");
 const auto& calendar=pkkm::calendar_template_entries();
 must(calendar.size()==85 && calendar.front().id=="calendar.row.2"
      && calendar.front().source_row==2 && calendar.front().month=="Pharast (March)"
      && calendar[12].source_row==14 && calendar[12].year_marker=="1 yr!"
      && calendar[24].source_row==26 && calendar[24].year_marker=="2 years!"
      && calendar[36].source_row==38 && calendar[36].year_marker=="year 3"
      && calendar.back().source_row==86 && calendar.back().month=="Pharast (March)",
      "calendar template preserves all 85 source occurrences and literal markers in order");
 const std::vector<std::string> source_months={"Pharast (March)","Gozran (April)","Desnus (may)","Sarenith (June)",
     "Erastus (July)","Arodus (Aug)","Rova (Sept)","Lamashan (Oct)","Neth (Nov)","Kuthona (Dec)",
     "Abadus (Jan)","Kalestril (Feb)"};
 const auto expected_marker=[](size_t index)->std::string {
     if(index==12)return "1 yr!"; if(index==24)return "2 years!"; if(index==36)return "year 3"; return {};
 };
 bool calendar_matches_source=true;
 for(size_t index=0;index<calendar.size();++index)
     calendar_matches_source=calendar_matches_source && calendar[index].source_row==static_cast<int>(index)+2
         && calendar[index].month==source_months[index%source_months.size()]
         && calendar[index].year_marker==expected_marker(index);
 must(calendar_matches_source,"all 85 month labels and three year markers match the read-only workbook sequence");
 must(r.settlements[0].map.rows==8 && r.settlements[0].map.columns==8
      && r.settlements[0].map.placements.size()==1
      && r.settlements[0].map.placements[0].building_name=="Castle"
      && r.settlements[0].map.placements[0].row==5 && r.settlements[0].map.placements[0].column==5
      && r.settlements[0].map.placements[0].width==2 && r.settlements[0].map.placements[0].height==2,
      "settlement map grid and explicit building footprint roundtrip");
 auto map_v7_fixture=nlohmann::json::parse(contents(path));
 map_v7_fixture["schema_version"]=7;
 map_v7_fixture.erase("turn_progress");
 map_v7_fixture.erase("calendar_notes");
 map_v7_fixture["settlements"][0]["map"]["rows"]=15;
 map_v7_fixture["settlements"][0]["map"]["columns"]=15;
 map_v7_fixture["settlements"][0]["map"]["labels"]={
     {{"text","Hill"},{"row",0},{"column",1},{"width",6},{"height",1}},
     {{"text","Forest"},{"row",1},{"column",7},{"width",1},{"height",6}},
     {{"text","Gate"},{"row",0},{"column",10},{"width",2},{"height",1}}};
 const std::string map_v7_path="pkkm_map_v7_test.json";
 put(map_v7_path,map_v7_fixture.dump(2));
 const auto labeled_map=pkkm::load(map_v7_path);
 const std::string map_v7_saved_path="pkkm_map_v7_roundtrip_test.json";
 pkkm::save(labeled_map,map_v7_saved_path);
 const auto labeled_json=nlohmann::json::parse(contents(map_v7_saved_path));
 must(labeled_map.schema_version==11 && labeled_map.turn_progress.empty() && labeled_map.calendar_notes.empty()
      && labeled_json["settlements"][0]["map"]["labels"].size()==3
      && labeled_json["settlements"][0]["map"]["labels"][0]["text"]=="Hill"
      && labeled_json["settlements"][0]["map"]["labels"][1]["row"]==1
      && labeled_json["settlements"][0]["map"]["labels"][2]["width"]==2,
      "schema 7 roundtrips terrain and corridor labels as explicit map regions");
 auto legacy_v8=nlohmann::json::parse(contents(path));
 legacy_v8["schema_version"]=8;
 legacy_v8.erase("calendar_notes");
 put(path,legacy_v8.dump(2));
 const auto migrated_v8=pkkm::load(path);
 must(migrated_v8.schema_version==11 && migrated_v8.turn_progress.size()==2
      && migrated_v8.calendar_notes.empty(),
      "schema 8 migrates turn checklist history and defaults calendar notes to empty");
 must(migrated_v8.greenbelt_map.hexes.empty() && migrated_v8.greenbelt_map.asset_path.empty(),
      "schema 8 migrates to an empty Greenbelt map");
 auto out_of_bounds_label=map_v7_fixture;
 out_of_bounds_label["settlements"][0]["map"]["labels"][0]["column"]=14;
 put(map_v7_path,out_of_bounds_label.dump(2));
 must_reject([&]{(void)pkkm::load(map_v7_path);});
 auto overlapping_labels=map_v7_fixture;
 overlapping_labels["settlements"][0]["map"]["labels"].push_back(
     {{"text","Overlap"},{"row",0},{"column",3},{"width",1},{"height",1}});
 put(map_v7_path,overlapping_labels.dump(2));
 must_reject([&]{(void)pkkm::load(map_v7_path);});
 auto label_over_structure=map_v7_fixture;
 label_over_structure["settlements"][0]["map"]["labels"].push_back(
     {{"text","Hidden"},{"row",5},{"column",5},{"width",1},{"height",1}});
 put(map_v7_path,label_over_structure.dump(2));
 must_reject([&]{(void)pkkm::load(map_v7_path);});
 const auto capital_map=pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::Capital);
 const auto city_map=pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::City);
 const auto example_map=pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::Example);
 const auto multi_district_map=pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::MultiDistrict);
 const auto city_layout_map=pkkm::workbook_map_template(pkkm::WorkbookMapTemplate::CityLayout);
 const pkkm::SettlementMap generic_six_by_six{6, 6};
 must(pkkm::city_layout_district_index(city_layout_map,0,0)==1
      && pkkm::city_layout_district_index(city_layout_map,1,1)==1
      && pkkm::city_layout_district_index(city_layout_map,0,2)==2
      && pkkm::city_layout_district_index(city_layout_map,4,4)==9
      && pkkm::city_layout_district_index(city_layout_map,6,0)==0
      && pkkm::city_layout_district_index(generic_six_by_six,0,0)==0,
      "PDF city layout groups cells into nine visual 2x2 city squares");
 const auto rotated_footprint=pkkm::rotate_map_footprint({2,1});
 const auto rotated_back=pkkm::rotate_map_footprint(rotated_footprint);
 must(rotated_footprint.width==1 && rotated_footprint.height==2
      && rotated_back.width==2 && rotated_back.height==1,
      "rotating a building footprint swaps width and height and rotates back cleanly");
 must_reject([] { (void)pkkm::rotate_map_footprint({0,1}); });
 must(pkkm::default_map_footprint_for_lots(0).width==1
      && pkkm::default_map_footprint_for_lots(0).height==1
      && pkkm::default_map_footprint_for_lots(1).width==1
      && pkkm::default_map_footprint_for_lots(2).width==2
      && pkkm::default_map_footprint_for_lots(2).height==1
      && pkkm::default_map_footprint_for_lots(4).width==2
      && pkkm::default_map_footprint_for_lots(4).height==2
      && pkkm::default_map_footprint_for_lots(3).width==1,
      "default placement dimensions follow explicit one-, two-, four-, and fallback lot categories");
 const auto matches_label=[](const pkkm::MapLabel& label,const std::string& text,
     int row,int column,int width,int height){
     return label.text==text && label.row==row && label.column==column
         && label.width==width && label.height==height;
 };
 must(capital_map.rows==8 && capital_map.columns==8 && capital_map.placements.size()==1
      && capital_map.placements[0].building_name=="Castle" && capital_map.placements[0].row==5
      && capital_map.placements[0].column==5 && capital_map.placements[0].width==2
      && capital_map.placements[0].height==2 && capital_map.labels.size()==4,
      "Capital Map preset preserves its 8x8 border labels and merged Castle region");
 must(matches_label(capital_map.labels[0],"Hill",0,1,6,1)
      && matches_label(capital_map.labels[1],"Forest",1,0,1,6)
      && matches_label(capital_map.labels[2],"Water",1,7,1,6)
      && matches_label(capital_map.labels[3],"Water",7,1,6,1),
      "Capital Map preset copies all four merged border ranges");
 must(city_map.rows==8 && city_map.columns==8 && city_map.placements.empty()
      && city_map.labels.size()==4 && matches_label(city_map.labels[0],"Hill",0,1,6,1)
      && matches_label(city_map.labels[1],"Forest",1,0,1,6)
      && matches_label(city_map.labels[2],"Water",1,7,1,6)
      && matches_label(city_map.labels[3],"Water",7,1,6,1),
      "City Map preset contains visual borders but no building placement");
 must(example_map.rows==8 && example_map.columns==8 && example_map.placements.empty()
      && example_map.labels.size()==7 && matches_label(example_map.labels[4],"2x lots",5,1,1,2)
      && matches_label(example_map.labels[5],"To be built",5,2,1,1)
      && matches_label(example_map.labels[6],"4x lots eg. castle",5,5,2,2),
      "Example Map preset keeps lot captions as visual annotations with exact merged ranges");
 must(city_layout_map.rows==6 && city_layout_map.columns==6
      && city_layout_map.template_id=="pdf.city_layout"
      && city_layout_map.placements.empty() && city_layout_map.labels.empty(),
      "PDF City Layout preset provides one blank 6x6 district with nine visual 2x2 city squares");
 must(multi_district_map.rows==15 && multi_district_map.columns==15
      && multi_district_map.placements.empty() && multi_district_map.labels.size()==14
      && matches_label(multi_district_map.labels[0],"Hill",0,1,6,1)
      && matches_label(multi_district_map.labels[1],"Hill",0,8,2,1)
      && matches_label(multi_district_map.labels[2],"Gate",0,10,2,1)
      && matches_label(multi_district_map.labels[3],"Hill",0,12,2,1)
      && matches_label(multi_district_map.labels[4],"Forest",1,0,1,6)
      && matches_label(multi_district_map.labels[5],"Forest",1,7,1,6)
      && matches_label(multi_district_map.labels[6],"Water",1,14,1,6)
      && matches_label(multi_district_map.labels[7],"Forest",7,1,6,1)
      && matches_label(multi_district_map.labels[8],"Hill",7,8,6,1)
      && matches_label(multi_district_map.labels[9],"Forest",8,0,1,6)
      && matches_label(multi_district_map.labels[10],"Forest",8,7,1,6)
      && matches_label(multi_district_map.labels[11],"Water",8,14,1,6)
      && matches_label(multi_district_map.labels[12],"Water",14,1,6,1)
      && matches_label(multi_district_map.labels[13],"Water",14,8,6,1),
      "Multi-District Map preset preserves all 14 merged annotations without mechanics");
 must(pkkm::map_occupied_district_count(city_layout_map)==1
      && pkkm::map_occupied_district_count(capital_map)==1,
      "recognized single-district templates count even before placements");
 auto occupied_single_layout = city_layout_map;
 occupied_single_layout.placements.push_back({"Hall", 0, 0, 1, 1});
 must(pkkm::map_occupied_district_count(occupied_single_layout)==1,
      "an occupied single-district map remains one effective district");
 pkkm::SettlementMap empty_single_map = city_layout_map;
 pkkm::Settlement empty_single_settlement;
 empty_single_settlement.name = "Empty Single";
 empty_single_settlement.map = empty_single_map;
 must(pkkm::effective_settlement_district_count(empty_single_settlement) == 1
      && pkkm::aggregate_settlements({empty_single_settlement}).districts == 1,
      "empty recognized single map contributes one effective district without changing manual storage");
 pkkm::KingdomRuleInputs map_dc_rules; map_dc_rules.kingdom_size = 10;
 must(pkkm::calculate_kingdom_summary(0, map_dc_rules, {empty_single_settlement}).control_dc == 31,
      "kingdom control DC includes the empty recognized single-map district");
 pkkm::Settlement multi_zero_settlement;
 multi_zero_settlement.name = "Mapped Four";
 multi_zero_settlement.map = multi_district_map;
 must(pkkm::effective_settlement_district_count(multi_zero_settlement) == 4,
      "recognized 2x2 map contributes all four districts even when empty");
 auto manual_override_settlement = empty_single_settlement;
 manual_override_settlement.districts = 3;
 must(pkkm::effective_settlement_district_count(manual_override_settlement) == 3,
      "persisted manual district count remains the maximum when above map count");
 pkkm::SettlementMap custom_six_by_six{6, 6, {{"Custom Hall", 0, 0, 1, 1}}};
 auto occupied_city_layout = city_layout_map;
 occupied_city_layout.placements.push_back({"Hall", 0, 0, 1, 1});
 must(pkkm::map_occupied_district_count(custom_six_by_six)==0
      && pkkm::map_occupied_district_count(occupied_city_layout)==1,
      "only an explicit PDF city-layout template contributes its occupied district");
 auto multi_district_occupancy = multi_district_map;
 multi_district_occupancy.placements = {{"Hall", 1, 1, 1, 1}, {"Shop", 8, 8, 1, 1}};
  must(pkkm::map_occupied_district_count(multi_district_map)==4
       && pkkm::map_occupied_district_count(multi_district_occupancy)==4,
      "multi-district maps count each occupied six-by-six district once");
 auto template_border_placement = k;
 template_border_placement.settlements[0].map = multi_district_map;
 template_border_placement.settlements[0].map.placements.push_back({"Fence", 0, 0, 1, 1});
 must_reject([&] { pkkm::validate(template_border_placement); });
 auto mismatched_template_geometry = k;
 mismatched_template_geometry.settlements[0].map = {8, 8, {{"Hall", 0, 0, 1, 1}}, {}, "workbook.multi_district"};
 must_reject([&] { pkkm::validate(mismatched_template_geometry); });
 auto unknown_empty_template = k;
 unknown_empty_template.settlements[0].map = {0, 0, {}, {}, "not.a.template"};
 must_reject([&] { pkkm::validate(unknown_empty_template); });
 auto template_roundtrip = k;
 template_roundtrip.settlements[0].map = multi_district_occupancy;
 const std::string template_map_path="pkkm_template_map_roundtrip_test.json";
 pkkm::save(template_roundtrip,template_map_path);
 const auto loaded_template_map=pkkm::load(template_map_path);
 must(loaded_template_map.settlements[0].map.template_id=="workbook.multi_district"
      && pkkm::map_occupied_district_count(loaded_template_map.settlements[0].map)==4,
      "workbook map template identity roundtrips before deriving district totals");
 std::remove(template_map_path.c_str());
 pkkm::Settlement map_sized_settlement;
 map_sized_settlement.name = "Mapped Town";
 map_sized_settlement.map = multi_district_occupancy;
 must(pkkm::aggregate_settlements({map_sized_settlement}).districts == 4,
      "occupied map districts raise settlement district totals automatically");
 must(r.rule_inputs.alignment=="CE" && r.rule_inputs.economy.events==1
      && r.rule_inputs.leadership.spymaster.bonus==4 && r.rule_inputs.kingdom_size==24,
      "roundtrip workbook-derived rule inputs");
 auto summary=pkkm::calculate_kingdom_summary(r.unrest,r.rule_inputs);
 must(summary.control_dc==51 && summary.population==8500 && summary.laws.consumption==6,
      "kingdom summary combines persisted rule inputs");
 must(summary.economy.total==15 && summary.loyalty.total==-7 && summary.stability.total==1,
      "kingdom summary calculates all three workbook statistics");
 must(summary.economy.events==1 && summary.economy.alignment==2 && summary.economy.improvements==2
      && summary.economy.leadership==6 && summary.economy.laws==3 && summary.economy.unrest_adjustment==-2
      && summary.economy.vacancy_adjustment==0 && summary.economy.other==3
      && summary.economy.events+summary.economy.alignment+summary.economy.improvements+summary.economy.leadership
         +summary.economy.laws+summary.economy.unrest_adjustment+summary.economy.vacancy_adjustment+summary.economy.other
         ==summary.economy.total,
      "kingdom summary exposes signed Economy modifier breakdown");
 must(summary.stability.unrest_adjustment==-2 && summary.stability.vacancy_adjustment==-4,
      "kingdom summary explains unrest and vacancy deductions as signed contributions");
 const auto settlement_totals=pkkm::aggregate_settlements({
     {"Oak",1200,2,3,-1,4,7}, {"Pine",800,1,2,3,-2,5}});
 must(settlement_totals.count==2 && settlement_totals.population==2000 && settlement_totals.districts==3
      && settlement_totals.economy==5 && settlement_totals.loyalty==2
      && settlement_totals.stability==2 && settlement_totals.defense==12,
      "settlement aggregation sums city-sheet totals and counts named settlements");
 must_reject([] { (void)pkkm::aggregate_settlements({{"Bad",0,-1}}); });
 auto map_15 = k;
 map_15.settlements[0].map = {15, 15, {{"Gate", 0, 10, 2, 1}}};
 pkkm::validate(map_15);
 auto overlapping_map = map_15;
 overlapping_map.settlements[0].map.placements.push_back({"Hall", 0, 11, 2, 1});
 must_reject([&] { pkkm::validate(overlapping_map); });
 auto out_of_bounds_map = map_15;
 out_of_bounds_map.settlements[0].map.placements[0] = {"Gate", 14, 14, 2, 1};
 must_reject([&] { pkkm::validate(out_of_bounds_map); });
 auto partial_map = map_15;
 partial_map.settlements[0].map.columns = 0;
 must_reject([&] { pkkm::validate(partial_map); });
 auto zero_footprint_map = map_15;
 zero_footprint_map.settlements[0].map.placements[0].width = 0;
 must_reject([&] { pkkm::validate(zero_footprint_map); });
 must_reject([] { (void)pkkm::aggregate_settlements({
     {"Oak",2147483647,0}, {"Pine",1,0}}); });
 const auto aggregated_summary=pkkm::calculate_kingdom_summary(0,r.rule_inputs,{
     {"Oak",1200,2,3,-1,4,7}, {"Pine",800,1,2,-2,1,5}});
 must(aggregated_summary.control_dc==47 && aggregated_summary.population==7500
      && aggregated_summary.economy.improvements==7 && aggregated_summary.loyalty.improvements==-3
      && aggregated_summary.stability.improvements==5,
      "settlement totals feed territory, population, and kingdom statistic summaries");
 const auto catalog=pkkm::load_building_catalog(argc>1 ? argv[1] : "assets/building_catalog.json");
 auto custom_building_kingdom = k;
 custom_building_kingdom.settlements[0].building_inventory.clear();
 custom_building_kingdom.settlements[0].building_inventory.push_back({
     "Custom Foundry", 2, "A forge built to the gamemaster's specification.", 4, true,
     {{"Economy", 2}, {"Consumption", -1}, {"Loyalty", 1},
      {"Stability", -2}, {"Defense", 3}}});
 const auto custom_building_totals = pkkm::calculate_settlement_building_totals(
     custom_building_kingdom.settlements[0], catalog);
 must(custom_building_totals.lots == 2 && custom_building_totals.economy == 4
      && custom_building_totals.consumption == -2 && custom_building_totals.loyalty == 2
      && custom_building_totals.stability == -4 && custom_building_totals.defense == 6,
      "custom settlement buildings contribute their automatic structured effects");
 custom_building_kingdom.settlements[0].apply_catalog_stat_effects = false;
 const auto custom_no_catalog_aggregate = pkkm::aggregate_settlements(
     custom_building_kingdom.settlements);
 must(custom_no_catalog_aggregate.economy == custom_building_kingdom.settlements[0].economy + 4
      && custom_no_catalog_aggregate.loyalty == custom_building_kingdom.settlements[0].loyalty + 2
      && custom_no_catalog_aggregate.stability == custom_building_kingdom.settlements[0].stability - 4
      && custom_no_catalog_aggregate.defense == custom_building_kingdom.settlements[0].defense + 6,
      "custom building effects contribute to settlement totals without a catalog");
 const auto custom_aggregate = pkkm::aggregate_settlements(custom_building_kingdom.settlements, catalog);
 must(custom_aggregate.economy == custom_building_kingdom.settlements[0].economy + 4
      && custom_aggregate.loyalty == custom_building_kingdom.settlements[0].loyalty + 2
      && custom_aggregate.stability == custom_building_kingdom.settlements[0].stability - 4,
      "custom building effects remain automatic when catalog effects are opt-in and disabled");
 must(custom_aggregate.defense == custom_building_kingdom.settlements[0].defense + 6,
      "custom Defense effects contribute to settlement totals while catalog effects are disabled");
 pkkm::GreenbeltMap misleading_labels;
 misleading_labels.hexes = {
     {0,0,"plains",true,1,"",{"Jasmine Garden"}},
     {1,0,"plains",true,1,"",{}}, {2,0,"plains",true,1,"",{}},
     {3,0,"plains",true,1,"",{}}, {4,0,"plains",true,1,"",{}},
     {5,0,"nonresource",true,1,"",{}}};
 misleading_labels.special_terrain = {{1,0,"Offroad","", ""},
     {2,0,"Riverfront","", ""}, {3,0,"Highwayman","", ""},
     {4,0,"Crossroads","", ""}};
 const auto misleading_label_summary = pkkm::calculate_kingdom_summary(
     0, k.rule_inputs, {}, nullptr, &misleading_labels);
 must(misleading_label_summary.economy_terrain == 0,
      "partial Mine, Resource, Road, River, and Highway labels do not trigger Greenbelt bonuses");
 const std::string custom_building_path="pkkm_test_custom_building.json";
 pkkm::save(custom_building_kingdom, custom_building_path);
 const auto custom_building_roundtrip = pkkm::load(custom_building_path);
 must(custom_building_roundtrip.settlements[0].building_inventory.back().custom
      && custom_building_roundtrip.settlements[0].building_inventory.back().bp_cost == 4
      && custom_building_roundtrip.settlements[0].building_inventory.back().stat_effects.size() == 5,
      "custom settlement building fields roundtrip through JSON persistence");
 std::remove(custom_building_path.c_str());
 int improvement_count=0;
 const pkkm::BuildingCatalogEntry* academy=nullptr;
 for (const auto& entry : catalog) {
     if (entry.kind==pkkm::CatalogRowKind::Improvement) {
         ++improvement_count;
         if (entry.name=="Academy") academy=&entry;
     }
 }
 must(improvement_count==70 && academy && academy->source_row==2 && academy->cost==52
      && academy->lots==2 && academy->economy==2 && academy->loyalty==2,
      "catalog import preserves the named-range rows and maps Academy source columns");
 const auto magic_entry = std::find_if(catalog.begin(), catalog.end(), [](const auto& entry) {
     return entry.kind==pkkm::CatalogRowKind::Improvement && !entry.magic_item.empty();
 });
 must(magic_entry!=catalog.end(), "catalog exposes at least one building-defined magic-item source");
 pkkm::Settlement magic_settlement{"Magic",0,0,0,0,0,0,{{magic_entry->name,2}}};
 const auto magic_preview=pkkm::preview_settlement_magic_items(magic_settlement,catalog);
 must(magic_preview.qualifying_buildings==1
      && magic_preview.minor_slots+magic_preview.medium_slots+magic_preview.major_slots>0
      && magic_preview.sources.size()==1,
      "magic-item preview derives slots from qualifying building inventory only");
 pkkm::Settlement tiered_magic{"Tiered Magic",0,0,0,0,0,0,{{"Black Market (2H)",2}}};
 const auto tiered_preview=pkkm::preview_settlement_magic_items(tiered_magic,catalog);
 must(tiered_preview.minor_slots==4 && tiered_preview.medium_slots==2
      && tiered_preview.major_slots==2,
      "magic-item preview parses and scales minor, medium, and major source tiers");
 const auto random_preview=pkkm::preview_settlement_random_magic_items(tiered_preview,42);
 must(random_preview.seed==42 && random_preview.source_profile=="d20pfsrd-all-captured"
      && random_preview.candidates.size()==8,
      "random magic-item preview creates one candidate per available slot");
 must(random_preview.candidates[0].tier==pkkm::RandomMagicItemTier::Minor
      && random_preview.candidates[4].tier==pkkm::RandomMagicItemTier::Medium
      && random_preview.candidates[6].tier==pkkm::RandomMagicItemTier::Major,
      "random magic-item preview preserves slot tiers and order");
 must(random_preview.candidates[0].category_roll>=1
      && random_preview.candidates[0].category_roll<=100
      && !random_preview.candidates[0].category.empty()
      && (random_preview.candidates[0].variant=="lesser"
          || random_preview.candidates[0].variant=="greater")
      && !random_preview.candidates[0].resolution_status.empty(),
      "random magic-item preview records auditable category rolls and resolution status");
 const auto repeated_random_preview=pkkm::preview_settlement_random_magic_items(tiered_preview,42);
 must(repeated_random_preview.candidates[0].category_roll==random_preview.candidates[0].category_roll
      && repeated_random_preview.candidates[0].category==random_preview.candidates[0].category
      && repeated_random_preview.candidates[0].variant==random_preview.candidates[0].variant,
      "random magic-item preview is reproducible for a supplied seed");
 pkkm::RandomMagicItemCatalogReference upkeep_catalog;
 upkeep_catalog.source_profile="d20pfsrd-all-captured";
 upkeep_catalog.record_count=1;
 upkeep_catalog.records.push_back({"rings", "minor", "lesser", "Lesser Minor Rings",
     1, 100, "Ring of counterspells", 4000, "https://www.d20pfsrd.com/magic-items/rings"});
 pkkm::Kingdom batch_city;
 batch_city.auto_generate_city_magic_items=true;
 auto batch_a=tiered_magic; batch_a.id="batch.a";
 auto batch_b=tiered_magic; batch_b.id="batch.b";
 batch_city.settlements={batch_a,batch_b};
 pkkm::GreenbeltHex batch_hex_a; batch_hex_a.claimed=true; batch_hex_a.claim_turn=1; batch_hex_a.settlement_id="batch.a";
 pkkm::GreenbeltHex batch_hex_b; batch_hex_b.q=1; batch_hex_b.claimed=true; batch_hex_b.claim_turn=1; batch_hex_b.settlement_id="batch.b";
 batch_city.greenbelt_map.hexes={batch_hex_a,batch_hex_b};
 pkkm::set_turn_checklist_step(batch_city,1,"upkeep.stability",true);
 pkkm::set_turn_checklist_step(batch_city,1,"upkeep.consumption",true);
 pkkm::Kingdom batch_initial=batch_city;
 {
  auto blocked=batch_initial; blocked.greenbelt_map.hexes[0].settlement_id.clear();
  auto direct=blocked; direct.turn=2;
  must_reject([&]{ pkkm::validate_city_stock_option_change(blocked,direct); });
  auto direct_disabled=blocked; direct_disabled.auto_generate_city_magic_items=false; direct_disabled.turn=2;
  must_reject([&]{ pkkm::validate_city_stock_option_change(blocked,direct_disabled); });
  auto off=blocked; off.auto_generate_city_magic_items=false;
  auto off_direct=off; off_direct.turn=2;
  pkkm::validate_city_stock_option_change(off,off_direct);
  auto enabling=off_direct; enabling.auto_generate_city_magic_items=true;
  must_reject([&]{ pkkm::validate_city_stock_option_change(off,enabling); });
  auto past_step=blocked; pkkm::set_turn_checklist_step(past_step,1,"upkeep.magic_items",true);
  auto rewound=past_step; pkkm::set_turn_checklist_step(rewound,1,"upkeep.consumption",false);
  must_reject([&]{ pkkm::validate_city_stock_option_change(past_step,rewound); });
  auto candidate=blocked; candidate.auto_generate_city_magic_items=false;
  must_reject([&]{ pkkm::validate_city_stock_option_change(blocked,candidate); });
  try { pkkm::validate_city_stock_option_change(blocked,candidate); must(false, "blocked disable must throw"); }
  catch (const std::invalid_argument& e) { must(std::string(e.what()).find("Cannot disable automatic city stock") != std::string::npos, "blocker error explains rejected disable"); }
  const std::string before="pkkm_disable_before.json", after="pkkm_disable_after.json";
  pkkm::save(blocked,before); auto trial=blocked;
  try { auto staged=trial; staged.auto_generate_city_magic_items=false; staged.treasury_bp += 1; pkkm::validate_city_stock_option_change(trial,staged); trial=std::move(staged); } catch (const std::invalid_argument&) {}
  pkkm::save(trial,after); must(contents(before)==contents(after), "failed candidate transition is atomic");
  std::remove(before.c_str()); std::remove(after.c_str());
  must(blocked.auto_generate_city_magic_items && !candidate.auto_generate_city_magic_items, "rejection leaves both states unchanged");
  auto early=blocked; pkkm::set_turn_checklist_step(early,1,"upkeep.consumption",false);
  auto early_candidate=early; early_candidate.auto_generate_city_magic_items=false;
  pkkm::validate_city_stock_option_change(early,early_candidate);
  auto inconsistent=early; pkkm::set_turn_checklist_step(inconsistent,1,"upkeep.magic_items",true);
  auto inconsistent_candidate=inconsistent; inconsistent_candidate.auto_generate_city_magic_items=false;
  must_reject([&]{ pkkm::validate_city_stock_option_change(inconsistent,inconsistent_candidate); });
  auto later=blocked; pkkm::set_turn_checklist_step(later,1,"upkeep.magic_items",true);
  auto later_candidate=later; later_candidate.auto_generate_city_magic_items=false;
  must_reject([&]{ pkkm::validate_city_stock_option_change(later,later_candidate); });
  auto resolved=batch_city; for (auto& city : resolved.settlements) city.magic_item_upkeep_turn=1;
  auto resolved_candidate=resolved; resolved_candidate.auto_generate_city_magic_items=false;
  pkkm::validate_city_stock_option_change(resolved,resolved_candidate);
  auto resolved_rewind=resolved; pkkm::set_turn_checklist_step(resolved_rewind,1,"upkeep.consumption",false);
  pkkm::validate_city_stock_option_change(resolved,resolved_rewind);
 }
 {
  auto q=pkkm::query_city_magic_item_upkeep(batch_initial);
  must(q.enabled && !q.skipped_for_no_hexes && q.cities.size()==2
       && q.cities[0].classification==pkkm::CityUpkeepClassification::Ready
       && q.cities[0].blocks_progress, "linked unprocessed cities require generation");
 }
 auto disabled=batch_initial; disabled.auto_generate_city_magic_items=false;
 const std::string disabled_before="pkkm_test_disabled_before.json", disabled_after="pkkm_test_disabled_after.json";
 pkkm::save(disabled,disabled_before);
 const auto disabled_result=pkkm::generate_kingdom_magic_items_upkeep(disabled,catalog,upkeep_catalog,42);
 pkkm::save(disabled,disabled_after);
 must(!disabled_result.enabled && disabled_result.cities.empty()
      && contents(disabled_before)==contents(disabled_after), "disabled batch is fully inert");
 std::remove(disabled_before.c_str()); std::remove(disabled_after.c_str());
 auto wrong_step=batch_initial;
 pkkm::set_turn_checklist_step(wrong_step,1,"upkeep.magic_items",true);
 must_reject([&]{ pkkm::generate_kingdom_magic_items_upkeep(wrong_step,catalog,upkeep_catalog,42); });
 auto failure=batch_initial;
 failure.settlements[1].building_inventory[0].name="unknown-building-for-batch";
 must_reject([&]{ pkkm::generate_kingdom_magic_items_upkeep(failure,catalog,upkeep_catalog,42); });
 must(failure.settlements[0].magic_item_upkeep_turn==0 && failure.settlements[0].random_magic_item_stock.empty(),
      "later city failure rolls back earlier city");
 // The malformed row passes batch preflight but fails validation only if selected
 // during the later city's generation. Find a deterministic distinguishing stream.
 {
     std::uint64_t seed=0;
     pkkm::SettlementRandomMagicItemCandidate selected;
     bool found=false;
     for (; seed<10000 && !found; ++seed) {
         const auto first=pkkm::preview_settlement_random_magic_items(tiered_preview,seed);
         const auto second=pkkm::preview_settlement_random_magic_items(tiered_preview,seed+1);
         for (const auto& c : second.candidates) {
             if (c.category!="Rings") continue;
             const bool first_matches=std::any_of(first.candidates.begin(),first.candidates.end(),
                 [&](const auto& a) { return a.category==c.category && a.tier==c.tier && a.variant==c.variant; });
             if (!first_matches) { selected=c; found=true; break; }
         }
     }
     must(found,"found distinct later-city generation stream");
     --seed;
     const std::string tier=selected.tier==pkkm::RandomMagicItemTier::Minor ? "minor"
         : selected.tier==pkkm::RandomMagicItemTier::Medium ? "medium" : "major";
     pkkm::RandomMagicItemCatalogReference late_catalog;
     late_catalog.source_profile="test-profile";
     late_catalog.records.push_back({"rings",tier,selected.variant,"test rings",1,100,"",0,"source"});
     late_catalog.record_count=1;
     auto staged=batch_initial;
     must(pkkm::generate_city_magic_items_upkeep(staged,"batch.a",catalog,late_catalog,seed,true,false)>0
          && staged.settlements[0].magic_item_upkeep_turn==1,
          "first city actually generates before later-city failure");
     must_reject([&]{ pkkm::generate_city_magic_items_upkeep(staged,"batch.b",catalog,late_catalog,seed+1,true,false); });
     auto rollback=batch_initial;
     const std::string before_path="pkkm_test_batch_before.json";
     const std::string after_path="pkkm_test_batch_after.json";
     pkkm::save(rollback,before_path);
     must_reject([&]{ pkkm::generate_kingdom_magic_items_upkeep(rollback,catalog,late_catalog,seed); });
     pkkm::save(rollback,after_path);
     must(nlohmann::json::parse(contents(before_path))==nlohmann::json::parse(contents(after_path)),
          "generation-stage failure rolls back the entire kingdom");
     std::remove(before_path.c_str());
     std::remove(after_path.c_str());
 }
 auto batch_result=pkkm::generate_kingdom_magic_items_upkeep(batch_city,catalog,upkeep_catalog,42);
 must(batch_result.cities.size()==2 && batch_result.cities[0].status==pkkm::CityUpkeepStatus::Processed
      && batch_result.cities[1].status==pkkm::CityUpkeepStatus::Processed, "batch processes both cities");
 must(batch_city.settlements[0].random_magic_item_stock[0].audit->seed
      !=batch_city.settlements[1].random_magic_item_stock[0].audit->seed, "batch city seeds differ");
 auto retry=pkkm::generate_kingdom_magic_items_upkeep(batch_city,catalog,upkeep_catalog,99);
 must(retry.cities[0].status==pkkm::CityUpkeepStatus::AlreadyProcessed
      && retry.cities[1].status==pkkm::CityUpkeepStatus::AlreadyProcessed, "batch retry skips processed cities");
 const std::string batch_path="pkkm_test_batch_upkeep.json";
 pkkm::save(batch_city,batch_path);
 auto batch_saved=pkkm::load(batch_path);
 auto saved_retry=pkkm::generate_kingdom_magic_items_upkeep(batch_saved,catalog,upkeep_catalog,99);
 must(saved_retry.cities[0].status==pkkm::CityUpkeepStatus::AlreadyProcessed
      && batch_saved.settlements[0].random_magic_item_stock[0].audit->seed
      ==batch_city.settlements[0].random_magic_item_stock[0].audit->seed, "batch reload retains markers and audit");
 std::remove(batch_path.c_str());
 auto legacy_batch=batch_city;
 legacy_batch.settlements[0].magic_item_upkeep_turn=0;
 legacy_batch.settlements[0].random_magic_item_stock.resize(1);
 auto legacy_result=pkkm::generate_kingdom_magic_items_upkeep(legacy_batch,catalog,upkeep_catalog,42);
 {
  auto candidate=legacy_batch; candidate.auto_generate_city_magic_items=false;
  must_reject([&]{ pkkm::validate_city_stock_option_change(legacy_batch,candidate); });
  auto unclaimed=legacy_batch; for (auto& hex : unclaimed.greenbelt_map.hexes) { hex.claimed=false; hex.claim_turn=0; }
  candidate=unclaimed; candidate.auto_generate_city_magic_items=false;
  pkkm::validate_city_stock_option_change(unclaimed,candidate);
 }
 must(legacy_result.cities[0].status==pkkm::CityUpkeepStatus::LegacyAmbiguous
      && legacy_batch.settlements[0].random_magic_item_stock.size()==1, "legacy ambiguity skips entire city");
 {
  auto recurrent=batch_initial;
  recurrent.greenbelt_map.hexes[0].settlement_id.clear();
  recurrent.settlements[0].magic_item_upkeep_acknowledgements.push_back({"batch.a",1,"unlinked","old review"});
  recurrent.greenbelt_map.hexes[0].settlement_id="batch.a";
  recurrent.greenbelt_map.hexes[0].settlement_id.clear();
  must(pkkm::query_city_magic_item_upkeep(recurrent).cities[0].blocks_progress,
       "old unlinked review cannot cover an untracked recurrence");
 }
 {
  auto current=batch_initial;
  current.greenbelt_map.hexes[0].settlement_id.clear();
  current.settlements[1].magic_item_upkeep_turn=1;
  must_reject([&]{ pkkm::advance_turn(current); });
  pkkm::advance_turn(current, {{"batch.a",1,"unlinked","reviewed"}});
  must(current.turn==2 && current.settlements[0].magic_item_upkeep_acknowledgements.size()==1,
       "explicit current review advances atomically");
  const std::string review_path="pkkm_test_atomic_review.json";
  pkkm::save(current,review_path);
  const auto json=nlohmann::json::parse(contents(review_path));
  must(json.at("settlements").at(0).at("magic_item_upkeep_acknowledgements").at(0).at("reason")=="reviewed",
       "explicit review is stored in JSON");
  auto loaded=pkkm::load(review_path);
  std::remove(review_path.c_str());
  must(loaded.settlements[0].magic_item_upkeep_acknowledgements[0].status=="unlinked", "review survives JSON reload");
  loaded.turn=1;
  loaded.greenbelt_map.hexes[0].settlement_id="batch.a";
  loaded.greenbelt_map.hexes[0].settlement_id.clear();
  must_reject([&]{ pkkm::advance_turn(loaded); });
  must(loaded.turn==1, "same-turn recurrence is not authorized by history");
  pkkm::advance_turn(loaded, {{"batch.a",1,"unlinked","reviewed again"}});
  must(loaded.turn==2 && loaded.settlements[0].magic_item_upkeep_acknowledgements.size()==2,
       "a new explicit action can review a same-turn recurrence");
  auto failed=batch_initial;
  failed.greenbelt_map.hexes[0].settlement_id.clear();
  failed.greenbelt_map.hexes[1].settlement_id.clear();
  const std::string before="pkkm_test_review_before.json", after="pkkm_test_review_after.json";
  pkkm::save(failed,before);
  must_reject([&]{ pkkm::advance_turn(failed, {{"batch.a",1,"unlinked","reviewed"}}); });
  pkkm::save(failed,after);
  must(contents(before)==contents(after), "partial acknowledgement failure rolls back everything");
  std::remove(before.c_str()); std::remove(after.c_str());
  must_reject([&]{ pkkm::advance_turn(failed, {{"batch.a",1,"unlinked"," "},{"batch.b",1,"unlinked","reviewed"}}); });
  pkkm::TurnResolutionRequest request; request.stability_success=true;
  must_reject([&]{ pkkm::apply_turn_resolution(failed,request); });
  pkkm::apply_turn_resolution(failed,request, {{"batch.a",1,"unlinked","reviewed"},{"batch.b",1,"unlinked","reviewed"}});
  must(failed.turn==2 && failed.settlements[0].magic_item_upkeep_acknowledgements.size()==1,
       "turn resolution consumes current reviews atomically");
 }
 auto no_hex=batch_initial; no_hex.greenbelt_map.hexes.clear();
 {
  pkkm::TurnResolutionRequest request; request.stability_success=true;
  const std::string before="pkkm_atomic_matrix_before.json", after="pkkm_atomic_matrix_after.json";
  const auto snapshot=[&](const pkkm::Kingdom& k, const std::string& path) { pkkm::save(k,path); return contents(path); };
  const auto invoke=[&](pkkm::Kingdom& k, bool resolution, const std::vector<pkkm::CityUpkeepAcknowledgement>& a) {
   if (resolution) pkkm::apply_turn_resolution(k,request,a); else pkkm::advance_turn(k,a);
  };
  for (bool resolution : {false,true}) {
   auto blocked=batch_initial; blocked.greenbelt_map.hexes[0].settlement_id.clear();
   blocked.settlements[1].magic_item_upkeep_turn=1;
   const std::vector<pkkm::CityUpkeepAcknowledgement> valid={{"batch.a",1,"unlinked","reviewed"}};
   const std::vector<std::vector<pkkm::CityUpkeepAcknowledgement>> invalid={
    {{"batch.b",1,"unlinked","reviewed"}}, {{"batch.a",1,"legacy_ambiguous","reviewed"}},
    {{"batch.a",2,"unlinked","reviewed"}},
    {{"batch.a",1,"unlinked","reviewed"},{"batch.a",1,"unlinked","again"}},
    {{"batch.a",1,"unlinked","reviewed"},{"batch.b",1,"unlinked","extra"}},
    {{"batch.a",1,"unlinked","   "}}, {}};
   for (const auto& a : invalid) {
    auto trial=blocked; const auto original=snapshot(trial,before);
    must_reject([&]{ invoke(trial,resolution,a); });
    must(snapshot(trial,after)==original,"invalid review leaves full kingdom unchanged");
   }
   auto legacy=legacy_batch; legacy.settlements[1].magic_item_upkeep_turn=1;
   must(pkkm::query_city_magic_item_upkeep(legacy).cities[0].classification==pkkm::CityUpkeepClassification::LegacyAmbiguous,
        "current legacy stock is explicitly ambiguous");
   invoke(legacy,resolution,{{"batch.a",1,"legacy_ambiguous","reviewed now"}});
   must(legacy.turn==2 && legacy.settlements[0].magic_item_upkeep_acknowledgements.back().reason=="reviewed now",
        "current legacy ambiguity accepts explicit atomic review");
   for (bool disabled_path : {false,true}) {
    auto skipped=batch_initial;
    if (disabled_path) skipped.auto_generate_city_magic_items=false;
    else for (auto& hex : skipped.greenbelt_map.hexes) { hex.claimed=false; hex.claim_turn=0; }
    const auto original=snapshot(skipped,before);
    must_reject([&]{ invoke(skipped,resolution,valid); });
    must(snapshot(skipped,after)==original,"extra review in skipped path is rejected atomically");
    auto expected=skipped;
    if (resolution && disabled_path) pkkm::apply_turn_resolution(expected,request);
    else ++expected.turn;
    invoke(skipped,resolution,{});
    must(snapshot(skipped,after)==snapshot(expected,before),"skip path advances without city mutation");
   }
  }
  std::remove(before.c_str()); std::remove(after.c_str());
 }
 const std::string no_hex_before="pkkm_test_no_hex_before.json", no_hex_after="pkkm_test_no_hex_after.json";
 pkkm::save(no_hex,no_hex_before);
 auto no_hex_result=pkkm::generate_kingdom_magic_items_upkeep(no_hex,catalog,upkeep_catalog,42);
 pkkm::save(no_hex,no_hex_after);
 must(no_hex_result.enabled && no_hex_result.cities.empty()
      && contents(no_hex_before)==contents(no_hex_after), "no claimed hex skips batch without any state mutation");
 std::remove(no_hex_before.c_str()); std::remove(no_hex_after.c_str());
 {
  auto unclaimed=batch_initial;
  for (auto& hex : unclaimed.greenbelt_map.hexes) { hex.claimed=false; hex.claim_turn=0; }
  pkkm::save(unclaimed,no_hex_before);
  const auto result=pkkm::generate_kingdom_magic_items_upkeep(unclaimed,catalog,upkeep_catalog,42);
  pkkm::save(unclaimed,no_hex_after);
  must(result.enabled && result.cities.empty() && contents(no_hex_before)==contents(no_hex_after),
       "unclaimed hex records do not prevent skipped batch");
  std::remove(no_hex_before.c_str()); std::remove(no_hex_after.c_str());
 }
 const std::string ack_path="pkkm_test_city_upkeep_ack.json", ack_after="pkkm_test_city_upkeep_ack_after.json";
 auto no_hex_query=pkkm::query_city_magic_item_upkeep(no_hex);
 must(no_hex_query.skipped_for_no_hexes && no_hex_query.cities.empty(), "no hex skips upkeep");
 pkkm::save(no_hex,ack_path);
 must_reject([&]{ pkkm::acknowledge_city_magic_item_upkeep(no_hex,"batch.a",1,pkkm::CityUpkeepStatus::Unlinked,"reviewed"); });
 pkkm::save(no_hex,ack_after);
 must(contents(ack_path)==contents(ack_after), "rejected acknowledgement is atomic");
 auto old=batch_initial; old.greenbelt_map.hexes[0].settlement_id.clear();
 old.settlements[0].magic_item_upkeep_acknowledgements.push_back({"batch.a",1,"unlinked","old review"});
 pkkm::save(old,ack_path);
 auto ack_migrated=pkkm::load(ack_path);
 must(ack_migrated.settlements[0].magic_item_upkeep_acknowledgements[0].reason=="old review" && !pkkm::city_magic_item_upkeep_acknowledged(ack_migrated,"batch.a",1,pkkm::CityUpkeepStatus::Unlinked) && pkkm::query_city_magic_item_upkeep(ack_migrated).cities[0].blocks_progress, "legacy review persists but is not trusted");
 std::remove(ack_path.c_str()); std::remove(ack_after.c_str());
 legacy_batch.settlements[0].magic_item_upkeep_acknowledgements.push_back({"batch.a",1,"legacy_ambiguous","old review"});
 auto recurrence=legacy_batch;
 auto stock=recurrence.settlements[0].random_magic_item_stock;
 recurrence.settlements[0].random_magic_item_stock.clear();
 must(pkkm::query_city_magic_item_upkeep(recurrence).cities[0].classification==pkkm::CityUpkeepClassification::Ready, "ambiguity resolved");
 recurrence.settlements[0].random_magic_item_stock=stock;
 must(pkkm::query_city_magic_item_upkeep(recurrence).cities[0].blocks_progress, "old review cannot cover recurrent ambiguity");
 must_reject([&]{ pkkm::acknowledge_city_magic_item_upkeep(legacy_batch,"batch.a",1,pkkm::CityUpkeepStatus::LegacyAmbiguous,"reviewed"); });
 {
  using C=pkkm::CityUpkeepClassification;
  auto mixed=legacy_batch;
  mixed.greenbelt_map.hexes[1].settlement_id.clear();
  auto third=batch_initial.settlements[0]; third.id="batch.c";
  mixed.settlements.push_back(third);
  auto hex=batch_hex_a; hex.q=2; hex.settlement_id="batch.c";
  mixed.greenbelt_map.hexes.push_back(hex);
  mixed.settlements[2].magic_item_upkeep_turn=1;
  const std::string before="pkkm_test_query_before.json", after="pkkm_test_query_after.json";
  pkkm::save(mixed,before);
  const auto q=pkkm::query_city_magic_item_upkeep(mixed);
  pkkm::save(mixed,after);
  must(contents(before)==contents(after), "query does not mutate kingdom");
  std::remove(before.c_str()); std::remove(after.c_str());
  must(q.cities.size()==3 && q.cities[0].classification==C::LegacyAmbiguous
       && !q.cities[0].acknowledged && q.cities[0].blocks_progress
       && q.cities[1].classification==C::Unlinked && q.cities[1].blocks_progress
       && q.cities[2].classification==C::AlreadyProcessed && !q.cities[2].blocks_progress,
       "mixed cities classify acknowledged legacy, unlinked and generated marker");
  auto& ack=mixed.settlements[0].magic_item_upkeep_acknowledgements[0];
  ack.status="unlinked";
  must(pkkm::query_city_magic_item_upkeep(mixed).cities[0].blocks_progress, "wrong status acknowledgement does not satisfy legacy");
  ack.status="legacy_ambiguous"; ack.turn=2;
  must(pkkm::query_city_magic_item_upkeep(mixed).cities[0].blocks_progress, "wrong turn acknowledgement does not satisfy legacy");
  mixed.settlements[1].magic_item_upkeep_acknowledgements.push_back({"batch.b",1,"unlinked","reviewed"});
  must(pkkm::query_city_magic_item_upkeep(mixed).cities[1].blocks_progress, "untracked acknowledgement cannot satisfy blocker");
  mixed.settlements[1].magic_item_upkeep_acknowledgements[0].status="legacy_ambiguous";
  must(pkkm::query_city_magic_item_upkeep(mixed).cities[1].blocks_progress, "wrong status acknowledgement does not satisfy unlinked");
  mixed.settlements[1].magic_item_upkeep_acknowledgements[0].status="unlinked";
  mixed.settlements[1].magic_item_upkeep_acknowledgements[0].turn=2;
  must(pkkm::query_city_magic_item_upkeep(mixed).cities[1].blocks_progress, "wrong turn acknowledgement does not satisfy unlinked");
  mixed.settlements[0].id.clear();
  mixed.settlements[1].id="duplicate"; mixed.settlements[2].id="duplicate";
  const auto invalid=pkkm::query_city_magic_item_upkeep(mixed);
  must(invalid.cities.size()==3 && invalid.cities[0].settlement_index==0
       && invalid.cities[0].classification==C::BlankId && invalid.cities[0].blocks_progress
       && invalid.cities[1].classification==C::DuplicateId && invalid.cities[1].blocks_progress
       && invalid.cities[2].classification==C::DuplicateId && invalid.cities[2].blocks_progress,
       "blank and every duplicate identity remain actionable blockers");
  for (auto& h : mixed.greenbelt_map.hexes) h.claimed=false;
  const auto skipped=pkkm::query_city_magic_item_upkeep(mixed);
  must(skipped.skipped_for_no_hexes && skipped.cities.empty(), "no claimed hex skips upkeep");
  mixed.auto_generate_city_magic_items=false;
  must(!pkkm::query_city_magic_item_upkeep(mixed).enabled, "disabled query is inert");
 }
 auto pending=batch_initial;
 pending.settlements[0].random_magic_item_stock.push_back(batch_city.settlements[0].random_magic_item_stock[0]);
 pending.settlements[0].random_magic_item_stock[0].generated_turn=1;
 pending.settlements[0].random_magic_item_stock[0].last_changed_turn=1;
 auto pending_result=pkkm::generate_kingdom_magic_items_upkeep(pending,catalog,upkeep_catalog,42);
 must(pending_result.cities[0].status==pkkm::CityUpkeepStatus::LegacyAmbiguous
      && pending.settlements[0].random_magic_item_stock[0].state==batch_city.settlements[0].random_magic_item_stock[0].state,
      "pending current-turn stock preserved");
 pkkm::Kingdom city_generation;
 city_generation.settlements.push_back(tiered_magic);
 city_generation.settlements[0].id="city.one";
 pkkm::set_turn_checklist_step(city_generation,1,"upkeep.stability",true);
 pkkm::set_turn_checklist_step(city_generation,1,"upkeep.consumption",true);
 must_reject([&]{ pkkm::generate_city_magic_items_upkeep(city_generation,"city.one",catalog,upkeep_catalog,42,true,false); });
 city_generation.auto_generate_city_magic_items=true;
 must_reject([&]{ pkkm::generate_city_magic_items_upkeep(city_generation,"city.one",catalog,upkeep_catalog,42,true,false); });
 must(pkkm::generate_city_magic_items_upkeep(city_generation,"city.one",catalog,upkeep_catalog,42,true,true)==8,
      "explicit no-hex override generates city slots");
 must(city_generation.settlements[0].magic_item_upkeep_turn==1, "city turn marker recorded");
 for (std::size_t i=0; i<random_preview.candidates.size(); ++i) {
     const auto& stock=city_generation.settlements[0].random_magic_item_stock[i];
     const auto& c=random_preview.candidates[i];
     must(stock.audit && stock.audit->seed==42 && stock.audit->category_roll==c.category_roll
         && stock.audit->category==c.category && stock.audit->variant==c.variant
         && stock.audit->item_roll>=1 && stock.audit->item_roll<=100
         && stock.audit->source_profile==upkeep_catalog.source_profile
         && !stock.audit->algorithm.empty(), "generated stock records actual audit facts");
 }
 city_generation.settlements[0].random_magic_item_stock[0].state="empty";
 must(pkkm::generate_city_magic_items_upkeep(city_generation,"city.one",catalog,upkeep_catalog,99,true,true)==0
      && city_generation.settlements[0].random_magic_item_stock[0].state=="empty", "same-turn retry never refills");
 const std::string city_generation_path="pkkm_test_city_generation.json";
 pkkm::save(city_generation,city_generation_path);
 auto city_generation_loaded=pkkm::load(city_generation_path);
 for (std::size_t i=0; i<city_generation.settlements[0].random_magic_item_stock.size(); ++i) {
     const auto& a=*city_generation.settlements[0].random_magic_item_stock[i].audit;
     const auto& loaded=city_generation_loaded.settlements[0].random_magic_item_stock[i].audit;
     must(loaded && loaded->seed==a.seed && loaded->category_roll==a.category_roll
         && loaded->category==a.category && loaded->variant==a.variant
         && loaded->item_roll==a.item_roll && loaded->source_profile==a.source_profile
         && loaded->algorithm==a.algorithm, "audit survives JSON roundtrip");
 }
 must(city_generation_loaded.settlements[0].magic_item_upkeep_turn==1 && city_generation_loaded.auto_generate_city_magic_items,
      "city marker and opt-in survive reload");
 must(pkkm::generate_city_magic_items_upkeep(city_generation_loaded,"city.one",catalog,upkeep_catalog,3,true,true)==0,
      "reload retry never refills");
 auto audit_json=nlohmann::json::parse(contents(city_generation_path));
 must(audit_json.at("schema_version") == 11, "current saves use schema 11 to protect nested audit data from older writers");
 // A schema-10 document must migrate without changing any other serialized data.
 auto legacy_schema10 = audit_json;
 legacy_schema10["schema_version"] = 10;
 put(city_generation_path, legacy_schema10.dump());
 const auto schema10_loaded = pkkm::load(city_generation_path);
 auto migrated_schema10 = nlohmann::json::parse(pkkm::serialize_kingdom(schema10_loaded));
 must(migrated_schema10 == audit_json, "schema 10 migration preserves the complete serialized document");
 put(city_generation_path, audit_json.dump());
 auto& stored=audit_json["settlements"][0]["random_magic_item_stock"];
 must(stored[0]["audit"].contains("seed") && !stored[0]["audit"].contains("nested_rolls"),
     "saved audit contains seed and does not invent nested rolls");
 auto nested_document = audit_json;
 auto& nested_city = nested_document["settlements"][0];
 const nlohmann::json nested = {{"spell_level", 1}, {"roll", 4}, {"outcome", "Bouncing spell"},
     {"capture", {{"profile", "d20pfsrd-magic-item-tables-v1"}, {"verification_status", "capture-unverified"},
         {"source_code", "PRG:UE"}, {"source_url", "https://www.d20pfsrd.com/magic-items/rods/"}}}};
 nested_city["random_magic_item_stock"][0]["audit"]["metamagic_rod"] = nested;
 nested_city["random_magic_item_history"].push_back(nested_city["random_magic_item_stock"][0]);
 put(city_generation_path, nested_document.dump());
 const auto nested_loaded = pkkm::load(city_generation_path);
 must(nlohmann::json::parse(pkkm::serialize_kingdom(nested_loaded)) == nested_document,
     "nested metamagic audit survives full stock and history roundtrip");
 auto invalid_nested = nested_document;
 invalid_nested["schema_version"] = 10;
 put(city_generation_path, invalid_nested.dump());
 must_reject([&]{ (void)pkkm::load(city_generation_path); });
 for (int invalid_roll : {0, 101}) {
     invalid_nested = nested_document;
     invalid_nested["settlements"][0]["random_magic_item_stock"][0]["audit"]["metamagic_rod"]["roll"] = invalid_roll;
     put(city_generation_path, invalid_nested.dump());
     must_reject([&]{ (void)pkkm::load(city_generation_path); });
 }
 invalid_nested = nested_document;
 invalid_nested["settlements"][0]["random_magic_item_stock"][0]["audit"]["metamagic_rod"].erase("capture");
 put(city_generation_path, invalid_nested.dump());
 must_reject([&]{ (void)pkkm::load(city_generation_path); });
 auto bad_audit=audit_json;
 bad_audit["settlements"][0]["random_magic_item_stock"][0]["audit"]["item_roll"]=101;
 put(city_generation_path,bad_audit.dump());
 must_reject([&]{ (void)pkkm::load(city_generation_path); });
 bad_audit=audit_json;
 bad_audit["settlements"][0]["random_magic_item_stock"][0]["audit"]["seed"]=-1;
 put(city_generation_path,bad_audit.dump());
 must_reject([&]{ (void)pkkm::load(city_generation_path); });
 for (auto& entry : stored) entry.erase("audit");
 put(city_generation_path,audit_json.dump());
 auto old_stock=pkkm::load(city_generation_path);
 must(!old_stock.settlements[0].random_magic_item_stock[0].audit,
     "legacy stock retains unavailable audit data as absent");
 pkkm::save(old_stock,city_generation_path);
 must(!nlohmann::json::parse(contents(city_generation_path))["settlements"][0]["random_magic_item_stock"][0].contains("audit"),
     "legacy audit remains absent after saving");
 std::remove(city_generation_path.c_str());
 auto second_city=tiered_magic; second_city.id="city.two";
 city_generation.settlements.push_back(second_city);
 auto bad_catalog=upkeep_catalog; bad_catalog.record_count=2;
 must_reject([&]{ pkkm::generate_city_magic_items_upkeep(city_generation,"city.two",catalog,bad_catalog,1,false,true); });
 must(city_generation.settlements[1].random_magic_item_stock.empty()
      && city_generation.settlements[1].magic_item_upkeep_turn==0, "failed generation is atomic");
 must(pkkm::generate_city_magic_items_upkeep(city_generation,"city.two",catalog,upkeep_catalog,1,false,true)==8
      && city_generation.settlements[0].random_magic_item_stock[0].state=="empty", "cities generate independently");
 auto duplicate_city=city_generation;
 duplicate_city.settlements[1].random_magic_item_stock.push_back(duplicate_city.settlements[1].random_magic_item_stock[0]);
 must_reject([&]{ pkkm::validate(duplicate_city); });
 auto legacy_city=city_generation;
 legacy_city.settlements[1].magic_item_upkeep_turn=0;
 legacy_city.settlements[1].random_magic_item_stock[0].state="empty";
 legacy_city.settlements[1].random_magic_item_stock[0].last_changed_turn=1;
 pkkm::generate_city_magic_items_upkeep(legacy_city,"city.two",catalog,upkeep_catalog,5,false,true);
 must(legacy_city.settlements[1].random_magic_item_stock[0].state=="empty", "legacy stock emptied this turn is not refilled");
 auto legacy_partial=city_generation;
 legacy_partial.settlements[1].magic_item_upkeep_turn=0;
 legacy_partial.settlements[1].random_magic_item_stock.resize(1);
 must(pkkm::generate_city_magic_items_upkeep(legacy_partial,"city.two",catalog,upkeep_catalog,5,false,true)==0
      && legacy_partial.settlements[1].random_magic_item_stock.size()==1,
      "legacy current-turn stock blocks whole-city regeneration");
 pkkm::SettlementMagicItemPreview rng_slot; rng_slot.minor_slots=1;
 bool different_roll=false;
 for (std::uint64_t rng_seed=0; rng_seed<1000; ++rng_seed) {
     const auto c=pkkm::preview_settlement_random_magic_items(rng_slot,rng_seed).candidates[0];
     if (c.category!="Rings") continue;
     pkkm::RandomMagicItemCatalogReference rng_catalog; rng_catalog.source_profile="test-profile";
     for (int roll=1; roll<=100; ++roll)
         rng_catalog.records.push_back({"rings","minor",c.variant,"rings",roll,roll,std::to_string(roll),0,"source"});
     rng_catalog.record_count=100;
     pkkm::Settlement a,b;
     pkkm::apply_random_magic_item_upkeep(a,rng_slot,rng_catalog,rng_seed,1);
     pkkm::apply_random_magic_item_upkeep(b,rng_slot,rng_catalog,rng_seed,1);
     must(a.random_magic_item_stock[0].item_name==b.random_magic_item_stock[0].item_name, "item roll reproducible");
     must(a.random_magic_item_stock[0].audit &&
         a.random_magic_item_stock[0].audit->item_roll==std::stoi(a.random_magic_item_stock[0].item_name),
         "audit item roll matches selected catalog row");
     if (std::stoi(a.random_magic_item_stock[0].item_name)!=c.category_roll) different_roll=true;
 }
 must(different_roll,"item rolls are not the category roll reused");
 {
     std::uint64_t seed=0;
     auto candidate=pkkm::preview_settlement_random_magic_items(rng_slot,seed).candidates[0];
     while (candidate.category!="Rings") candidate=pkkm::preview_settlement_random_magic_items(rng_slot,++seed).candidates[0];
     pkkm::RandomMagicItemCatalogReference table; table.source_profile="test-profile";
     for (int i=1;i<=100;++i) table.records.push_back({"rings","minor",candidate.variant,"rings",i,i,std::to_string(i),0,"source"});
     table.record_count=100;
     pkkm::Settlement valid;
     pkkm::apply_random_magic_item_upkeep(valid,rng_slot,table,seed,1);
     const int selected=valid.random_magic_item_stock[0].audit->item_roll;
     const int other=selected==1 ? 100 : 1;
     auto check_manual=[&](pkkm::RandomMagicItemCatalogReference broken, const char* message) {
         broken.record_count=static_cast<int>(broken.records.size());
         pkkm::Settlement city;
         pkkm::apply_random_magic_item_upkeep(city,rng_slot,broken,seed,1);
         must(city.random_magic_item_stock[0].state=="manual_resolution",message);
     };
     auto gap=table; gap.records.erase(gap.records.begin()+other-1);
     check_manual(gap,"gap away from selected roll stays manual");
     auto overlap=table; overlap.records.push_back(overlap.records[other-1]);
     check_manual(overlap,"overlap away from selected roll stays manual");
     auto invalid=table; invalid.records.push_back({"rings","minor",candidate.variant,"rings",101,102,"invalid",0,"source"});
     check_manual(invalid,"out-of-range row stays manual");
     invalid.records.back().low=50; invalid.records.back().high=49;
     check_manual(invalid,"reversed row stays manual");
     must(valid.random_magic_item_stock[0].state=="generated", "complete boundary-inclusive table resolves");
 }
 auto missing_profile=upkeep_catalog; missing_profile.source_profile.clear();
 pkkm::Settlement profile_city;
 must_reject([&]{ pkkm::apply_random_magic_item_upkeep(profile_city,rng_slot,missing_profile,1,1); });
 must(profile_city.random_magic_item_stock.empty(), "missing source profile fails atomically");
 auto unsafe_catalog=upkeep_catalog;
 std::uint64_t unsafe_seed=0;
 pkkm::SettlementMagicItemPreview one_slot; one_slot.minor_slots=1;
 auto unsafe_candidate=pkkm::preview_settlement_random_magic_items(one_slot,unsafe_seed).candidates[0];
 while (unsafe_candidate.category!="Armor and shields" && unsafe_candidate.category!="Weapons" && unsafe_candidate.category!="Wondrous items")
     unsafe_candidate=pkkm::preview_settlement_random_magic_items(one_slot,++unsafe_seed).candidates[0];
 const std::string unsafe_slug = unsafe_candidate.category=="Armor and shields" ? "magic-armor" :
     unsafe_candidate.category=="Weapons" ? "magic-weapons" : "wondrous-items";
 unsafe_catalog.records={{unsafe_slug,"minor",unsafe_candidate.variant,"one table",1,100,"unresolved category",0,"source"}};
 pkkm::Settlement unsafe_city;
 pkkm::apply_random_magic_item_upkeep(unsafe_city,one_slot,unsafe_catalog,unsafe_seed,1);
 must(unsafe_city.random_magic_item_stock[0].state=="manual_resolution", "multi-stage categories stay manual even with a single table");
 const auto pending_audit=*unsafe_city.random_magic_item_stock[0].audit;
 must(pkkm::apply_random_magic_item_upkeep(unsafe_city,one_slot,unsafe_catalog,999,2)==0
     && unsafe_city.random_magic_item_stock[0].state=="manual_resolution"
     && unsafe_city.random_magic_item_stock[0].audit->seed==pending_audit.seed
     && unsafe_city.random_magic_item_stock[0].audit->item_roll==pending_audit.item_roll,
     "pending manual resolution retains its original audit");
 {
     auto pending_manual = batch_initial;
     pending_manual.settlements[0].random_magic_item_stock = unsafe_city.random_magic_item_stock;
     auto check_reject = [&](auto invalid, const std::string& city, const std::string& tier, int slot,
                             const std::string& name, int price, const std::string& source) {
         const auto before=invalid.settlements[0].random_magic_item_stock.size();
         const auto state=invalid.settlements[0].random_magic_item_stock[0].state;
         const auto history=invalid.settlements[0].random_magic_item_history.size();
         must_reject([&]{ pkkm::resolve_manual_magic_item_stock(invalid,city,tier,slot,name,price,source); });
         must(invalid.settlements[0].random_magic_item_stock.size()==before
             && invalid.settlements[0].random_magic_item_stock[0].state==state
             && invalid.settlements[0].random_magic_item_history.size()==history,
             "rejected manual resolution is atomic");
     };
     check_reject(pending_manual,"batch.a","minor",1," ",0,"source");
     check_reject(pending_manual,"batch.a","minor",1,"item",-1,"source");
     check_reject(pending_manual,"batch.a","minor",1,"item",0," \t");
     check_reject(pending_manual,"batch.a","minor",2,"item",0,"source");
     check_reject(pending_manual,"missing","minor",1,"item",0,"source");
     auto duplicate=pending_manual;
     duplicate.settlements[0].random_magic_item_stock.push_back(duplicate.settlements[0].random_magic_item_stock[0]);
     check_reject(duplicate,"batch.a","minor",1,"item",0,"source");
     auto generated=pending_manual; generated.settlements[0].random_magic_item_stock[0].state="generated";
     generated.settlements[0].random_magic_item_stock[0].item_name="existing";
     check_reject(generated,"batch.a","minor",1,"item",0,"source");
     auto empty=pending_manual; empty.settlements[0].random_magic_item_stock[0].state="empty";
     check_reject(empty,"batch.a","minor",1,"item",0,"source");
     auto invalid_candidate=pending_manual; invalid_candidate.turn=2;
     invalid_candidate.settlements[0].random_magic_item_stock[0].removal_turn=1;
     check_reject(invalid_candidate,"batch.a","minor",1,"item",0,"source");
     auto unknown = pending_manual;
     pkkm::resolve_manual_magic_item_stock(unknown, "batch.a", "minor", 1, "Unknown price", std::nullopt, "GM note");
     const auto unknown_availability=pkkm::preview_random_magic_item_availability(unknown.settlements[0],1000,42);
     must(unknown_availability.size()==1 && unknown_availability[0].status=="price_unknown"
         && !unknown_availability[0].availability_known, "unknown price remains unresolved");
     auto manual = pending_manual;
     pkkm::resolve_manual_magic_item_stock(manual, "batch.a", "minor", 1,
         "  Exact item  ", 0, "GM source");
     const auto& resolved = manual.settlements[0].random_magic_item_stock[0];
     for (bool history : {false, true}) {
         for (const auto& pair : std::vector<std::pair<std::string, std::string>>{
                  {"manual", ""}, {"manual", " \t"}, {"", "GM source"}, {"automatic", "GM source"}}) {
             auto invalid = manual;
             auto& city = invalid.settlements[0];
             if (history) city.random_magic_item_history = {resolved};
             auto& entry = history ? city.random_magic_item_history[0] : city.random_magic_item_stock[0];
             entry.resolution_kind = pair.first;
             entry.resolution_provenance = pair.second;
             must_reject([&]{ pkkm::validate(invalid); });
         }
     }
     pkkm::Kingdom legacy_aggregate{10, "Aggregate", 1, 0, 0, pkkm::RuleProfile::Pdf, false, pkkm::KingdomRuleInputs{}};
     must(!legacy_aggregate.auto_generate_city_magic_items, "legacy positional aggregate keeps default generation option");
     auto legacy_resolution = manual;
     legacy_resolution.settlements[0].random_magic_item_stock[0].resolution_kind.clear();
     legacy_resolution.settlements[0].random_magic_item_stock[0].resolution_provenance.clear();
     pkkm::validate(legacy_resolution);
     must(resolved.state=="generated" && resolved.item_name=="  Exact item  " && resolved.price_gp==0
         && resolved.source_table==unsafe_candidate.category && resolved.resolution_kind=="manual" && resolved.resolution_provenance=="GM source" && resolved.audit->seed==pending_audit.seed
         && manual.settlements[0].random_magic_item_history.size()==1
         && manual.settlements[0].random_magic_item_history[0].source_table==unsafe_candidate.category,
         "manual resolution preserves exact facts and original generation audit");
     const std::string path="pkkm_test_manual_resolution.json";
     pkkm::save(manual,path);
     const auto before_repeat=contents(path);
     must_reject([&]{ pkkm::resolve_manual_magic_item_stock(manual,"batch.a","minor",1,"different",12,"other"); });
     pkkm::save(manual,path);
     must(contents(path)==before_repeat, "repeat resolution leaves entire kingdom unchanged");
     auto loaded=pkkm::load(path);
     must(loaded.settlements[0].random_magic_item_stock[0].price_gp==0
         && loaded.settlements[0].random_magic_item_stock[0].item_name=="  Exact item  "
         && loaded.settlements[0].random_magic_item_history[0].audit->item_roll==pending_audit.item_roll,
         "manual resolution and original history roundtrip");
     pkkm::save(unknown,path);
     auto unknown_json=nlohmann::json::parse(contents(path));
     must(unknown_json["settlements"][0]["random_magic_item_stock"][0]["price_gp"].is_null(), "unknown price serializes null");
     auto unknown_loaded=pkkm::load(path);
     must(!unknown_loaded.settlements[0].random_magic_item_stock[0].price_known
         && unknown_loaded.settlements[0].random_magic_item_stock[0].resolution_provenance=="GM note", "unknown and provenance roundtrip");
     auto null_history = unknown_json;
     null_history["settlements"][0]["random_magic_item_history"] = nlohmann::json::array({null_history["settlements"][0]["random_magic_item_stock"][0]});
     put(path, null_history.dump());
     const auto null_loaded = pkkm::load(path);
     must(!null_loaded.settlements[0].random_magic_item_stock[0].price_known
         && !null_loaded.settlements[0].random_magic_item_history[0].price_known,
         "explicit null active and history prices remain unknown");
     auto legacy_price = unknown_json;
     auto& legacy_city = legacy_price["settlements"][0];
     legacy_city["random_magic_item_history"] = nlohmann::json::array({legacy_city["random_magic_item_stock"][0]});
     legacy_city["random_magic_item_stock"][0].erase("price_gp");
     legacy_city["random_magic_item_history"][0].erase("price_gp");
     put(path, legacy_price.dump());
     auto migrated_price = pkkm::load(path);
     must(migrated_price.settlements[0].random_magic_item_stock[0].price_known && migrated_price.settlements[0].random_magic_item_stock[0].price_gp == 0
         && migrated_price.settlements[0].random_magic_item_history[0].price_known && migrated_price.settlements[0].random_magic_item_history[0].price_gp == 0,
         "omitted legacy active and history prices migrate as known zero");
     pkkm::save(migrated_price, path);
     auto migrated_json = nlohmann::json::parse(contents(path));
     must(migrated_json["settlements"][0]["random_magic_item_stock"][0]["price_gp"] == 0
         && migrated_json["settlements"][0]["random_magic_item_history"][0]["price_gp"] == 0,
         "migrated prices persist as explicit zero");
     for (const auto& source : {manual, unknown}) {
         auto removed = source;
         removed.turn = 2;
         const auto original = removed.settlements[0].random_magic_item_stock[0];
         pkkm::remove_random_magic_item_stock(removed.settlements[0], "minor", 1, 2);
         const auto check_removed = [&](const pkkm::Kingdom& value) {
             const auto& city = value.settlements[0];
             const auto& slot = city.random_magic_item_stock[0];
             const auto& history = city.random_magic_item_history;
             must(slot.state == "empty" && slot.item_name.empty() && slot.price_gp == 0
                 && slot.price_known && slot.resolution_kind.empty() && slot.resolution_provenance.empty(),
                 "removed manual stock clears empty-slot price and resolution metadata");
             must(history.size() == 2 && history[0].state == "manual_resolution"
                 && history[1].item_name == original.item_name && history[1].price_gp == original.price_gp
                 && history[1].price_known == original.price_known && history[1].resolution_kind == original.resolution_kind
                 && history[1].resolution_provenance == original.resolution_provenance
                 && history[1].source_table == original.source_table && history[1].source_url == original.source_url
                 && history[1].removal_turn == 2 && history[1].audit && original.audit
                 && history[1].audit->seed == original.audit->seed
                 && history[1].audit->item_roll == original.audit->item_roll,
                 "removal preserves manual resolution and generation evidence in history");
         };
         check_removed(removed);
         pkkm::save(removed, path);
         check_removed(pkkm::load(path));
     }
     manual.settlements[0].random_magic_item_stock[0].state="sold";
     manual.turn=2;
     pkkm::apply_random_magic_item_upkeep(manual.settlements[0],one_slot,unsafe_catalog,unsafe_seed,2);
     must(manual.settlements[0].random_magic_item_history.size()==2
         && manual.settlements[0].random_magic_item_history[1].state=="sold", "resolved sold stock archived after pending snapshot");
     std::remove(path.c_str());
 }
 {
     pkkm::Settlement legacy; legacy.name="Legacy history";
     legacy.random_magic_item_history.push_back({"minor",1,"generated","Earlier",100,"Old table","old source",0,0});
     legacy.random_magic_item_stock.push_back({"minor",1,"sold","Later",200,"Other table","other source",0,0});
     pkkm::apply_random_magic_item_upkeep(legacy,one_slot,upkeep_catalog,42,2);
     must(legacy.random_magic_item_history.size()==2 && legacy.random_magic_item_history[1].item_name=="Later"
         && !legacy.random_magic_item_history[1].audit, "distinct unknown-turn legacy stock is archived without invented audit");
     pkkm::Kingdom legacy_kingdom; legacy_kingdom.turn=2; legacy_kingdom.settlements.push_back(legacy);
     const std::string path="pkkm_test_legacy_history.json";
     pkkm::save(legacy_kingdom,path);
     const auto restored=pkkm::load(path);
     must(restored.settlements[0].random_magic_item_history.size()==2
         && restored.settlements[0].random_magic_item_history[1].item_name=="Later"
         && !restored.settlements[0].random_magic_item_history[1].audit, "legacy history roundtrips without fabricated audit");
     std::remove(path.c_str());
     pkkm::Settlement audit_only; audit_only.name="Audit only";
     auto entry=city_generation.settlements[0].random_magic_item_stock[0];
     entry.state="empty"; entry.item_name.clear(); entry.source_table.clear(); entry.source_url.clear();
     entry.generated_turn=0; entry.last_changed_turn=0;
     audit_only.random_magic_item_stock.push_back(entry);
     pkkm::apply_random_magic_item_upkeep(audit_only,one_slot,upkeep_catalog,42,2);
     must(audit_only.random_magic_item_history.size()==1 && audit_only.random_magic_item_history[0].audit,
         "unknown-turn audit-only stock without history remains archived");
 }
 pkkm::Settlement upkeep_settlement=tiered_magic;
 const int populated_slots=pkkm::apply_random_magic_item_upkeep(
     upkeep_settlement, tiered_preview, upkeep_catalog, 42, 7);
 must(populated_slots==8 && upkeep_settlement.random_magic_item_stock.size()==8,
      "random magic-item upkeep populates each empty settlement slot");
 const int repeated_population=pkkm::apply_random_magic_item_upkeep(
     upkeep_settlement, tiered_preview, upkeep_catalog, 42, 8);
 must(repeated_population==0,
      "random magic-item upkeep preserves generated and manual-resolution stock");
 auto generated_stock=std::find_if(upkeep_settlement.random_magic_item_stock.begin(),
     upkeep_settlement.random_magic_item_stock.end(), [](const auto& stock) {
         return stock.state=="generated";
     });
 {
     pkkm::Settlement history_fixture; history_fixture.name="History";
     std::uint64_t history_seed=0;
     auto history_candidate=pkkm::preview_settlement_random_magic_items(one_slot,history_seed).candidates[0];
     while (history_candidate.category!="Rings")
         history_candidate=pkkm::preview_settlement_random_magic_items(one_slot,++history_seed).candidates[0];
     auto history_catalog=upkeep_catalog;
     history_catalog.records[0].variant=history_candidate.variant;
     pkkm::apply_random_magic_item_upkeep(history_fixture,one_slot,history_catalog,history_seed,7);
     pkkm::Kingdom history_kingdom; history_kingdom.turn=9;
     history_kingdom.settlements.push_back(history_fixture);
     auto& history_city=history_kingdom.settlements[0];
     const auto original=history_city.random_magic_item_stock[0];
     for (int field=0; field<3; ++field) {
         auto future=history_kingdom;
         auto& stock=future.settlements[0].random_magic_item_stock[0];
         if (field==0) { stock.generated_turn=10; stock.last_changed_turn=10; }
         if (field==1) stock.last_changed_turn=10;
         if (field==2) stock.removal_turn=10;
         must_reject([&]{ pkkm::validate(future); });
         future.settlements[0].random_magic_item_history.push_back(stock);
         future.settlements[0].random_magic_item_stock.clear();
         must_reject([&]{ pkkm::validate(future); });
     }
     must_reject([&]{ pkkm::remove_random_magic_item_stock(history_city, original.tier, original.slot_index, 6); });
     pkkm::remove_random_magic_item_stock(history_city, original.tier, original.slot_index, 9);
     const std::string history_path="pkkm_test_stock_history.json";
     pkkm::save(history_kingdom,history_path);
     auto history_json=nlohmann::json::parse(contents(history_path));
     for (const auto* collection : {"random_magic_item_stock", "random_magic_item_history"}) {
         for (const auto* field : {"generated_turn", "last_changed_turn", "removal_turn"}) {
             auto future=history_json;
             auto& item=future["settlements"][0][collection][0];
             item[field]=10;
             if (std::string(field)=="generated_turn") item["last_changed_turn"]=10;
             if (std::string(field)!="removal_turn" && std::string(collection)=="random_magic_item_history") item["removal_turn"]=10;
             put(history_path,future.dump());
             must_reject([&]{ (void)pkkm::load(history_path); });
         }
     }
     must(history_json["settlements"][0].contains("random_magic_item_history") &&
          history_json["settlements"][0]["random_magic_item_history"].size()==1 &&
          history_json["settlements"][0]["random_magic_item_history"][0]["item_name"]==original.item_name &&
          history_json["settlements"][0]["random_magic_item_history"][0]["last_changed_turn"]==original.last_changed_turn &&
          history_json["settlements"][0]["random_magic_item_history"][0]["removal_turn"]==9 &&
          history_json["settlements"][0]["random_magic_item_history"][0]["audit"]["seed"]==original.audit->seed,
          "removed stock retains complete historical item");
     auto bad_history=history_json;
     bad_history["settlements"][0]["random_magic_item_history"][0]["audit"]["category"]="Weapons";
     put(history_path,bad_history.dump());
     must_reject([&]{ (void)pkkm::load(history_path); });
     bad_history=history_json;
     bad_history["settlements"][0]["random_magic_item_history"][0]["last_changed_turn"]=6;
     put(history_path,bad_history.dump());
     must_reject([&]{ (void)pkkm::load(history_path); });
     put(history_path,history_json.dump());
     auto history_reload=pkkm::load(history_path); history_reload.turn=10;
     must(pkkm::apply_random_magic_item_upkeep(history_reload.settlements[0],one_slot,upkeep_catalog,55,10)==1
          && history_reload.settlements[0].random_magic_item_stock[0].generated_turn==10,
          "removed slot refills on a later turn");
     pkkm::save(history_reload,history_path);
     auto refilled_json=nlohmann::json::parse(contents(history_path));
     must(refilled_json["settlements"][0]["random_magic_item_history"]==history_json["settlements"][0]["random_magic_item_history"],
          "refill retains removed item and audit across reload");
     std::remove(history_path.c_str());
 }
 if (generated_stock!=upkeep_settlement.random_magic_item_stock.end()) {
     pkkm::remove_random_magic_item_stock(upkeep_settlement,
         generated_stock->tier, generated_stock->slot_index, 9);
     must(generated_stock->state=="empty" && generated_stock->item_name.empty(),
          "random magic-item purchase or sale removes generated stock until next upkeep");
 }
 pkkm::Settlement availability_settlement;
 availability_settlement.name="Availability";
 availability_settlement.random_magic_item_stock.push_back({"minor",1,"generated",
     "Affordable Ring",4000,"Table","source",1,1});
 availability_settlement.random_magic_item_stock.push_back({"medium",1,"generated",
     "Expensive Ring",5000,"Table","source",1,1});
 const auto availability=pkkm::preview_random_magic_item_availability(
     availability_settlement,4000,42);
 must(availability.size()==2 && availability[1].available
      && availability[1].status=="above_base_value_always_available"
      && availability[0].roll>=1 && availability[0].roll<=100,
      "random magic-item availability applies the 75 percent base-value rule as a pure preview");
 pkkm::SettlementMagicItemPreview negative_random_slots;
 negative_random_slots.minor_slots=-1;
 must_reject([&] { (void)pkkm::preview_settlement_random_magic_items(negative_random_slots,42); });
 pkkm::Settlement unknown_magic{"Unknown Magic",0,0,0,0,0,0,{{"Not A Building",1}}};
 must_reject([&] { (void)pkkm::preview_settlement_magic_items(unknown_magic,catalog); });
 pkkm::Settlement negative_magic{"Negative Magic",0,0,0,0,0,0,{{magic_entry->name,-1}}};
 must_reject([&] { (void)pkkm::preview_settlement_magic_items(negative_magic,catalog); });
 pkkm::Settlement discount_sources{"Discount Sources",0,0,0,0,0,0,{{"Black Market (2H)",1}}};
 const auto discount_preview=pkkm::preview_settlement_building_discounts(
      discount_sources,"Brothel",catalog,true);
 must(discount_preview.stacking_enabled && discount_preview.source_buildings.size()==1
      && discount_preview.source_buildings.front()=="Black Market (2H)",
      "discount preview reports built source buildings and explicit stacking mode");
 pkkm::Settlement stacked_sources{"Stacked Sources",0,0,0,0,0,0,{{"Academy",1},{"Bardic College",1}}};
 const auto stacked_preview=pkkm::preview_settlement_building_discounts(
     stacked_sources,"Library",catalog,true);
 const auto single_preview=pkkm::preview_settlement_building_discounts(
     stacked_sources,"Library",catalog,false);
 must(stacked_preview.source_buildings.size()==2 && !single_preview.stacking_enabled
      && single_preview.source_buildings.size()==1,
      "discount preview distinguishes stacked and non-stacked built sources");
 must_reject([&] { (void)pkkm::preview_settlement_building_discounts(
     discount_sources,"",catalog,true); });
 pkkm::Settlement zero_sources{"Zero Sources",0,0,0,0,0,0,{{"Academy",0}}};
 const auto zero_discount_preview=pkkm::preview_settlement_building_discounts(
     zero_sources,"Library",catalog,true);
 const auto zero_magic_preview=pkkm::preview_settlement_magic_items(zero_sources,catalog);
 must(zero_discount_preview.source_buildings.empty() && zero_magic_preview.qualifying_buildings==0
      && zero_magic_preview.minor_slots==0 && zero_magic_preview.medium_slots==0
      && zero_magic_preview.major_slots==0,
      "zero-count inventory entries do not represent built sources or magic slots");
 const auto building_totals=pkkm::calculate_settlement_building_totals(
     {"Effects",0,0,0,0,0,0,{{"Academy",2},{"Barracks",1}}},catalog);
 must(building_totals.lots==5 && building_totals.economy==4 && building_totals.loyalty==4
      && building_totals.stability==0 && building_totals.defense==2 && building_totals.unrest==-1
      && building_totals.corruption==academy->corruption*2
      && building_totals.crime==academy->crime*2
      && building_totals.law==academy->law*2
      && building_totals.lore==academy->lore*2
      && building_totals.society==academy->society*2
      && building_totals.productivity==academy->productivity*2
      && building_totals.fame==academy->fame*2,
      "building inventory totals preserve catalog stat bonuses as a separate preview");
 pkkm::Settlement preview_only{"Preview",0,0,3,-1,4,0,{{"Academy",2}}};
 const auto preview_totals=pkkm::aggregate_settlements({preview_only},catalog);
 must(preview_totals.economy==3 && preview_totals.loyalty==-1 && preview_totals.stability==4,
      "catalog stat bonuses remain unapplied by default");
 pkkm::Settlement opted_in{"Opted In",0,0,3,-1,4,0,{{"Academy",2}}};
 opted_in.apply_catalog_stat_effects=true;
 const auto applied_totals=pkkm::aggregate_settlements({opted_in},catalog);
 must(applied_totals.economy==7 && applied_totals.loyalty==3 && applied_totals.stability==4
      && opted_in.economy==3 && opted_in.loyalty==-1 && opted_in.stability==4,
      "opted-in catalog bonuses affect totals without changing stored legacy values");
 must_reject([&] { (void)pkkm::aggregate_settlements({opted_in}); });
 pkkm::Settlement catalog_defense_preview{"Catalog Defense",0,0,0,0,0,9,{{"Barracks",1}}};
 catalog_defense_preview.apply_catalog_stat_effects = true;
 const auto catalog_defense_breakdown = pkkm::calculate_settlement_building_totals(
     catalog_defense_preview, catalog);
 const auto catalog_defense_aggregate = pkkm::aggregate_settlements(
     {catalog_defense_preview}, catalog);
 must(catalog_defense_breakdown.defense == 2 && catalog_defense_aggregate.defense == 9,
      "catalog Defense remains a preview and does not replace stored settlement Defense");
 const auto derived_size=pkkm::calculate_settlement_size(
     {"New Town",0,0,0,0,0,0,{{"Academy",2}}},catalog);
 must(derived_size.lots==4 && derived_size.districts==1 && derived_size.population==1000,
      "settlement size derives lots, minimum districts, and population from building inventory");
 pkkm::Building custom_building;
 custom_building.name="Custom Foundry";
 custom_building.count=2;
 custom_building.bp_cost=4;
 custom_building.custom=true;
 custom_building.stat_effects={{"Economy",2},{"Consumption",-1}};
 pkkm::Settlement custom_settlement{"Custom Town",0,0,3,-1,4,0,{custom_building}};
 const auto custom_size=pkkm::calculate_settlement_size(custom_settlement,catalog);
 const auto custom_market=pkkm::calculate_settlement_market_reference(custom_settlement,catalog);
 const auto custom_magic=pkkm::preview_settlement_magic_items(custom_settlement,catalog);
 must(custom_size.lots==2 && custom_market.base_value==0 && custom_market.buy_limit==1000
      && custom_market.sell_limit==5000 && custom_magic.minor_slots==0
      && custom_magic.medium_slots==0 && custom_magic.major_slots==0,
      "custom settlement buildings remain valid in size, market, and magic-item previews without catalog rows");
 const auto custom_totals=pkkm::aggregate_settlements({custom_settlement},catalog);
 must(custom_totals.economy==7 && custom_totals.loyalty==-1 && custom_totals.stability==4,
      "custom settlement building stat effects contribute to derived settlement totals");
 const auto mapped_size=pkkm::calculate_settlement_size(map_sized_settlement,catalog);
 must(mapped_size.lots==0 && mapped_size.districts==4
       && pkkm::aggregate_settlements({map_sized_settlement},catalog).districts==4,
      "occupied map districts also raise catalog-aware settlement totals automatically");
 pkkm::KingdomRuleInputs size_rules;
 size_rules.kingdom_size=1;
 const auto building_summary=pkkm::calculate_kingdom_summary(0,size_rules,
     {{"New Town",0,0,0,0,0,0,{{"Academy",2}}}},&catalog);
 must(building_summary.settlement_totals.lots==4 && building_summary.settlement_totals.districts==1
      && building_summary.settlement_totals.population==1000 && building_summary.population==1000,
      "catalog-derived settlement size feeds kingdom totals and population");
 const auto market_reference=pkkm::calculate_settlement_market_reference(
     {"Market Town",0,0,0,0,0,0,{{"Academy",2}}},catalog);
 must(pkkm::calculate_settlement_catalog_cost(
     {"Market Town",0,0,0,0,0,0,{{"Academy",2}}},catalog)==academy->cost*2,
     "settlement catalog cost reference aggregates source costs without mutation");
 auto invalid_cost_catalog=catalog;
 for (auto& entry : invalid_cost_catalog) {
     if (entry.name=="Academy") entry.cost=-1;
 }
 must_reject([&] { (void)pkkm::calculate_settlement_catalog_cost(
     {"Invalid Cost",0,0,0,0,0,0,{{"Academy",1}}},invalid_cost_catalog); });
 auto overflowing_cost_catalog=catalog;
 for (auto& entry : overflowing_cost_catalog) {
     if (entry.name=="Academy") entry.cost=std::numeric_limits<int>::max();
 }
 must_reject([&] { (void)pkkm::calculate_settlement_catalog_cost(
     {"Overflow Cost",0,0,0,0,0,0,{{"Academy",2}}},overflowing_cost_catalog); });
 must(market_reference.base_value==academy->base_value*2
     && market_reference.buy_limit==market_reference.base_value+1000
     && market_reference.sell_limit==market_reference.base_value+5000
     && market_reference.spellcasting_level==4,
     "settlement market reference follows workbook population tiers and catalog base value");

 std::vector<pkkm::BuildingCatalogEntry> construction_catalog;
 pkkm::BuildingCatalogEntry academy_building; academy_building.source_row=1; academy_building.kind=pkkm::CatalogRowKind::Improvement;
 academy_building.name="Academy"; academy_building.cost=5; academy_building.lots=1; academy_building.economy=1; academy_building.discounts="Library, Shrine";
 construction_catalog.push_back(academy_building);
 pkkm::BuildingCatalogEntry library_building; library_building.source_row=2; library_building.kind=pkkm::CatalogRowKind::Improvement;
 library_building.name="Library"; library_building.cost=7; library_building.lots=1; library_building.loyalty=2;
 construction_catalog.push_back(library_building);
 pkkm::BuildingCatalogEntry shrine_building; shrine_building.source_row=3; shrine_building.kind=pkkm::CatalogRowKind::Improvement;
 shrine_building.name="Shrine"; shrine_building.cost=4; shrine_building.lots=1; shrine_building.stability=1; shrine_building.upgrade_to="Temple";
 construction_catalog.push_back(shrine_building);
 pkkm::BuildingCatalogEntry temple_building; temple_building.source_row=4; temple_building.kind=pkkm::CatalogRowKind::Improvement;
 temple_building.name="Temple"; temple_building.cost=10; temple_building.lots=2; temple_building.stability=3; temple_building.upgrade_from="Shrine";
 construction_catalog.push_back(temple_building);

  pkkm::Kingdom multi_target_discount;
  multi_target_discount.turn=1;
  multi_target_discount.treasury_bp=20;
  multi_target_discount.rule_inputs.kingdom_size=26;
  multi_target_discount.settlements.push_back({"Discount Town",0,1,0,0,0,0,{{"Academy",1}},false,{2,8,{{"Academy",0,0,1,1}}},"settlement.discount"});
  const auto multi_target_result=pkkm::apply_construction(multi_target_discount,
      {"settlement.discount", {{"Library",1,"",1,0,1,1},{"Shrine",1,"",1,1,1,1}}, false, false}, construction_catalog);
  must(multi_target_result.successful && multi_target_result.discounted_buildings==1
       && multi_target_result.discounted_cost==7,
       "one discount source cannot be reused across target types in one transaction");

  pkkm::Kingdom construction_kingdom;
  construction_kingdom.name="Construction";
  construction_kingdom.turn=2;
  construction_kingdom.treasury_bp=100;
  construction_kingdom.rule_inputs.kingdom_size=26;
  construction_kingdom.settlements.push_back({"Buildtown",0,1,0,0,0,0,{{"Academy",1}},true,{2,8,{{"Academy",0,0,1,1}}},"settlement.buildtown"});
  const pkkm::ConstructionRequest library_request{
      "settlement.buildtown", {{"Library",1,"",0,1,1,1},{"Library",1,"",0,2,1,1}}, false, false};

  const auto library_result=pkkm::apply_construction(construction_kingdom,library_request,construction_catalog);

  must(library_result.finalized && library_result.successful && library_result.full_cost==14
       && library_result.discounted_cost==10 && library_result.discounted_buildings==1
       && construction_kingdom.treasury_bp==90
       && construction_kingdom.settlements[0].building_inventory.size()==2
       && construction_kingdom.settlements[0].building_inventory[1].name=="Library"
       && construction_kingdom.settlements[0].building_inventory[1].count==2
       && construction_kingdom.construction_transactions.size()==1,
       "construction finalization totals multiple buildings, applies one discount, deducts BP, and records history");
  const auto construction_summary=pkkm::calculate_kingdom_summary(
      construction_kingdom.unrest, construction_kingdom.rule_inputs,
      construction_kingdom.settlements, &construction_catalog);

  must(construction_summary.settlement_totals.loyalty==4,
       "construction stat effects flow into kingdom totals");
  const auto prior_limit=pkkm::apply_construction(construction_kingdom,
      {"settlement.buildtown", {{"Library",1,"",1,0,1,1},{"Library",1,"",1,1,1,1},
          {"Library",1,"",1,2,1,1},{"Library",1,"",1,3,1,1}}, false, false}, construction_catalog);
  must(!prior_limit.finalized && !prior_limit.successful && !prior_limit.failures.empty()
       && construction_kingdom.construction_transactions.size()==2,
       "construction limit includes successful construction transactions already recorded this turn");
  const auto failed_limit=pkkm::apply_construction(construction_kingdom,
      {"settlement.buildtown", {{"Library",1,"",1,0,1,1},{"Library",1,"",1,1,1,1},
          {"Library",1,"",1,2,1,1},{"Library",1,"",1,3,1,1},
          {"Library",1,"",1,4,1,1},{"Library",1,"",1,5,1,1}}, false, false, {"GM terrain: clear"}}, construction_catalog);

  must(!failed_limit.finalized && !failed_limit.successful && !failed_limit.failures.empty()
       && construction_kingdom.treasury_bp==90 && construction_kingdom.construction_transactions.size()==3
       && !construction_kingdom.construction_transactions.back().successful
       && !construction_kingdom.construction_transactions.back().failures.empty()
       && construction_kingdom.construction_transactions.back().terrain_facts.size()==1,
       "construction limit failure is recorded without mutating state");
  const auto forced_limit=pkkm::apply_construction(construction_kingdom,
      {"settlement.buildtown", {{"Library",1,"",1,0,1,1},{"Library",1,"",1,1,1,1},
          {"Library",1,"",1,2,1,1},{"Library",1,"",1,3,1,1},
          {"Library",1,"",1,4,1,1},{"Library",1,"",1,5,1,1}}, true, true}, construction_catalog);


  must(forced_limit.finalized && forced_limit.successful && construction_kingdom.treasury_bp==48,
       "construction overrides can finalize a failed limit check after totaling BP");
  must_reject([&] {
      pkkm::apply_construction(construction_kingdom,
          {"settlement.buildtown", {{"Library",2,"",1,0,1,1}}, true, true}, construction_catalog);
  });
  must_reject([&] {
      pkkm::apply_construction(construction_kingdom,
          {"settlement.buildtown", {{"Library",1,"",std::numeric_limits<int>::max(),0,1,1}}, true, true}, construction_catalog);
  });
  must_reject([&] {
      pkkm::apply_construction(construction_kingdom,
          {"settlement.buildtown", {{"Library",1,"",0,1,1,1}}, true, true}, construction_catalog);
  });
  const auto shrine_result=pkkm::apply_construction(construction_kingdom,
      {"settlement.buildtown", {{"Shrine",1,"",1,6,1,1}}, true, true}, construction_catalog);

  must(shrine_result.successful,
       "construction accepts a new building line before upgrade testing");
  auto incomplete_upgrade_catalog=construction_catalog;
  incomplete_upgrade_catalog[3].upgrade_from.clear();
  must_reject([&] {
      pkkm::apply_construction(construction_kingdom,
          {"settlement.buildtown", {{"Temple",1,"Shrine",1,6,2,1}}, true, true}, incomplete_upgrade_catalog);
  });
  auto missing_source_placement=construction_kingdom;
  missing_source_placement.settlements[0].map.placements.erase(
      std::remove_if(missing_source_placement.settlements[0].map.placements.begin(),
          missing_source_placement.settlements[0].map.placements.end(), [](const auto& placement) {
              return placement.building_name=="Shrine";
          }), missing_source_placement.settlements[0].map.placements.end());
  must_reject([&] {
      pkkm::apply_construction(missing_source_placement,
          {"settlement.buildtown", {{"Temple",1,"Shrine",1,6,2,1}}, true, true}, construction_catalog);
  });
  const auto temple_result=pkkm::apply_construction(construction_kingdom,
      {"settlement.buildtown", {{"Temple",1,"Shrine",1,6,2,1}}, true, true}, construction_catalog);

  must(temple_result.successful && temple_result.discounted_cost==6,
       "upgrade charges the BP cost difference and accepts the larger supplied footprint");
  const auto shrine_count=std::find_if(construction_kingdom.settlements[0].building_inventory.begin(),
      construction_kingdom.settlements[0].building_inventory.end(), [](const auto& building) {
          return building.name=="Shrine";
      });
  const auto temple_count=std::find_if(construction_kingdom.settlements[0].building_inventory.begin(),
      construction_kingdom.settlements[0].building_inventory.end(), [](const auto& building) {
          return building.name=="Temple";
      });
  must(shrine_count!=construction_kingdom.settlements[0].building_inventory.end()
       && shrine_count->count==0
       && temple_count!=construction_kingdom.settlements[0].building_inventory.end()
       && temple_count->count==1,
       "upgrade removes the old building modifier and adds the new building");
  must_reject([&] { pkkm::reverse_construction(construction_kingdom, 0, construction_catalog, false); });
  pkkm::reverse_construction(construction_kingdom, construction_kingdom.construction_transactions.size()-1,
      construction_catalog, true);
  must(construction_kingdom.treasury_bp==44 && construction_kingdom.construction_transactions.back().reversal,
       "construction reversal requires explicit invocation and preserves audit history");
  const auto restored_source=std::find_if(construction_kingdom.settlements[0].map.placements.begin(),
      construction_kingdom.settlements[0].map.placements.end(), [](const auto& placement) {
          return placement.building_name=="Shrine";
      });
  must(restored_source!=construction_kingdom.settlements[0].map.placements.end()
       && restored_source->width==1 && restored_source->height==1
       && construction_kingdom.construction_transactions[5].lines[0].source_width==1,
       "construction reversal restores the original upgrade footprint");
  must_reject([&] { pkkm::reverse_construction(construction_kingdom, 0, construction_catalog, true); });
  pkkm::Kingdom replacement_after_reversal;
  replacement_after_reversal.turn=1;
  replacement_after_reversal.treasury_bp=20;
  replacement_after_reversal.rule_inputs.kingdom_size=1;
  replacement_after_reversal.settlements.push_back({"Replacement",0,1,0,0,0,0,{},false,{2,2,{}},"settlement.replacement"});
  const auto first_replacement=pkkm::apply_construction(replacement_after_reversal,
      {"settlement.replacement", {{"Academy",1,"",0,0,1,1}}, false, false}, construction_catalog);
  must(first_replacement.successful, "replacement-limit fixture accepts its first construction");
  pkkm::reverse_construction(replacement_after_reversal, 0, construction_catalog, true);
  const auto second_replacement=pkkm::apply_construction(replacement_after_reversal,
      {"settlement.replacement", {{"Academy",1,"",1,0,1,1}}, false, false}, construction_catalog);
  must(second_replacement.successful, "reversed construction no longer consumes the current-turn building limit");
  pkkm::Kingdom independent_overrides;
  independent_overrides.turn=1;
  independent_overrides.treasury_bp=20;
  independent_overrides.rule_inputs.kingdom_size=1;
  independent_overrides.settlements.push_back({"Override Test",0,1,0,0,0,0,{},false,{2,2,{}},"settlement.override"});
  const auto initial_override_test=pkkm::apply_construction(independent_overrides,
      {"settlement.override", {{"Academy",1,"",0,0,1,1}}, false, false}, construction_catalog);
  must(initial_override_test.successful, "independent override fixture accepts its initial construction");
  const auto failed_limit_override=pkkm::apply_construction(independent_overrides,
      {"settlement.override", {{"Library",1,"",1,0,1,1}}, false, true}, construction_catalog);
  must(!failed_limit_override.successful && !failed_limit_override.finalized,
       "failed-check override cannot bypass the separate building-limit override");
  const auto construction_path=std::filesystem::temp_directory_path()/"pkkm-construction-transaction.json";
  pkkm::save(construction_kingdom, construction_path.string());
  const auto malformed_construction_path=std::filesystem::temp_directory_path()/"pkkm-malformed-construction.json";
  auto malformed_construction=contents(construction_path.string());
  const auto reverses_marker=malformed_construction.find("\"reverses_index\": -1");
  must(reverses_marker!=std::string::npos, "construction reversal index is serialized");
  malformed_construction.replace(reverses_marker, std::string("\"reverses_index\": -1").size(), "\"reverses_index\": 0");
  put(malformed_construction_path.string(), malformed_construction);
  must_reject([&] { pkkm::load(malformed_construction_path.string()); });
  std::filesystem::remove(malformed_construction_path);
  const auto reloaded_construction=pkkm::load(construction_path.string());
  must(reloaded_construction.construction_transactions.size()==construction_kingdom.construction_transactions.size()
       && reloaded_construction.construction_transactions.back().reversal
       && reloaded_construction.construction_transactions.back().reverses_index==5
       && reloaded_construction.construction_transactions[0].discount_sources.size()==1
       && reloaded_construction.construction_transactions[2].terrain_facts.size()==1
       && !reloaded_construction.construction_transactions[2].failures.empty(),
       "construction transactions persist with reversal linkage");
  std::filesystem::remove(construction_path);
  const auto market_boundary=pkkm::calculate_settlement_market_reference(
     {"Small Town",250,0,0,0,0,0,{}},catalog);
 must(market_boundary.buy_limit==1000 && market_boundary.sell_limit==2500
     && market_boundary.spellcasting_level==4,
     "settlement market reference preserves the 250-population boundary");
 auto overflowing_market_catalog=catalog;
 for (auto& entry : overflowing_market_catalog) {
     if (entry.name=="Academy") entry.base_value=std::numeric_limits<int>::max();
 }
 must_reject([&] { (void)pkkm::calculate_settlement_market_reference(
     {"Overflow Market",0,0,0,0,0,0,{{"Academy",1}}},overflowing_market_catalog); });
 const auto boundary_size=pkkm::calculate_settlement_size(
     {"Boundary Town",9000,1,0,0,0,0,{{"Academy",18}}},catalog);
 must(boundary_size.lots==36 && boundary_size.districts==1 && boundary_size.population==9000,
      "settlement size follows strict district-override and inclusive population-override boundaries");
 const auto raised_override_size=pkkm::calculate_settlement_size(
     {"Raised Override",9001,2,0,0,0,0,{{"Academy",18}}},catalog);
 must(raised_override_size.districts==2 && raised_override_size.population==9001,
      "settlement size honors overrides above workbook minimums");
 must_reject([&] { (void)pkkm::calculate_settlement_size(
     {"Overflow Town",0,0,0,0,0,0,{{"Academy",std::numeric_limits<int>::max()}}},catalog); });
 const auto town_matches=pkkm::search_building_catalog(catalog,"Town");
 must(town_matches.size()==1 && town_matches[0].name=="Town Hall"
      && town_matches[0].kind==pkkm::CatalogRowKind::Improvement,
      "catalog search excludes settlement-kind markers from selectable improvements");
 const std::string catalog_fixture="pkkm_catalog_filter_test.json";
 put(catalog_fixture,R"({"records":[
 {"source_row":1,"kind":"basic","name":"Basic","source_values":[]},
 {"source_row":2,"kind":"town","name":"Town","source_values":[]},
 {"source_row":3,"kind":"city","name":"City","source_values":[]},
 {"source_row":4,"kind":"district","name":"District","source_values":[]},
 {"source_row":5,"kind":"improvement","name":"District Hall","source_values":[],"building":{}}
]})");
 const auto mixed_catalog=pkkm::load_building_catalog(catalog_fixture);
 const auto district_matches=pkkm::search_building_catalog(mixed_catalog,"District");
 must(mixed_catalog.size()==5 && mixed_catalog[0].kind==pkkm::CatalogRowKind::Basic
      && mixed_catalog[1].kind==pkkm::CatalogRowKind::Town && mixed_catalog[2].kind==pkkm::CatalogRowKind::City
      && mixed_catalog[3].kind==pkkm::CatalogRowKind::District
      && district_matches.size()==1 && district_matches[0].name=="District Hall",
      "catalog retains explicit non-building kinds while exposing only improvements to search");
 std::remove(catalog_fixture.c_str());
 auto invalid_inventory=k;
 invalid_inventory.settlements[0].building_inventory[0].count=-1;
 must_reject([&]{pkkm::validate(invalid_inventory);});
 auto oversized_inventory=nlohmann::json::parse(contents(path));
 oversized_inventory["settlements"][0]["building_inventory"][0]["count"]=4294967296LL;
 put(path,oversized_inventory.dump(2));
 must_reject([&]{(void)pkkm::load(path);});
 auto underflow_inventory=nlohmann::json::parse(contents(path));
 underflow_inventory["settlements"][0]["building_inventory"][0]["count"]=-4294967296LL;
 put(path,underflow_inventory.dump(2));
 must_reject([&]{(void)pkkm::load(path);});
 auto unsigned_overflow_inventory=nlohmann::json::parse(contents(path));
 unsigned_overflow_inventory["settlements"][0]["building_inventory"][0]["count"]=18446744073709551615ULL;
 put(path,unsigned_overflow_inventory.dump(2));
 must_reject([&]{(void)pkkm::load(path);});
 auto integer_boundaries=k;
 integer_boundaries.settlements[0].building_inventory[0].count=std::numeric_limits<int>::max();
 integer_boundaries.settlements[0].economy=std::numeric_limits<int>::min();
 pkkm::save(integer_boundaries,path);
 const auto boundary_roundtrip=pkkm::load(path);
 must(boundary_roundtrip.settlements[0].building_inventory[0].count==std::numeric_limits<int>::max()
      && boundary_roundtrip.settlements[0].economy==std::numeric_limits<int>::min(),
      "native int minimum and maximum values roundtrip without truncation");
 pkkm::save(k,path);
 auto legacy_v3=nlohmann::json::parse(contents(path));
 legacy_v3["schema_version"]=3;
 legacy_v3["settlements"][0].erase("building_inventory");
 put(path,legacy_v3.dump(2));
 const auto migrated_v3=pkkm::load(path);
 must(migrated_v3.schema_version==11 && migrated_v3.turn_progress.empty() && migrated_v3.calendar_notes.empty() && migrated_v3.settlements.size()==1
      && migrated_v3.settlements[0].building_inventory.empty()
      && migrated_v3.settlements[0].population==1200
      && !migrated_v3.settlements[0].apply_catalog_stat_effects,
      "schema 3 settlement records migrate with empty building inventories");
 pkkm::save(k,path);
 auto legacy_v4=nlohmann::json::parse(contents(path));
 legacy_v4["schema_version"]=4;
 legacy_v4["settlements"][0].erase("apply_catalog_stat_effects");
 legacy_v4["settlements"][0].erase("map");
 put(path,legacy_v4.dump(2));
 const auto migrated_v4=pkkm::load(path);
 must(migrated_v4.schema_version==11 && migrated_v4.turn_progress.empty() && migrated_v4.calendar_notes.empty() && !migrated_v4.settlements[0].apply_catalog_stat_effects
      && migrated_v4.settlements[0].economy==3 && migrated_v4.settlements[0].loyalty==-1
      && migrated_v4.settlements[0].building_inventory.size()==1,
      "schema 4 migration preserves saved totals and defaults catalog opt-in off");
 pkkm::save(k,path);
 auto legacy_v5=nlohmann::json::parse(contents(path));
 legacy_v5["schema_version"]=5;
 legacy_v5["settlements"][0].erase("map");
 put(path,legacy_v5.dump(2));
 const auto migrated_v5=pkkm::load(path);
 must(migrated_v5.schema_version==11 && migrated_v5.turn_progress.empty() && migrated_v5.calendar_notes.empty() && migrated_v5.settlements[0].map.rows==0
      && migrated_v5.settlements[0].map.columns==0 && migrated_v5.settlements[0].map.placements.empty(),
      "schema 5 migration defaults map to empty");
 pkkm::save(k,path);
 auto legacy_v6=nlohmann::json::parse(contents(path));
 legacy_v6["schema_version"]=6;
 legacy_v6["settlements"][0]["map"].erase("labels");
 put(path,legacy_v6.dump(2));
 const auto migrated_v6=pkkm::load(path);
 pkkm::save(migrated_v6,path);
 const auto migrated_v6_json=nlohmann::json::parse(contents(path));
 must(migrated_v6.schema_version==11 && migrated_v6.turn_progress.empty() && migrated_v6.calendar_notes.empty()
      && migrated_v6_json["settlements"][0]["map"]["labels"].empty(),
      "schema 6 maps migrate with an empty annotation list");
 auto invalid=k; invalid.turn=0; bool rejected=false;
 try {pkkm::validate(invalid);} catch(const std::invalid_argument&) {rejected=true;}
 must(rejected,"validation rejects turn zero");
 auto unknown_turn_step=k; unknown_turn_step.turn_progress[0].completed_step_ids.push_back("unknown.step");
 must_reject([&]{pkkm::validate(unknown_turn_step);});
 auto duplicate_turn_step=k; duplicate_turn_step.turn_progress[0].completed_step_ids.push_back("upkeep.stability");
 must_reject([&]{pkkm::validate(duplicate_turn_step);});
 auto duplicate_turn=k; duplicate_turn.turn_progress.push_back({4,{}});
 must_reject([&]{pkkm::validate(duplicate_turn);});
 auto unknown_calendar_entry=k; unknown_calendar_entry.calendar_notes.push_back({"calendar.row.999"});
 must_reject([&]{pkkm::validate(unknown_calendar_entry);});
 auto duplicate_calendar_entry=k; duplicate_calendar_entry.calendar_notes.push_back(k.calendar_notes.front());
 must_reject([&]{pkkm::validate(duplicate_calendar_entry);});
 k.name=std::string("A\x01\x1f",3)+" Realm";
 pkkm::save(k,path);  must(pkkm::load(path).name==k.name,"control escape roundtrip");
  must(contents(path).find("\\u0001")!=std::string::npos,"control escape serialized");
 auto original=contents(path);
 const std::string sentinel=path+".tmp";
 put(sentinel,"unrelated sentinel");
 pkkm::save(k,path);
 must(contents(sentinel)=="unrelated sentinel","save preserves pre-existing temporary sentinel");
 auto invalid_utf8=k; invalid_utf8.name=std::string("\xff",1);
 must_reject([&]{pkkm::save(invalid_utf8,path);});
 must(contents(path)==original && contents(sentinel)=="unrelated sentinel","serialization failure preserves destination and sentinel");
 std::remove(sentinel.c_str());
 {
  const std::string blocked="pkkm_save_blocked_directory";
  std::filesystem::create_directory(blocked);
  put(blocked+"/sentinel","preserved");
  must_reject([&]{pkkm::save(k,blocked);});
  must(contents(blocked+"/sentinel")=="preserved","failed replacement preserves destination");
  for (const auto& entry : std::filesystem::directory_iterator("."))
   must(entry.path().filename().string().find(".pkkm-save-")!=0,"failed replacement removes owned temporary file");
  std::filesystem::remove(blocked+"/sentinel");
  std::filesystem::remove(blocked);
 }
 {
  std::vector<std::thread> writers;
  std::vector<int> failures(8,0);
  for (int i=0;i<8;++i) writers.emplace_back([&,i]{try {pkkm::save(k,path);} catch (...) {failures[i]=1;}});
  for (auto& writer : writers) writer.join();
  must(std::any_of(failures.begin(),failures.end(),[](int f){return f==0;}),"at least one concurrent save succeeds");
  must(contents(path)==original,"concurrent saves produce complete destination");
  for (const auto& entry : std::filesystem::directory_iterator("."))
   must(entry.path().filename().string().find(".pkkm-save-")!=0,"concurrent saves leave no temporary files");
 }
 must_reject([&]{pkkm::save(k,"missing-parent/save.json");});
 must(contents(path)==original,"failed save preserves existing file");
 const std::string source_guard_path="pkkm_source_guard.xlsx";
 put(source_guard_path,"source sentinel");
 must_reject([&]{pkkm::save(k,source_guard_path);});
 must(contents(source_guard_path)=="source sentinel","spreadsheet source is not mutated by save");
#ifdef _WIN32
 {
  const auto dir=std::filesystem::temp_directory_path()/"pkkm-save-normalization-regression";
  std::filesystem::create_directories(dir/"folder");
  const auto workbook=dir/"book.xlsx";
  put(workbook.string(),"disposable workbook sentinel");
  for (const auto& suffix : {".", " "}) {
   const auto target=workbook.string()+suffix;
   must_reject([&]{pkkm::save(k,target);});
   must(contents(workbook.string())=="disposable workbook sentinel","normalized workbook remains unchanged");
   must_reject([&]{pkkm::save(k,(dir/(std::string("folder")+suffix)/"save.json").string());});
   must(!std::filesystem::exists(dir/"folder"/"save.json"),"ambiguous directory component rejected before creation");
  }
  must(std::distance(std::filesystem::directory_iterator(dir),std::filesystem::directory_iterator{})==2,"ambiguous targets leave no sibling files");
  std::filesystem::remove_all(dir);
 }
 {
  const auto dir=std::filesystem::temp_directory_path()/"pkkm-save-long-regression";
  std::filesystem::create_directories(dir);
  const auto long_path=std::string("\\\\?\\")+(dir/std::string(245,'a').append(".json")).string();
  put(long_path,"old destination");
  must(contents(long_path)=="old destination","long Windows destination is creatable");
  pkkm::save(k,long_path);
  must(contents(long_path)==original,"long destination atomically replaced with complete save");
  must(std::distance(std::filesystem::directory_iterator(dir),std::filesystem::directory_iterator{})==1,"long save leaves no temporary sibling");
  must(std::filesystem::remove(std::filesystem::u8path(long_path)),"long destination removed through extended path");
  std::filesystem::remove_all(dir);
 }
#endif
 auto legacy_v2=original;
 const auto version_position=legacy_v2.find("\"schema_version\": 11");
 must(version_position!=std::string::npos,"current save schema version present");
 legacy_v2.replace(version_position,std::string("\"schema_version\": 11").size(),"\"schema_version\": 2");
 const auto settlements_position=legacy_v2.find("  \"settlements\": [");
 const auto settlements_close=legacy_v2.find("\n  ],",settlements_position);
 must(settlements_position!=std::string::npos && settlements_close!=std::string::npos,
      "settlement array can be converted to a schema-v2 fixture");
 legacy_v2.replace(settlements_position,settlements_close+5-settlements_position,
     "  \"settlements\": [\n    {\n      \"name\": \"Oak\",\n      \"population\": 1200\n    }\n  ],");
 put(path,legacy_v2);
 const auto migrated_v2=pkkm::load(path);
 must(migrated_v2.schema_version==11 && migrated_v2.turn_progress.empty() && migrated_v2.calendar_notes.empty() && migrated_v2.settlements.size()==1
      && migrated_v2.settlements[0].districts==0 && migrated_v2.settlements[0].economy==0,
      "schema 2 settlements migrate with zero defaults for new aggregate inputs");
 put(path,R"({"schema_version":1,"name":"right","turn":1,"treasury_bp":0,"unrest":0,"settlements":[],"buildings":[],"extra":{"name":"wrong"}})");
 must(pkkm::load(path).name=="right","nested key does not shadow root field");
 auto migrated=pkkm::load(path);
 must(migrated.schema_version==11 && migrated.turn_progress.empty() && migrated.calendar_notes.empty() && migrated.rule_inputs.alignment=="N","schema 1 saves migrate to defaults");
 must_reject([&]{put(path,R"({"schema_version":1,"name":"x","turn":1,"treasury_bp":0,"unrest":0,"buildings":[]})");(void)pkkm::load(path);});
 must_reject([&]{put(path,R"({"schema_version":1,"name":"x","turn":1,"treasury_bp":0,"unrest":0,"settlements":[],"buildings":[] garbage})");(void)pkkm::load(path);});
 must_reject([&]{put(path,"[]");(void)pkkm::load(path);});
 put(path,R"({"schema_version":10,"name":"x","turn":1,"treasury_bp":0,"unrest":0,"settlements":[],"buildings":[],"item_deposits":[{"turn":1,"item_value":8000,"bp_received":2,"treasury_delta":2}]})");
 must_reject([&]{(void)pkkm::load(path);});
 put(path,R"({"schema_version":10,"name":"x","turn":1,"treasury_bp":0,"unrest":0,"settlements":[],"buildings":[],"loyalty_checks":[{"turn":1,"success":true,"unrest_delta":0,"loyalty_delta":-1}]})");
 must_reject([&]{(void)pkkm::load(path);});
 auto neutral = pkkm::alignment_bonuses("N");
 must(neutral.economy == 0 && neutral.loyalty == 0 && neutral.stability == 4, "single-letter neutral alignment gets both stability bonuses");
 auto chaotic_evil = pkkm::alignment_bonuses("CE");
 must(chaotic_evil.economy == 2 && chaotic_evil.loyalty == 2 && chaotic_evil.stability == 0, "alignment endpoints award the workbook's distinct bonuses");
 auto lawful = pkkm::calculate_laws({pkkm::PromotionLaw::Aggressive, true, pkkm::TaxationLaw::Heavy, true, 12});
 must(lawful.economy == 3 && lawful.loyalty == 1 && lawful.stability == 3 && lawful.consumption == 6,
      "edict and law bonuses combine with workbook rounding and special buildings");
 auto half_tax = pkkm::calculate_laws({pkkm::PromotionLaw::Token, true, pkkm::TaxationLaw::Light, true, 0});
 must(half_tax.economy == 1 && half_tax.loyalty == -2 && half_tax.stability == 1 && half_tax.consumption == 1,
      "negative half taxation rounds away from zero and cathedral halves consumption upward");
 must_reject([] { (void)pkkm::alignment_bonuses("bad"); });
 pkkm::KingdomLeadershipInput vacant_leadership;
 auto vacancies = pkkm::calculate_leadership(vacant_leadership);
 must(vacancies.economy_vacancy == 16 && vacancies.loyalty_vacancy == 8 && vacancies.stability_vacancy == 4,
      "leadership vacancies use source-specific per-role penalties");
 pkkm::KingdomLeadershipInput staffed;
 staffed.baron_bonus = 3; staffed.baron_benefits = {true, true, false};
 staffed.councilor = {true, 2}; staffed.general = {true, 1}; staffed.grand_diplomat = {true, 2};
 staffed.high_priest = {true, 3}; staffed.magister = {true, 2}; staffed.marshal = {true, 1};
 staffed.royal_enforcer = {true, 1}; staffed.spymaster = {true, 4}; staffed.spymaster_benefit = pkkm::KingdomStatFocus::Stability;
 staffed.treasurer = {true, 3}; staffed.warden = {true, 3};
 auto leadership = pkkm::calculate_leadership(staffed);
 must(leadership.economy_bonus == 9 && leadership.loyalty_bonus == 9 && leadership.stability_bonus == 10,
      "leader role bonuses and Baron/Spymaster benefits aggregate by stat");
 must(leadership.economy_vacancy == 0 && leadership.loyalty_vacancy == 0 && leadership.stability_vacancy == 0,
      "filled leadership slots remove their vacancy deductions");
 must(pkkm::control_dc(24, 7, 3) == 54, "Control DC matches kingdom size, districts, and other input");
 must(pkkm::population_total(24, 3, 3250) == 8500, "population includes 250 residents per non-city hex");
 auto stat = pkkm::calculate_stat({3, 2, 1, 4, 0, 2, 3, 1}, 20);
 must(stat.total == 6, "kingdom stat sums categories and subtracts unrest/vacancies");
 must(stat.check_threshold_percent == 65, "kingdom check threshold follows workbook formula");
 must(pkkm::calculate_stat({}, 20).check_threshold_percent == 95, "empty kingdom stat uses control DC threshold formula");
 std::remove(path.c_str());
 std::remove(source_guard_path.c_str());
 std::remove(map_v7_path.c_str());
 std::remove(map_v7_saved_path.c_str());
 std::cout<<"PASS: JSON round-trip and validation\\n";
 return 0;
 } catch (const std::exception& e) { std::cerr << "TEST ERROR: " << e.what() << "\\n"; return 1; }
}
