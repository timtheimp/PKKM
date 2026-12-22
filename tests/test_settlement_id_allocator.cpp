#include "pkkm/settlement_id_allocator.hpp"
#include <iostream>
#include <stdexcept>

static void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

int main() {
    pkkm::Kingdom live;
    pkkm::Settlement old; old.id = "settlement.1";
    live.settlements.push_back(old);
    pkkm::GreenbeltHex linked; linked.settlement_id = old.id;
    live.greenbelt_map.hexes.push_back(linked);
    std::vector<pkkm::Settlement> draft;
    pkkm::GreenbeltMap map_draft;
    std::vector<std::string> retired;
    auto id = pkkm::next_safe_settlement_id(live, draft, map_draft, retired, {});
    require(id != old.id, "removed live settlement ID was reused");
    pkkm::Settlement added; added.id = id; draft.push_back(added);
    retired.push_back(id); draft.clear();
    auto next = pkkm::next_safe_settlement_id(live, draft, map_draft, retired, {});
    require(next != id && next != old.id, "removed draft settlement ID was reused");
    linked.settlement_id = next; map_draft.hexes.push_back(linked);
    pkkm::ConstructionRecord record; record.settlement_id = "settlement.4";
    live.construction_transactions.push_back(record);
    pkkm::ValuableItemSaleRecord sale; sale.city_id = "settlement.5";
    live.valuable_item_sales.push_back(sale);
    next = pkkm::next_safe_settlement_id(live, draft, map_draft, retired, {"settlement.6"});
    require(next == "settlement.7", "draft, audit or active reference collision not skipped");
    pkkm::Settlement blank; draft.push_back(blank);
    pkkm::assign_missing_settlement_ids(live, draft, map_draft, retired, {"settlement.6"});
    require(draft[0].id == "settlement.7", "blank-ID assignment did not use safe allocator");
    pkkm::Kingdom candidate;
    old.name = "Original";
    candidate.settlements.push_back(old);
    linked.settlement_id = old.id;
    candidate.greenbelt_map.hexes.push_back(linked);
    pkkm::validate(candidate);
    pkkm::Settlement replacement; replacement.name = "Replacement";
    std::vector<pkkm::Settlement> replacement_draft;
    replacement.id = pkkm::next_safe_settlement_id(candidate, replacement_draft, {}, {}, {});
    replacement_draft.push_back(replacement);
    auto edited = candidate;
    edited.settlements = replacement_draft;
    bool rejected = false;
    try { pkkm::validate(edited); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "removing a linked settlement silently transferred its hex");
    require(candidate.greenbelt_map.hexes[0].settlement_id == old.id, "live link changed on failed apply");
    pkkm::SettlementDraftIdentity session;
    std::vector<pkkm::Settlement> cities(2);
    cities[0].id = "a"; cities[1].id = "b";
    const auto ticket = session.capture(cities, 1);
    std::swap(cities[0], cities[1]);
    require(session.resolve(cities, ticket) == 0, "worksheet did not follow identity after reorder");
    cities.erase(cities.begin());
    bool stale = false;
    try { session.resolve(cities, ticket); } catch (const std::invalid_argument&) { stale = true; }
    require(stale, "removed worksheet target was accepted");
    cities.push_back(pkkm::Settlement{}); cities.back().id = "b";
    session.cancel();
    stale = false;
    try { session.resolve(cities, ticket); } catch (const std::invalid_argument&) { stale = true; }
    require(stale, "cancelled worksheet target was reused");
    bool blank_rejected = false;
    try { session.capture(std::vector<pkkm::Settlement>(1), 0); } catch (const std::invalid_argument&) { blank_rejected = true; }
    require(blank_rejected, "blank worksheet identity accepted");
    cities.push_back(cities.back());
    bool duplicate = false;
    try { session.capture(cities, 1); } catch (const std::invalid_argument&) { duplicate = true; }
    require(duplicate, "ambiguous worksheet identity accepted");
    pkkm::Kingdom invalid_live;
    std::vector<pkkm::Settlement> invalid_draft(1);
    invalid_draft[0].name = "";
    bool apply_failed = false;
    try { pkkm::validated_settlement_candidate(invalid_live, invalid_draft, {}, {}, {}); }
    catch (const std::invalid_argument&) { apply_failed = true; }
    require(apply_failed, "invalid candidate accepted");
    require(invalid_draft[0].id.empty() && invalid_live.settlements.empty(), "failed apply mutated draft or live state");
    std::vector<std::string> discarded;
    invalid_draft[0].id = "settlement.1";
    pkkm::retire_settlement_draft_ids(invalid_draft, discarded);
    require(pkkm::next_safe_settlement_id(invalid_live, {}, {}, discarded, {}) != "settlement.1", "discarded identity reused");
    std::cout << "settlement ID regression passed\n";
}
