#include "pkkm/commission_armor_reference.hpp"

#include <stdexcept>

namespace pkkm {
CommissionArmorEnhancementReference commission_armor_enhancement_reference(int bonus) {
    if (bonus < 1 || bonus > 5) {
        throw std::invalid_argument("armor enhancement bonus must be +1 through +5");
    }
    static constexpr int prices[] = {1000, 4000, 9000, 16000, 25000};
    return {bonus, prices[bonus - 1],
            "https://www.d20pfsrd.com/magic-items/magic-armor/",
            "d13fe2df7765a2638ca03756594ad8a44488e2ba531e0baff688d34a920d3e37",
            "2026-10-27T18:00:07.333512+00:00", 2, bonus, "Spellscribed Armor"};
}
}
