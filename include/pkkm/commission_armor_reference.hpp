#pragma once

#include <string_view>

namespace pkkm {
// Informational captured base price only: not an item price, commission cost,
// BP conversion, or determination of eligibility. Redistribution rights for
// the captured source remain unresolved.
struct CommissionArmorEnhancementReference {
    int enhancement_bonus;
    int base_price_gp;
    std::string_view source_url;
    std::string_view source_sha256;
    std::string_view captured_at_utc;
    int table_index; // Zero-based in the captured inventory.
    int row_index;   // Zero-based including the header.
    std::string_view captured_heading; // Capture metadata; not a verified table title.
};

// Accepts only +1 through +5; throws std::invalid_argument otherwise.
// Pure lookup: does not inspect or modify a commission or kingdom.
CommissionArmorEnhancementReference commission_armor_enhancement_reference(int bonus);
}
