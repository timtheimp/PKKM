#include "pkkm/weapon_ability_preview.hpp"
#include <nlohmann/json.hpp>
#include <regex>
#include <stdexcept>
namespace pkkm {
using nlohmann::json;
namespace {
json load(const char* const* chunks, std::size_t count) { std::string s; for (std::size_t i=0;i<count;++i) s+=chunks[i]; return json::parse(s); }
const json& parent_table() { static const auto t=[] { const char* chunks[]={
#include "greater_minor_weapon_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t.at(0); }
const json& medium_parent_table() { static const auto t=[] { const char* chunks[]={
#include "lesser_medium_weapon_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t.at(0); }
const json& greater_medium_parent_table() { static const auto t=[] { const char* chunks[]={
#include "greater_medium_weapon_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t.at(0); }
const json& lesser_major_parent_table() { static const auto t=[] { const char* chunks[]={
#include "lesser_major_weapon_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t.at(0); }
const json& greater_major_parent_table() { static const auto t=[] { const char* chunks[]={
#include "greater_major_weapon_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t.at(0); }
const json& plus4_ability_table() { static const auto t=[] { const char* chunks[]={
#include "weapon_plus4_ability_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t; }
const json& plus3_ability_table() { static const auto t=[] { const char* chunks[]={
#include "weapon_plus3_ability_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t; }
const json& plus2_ability_table() { static const auto t=[] { const char* chunks[]={
#include "weapon_plus2_ability_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t; }
const json& ability_table() { static const auto t=[] { const char* chunks[]={
#include "weapon_ability_data.inc"
}; return load(chunks,sizeof(chunks)/sizeof(*chunks)); }(); return t; }
const json* match(const json& rows, int roll) {
 const json* found=nullptr; static const std::regex range("^([0-9]+)(?:\\xE2\\x80\\x94|\\xE2\\x80\\x93|-)([0-9]+)$|^([0-9]+)$");
 for (const auto& row:rows) { const auto label=row.at("cells").at(0).at("text").get<std::string>(); std::smatch m; if (!std::regex_match(label,m,range)) continue;
  int lo=std::stoi(m[3].matched ? m[3].str() : m[1].str()), hi=m[3].matched ? lo : std::stoi(m[2].str());
  if (lo<1 || hi>100 || lo>hi) continue;
  if (roll>=lo && roll<=hi) { if(found) throw std::logic_error("overlapping captured weapon ranges"); found=&row; }
 } return found;
}
}
WeaponAbilityPreview preview_weapon_ability(const SettlementMagicItemStock& stock, std::optional<WeaponAbilityCategory> category, std::optional<int> roll) {
 const bool greater_major = stock.tier=="major" && stock.audit && stock.audit->variant=="greater";
 const bool lesser_major = stock.tier=="major" && stock.audit && stock.audit->variant=="lesser";
 const bool medium = stock.tier=="medium" && stock.audit && stock.audit->variant=="lesser";
 const bool greater_medium = stock.tier=="medium" && stock.audit && stock.audit->variant=="greater";
 const bool minor = stock.tier=="minor" && stock.audit && stock.audit->variant=="greater";
 if (stock.state!="manual_resolution" || (!medium && !minor && !greater_medium && !lesser_major && !greater_major) || stock.source_table!="Weapons" || stock.audit->category!="Weapons" || stock.audit->source_profile!="d20pfsrd-all-captured" || stock.audit->item_roll<1 || stock.audit->item_roll>100) throw std::invalid_argument("unsupported pending weapon");
 validate_random_magic_item_audit_category(stock.tier,*stock.audit);
 if(category && *category!=WeaponAbilityCategory::melee && *category!=WeaponAbilityCategory::ranged && *category!=WeaponAbilityCategory::ammunition) throw std::invalid_argument("invalid weapon category");
 if(roll && (*roll<1 || *roll>100)) throw std::invalid_argument("invalid ability roll");
 const int p=stock.audit->item_roll;
 const auto& parent = greater_major ? greater_major_parent_table() : lesser_major ? lesser_major_parent_table() : greater_medium ? greater_medium_parent_table() : medium ? medium_parent_table() : parent_table();
 const auto* row = match(parent.at("rows"), p); if(!row) throw std::logic_error("captured parent source gap");
 const char* review = greater_major ? "references/greater-major-ability-graph.md" : lesser_major ? "references/lesser-major-ability-graph.md" : greater_medium ? "references/greater-medium-ability-graph.md" : "references/lesser-medium-ability-graph.md";
 auto provenance = parent; provenance.erase("rows");
 if (medium || greater_medium || lesser_major || greater_major) provenance["footnote_review"] = {{"reference",review},{"note","Parent footnote 1 mentions melee, ranged and ammunition; category routing is not established."}};
 WeaponAbilityPreview result{WeaponAbilityStatus::pending_unsupported,{}, {}, row->dump(), provenance.dump(), {}, {}, "complete item generation"};
 int min_roll = 54, max_roll = 80;
 if (greater_major) { min_roll = 21; max_roll = 80; }
 else if (lesser_major || greater_medium) { min_roll = 23; max_roll = 80; }
 else if (medium) { min_roll = 57; max_roll = 68; }
 else { min_roll = 54; max_roll = 80; }
 if (p < min_roll || p > max_roll) { if(category || roll) throw std::invalid_argument("ability inputs outside supported branch"); return result; }
 std::vector<int> available_bonuses;
 if (greater_major) {
     if (p <= 30 || (p >= 52 && p <= 59)) available_bonuses.push_back(4);
     if ((p >= 31 && p <= 38) || (p >= 60 && p <= 67)) available_bonuses.push_back(3);
     if ((p >= 39 && p <= 46) || (p >= 68 && p <= 71)) available_bonuses.push_back(2);
     if ((p >= 47 && p <= 51) || (p >= 72 && p <= 74)) available_bonuses.push_back(1);
     if (p >= 75 && p <= 77) available_bonuses = {4, 1};
     if (p >= 78 && p <= 80) available_bonuses = {3, 2};
 } else if (lesser_major) {
     if (p <= 32) available_bonuses.push_back(2);
     else if (p <= 44) available_bonuses.push_back(3);
     else if (p <= 56) available_bonuses.push_back(2);
     else if (p <= 68) available_bonuses.push_back(1);
     else available_bonuses.push_back(4);
 } else if (greater_medium) {
     // Greater-medium: ability +2 for rolls 33-44 and 57-68, +1 otherwise
     if ((p >= 33 && p <= 44) || (p >= 57 && p <= 68)) available_bonuses.push_back(2);
     else available_bonuses.push_back(1);
 } else if (medium) {
     available_bonuses.push_back(2);
 } else {
     available_bonuses.push_back(1);
 }
 if (!category) { if(roll) throw std::invalid_argument("category required"); result.status = WeaponAbilityStatus::pending_weapon_category; return result; }
 result.category = category;
 if (*category != WeaponAbilityCategory::melee) { result.status = WeaponAbilityStatus::pending_unverified_route; return result; }
 int selected_bonus = available_bonuses[0];
 if (greater_major && available_bonuses.size() > 1) {
     result.status = WeaponAbilityStatus::pending_ability_selection;
     result.available_bonuses = available_bonuses;
     return result;
 }
 if (selected_bonus == 4) {
     result.status = WeaponAbilityStatus::pending_missing_plus4_fragment;
     result.routing_unverified = true;
     result.selected_bonus = 4;
     result.unresolved = "GM-selected conditional reference; source category routing unverified; weapon identity and ability suitability; complete item generation; missing +4 fragment";
     return result;
 }
 std::string anchor = "table-plus" + std::to_string(selected_bonus) + "-weapon-abilities";
 // Determine expected weapon enhancement from parent roll and tier
 std::string weapon_enhancement;
 if (greater_major) {
     if (p <= 74) weapon_enhancement = "+4";
     else weapon_enhancement = "+5";
 } else if (lesser_major) {
     if (p <= 44) weapon_enhancement = "+1";
     else if (p <= 56) weapon_enhancement = "+2";
     else if (p <= 68) weapon_enhancement = "+3";
     else weapon_enhancement = "+4";
 } else if (greater_medium) {
     if (p <= 44) weapon_enhancement = "+1";
     else if (p <= 68) weapon_enhancement = "+2";
     else weapon_enhancement = "+3";
 } else if (medium) {
     weapon_enhancement = "+1";
 } else {
     weapon_enhancement = "+1";
 }
 const auto& cell = row->at("cells").at(1);
 if (cell.at("text").get<std::string>().find(weapon_enhancement + " weapon") == std::string::npos) {
     throw std::logic_error("parent ability link mismatch");
 }
 if (!roll) { result.status = WeaponAbilityStatus::pending_nested_roll; return result; }
 const auto& nested = selected_bonus == 4 ? plus4_ability_table() : selected_bonus == 3 ? plus3_ability_table() : selected_bonus == 2 ? plus2_ability_table() : ability_table();
 if (nested.at("binding").at("anchor_name") != anchor) throw std::logic_error("ability anchor mismatch");
 result.roll = roll;
 auto meta = nested; meta.erase("rows");
 if (medium || greater_medium || lesser_major || greater_major) meta["footnote_review"] = {{"reference",review},{"note","Reviewed footnotes address pricing and weapon restrictions; applicability remains manual."}};
 result.nested_provenance_json = meta.dump();
 const auto* hit = match(nested.at("rows"), *roll);
 result.status = hit ? WeaponAbilityStatus::pending_unverified_route : WeaponAbilityStatus::pending_source_gap;
 if (hit) result.ability_row_json = hit->dump();
 result.routing_unverified = true;
 result.selected_bonus = selected_bonus;
 result.unresolved = "GM-selected conditional reference; source category routing unverified; weapon identity and ability suitability; complete item generation";
 return result;
}
}