#include "pkkm/city_stock_report.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

int main() {
    pkkm::Kingdom k;
    k.turn = 4;
    pkkm::Settlement city;
    city.id = "city.a"; city.name = "A"; city.districts = 2;
    city.building_inventory.push_back({"Magic Shop", 1});
    city.random_magic_item_stock.push_back({"minor", 1, "generated", "Dagger", 5000});
    city.random_magic_item_stock.push_back({"medium", 1, "manual_resolution", "Unknown", 0});
    pkkm::Settlement second;
    second.id = "city.b"; second.name = "B"; second.districts = 1;
    second.random_magic_item_stock.push_back({"major", 1, "generated", "Orb", 4000});
    k.settlements.push_back(city);
    k.settlements.push_back(second);
    k.valuable_item_sales.push_back({4, "Sold Thing", "city.a", 1, 5000,
        pkkm::MagicItemCategory::Minor, 20, 10, false, 0});
    pkkm::BuildingCatalogEntry shop;
    shop.kind = pkkm::CatalogRowKind::Improvement; shop.name = "Magic Shop";
    shop.magic_item = "1 minor, 2 medium";
    const auto report = pkkm::preview_city_stock_report(k, {shop});
    if (report.cities.size() != 2 || report.cities[0].checks_not_recorded != 1 || report.cities[0].capacity.minor_slots != 1 ||
        report.cities[0].capacity.medium_slots != 2 || report.cities[0].stock.size() != 2 ||
        report.cities[0].stock[0].reference_bp_if_sold != 2 || report.cities[0].stock[1].reference_bp_if_sold != 8 || report.cities[0].stock[1].price_above_threshold ||
        report.cities[0].stock[1].active_sale_eligible.has_value() ||
        report.cities[0].districts[0].checks_used != 1 || report.cities[0].districts[0].checks_remaining != 0 ||
        report.cities[0].districts_not_listed != 1 ||
        report.cities[1].stock[0].reference_bp_if_sold != 15 || report.cities[1].stock[0].price_above_threshold) return EXIT_FAILURE;
    pkkm::SettlementMap recognized_multi{15, 15, {}, {}, "workbook.multi_district"};
    pkkm::Settlement manual_zero_map_city; manual_zero_map_city.id = "mapped"; manual_zero_map_city.name = "Mapped";
    manual_zero_map_city.map = recognized_multi;
    if (pkkm::effective_settlement_district_count(manual_zero_map_city) != 4) return EXIT_FAILURE;
    pkkm::Kingdom map_report_kingdom;
    manual_zero_map_city.districts = 0;
    map_report_kingdom.turn = 4;
    map_report_kingdom.settlements = {manual_zero_map_city};
    const auto mapped_report = pkkm::preview_city_stock_report(map_report_kingdom, {});
    if (mapped_report.cities.size() != 1 || mapped_report.cities[0].districts_total != 4) return EXIT_FAILURE;
    map_report_kingdom.valuable_item_sales.push_back({4, "Mapped sale", "mapped", 4, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto mapped_sale_report = pkkm::preview_city_stock_report(map_report_kingdom, {});
    if (mapped_sale_report.cities[0].districts.size() != 1
        || mapped_sale_report.cities[0].districts[0].district != 4
        || mapped_sale_report.cities[0].districts_not_listed != 3) return EXIT_FAILURE;
    pkkm::Settlement generic; generic.name = "Generic"; generic.map = {6, 6, {}, {}, ""};
    if (pkkm::effective_settlement_district_count(generic) != 0) return EXIT_FAILURE;
    generic.districts = 3;
    if (pkkm::effective_settlement_district_count(generic) != 3) return EXIT_FAILURE;
    const auto before = pkkm::serialize_kingdom(k);
    (void)pkkm::preview_city_stock_report(k, {shop});
    if (pkkm::serialize_kingdom(k) != before) return EXIT_FAILURE;
    // Regression contract: slot identity, explicit price-only threshold, failed-check counts,
    // unavailable stock separation, and ambiguous legacy city IDs must not imply attribution.
    city.random_magic_item_stock[0].slot_index = 7;
    city.random_magic_item_stock[0].state = "sold";
    second.id = "city.a";
    k.settlements[0] = city;
    k.settlements[1] = second;
    k.valuable_item_sales.push_back({4, "Failed", "city.a", 2, 5000,
        pkkm::MagicItemCategory::Minor, 20, 1, false, 0});
    const auto ambiguous = pkkm::preview_city_stock_report(k, {shop});
    if (!ambiguous.cities[0].stock[0].slot_index ||
        !ambiguous.cities[0].stock[0].price_above_threshold ||
        ambiguous.cities[0].stock[0].active_sale_eligible ||
        !ambiguous.cities[0].districts.empty() ||
        ambiguous.cities[0].checks_not_recorded.has_value() ||
        !ambiguous.cities[0].unrecorded_district_ranges.empty() ||
        ambiguous.cities[0].identity_attributable) return EXIT_FAILURE;
    // Exact missing districts are represented as sparse inclusive ranges.
    pkkm::Settlement mixed; mixed.id = "mixed"; mixed.districts = 4;
    pkkm::Kingdom mixed_kingdom; mixed_kingdom.turn = 1; mixed_kingdom.settlements = {mixed};
    mixed_kingdom.valuable_item_sales.push_back({1, "Recorded 2", "mixed", 2, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto mixed_report = pkkm::preview_city_stock_report(mixed_kingdom, {});
    if (mixed_report.cities[0].unrecorded_district_ranges != std::vector<std::pair<int,int>>{{1,1},{3,4}})
        return EXIT_FAILURE;
    // INT_MAX endpoint is represented without increment overflow.
    pkkm::Settlement maximum; maximum.id = "maximum"; maximum.districts = (std::numeric_limits<int>::max)();
    pkkm::Kingdom maximum_k; maximum_k.turn = 1; maximum_k.settlements = {maximum};
    maximum_k.valuable_item_sales.push_back({1, "Last", "maximum", (std::numeric_limits<int>::max)(), 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto max_report = pkkm::preview_city_stock_report(maximum_k, {});
    if (max_report.cities[0].unrecorded_district_ranges != std::vector<std::pair<int,int>>{{1,(std::numeric_limits<int>::max)()-1}})
        return EXIT_FAILURE;
    // No recorded districts and all recorded districts have explicit range states.
    pkkm::Kingdom no_records; no_records.turn = 1; no_records.settlements = {mixed};
    const auto none_report = pkkm::preview_city_stock_report(no_records, {});
    if (none_report.cities[0].unrecorded_district_ranges != std::vector<std::pair<int,int>>{{1,4}}) return EXIT_FAILURE;
    mixed_kingdom.valuable_item_sales.clear();
    for (int d = 1; d <= 4; ++d) mixed_kingdom.valuable_item_sales.push_back({1, "R", "mixed", d, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto all_report = pkkm::preview_city_stock_report(mixed_kingdom, {});
    if (!all_report.cities[0].unrecorded_district_ranges.empty()) return EXIT_FAILURE;
    // Large manual district counts stay sparse; only checks actually present are listed.
    pkkm::Settlement large; large.id = "large"; large.districts = 1000000000;
    pkkm::Kingdom large_kingdom; large_kingdom.turn = 1; large_kingdom.settlements = {large};
    large_kingdom.valuable_item_sales.push_back({1, "Recorded", "large", 1000000000, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto large_report = pkkm::preview_city_stock_report(large_kingdom, {});
    if (!large_report.cities[0].checks_not_recorded ||
        *large_report.cities[0].checks_not_recorded != 999999999 ||
        large_report.cities[0].districts.size() != 1 ||
        large_report.cities[0].districts_not_listed != 999999999) return EXIT_FAILURE;
    // Identity attribution must be explicit even without any sale rows.
    pkkm::Kingdom malformed;
    malformed.turn = 1;
    pkkm::Settlement blank_a; blank_a.name = "Blank A"; blank_a.districts = 1;
    pkkm::Settlement blank_b; blank_b.name = "Blank B"; blank_b.districts = 1;
    pkkm::Settlement duplicate_a; duplicate_a.id = "dup"; duplicate_a.name = "Dup A"; duplicate_a.districts = 1;
    pkkm::Settlement duplicate_b = duplicate_a; duplicate_b.name = "Dup B";
    malformed.settlements = {blank_a, blank_b, duplicate_a, duplicate_b};
    const auto identities = pkkm::preview_city_stock_report(malformed, {});
    for (const auto& item : identities.cities)
        if (item.identity_attributable || item.checks_not_recorded.has_value() ||
            !item.unrecorded_district_ranges.empty()) return EXIT_FAILURE;

    city.random_magic_item_stock.push_back({"minor", 2, "empty", "", 0});
    city.random_magic_item_stock[0].state = "sold";
    city.random_magic_item_stock[1].state = "manual_resolution";
    second.id = "city.b";
    k.settlements = {city, second};
    const auto labels = pkkm::preview_city_stock_report(k, {shop});
    if (labels.cities[0].stock[0].reference_bp_if_sold != 2 ||
        labels.cities[0].stock[1].reference_bp_if_sold != 8 ||
        labels.cities[0].stock[0].state != "sold" ||
        labels.cities[0].stock[1].state != "manual_resolution" ||
        labels.cities[0].stock[2].state != "empty" ||
        labels.cities[0].stock[2].reference_bp_if_sold != 2) return EXIT_FAILURE;

    // A malformed or duplicate matching current-turn sale makes only that city's
    // check attribution unknown; stock/capacity and unrelated cities remain visible.
    auto duplicate_sale = k;
    duplicate_sale.valuable_item_sales.push_back(duplicate_sale.valuable_item_sales.front());
    const auto duplicate_sale_count = duplicate_sale.valuable_item_sales.size();
    const int duplicate_first_district = duplicate_sale.valuable_item_sales.front().district;
    const auto duplicate_report = pkkm::preview_city_stock_report(duplicate_sale, {shop});
    if (duplicate_sale.valuable_item_sales.size() != duplicate_sale_count ||
        duplicate_sale.valuable_item_sales.front().district != duplicate_first_district ||
        !duplicate_report.cities[0].sale_checks_unknown ||
        duplicate_report.cities[0].attribution_warning.empty() ||
        duplicate_report.cities[0].checks_not_recorded.has_value() ||
        duplicate_report.cities[0].districts_not_listed != 0 ||
        !duplicate_report.cities[0].unrecorded_district_ranges.empty() ||
        !duplicate_report.cities[0].districts.empty() ||
        duplicate_report.cities[0].capacity.minor_slots != 1 ||
        duplicate_report.cities[0].stock.size() != 3 ||
        duplicate_report.cities[1].sale_checks_unknown ||
        duplicate_report.cities[1].checks_not_recorded != 1) return EXIT_FAILURE;
    auto malformed_sale = k;
    malformed_sale.valuable_item_sales.front().district = 99;
    const auto malformed_sale_count = malformed_sale.valuable_item_sales.size();
    const int malformed_district = malformed_sale.valuable_item_sales.front().district;
    const auto malformed_report = pkkm::preview_city_stock_report(malformed_sale, {shop});
    if (malformed_sale.valuable_item_sales.size() != malformed_sale_count ||
        malformed_sale.valuable_item_sales.front().district != malformed_district ||
        !malformed_report.cities[0].sale_checks_unknown ||
        malformed_report.cities[0].attribution_warning.empty() ||
        malformed_report.cities[0].checks_not_recorded.has_value() ||
        malformed_report.cities[0].districts_not_listed != 0 ||
        !malformed_report.cities[0].unrecorded_district_ranges.empty() ||
        malformed_report.cities[0].capacity.minor_slots != 1 ||
        malformed_report.cities[0].stock.size() != 3 ||
        malformed_report.cities[1].sale_checks_unknown ||
        malformed_report.cities[1].checks_not_recorded != 1) return EXIT_FAILURE;

    // A matching row with internally inconsistent sale facts is also corruption.
    auto bad_check_facts = k;
    bad_check_facts.valuable_item_sales.front().economy_check_dc = -1;
    const auto bad_facts_report = pkkm::preview_city_stock_report(bad_check_facts, {shop});
    if (!bad_facts_report.cities[0].sale_checks_unknown ||
        bad_facts_report.cities[0].checks_not_recorded.has_value() ||
        !bad_facts_report.cities[0].districts.empty() ||
        bad_facts_report.cities[0].capacity.minor_slots != 1 ||
        bad_facts_report.cities[0].stock.size() != 3 ||
        bad_facts_report.cities[1].sale_checks_unknown ||
        bad_facts_report.cities[1].checks_not_recorded != 1) return EXIT_FAILURE;

    // First/last missing ranges and zero-district cities remain exact and sparse.
    pkkm::Settlement edge; edge.id = "edge"; edge.districts = 4;
    pkkm::Kingdom edge_k; edge_k.turn = 1; edge_k.settlements = {edge};
    edge_k.valuable_item_sales.push_back({1, "first", "edge", 2, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    edge_k.valuable_item_sales.push_back({1, "last", "edge", 3, 5000,
        pkkm::MagicItemCategory::Minor, 20, 20, true, 2});
    const auto edge_report = pkkm::preview_city_stock_report(edge_k, {});
    if (edge_report.cities[0].unrecorded_district_ranges !=
        std::vector<std::pair<int,int>>{{1,1},{4,4}}) return EXIT_FAILURE;
    pkkm::Settlement zero; zero.id = "zero";
    pkkm::Kingdom zero_k; zero_k.turn = 1; zero_k.settlements = {zero};
    const auto zero_report = pkkm::preview_city_stock_report(zero_k, {});
    if (zero_report.cities[0].districts_total != 0 ||
        zero_report.cities[0].checks_not_recorded != 0 ||
        !zero_report.cities[0].unrecorded_district_ranges.empty()) return EXIT_FAILURE;
    // Current-turn matching sale rows must agree with the domain sale contract.
    // Each corrupt row invalidates attribution only for its city; an earlier-turn
    // malformed row is historical and must not poison current-turn reporting.
    auto sale_fixture = [] {
        pkkm::Kingdom value;
        value.turn = 7;
        pkkm::Settlement a; a.id = "sale.a"; a.districts = 2;
        pkkm::Settlement b; b.id = "sale.b"; b.districts = 1;
        value.settlements = {a, b};
        return value;
    };
    auto valid_sale = [](int turn, const std::string& city_id, int district = 1) {
        return pkkm::ValuableItemSaleRecord{turn, "Relic", city_id, district, 4001,
            pkkm::MagicItemCategory::Minor, 20, 20, true, 2};
    };
    auto assert_malformed_match_isolated = [&](pkkm::ValuableItemSaleRecord sale) {
        auto fixture = sale_fixture();
        fixture.valuable_item_sales.push_back(sale);
        const auto original = sale;
        bool serialization_rejected = false;
        try { (void)pkkm::serialize_kingdom(fixture); }
        catch (const std::invalid_argument&) { serialization_rejected = true; }
        const auto projection = pkkm::preview_city_stock_report(fixture, {});
        const auto& after = fixture.valuable_item_sales.front();
        return serialization_rejected && fixture.valuable_item_sales.size() == 1
            && after.turn == original.turn && after.item_name == original.item_name
            && after.city_id == original.city_id && after.district == original.district
            && after.item_value_gp == original.item_value_gp && after.category == original.category
            && after.economy_check_dc == original.economy_check_dc
            && after.economy_check_result == original.economy_check_result
            && after.sold == original.sold && after.bp_received == original.bp_received
            && projection.cities[0].sale_checks_unknown
            && projection.cities[0].attribution_warning.size() > 0
            && !projection.cities[0].checks_not_recorded
            && projection.cities[0].districts.empty()
            && !projection.cities[1].sale_checks_unknown
            && projection.cities[1].checks_not_recorded == 1;
    };
    auto empty_item = valid_sale(7, "sale.a"); empty_item.item_name.clear();
    auto exact_threshold = valid_sale(7, "sale.a"); exact_threshold.item_value_gp = 4000;
    auto wrong_sold = valid_sale(7, "sale.a"); wrong_sold.sold = false; wrong_sold.bp_received = 0;
    auto wrong_bp = valid_sale(7, "sale.a"); wrong_bp.bp_received = 8;
    auto invalid_category = valid_sale(7, "sale.a");
    invalid_category.category = static_cast<pkkm::MagicItemCategory>(999);
    if (!assert_malformed_match_isolated(empty_item)
        || !assert_malformed_match_isolated(exact_threshold)
        || !assert_malformed_match_isolated(wrong_sold)
        || !assert_malformed_match_isolated(wrong_bp)) return EXIT_FAILURE;
    auto invalid_fixture = sale_fixture();
    invalid_fixture.valuable_item_sales.push_back(invalid_category);
    bool invalid_enum_serialization_rejected = false;
    try { (void)pkkm::serialize_kingdom(invalid_fixture); }
    catch (const std::invalid_argument&) { invalid_enum_serialization_rejected = true; }
    const auto invalid_category_before = invalid_fixture.valuable_item_sales.front();
    const auto invalid_report = pkkm::preview_city_stock_report(invalid_fixture, {});
    const auto& invalid_category_after = invalid_fixture.valuable_item_sales.front();
    if (!invalid_enum_serialization_rejected
        || invalid_category_after.category != invalid_category_before.category
        || invalid_category_after.item_name != invalid_category_before.item_name
        || !invalid_report.cities[0].sale_checks_unknown
        || invalid_report.cities[0].attribution_warning.empty()
        || invalid_report.cities[1].sale_checks_unknown
        || invalid_report.cities[1].checks_not_recorded != 1) return EXIT_FAILURE;

    auto history = sale_fixture();
    auto malformed_old_row = valid_sale(6, "sale.a");
    malformed_old_row.item_name.clear();
    malformed_old_row.district = 99;
    malformed_old_row.bp_received = -100;
    history.valuable_item_sales.push_back(malformed_old_row);
    history.valuable_item_sales.push_back(valid_sale(7, "sale.b"));
    const auto history_sales_before = history.valuable_item_sales;
    const auto history_report = pkkm::preview_city_stock_report(history, {});
    if (history.valuable_item_sales.size() != history_sales_before.size()
        || history.valuable_item_sales[0].item_name != history_sales_before[0].item_name
        || history.valuable_item_sales[0].district != history_sales_before[0].district
        || history.valuable_item_sales[0].bp_received != history_sales_before[0].bp_received
        || history_report.cities[0].sale_checks_unknown
        || history_report.cities[0].checks_not_recorded != 2
        || history_report.cities[1].sale_checks_unknown
        || history_report.cities[1].checks_not_recorded != 0
        || history_report.cities[1].districts.size() != 1
        || history_report.cities[1].districts[0].checks_used != 1) return EXIT_FAILURE;

    std::cout << "city stock report contract passed\n";
}
