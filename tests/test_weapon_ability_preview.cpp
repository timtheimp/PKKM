#include "pkkm/weapon_ability_preview.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>
using namespace pkkm;
using nlohmann::json;
static void check(bool v) { if (!v) throw std::runtime_error("weapon ability preview failed"); }
template<class F> static void invalid(F f) { try { f(); } catch (const std::invalid_argument&) { return; } throw std::runtime_error("expected invalid input"); }
#include <iostream>
int main() try {
 auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
 std::ifstream f(root / "references/magic-item-link-inventory.json"), b(root / "references/magic-item-weapon-ability-bindings.json"), pb(root / "references/magic-item-other-weapon-bindings.json");
 check(f.good() && b.good() && pb.good()); auto inv=json::parse(f), bindings=json::parse(b), parents=json::parse(pb);
 auto rows=inv.at("pages").at(12).at("tables").at(9).at("rows");
 SettlementMagicItemStock s; s.tier="minor"; s.state="manual_resolution"; s.source_table="Weapons"; s.audit=SettlementMagicItemAudit{42,5,"Weapons","greater",54,"d20pfsrd-all-captured","mt19937_64-std-uniform-int-distribution-two-stream-v1"};
 for(int p=54;p<=80;++p) { s.audit->item_roll=p; for(int r=1;r<=100;++r) {
  auto x=preview_weapon_ability(s, WeaponAbilityCategory::melee, r); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.routing_unverified && x.roll==r);
  check(json::parse(x.parent_row_json)==inv.at("pages").at(12).at("tables").at(4).at("rows").at(3));
  check(json::parse(x.parent_provenance_json).at("binding")==parents.at("pairs").at(0).at("parent"));
  check(json::parse(x.nested_provenance_json).at("binding")==bindings.at("tables").at(0));
  int matches=0; for(const auto& row:rows) { auto label=row.at("cells").at(0).at("text").get<std::string>(); auto dash=label.find("\xE2\x80\x94"); try { size_t n=0; int lo=std::stoi(label.substr(0,dash), &n); if(n!=(dash==std::string::npos ? label.size() : dash)) continue; int hi=dash==std::string::npos ? lo : std::stoi(label.substr(dash+3)); if(r>=lo && r<=hi) {++matches; check(json::parse(x.ability_row_json)==row);} } catch(const std::invalid_argument&) {} } check(matches==1);
 }}
 s.audit->item_roll=54; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_weapon_category); check(preview_weapon_ability(s, WeaponAbilityCategory::melee).status==WeaponAbilityStatus::pending_nested_roll); check(preview_weapon_ability(s,WeaponAbilityCategory::ranged,1).status==WeaponAbilityStatus::pending_unverified_route); check(preview_weapon_ability(s,WeaponAbilityCategory::ammunition,100).status==WeaponAbilityStatus::pending_unverified_route);
 invalid([&]{preview_weapon_ability(s,{},1);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,0);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,101);}); invalid([&]{preview_weapon_ability(s,static_cast<WeaponAbilityCategory>(99));});
 s.audit->item_roll=53; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_unsupported); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,1);});
 s.audit->item_roll=81; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_unsupported);
 s.audit->item_roll=54; Kingdom k; Settlement city; city.name="Ability preview"; s.slot_index=1; s.generated_turn=1; s.last_changed_turn=1; city.random_magic_item_stock.push_back(s); k.settlements.push_back(city); const auto before=serialize_kingdom(k); preview_weapon_ability(k.settlements[0].random_magic_item_stock[0],WeaponAbilityCategory::melee,1); check(before==serialize_kingdom(k));
 s.tier="medium"; s.audit->variant="lesser"; s.audit->category_roll=11; s.audit->item_roll=57;
 for(int p=57;p<=68;++p) { s.audit->item_roll=p; for(int r=1;r<=100;++r) {
  auto x=preview_weapon_ability(s,WeaponAbilityCategory::melee,r);
  check(x.status==WeaponAbilityStatus::pending_unverified_route && x.routing_unverified && x.roll==r);
  check(json::parse(x.parent_row_json)==inv.at("pages").at(12).at("tables").at(5).at("rows").at(6));
  check(json::parse(x.parent_provenance_json).at("binding")==parents.at("pairs").at(1).at("parent"));
  check(json::parse(x.parent_provenance_json).at("footnote_review").at("reference")=="references/lesser-medium-ability-graph.md");
  check(json::parse(x.nested_provenance_json).at("footnote_review").at("reference")=="references/lesser-medium-ability-graph.md");
  check(json::parse(x.nested_provenance_json).at("binding")==bindings.at("tables").at(1));
  int matches=0; for(const auto& row:inv.at("pages").at(12).at("tables").at(10).at("rows")) { auto label=row.at("cells").at(0).at("text").get<std::string>(); auto dash=label.find("\xE2\x80\x94"); try { size_t n=0; int lo=std::stoi(label.substr(0,dash),&n); if(n!=(dash==std::string::npos?label.size():dash)) continue; int hi=dash==std::string::npos?lo:std::stoi(label.substr(dash+3)); if(r>=lo && r<=hi) { ++matches; check(json::parse(x.ability_row_json)==row); } } catch(const std::invalid_argument&) {} } check(matches==1);
 }}
 s.audit->item_roll=57; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_weapon_category); check(preview_weapon_ability(s,WeaponAbilityCategory::melee).status==WeaponAbilityStatus::pending_nested_roll);
 for(auto c:{WeaponAbilityCategory::ranged,WeaponAbilityCategory::ammunition}) { auto x=preview_weapon_ability(s,c,1); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.ability_row_json.empty() && x.nested_provenance_json.empty()); }
 invalid([&]{preview_weapon_ability(s,{},1);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,0);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,101);}); invalid([&]{preview_weapon_ability(s,static_cast<WeaponAbilityCategory>(99));});
 for(int p:{56,69}) { s.audit->item_roll=p; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_unsupported); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,1);}); }
 s.audit->item_roll=57; k.settlements[0].random_magic_item_stock[0]=s; const auto medium_before=serialize_kingdom(k); preview_weapon_ability(k.settlements[0].random_magic_item_stock[0],WeaponAbilityCategory::melee,100); check(medium_before==serialize_kingdom(k));
 s.tier="medium"; s.audit->variant="greater"; s.audit->category_roll=11;
 for(int p=23;p<=80;++p) { s.audit->item_roll=p; const int idx=(p>=33 && p<=44)||(p>=57 && p<=68)?10:9; for(int r=1;r<=100;++r) {
  auto x=preview_weapon_ability(s,WeaponAbilityCategory::melee,r); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.routing_unverified && x.roll==r);
  const int parent_index=p<=32?3:p<=44?4:p<=56?5:p<=68?6:7; check(json::parse(x.parent_row_json)==inv.at("pages").at(12).at("tables").at(6).at("rows").at(parent_index));
  check(json::parse(x.parent_provenance_json).at("footnote_review").at("reference")=="references/greater-medium-ability-graph.md");
  check(json::parse(x.nested_provenance_json).at("footnote_review").at("reference")=="references/greater-medium-ability-graph.md");
  check(json::parse(x.parent_provenance_json).at("binding")==parents.at("pairs").at(2).at("parent"));
  check(json::parse(x.nested_provenance_json).at("binding")==bindings.at("tables").at(idx-9));
  int matches=0; for(const auto& row:inv.at("pages").at(12).at("tables").at(idx).at("rows")) { auto label=row.at("cells").at(0).at("text").get<std::string>(); auto dash=label.find("\xE2\x80\x94"); try { size_t n=0; int lo=std::stoi(label.substr(0,dash),&n); if(n!=(dash==std::string::npos?label.size():dash)) continue; int hi=dash==std::string::npos?lo:std::stoi(label.substr(dash+3)); if(r>=lo && r<=hi) { ++matches; check(json::parse(x.ability_row_json)==row); } } catch(const std::invalid_argument&) {} } check(matches==1);
 }}
 s.audit->item_roll=23; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_weapon_category); check(preview_weapon_ability(s,WeaponAbilityCategory::melee).status==WeaponAbilityStatus::pending_nested_roll);
 for(auto c:{WeaponAbilityCategory::ranged,WeaponAbilityCategory::ammunition}) { auto x=preview_weapon_ability(s,c,1); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.ability_row_json.empty()); }
 invalid([&]{preview_weapon_ability(s,{},1);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,0);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,101);}); invalid([&]{preview_weapon_ability(s,static_cast<WeaponAbilityCategory>(99));});
 for(int p:{22,81}) { s.audit->item_roll=p; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_unsupported); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,1);}); }
 s.audit->item_roll=23; k.settlements[0].random_magic_item_stock[0]=s; const auto greater_before=serialize_kingdom(k); preview_weapon_ability(k.settlements[0].random_magic_item_stock[0],WeaponAbilityCategory::melee,1); check(greater_before==serialize_kingdom(k));
 s.tier="major"; s.audit->variant="lesser"; s.audit->category_roll=11;
 for(int p=23;p<=80;++p) { s.audit->item_roll=p;
   if (p >= 69) {
     for(int r=1;r<=100;++r) {
       auto x=preview_weapon_ability(s,WeaponAbilityCategory::melee,r);
       check(x.status==WeaponAbilityStatus::pending_missing_plus4_fragment && x.routing_unverified && x.selected_bonus==4);
       const int pi=p<=32?3:p<=44?4:p<=56?5:p<=68?6:7; check(json::parse(x.parent_row_json)==inv.at("pages").at(12).at("tables").at(7).at("rows").at(pi));
       check(json::parse(x.parent_provenance_json).at("binding")==parents.at("pairs").at(3).at("parent"));
       check(x.nested_provenance_json.empty() && x.ability_row_json.empty());
     }
     continue;
   }
   const int idx=p<=32 || (p>=45 && p<=56) ? 10 : p<=44 ? 11 : 9;
   for(int r=1;r<=100;++r) {
     auto x=preview_weapon_ability(s,WeaponAbilityCategory::melee,r); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.routing_unverified && x.roll==r);
     const int pi=p<=32?3:p<=44?4:p<=56?5:p<=68?6:7; check(json::parse(x.parent_row_json)==inv.at("pages").at(12).at("tables").at(7).at("rows").at(pi));
     check(json::parse(x.parent_provenance_json).at("binding")==parents.at("pairs").at(3).at("parent"));
     check(json::parse(x.parent_provenance_json).at("source_url")==inv.at("pages").at(12).at("url"));
     check(json::parse(x.parent_provenance_json).at("inventory_file_sha256")==parents.at("inventory_file_sha256"));
     check(json::parse(x.nested_provenance_json).at("binding")==bindings.at("tables").at(idx-9));
     check(json::parse(x.nested_provenance_json).at("source_url")==inv.at("pages").at(12).at("url"));
     check(json::parse(x.nested_provenance_json).at("source_response_sha256")==inv.at("pages").at(12).at("sha256"));
     int matches=0; for(const auto& row:inv.at("pages").at(12).at("tables").at(idx).at("rows")) { auto label=row.at("cells").at(0).at("text").get<std::string>(); auto dash=label.find("\xE2\x80\x94"); try { size_t n=0; int lo=std::stoi(label.substr(0,dash),&n); if(n!=(dash==std::string::npos?label.size():dash)) continue; int hi=dash==std::string::npos?lo:std::stoi(label.substr(dash+3)); if(r>=lo && r<=hi) { ++matches; check(json::parse(x.ability_row_json)==row); } } catch(const std::invalid_argument&) {} } check(matches==1);
   }
 }
 s.audit->item_roll=23; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_weapon_category); check(preview_weapon_ability(s,WeaponAbilityCategory::melee).status==WeaponAbilityStatus::pending_nested_roll);
 for(auto c:{WeaponAbilityCategory::ranged,WeaponAbilityCategory::ammunition}) { auto x=preview_weapon_ability(s,c,1); check(x.status==WeaponAbilityStatus::pending_unverified_route && x.ability_row_json.empty() && x.nested_provenance_json.empty()); }
 invalid([&]{preview_weapon_ability(s,{},1);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,0);}); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,101);}); invalid([&]{preview_weapon_ability(s,static_cast<WeaponAbilityCategory>(99));});
 for(int p:{22,81}) { s.audit->item_roll=p; check(preview_weapon_ability(s).status==WeaponAbilityStatus::pending_unsupported); invalid([&]{preview_weapon_ability(s,WeaponAbilityCategory::melee,1);}); }
 s.audit->item_roll=33; k.settlements[0].random_magic_item_stock[0]=s; const auto major_before=serialize_kingdom(k); preview_weapon_ability(k.settlements[0].random_magic_item_stock[0],WeaponAbilityCategory::melee,1); check(major_before==serialize_kingdom(k));
 s.tier="minor"; s.audit->variant="greater"; s.audit->category_roll=5; s.audit->item_roll=54;
 auto bad=s; bad.audit->variant="lesser"; invalid([&]{preview_weapon_ability(bad);}); bad=s; bad.audit.reset(); invalid([&]{preview_weapon_ability(bad);}); bad=s; bad.state="generated"; invalid([&]{preview_weapon_ability(bad);}); bad=s; bad.audit->category_roll=1; invalid([&]{preview_weapon_ability(bad);});
} catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }