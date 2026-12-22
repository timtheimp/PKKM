#include "pkkm/specific_potions_reference.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>
namespace pkkm {
namespace {
SpecificPotionTier parse_tier(const std::string& s) { if(s=="Minor") return SpecificPotionTier::Minor; if(s=="Medium") return SpecificPotionTier::Medium; if(s=="Major") return SpecificPotionTier::Major; throw std::invalid_argument("invalid tier"); }
void validate_reference(const SpecificPotionReference& reference) {
 if (reference.reference_status != "conditional_reference_not_generator_routing" ||
     reference.source_url != "https://www.d20pfsrd.com/magic-items/potions/" ||
     reference.table_heading != "Table: Specific Potions and Oils" || reference.source_labels_present || reference.tiers.size() != 3)
  throw std::invalid_argument("invalid potion reference provenance or tier count");
 for (auto tier : {SpecificPotionTier::Minor, SpecificPotionTier::Medium, SpecificPotionTier::Major}) {
  const SpecificPotionTierTable* selected = nullptr;
  for (const auto& table : reference.tiers) if (table.tier == tier) {
   if (selected) throw std::invalid_argument("duplicate potion tier");
   selected = &table;
  }
  if (!selected) throw std::invalid_argument("missing potion tier");
  int next = 1;
  for (const auto& entry : selected->entries) {
   if (entry.first_roll != next || entry.last_roll < entry.first_roll || entry.last_roll > 100 ||
       entry.name.empty() || entry.market_price.empty())
    throw std::invalid_argument("invalid potion range or entry");
   next = entry.last_roll + 1;
  }
  if (next != 101) throw std::invalid_argument("incomplete potion tier");
 }
}
}
SpecificPotionReference load_specific_potions_reference(const std::string& path) {
 std::ifstream f(path); if(!f) throw std::invalid_argument("specific potion reference missing");
 nlohmann::json j; try { f>>j; } catch(...) { throw std::invalid_argument("malformed specific potion reference"); }
 try {
  if(j.at("reference_status")!="conditional_reference_not_generator_routing") throw std::invalid_argument("invalid provenance");
  if(j.at("source_url")!="https://www.d20pfsrd.com/magic-items/potions/" || j.at("table_heading")!="Table: Specific Potions and Oils") throw std::invalid_argument("invalid provenance");
  SpecificPotionReference out{j.at("source_url"),j.at("table_heading"),j.at("reference_status"),j.at("source_labels_present").get<bool>(),{}};
  for(const auto& t:j.at("tiers")) {
   SpecificPotionTierTable table{parse_tier(t.at("tier")),{}};
   for(const auto& e:t.at("entries")) { int a=e.at("first_roll"), b=e.at("last_roll"); std::string n=e.at("name"), p=e.at("market_price"); if(a<1||b>100||a>b||n.empty()||p.empty()) throw std::invalid_argument("invalid potion entry"); table.entries.push_back({a,b,n,p}); }
   if(table.entries.empty()) throw std::invalid_argument("missing potion entries");
   int next=1; for(const auto& e:table.entries) { if(e.first_roll!=next) throw std::invalid_argument("overlap or gap in potion ranges"); next=e.last_roll+1; } if(next!=101) throw std::invalid_argument("incomplete potion tier");
   for(const auto& old:out.tiers) if(old.tier==table.tier) throw std::invalid_argument("duplicate potion tier");
   out.tiers.push_back(std::move(table));
  }
  validate_reference(out); return out;
 } catch(const std::invalid_argument&) { throw; } catch(...) { throw std::invalid_argument("malformed specific potion reference"); }
}
const SpecificPotionEntry& lookup_specific_potion(const SpecificPotionReference& r, SpecificPotionTier tier, int roll) {
 if(roll<1||roll>100) throw std::invalid_argument("roll must be 1-100");
 validate_reference(r);
 for(const auto& t:r.tiers) if(t.tier==tier) for(const auto& e:t.entries) if(roll>=e.first_roll&&roll<=e.last_roll) return e;
 throw std::invalid_argument("tier unavailable");
}
}
