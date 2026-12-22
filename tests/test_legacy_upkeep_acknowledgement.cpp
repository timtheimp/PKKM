#include "pkkm/kingdom.hpp"
#include "pkkm/buildings.hpp"
#include <nlohmann/json.hpp>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace pkkm;
using Json = nlohmann::json;
static void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
static Json snapshot(const Kingdom& k) {
    const char* file = "legacy_ack_snapshot.json";
    save(k, file); std::ifstream input(file); auto result = Json::parse(input); input.close(); std::remove(file); return result;
}
static Kingdom fixture() {
    Kingdom k; k.auto_generate_city_magic_items = true;
    Settlement city; city.id = "city.a"; city.name = "Legacy";
    SettlementMagicItemStock stock; stock.tier = "minor"; stock.slot_index = 1;
    stock.state = "generated"; stock.item_name = "Legacy ring"; stock.price_gp = 1234;
    stock.generated_turn = 1; stock.last_changed_turn = 1; city.random_magic_item_stock.push_back(stock);
    k.settlements.push_back(city);
    GreenbeltHex h; h.claimed = true; h.claim_turn = 1; h.settlement_id = city.id; k.greenbelt_map.hexes.push_back(h);
    return k;
}
static void invoke(Kingdom& k, bool resolution, const std::vector<CityUpkeepAcknowledgement>& a) {
    if (resolution) { TurnResolutionRequest req; req.stability_success = true; apply_turn_resolution(k, req, a); }
    else advance_turn(k, a);
}
static void rejected(Kingdom& k, bool resolution, const std::vector<CityUpkeepAcknowledgement>& a) {
    auto before = snapshot(k); bool threw = false;
    try { invoke(k, resolution, a); } catch (const std::exception&) { threw = true; }
    require(threw, "expected rejection"); require(snapshot(k) == before, "rejected action partially mutated kingdom");
}
int main() {
 try {
  for (bool resolution : {false, true}) {
    auto k = fixture();
    require(query_city_magic_item_upkeep(k).cities.at(0).classification == CityUpkeepClassification::LegacyAmbiguous, "fixture not legacy ambiguous");
    const auto initial = snapshot(k); const CityUpkeepAcknowledgement ack{"city.a", 1, "legacy_ambiguous", "Current GM decision"};
    for (const auto& invalid : std::vector<std::vector<CityUpkeepAcknowledgement>>{
      {}, {{"city.a",1,"legacy_ambiguous","  "}}, {{"city.a",1,"unlinked","wrong"}},
      {{"city.a",2,"legacy_ambiguous","wrong"}}, {{"other",1,"legacy_ambiguous","wrong"}},
      {ack, ack}, {ack, {"other",1,"legacy_ambiguous","extra"}}}) rejected(k, resolution, invalid);
    auto two = fixture(); Settlement second = two.settlements[0]; second.id = "city.b";
    two.settlements.push_back(second); auto hex = two.greenbelt_map.hexes[0]; hex.q = 1; hex.settlement_id = "city.b"; two.greenbelt_map.hexes.push_back(hex);
    rejected(two, resolution, {ack});
    invoke(k, resolution, {ack});
    auto after = snapshot(k); auto& original_city = initial.at("settlements").at(0); auto& actual_city = after.at("settlements").at(0);
    require(k.turn == 2, "turn did not advance");
    require(actual_city.at("random_magic_item_stock") == original_city.at("random_magic_item_stock"), "stock changed");
    require(actual_city.at("magic_item_upkeep_turn") == original_city.at("magic_item_upkeep_turn"), "generation marker changed");
    auto audits = actual_city.at("magic_item_upkeep_acknowledgements");
    require(audits.size() == 1 && audits[0].at("settlement_id") == "city.a" && audits[0].at("turn") == 1 && audits[0].at("status") == "legacy_ambiguous" && audits[0].at("reason") == "Current GM decision", "audit mismatch");
    const char* path = "legacy_ack_roundtrip.json"; save(k,path); auto loaded = load(path); std::remove(path);
    require(snapshot(loaded) == after, "JSON roundtrip changed state");
    loaded.turn = 1;
    auto& recurring_stock = loaded.settlements[0].random_magic_item_stock[0];
    recurring_stock.generated_turn = 0; recurring_stock.last_changed_turn = 0;
    require(query_city_magic_item_upkeep(loaded).cities.at(0).classification == CityUpkeepClassification::Ready, "condition did not clear");
    recurring_stock.generated_turn = 1; recurring_stock.last_changed_turn = 1;
    require(query_city_magic_item_upkeep(loaded).cities.at(0).classification == CityUpkeepClassification::LegacyAmbiguous, "condition did not recur");
    rejected(loaded, resolution, {});
    invoke(loaded, resolution, {{"city.a",1,"legacy_ambiguous","Reviewed recurrence"}});
    require(loaded.settlements[0].magic_item_upkeep_acknowledgements.size() == 2 && loaded.settlements[0].magic_item_upkeep_acknowledgements.back().reason == "Reviewed recurrence", "recurrence was waived or not audited");
    auto overflow = fixture(); overflow.turn = std::numeric_limits<int>::max(); overflow.settlements[0].random_magic_item_stock[0].last_changed_turn = overflow.turn;
    rejected(overflow, resolution, {{"city.a",overflow.turn,"legacy_ambiguous","Overflow"}});
  }
  std::cout << "legacy acknowledgement behavioral matrix passed\n"; return 0;
 } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
