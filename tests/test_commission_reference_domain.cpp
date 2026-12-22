#include "pkkm/commission_catalog.hpp"
#include <cstdlib>
#include <iostream>

int main() {
    const auto& items = pkkm::commission_reference_catalog();
    if (items.size() != 5) return 1;
    const auto* ring = pkkm::find_commission_reference("Ring of protection +1");
    if (!ring || ring->market_price_gp != 2000 || ring->source.table_index != 2 ||
        ring->source.row_index != 4 || ring->source.table_heading != "Rings" ||
        ring->source.table_column != "Ring" || ring->source.book_label != "PRG:UE" ||
        ring->source.page_url != "https://www.d20pfsrd.com/magic-items/rings/" ||
        ring->source.definition_url != "https://www.d20pfsrd.com/magic-items/rings/ring-of-protection" ||
        ring->source.page_sha256 != "f1b89997882c9d2d1a9ac39342d61aa8383e4849823063bc769a9fb992f9777f" ||
        ring->source.captured_at_utc != "2026-10-27T18:00:07.333512+00:00" ||
        pkkm::find_commission_reference("Ring of protection +2")) return 4;
    struct Expected { const char* name; int price; int table; const char* column; const char* book; const char* slug; };
    const Expected expected[] = {
        {"Staff of illumination", 51500, 5, "Greater Major Staff", "PRG:UE", "staff-of-illumination"},
        {"Staff of blessed relief", 7200, 2, "Lesser Medium Staff", "PRG:UE", "staff-of-blessed-relief"},
        {"Staff of fire", 18950, 3, "Greater Medium Staff", "CRB", "staff-of-fire"},
        {"Staff of acid", 28600, 4, "Lesser Major Staff", "PRG:UE", "staff-of-acid"},
    };
    for (const auto& e : expected) {
        const auto* item = pkkm::find_commission_reference(e.name);
        if (!item || item->market_price_gp != e.price || item->source.table_index != e.table ||
            item->source.row_index != 1 || item->source.table_column != e.column ||
            item->source.table_heading != "Table: Staffs" || item->source.book_label != e.book ||
            item->source.definition_url != std::string("https://www.d20pfsrd.com/magic-items/staves/") + e.slug ||
            item->source.page_url != "https://www.d20pfsrd.com/magic-items/staves/" ||
            item->source.page_sha256 != "d0874717005e1d8d169bfe4a736026e60748508e7316705048090de685c34849" ||
            item->source.captured_at_utc != "2026-10-27T18:00:07.333512+00:00") return 2;
    }
    if (pkkm::find_commission_reference("staff of fire") ||
        pkkm::find_commission_reference("Unknown")) return 3;
    std::cout << "commission reference tests passed\n";
}
