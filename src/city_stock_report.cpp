#include "pkkm/city_stock_report.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>

namespace pkkm {
KingdomCityStockReport preview_city_stock_report(
    const Kingdom& kingdom, const std::vector<BuildingCatalogEntry>& catalog) {
    KingdomCityStockReport result;
    result.turn = kingdom.turn;
    std::map<std::string, int> id_counts;
    for (const auto& city : kingdom.settlements) if (!city.id.empty()) ++id_counts[city.id];
    for (const auto& city : kingdom.settlements) {
        CityStockReport row;
        row.city_id = city.id;
        row.city_name = city.name;
        row.identity_attributable = !city.id.empty() && id_counts[city.id] == 1;
        row.capacity = preview_settlement_magic_items(city, catalog);
        row.districts_total = effective_settlement_district_count(city);
        const bool uniquely_identified = !city.id.empty() && id_counts[city.id] == 1;
        std::map<int, CityDistrictChecksReport> observed_checks;
        std::map<int, CityDistrictChecksReport> used_districts;
        bool malformed_matching_sale = false;
        bool duplicate_matching_sale = false;
        if (uniquely_identified) {
            std::map<int, int> observed_sales;
            for (const auto& sale : kingdom.valuable_item_sales) {
                if (sale.turn != kingdom.turn || sale.city_id != city.id) continue;
                if (sale.district < 1 || sale.district > row.districts_total) {
                    malformed_matching_sale = true;
                    continue;
                }
                bool internally_consistent = !sale.item_name.empty() && sale.item_value_gp > 4000;
                try {
                    const int expected_dc = valuable_item_sale_dc(sale.category);
                    const bool expected_sold = sale.economy_check_result >= expected_dc;
                    internally_consistent = internally_consistent
                        && sale.economy_check_dc == expected_dc
                        && sale.sold == expected_sold
                        && sale.bp_received == (expected_sold ? magic_item_sale_bp(sale.category) : 0);
                } catch (const std::invalid_argument&) {
                    internally_consistent = false;
                }
                if (!internally_consistent) {
                    malformed_matching_sale = true;
                    continue;
                }
                if (++observed_sales[sale.district] > 1) {
                    duplicate_matching_sale = true;
                    continue;
                }
                auto& check = observed_checks[sale.district];
                check.district = sale.district;
                ++check.checks_used;
                if (!sale.sold) ++check.failed_checks;
                check.checks_remaining = std::max(0, 1 - check.checks_used);
            }
        } else {
            // Legacy blank/duplicate identities cannot safely associate sale rows with a city.
        }
        row.sale_checks_unknown = uniquely_identified &&
            (malformed_matching_sale || duplicate_matching_sale);
        if (malformed_matching_sale || duplicate_matching_sale) {
            row.attribution_warning = "Matching current-turn sale data is malformed or duplicated; check attribution is unknown.";
        }
        if (!row.sale_checks_unknown) used_districts = std::move(observed_checks);
        if (!row.sale_checks_unknown)
            row.districts_not_listed = row.districts_total - static_cast<int>(used_districts.size());
        if (uniquely_identified && !row.sale_checks_unknown)
            row.checks_not_recorded = row.districts_total - static_cast<int>(used_districts.size());
        for (const auto& district : used_districts) row.districts.push_back(district.second);
        if (uniquely_identified && !row.sale_checks_unknown) {
            long long next = 1;
            for (const auto& district : used_districts) {
                if (next < district.first)
                    row.unrecorded_district_ranges.emplace_back(static_cast<int>(next), district.first - 1);
                next = static_cast<long long>(district.first) + 1;
            }
            if (next <= row.districts_total)
                row.unrecorded_district_ranges.emplace_back(static_cast<int>(next), row.districts_total);
        }
        for (const auto& item : city.random_magic_item_stock) {
            CityStockEntryReport stock;
            stock.category = item.tier;
            stock.state = item.state;
            stock.name = item.item_name;
            stock.slot_index = item.slot_index;
            stock.price_known = item.price_known;
            if (item.price_known) stock.price_gp = item.price_gp;
            if (item.tier == "minor") stock.reference_bp_if_sold = 2;
            else if (item.tier == "medium") stock.reference_bp_if_sold = 8;
            else if (item.tier == "major") stock.reference_bp_if_sold = 15;
            stock.price_above_threshold = item.price_known && item.price_gp > 4000;
            // The source does not define complete stock-state eligibility here.
            stock.active_sale_eligible = std::nullopt;
            row.stock.push_back(std::move(stock));
        }
        result.cities.push_back(std::move(row));
    }
    return result;
}
}
