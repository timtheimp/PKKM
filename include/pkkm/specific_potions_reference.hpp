#pragma once
#include <string>
#include <vector>
namespace pkkm {
enum class SpecificPotionTier { Minor, Medium, Major };
struct SpecificPotionEntry { int first_roll; int last_roll; std::string name; std::string market_price; };
struct SpecificPotionTierTable { SpecificPotionTier tier; std::vector<SpecificPotionEntry> entries; };
struct SpecificPotionReference { std::string source_url; std::string table_heading; std::string reference_status; bool source_labels_present; std::vector<SpecificPotionTierTable> tiers; };
SpecificPotionReference load_specific_potions_reference(const std::string& path);
const SpecificPotionEntry& lookup_specific_potion(const SpecificPotionReference&, SpecificPotionTier, int roll);
}
