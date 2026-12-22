#pragma once

#include "pkkm/kingdom.hpp"
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace pkkm {
class SettlementDraftIdentity {
public:
    struct Ticket { std::string id; std::size_t generation; };
    Ticket capture(const std::vector<Settlement>& cities, std::size_t index) const {
        if (index >= cities.size() || cities[index].id.empty())
            throw std::invalid_argument("Apply the settlement draft to assign an ID before opening the worksheet.");
        Ticket ticket{cities[index].id, generation_};
        resolve(cities, ticket);
        return ticket;
    }
    std::size_t resolve(const std::vector<Settlement>& cities, const Ticket& ticket) const {
        if (ticket.id.empty() || ticket.generation != generation_)
            throw std::invalid_argument("The worksheet draft is stale; close and reopen it.");
        std::size_t found = cities.size();
        for (std::size_t i = 0; i < cities.size(); ++i) {
            if (cities[i].id != ticket.id) continue;
            if (found != cities.size()) throw std::invalid_argument("The worksheet settlement ID is ambiguous.");
            found = i;
        }
        if (found == cities.size()) throw std::invalid_argument("The worksheet settlement no longer exists.");
        return found;
    }
    void cancel() { ++generation_; }
private:
    std::size_t generation_ = 0;
};
// Reserve both applied and staged identities, plus references that can outlive
// a settlement. No persisted IDs or existing references are rewritten.
inline std::string next_safe_settlement_id(const Kingdom& live,
        const std::vector<Settlement>& draft, const GreenbeltMap& map_draft,
        const std::vector<std::string>& retired, const std::vector<std::string>& active_references) {
    std::set<std::string> used(retired.begin(), retired.end());
    used.insert(active_references.begin(), active_references.end());
    for (const auto& city : live.settlements) used.insert(city.id);
    for (const auto& city : draft) used.insert(city.id);
    for (const auto& hex : live.greenbelt_map.hexes) used.insert(hex.settlement_id);
    for (const auto& hex : map_draft.hexes) used.insert(hex.settlement_id);
    for (const auto& entry : live.construction_transactions) used.insert(entry.settlement_id);
    for (const auto& entry : live.valuable_item_sales) used.insert(entry.city_id);
    for (std::size_t n = 1;; ++n) {
        const auto id = "settlement." + std::to_string(n);
        if (used.find(id) == used.end()) return id;
        if (n == std::numeric_limits<std::size_t>::max())
            throw std::overflow_error("No settlement ID available");
    }
}

inline void assign_missing_settlement_ids(const Kingdom& live, std::vector<Settlement>& draft,
        const GreenbeltMap& map_draft, const std::vector<std::string>& retired,
        const std::vector<std::string>& active_references) {
    for (auto& city : draft)
        if (city.id.empty())
            city.id = next_safe_settlement_id(live, draft, map_draft, retired, active_references);
}
inline void retire_settlement_draft_ids(const std::vector<Settlement>& draft, std::vector<std::string>& retired) {
    for (const auto& city : draft) if (!city.id.empty()) retired.push_back(city.id);
}
inline Kingdom validated_settlement_candidate(const Kingdom& live, const std::vector<Settlement>& draft,
        const GreenbeltMap& map_draft, const std::vector<std::string>& retired,
        const std::vector<std::string>& active_references) {
    Kingdom candidate = live;
    candidate.settlements = draft;
    assign_missing_settlement_ids(live, candidate.settlements, map_draft, retired, active_references);
    validate(candidate);
    return candidate;
}
}
