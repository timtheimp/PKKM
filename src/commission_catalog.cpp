#include "pkkm/commission_catalog.hpp"

namespace pkkm {
namespace {
CommissionReferenceItem entry(const char* name, int price, const char* slug,
                              int table, const char* column, const char* book) {
    constexpr auto page = "https://www.d20pfsrd.com/magic-items/staves/";
    return {name, price, {std::string(page) + slug, page,
        "d0874717005e1d8d169bfe4a736026e60748508e7316705048090de685c34849",
        "2026-10-27T18:00:07.333512+00:00", table, 1, "Table: Staffs", column, book}};
}
}
const std::vector<CommissionReferenceItem>& commission_reference_catalog() {
    // Transcribed from references/commission-item-review.json (schema 1).
    // Definition pages reviewed live were not captured or hashed. d20PFSRD is
    // a third-party reproduction; original publication rights are unverified.
    static const std::vector<CommissionReferenceItem> items = {
        entry("Staff of illumination", 51500, "staff-of-illumination", 5, "Greater Major Staff", "PRG:UE"),
        entry("Staff of blessed relief", 7200, "staff-of-blessed-relief", 2, "Lesser Medium Staff", "PRG:UE"),
        entry("Staff of fire", 18950, "staff-of-fire", 3, "Greater Medium Staff", "CRB"),
        entry("Staff of acid", 28600, "staff-of-acid", 4, "Lesser Major Staff", "PRG:UE"),
        {"Ring of protection +1", 2000, {
            "https://www.d20pfsrd.com/magic-items/rings/ring-of-protection",
            "https://www.d20pfsrd.com/magic-items/rings/",
            "f1b89997882c9d2d1a9ac39342d61aa8383e4849823063bc769a9fb992f9777f",
            "2026-10-27T18:00:07.333512+00:00", 2, 4, "Rings", "Ring", "PRG:UE"}},
    };
    return items;
}
const CommissionReferenceItem* find_commission_reference(std::string_view name) {
    for (const auto& item : commission_reference_catalog()) {
        if (item.name == name) return &item;
    }
    return nullptr;
}
}
