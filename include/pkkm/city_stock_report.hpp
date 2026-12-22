#pragma once
#include "pkkm/buildings.hpp"
#include "pkkm/kingdom.hpp"
#include <optional>
#include <utility>
#include <vector>

namespace pkkm {
struct CityStockEntryReport {
    std::string category;
    std::string state;
    std::string name;
    int slot_index = 0;
    bool price_known = false;
    std::optional<int> price_gp;
    std::optional<int> reference_bp_if_sold;
    bool price_above_threshold = false;
    std::optional<bool> active_sale_eligible;
};
struct CityDistrictChecksReport { int district = 0; int checks_used = 0; int checks_remaining = 0; int failed_checks = 0; bool checks_unknown = false; };
struct CityStockReport {
    std::string city_id;
    std::string city_name;
    bool identity_attributable = false;
    SettlementMagicItemPreview capacity;
    std::vector<CityStockEntryReport> stock;
    int districts_total = 0;
    int districts_not_listed = 0;
    bool sale_checks_unknown = false;
    std::string attribution_warning;
    std::optional<int> checks_not_recorded;
    std::vector<CityDistrictChecksReport> districts;
    std::vector<std::pair<int, int>> unrecorded_district_ranges;
};
struct KingdomCityStockReport { int turn = 0; std::vector<CityStockReport> cities; };
// Read-only projection over kingdom data. Callers should provide a domain-validated
// Kingdom; legacy blank/duplicate settlement IDs are permitted but marked not
// identity-attributable. Malformed/duplicate matching current-turn sale rows make only
// that city's check attribution unknown with a warning; stock and capacity remain visible.
// Capacity is building-derived; actual stock is reported separately.
KingdomCityStockReport preview_city_stock_report(
    const Kingdom& kingdom, const std::vector<BuildingCatalogEntry>& catalog);
}
