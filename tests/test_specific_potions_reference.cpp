#include "pkkm/specific_potions_reference.hpp"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
template<class F> bool rejects(F fn) {
    try { fn(); } catch (const std::invalid_argument&) { return true; }
    return false;
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto ref = pkkm::load_specific_potions_reference(argv[1]);
    if (ref.tiers.size() != 3 || ref.reference_status != "conditional_reference_not_generator_routing" || ref.source_url.empty()) return 3;
    for (const auto& tier : ref.tiers) {
        if (tier.entries.size() < 1) return 4;
        for (int roll = 1; roll <= 100; ++roll) {
            const auto& found = pkkm::lookup_specific_potion(ref, tier.tier, roll);
            if (found.name.empty() || found.market_price.empty() || found.first_roll > roll || found.last_roll < roll) return 5;
        }
    }
    using pkkm::SpecificPotionTier;
    if (!rejects([&] { pkkm::lookup_specific_potion(ref, SpecificPotionTier::Minor, 0); })) return 6;
    if (!rejects([&] { pkkm::lookup_specific_potion(ref, SpecificPotionTier::Minor, 101); })) return 7;
    auto altered = ref;
    altered.source_labels_present = true;
    if (!rejects([&] { pkkm::lookup_specific_potion(altered, SpecificPotionTier::Minor, 1); })) return 11;
    altered = ref;
    altered.tiers.push_back(altered.tiers.front());
    if (!rejects([&] { pkkm::lookup_specific_potion(altered, SpecificPotionTier::Minor, 1); })) return 8;
    altered = ref; altered.tiers.front().entries.front().first_roll = 2;
    if (!rejects([&] { pkkm::lookup_specific_potion(altered, SpecificPotionTier::Minor, 2); })) return 9;
    altered = ref; altered.reference_status = "book_verified";
    if (!rejects([&] { pkkm::lookup_specific_potion(altered, SpecificPotionTier::Minor, 1); })) return 10;
    std::cout << "specific potion reference test passed\n";
}
