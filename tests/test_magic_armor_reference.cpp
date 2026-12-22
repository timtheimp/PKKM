#include "pkkm/magic_armor_reference.hpp"
#include <stdexcept>
#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include "../third_party/nlohmann/json.hpp"
using namespace pkkm;
void require(bool condition) { if (!condition) throw std::runtime_error("armor reference test failed"); }
template<class F> void invalid(F f) { try { f(); } catch (const std::invalid_argument&) { return; } throw std::runtime_error("expected invalid_argument"); }
int main() {
    using json = nlohmann::json;
    const auto root = std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream raw_input(root / "references/magic-item-link-inventory.json");
    std::ifstream binding_input(root / "references/magic-item-armor-bindings.json");
    require(raw_input.good() && binding_input.good());
    json raw, bindings; raw_input >> raw; binding_input >> bindings;
    const ArmorTier tiers[] = {ArmorTier::minor, ArmorTier::minor, ArmorTier::medium, ArmorTier::medium, ArmorTier::major, ArmorTier::major};
    const ArmorVariant variants[] = {ArmorVariant::lesser, ArmorVariant::greater, ArmorVariant::lesser, ArmorVariant::greater, ArmorVariant::lesser, ArmorVariant::greater};
    int checked = 0;
    for (int t=0; t<6; ++t) {
        const auto& binding = bindings.at("bindings").at(t);
        require(binding.at("inventory_table_index") == t+3);
        const auto& rows = raw.at("pages").at(8).at("tables").at(t+3).at("rows");
        require(rows.size() == binding.at("row_cell_text").size());
        for (int roll=1; roll<=100; ++roll) {
            int matches=0;
            for (std::size_t i=1; i<rows.size(); ++i) {
                const auto& cells=rows.at(i).at("cells");
                if (cells.size()<2) continue;
                auto text=cells.at(0).at("text").get<std::string>();
                auto sep=text.find("—");
                if (sep==std::string::npos) continue;
                int lo=std::stoi(text.substr(0,sep)), hi=std::stoi(text.substr(sep+3));
                if (roll<lo || roll>hi) continue;
                ++matches; auto result=lookup_armor_parent(tiers[t],variants[t],roll);
                require(result.row.minimum==lo && result.row.maximum==hi && result.row.row_index==static_cast<int>(i) && result.row.roll==roll);
                require(result.row.name==cells.at(1).at("text") && json::parse(result.row.provenance_json)==rows.at(i));
                require(binding.at("row_cell_text").at(i).at(0)==text && binding.at("row_cell_text").at(i).at(1)==result.row.name);
                auto provenance=json::parse(result.provenance_json);
                require(provenance.at("binding")==binding && provenance.at("source_url")==bindings.at("source_url"));
                ++checked;
            }
            require(matches==1);
        }
    }
    require(checked==600);
    invalid([]{ lookup_armor_parent(ArmorTier::minor,ArmorVariant::lesser,0); });
    invalid([]{ lookup_armor_parent(ArmorTier::minor,ArmorVariant::lesser,101); });
    invalid([]{ lookup_armor_parent(static_cast<ArmorTier>(42),ArmorVariant::lesser,1); });
    invalid([]{ lookup_armor_parent(ArmorTier::minor,static_cast<ArmorVariant>(42),1); });
    std::ifstream input(std::filesystem::path(__FILE__).parent_path().parent_path() / "references/magic-item-armor-review.json");
    require(input.good());
    json inventory; input >> inventory;
    auto metadata = json::parse(resolve_greater_major_armor(1, ArmorChoice::armor).provenance_json);
    require(metadata.at("preserved_non_rolled_rows_reference").at("path") == "references/magic-item-armor-review.json");
    auto refs = metadata.at("preserved_non_rolled_rows_reference").at("nodes");
    for (const auto& node : inventory.at("nodes")) {
        auto id = node.at("id").get<std::string>();
        json expected = json::array();
        for (const auto& row : node.at("rows")) {
            const auto& condition = row.at("condition");
            if (condition.at("type") != "d100") { expected.push_back(row.at("row_index")); continue; }
            int lo = condition.at("min"), hi = condition.at("max");
            for (int roll = lo; roll <= hi; ++roll) {
                auto result = id == "greater-major-armor-or-shield"
                    ? resolve_greater_major_armor(roll, ArmorChoice::armor)
                    : resolve_greater_major_armor(81, ArmorChoice::armor, roll);
                const auto& actual = id == "greater-major-armor-or-shield" ? result.parent : result.item;
                require(actual.row_index == row.at("row_index") && actual.minimum == lo && actual.maximum == hi && actual.roll == roll);
                require(json::parse(actual.provenance_json) == row);
                const auto& cells = row.at("source_row").at("cells");
                require(actual.name == cells.at(1).at("text"));
                if (id == "greater-major-specific-armor") {
                    require(actual.price_gp == cells.at(2).at("text") && actual.source_code == cells.at(3).at("text"));
                }
            }
        }
        require(refs.at(id) == expected);
    }
    require(refs.at("greater-major-armor-or-shield") == json::array({14}));
    require(refs.at("greater-major-specific-armor") == json::array({5, 7, 15}));
    const int parent_bounds[][2] = {{1,10},{11,20},{21,30},{31,38},{39,46},{47,51},{52,59},{60,67},{68,71},{72,74},{75,77},{78,80},{81,100}};
    for (int i=0;i<13;++i) for (int roll : parent_bounds[i]) for (auto choice : {ArmorChoice::armor,ArmorChoice::shield}) {
        auto r=resolve_greater_major_armor(roll,choice);
        require(r.choice==choice && r.parent.row_index==i+1 && r.parent.minimum==parent_bounds[i][0] && r.parent.maximum==parent_bounds[i][1] && r.parent.roll==roll);
        require(!r.parent.provenance_json.empty() && r.provenance_json.find("d13fe2df7765a263")!=std::string::npos);
        require(r.status==(i<12 ? ArmorResolutionStatus::unresolved_other_branch : choice==ArmorChoice::armor ? ArmorResolutionStatus::requires_specific_armor_roll : ArmorResolutionStatus::requires_specific_shield_roll));
        require(!r.unresolved.empty());
    }
    const int item_bounds[][3]={{1,10,1},{11,14,2},{15,24,3},{25,28,4},{29,32,6},{33,38,8},{39,42,9},{43,48,10},{49,52,11},{53,58,12},{59,64,13},{65,70,14},{71,76,16},{77,82,17},{83,88,18},{89,96,19},{97,100,20}};
    for (const auto& b : item_bounds) for (int roll : {b[0],b[1]}) {
        auto r=resolve_greater_major_armor(100,ArmorChoice::armor,roll);
        require(r.status==ArmorResolutionStatus::specific_armor && r.item.row_index==b[2] && r.item.minimum==b[0] && r.item.maximum==b[1] && r.item.roll==roll);
        require(!r.item.name.empty() && !r.item.price_gp.empty() && r.item.source_code=="PZO1123" && r.item.provenance_json.find("literal_link")!=std::string::npos && !r.unresolved.empty());
        if (b[2]==12) require(r.unresolved.find("giant_type_choice")!=std::string::npos);
    }
    auto first=resolve_greater_major_armor(81,ArmorChoice::armor,1);
    require(first.item.name=="Breastplate of command" && first.item.price_gp=="25,400");
    for (int x : {-1,0,101,1000}) { invalid([&]{resolve_greater_major_armor(x,ArmorChoice::armor);}); invalid([&]{resolve_greater_major_armor(81,ArmorChoice::armor,x);}); }
    invalid([]{resolve_greater_major_armor(81,static_cast<ArmorChoice>(42));});
    invalid([]{resolve_greater_major_armor(80,ArmorChoice::armor,1);});
    for (int roll : {0, 101}) invalid([&]{resolve_greater_major_armor(81,ArmorChoice::shield,roll);});
    invalid([]{resolve_greater_major_armor(80,ArmorChoice::shield,1);});
    std::cout << "magic armor reference tests passed\n";
}
