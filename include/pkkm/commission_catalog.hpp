#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace pkkm {
// Selection reference only. A missing entry says nothing about validity or eligibility.
// Prices are listed market prices in gp, not commission costs.
struct CommissionReferenceSource {
    std::string definition_url;
    std::string page_url;
    std::string page_sha256; // Captured table page, not the live definition page.
    std::string captured_at_utc;
    int table_index;
    int row_index;
    std::string table_heading;
    std::string table_column;
    std::string book_label;
};
struct CommissionReferenceItem {
    std::string name;
    int market_price_gp;
    CommissionReferenceSource source;
};
// Static, immutable reviewed subset; lookup is case-sensitive and exact.
const std::vector<CommissionReferenceItem>& commission_reference_catalog();
const CommissionReferenceItem* find_commission_reference(std::string_view name);
}
