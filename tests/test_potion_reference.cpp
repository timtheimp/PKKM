#include "pkkm/potion_reference.hpp"
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

static void require(bool value) { if (!value) { std::cerr << "potion reference failure\n"; std::exit(1); } }
template<class F> static void invalid(F f) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    require(false);
}
int main(int argc, char** argv) {
    using namespace pkkm;
    require(argc == 2);
    std::ifstream input(argv[1]);
    require(input.good());
    nlohmann::json capture; input >> capture;
    const std::string url = "https://www.d20pfsrd.com/magic-items/potions/";
    bool found = false;
    for (const auto& page : capture.at("pages")) {
        if (page.at("url") != url) continue;
        const auto& rows = page.at("tables").at(0).at("rows");
        require(rows.at(0).at("cells").at(3).at("text") == "Spell Level");
        require(rows.at(0).at("cells").at(4).at("text") == "Caster Level");
        const PotionTier tiers[] = {PotionTier::Minor, PotionTier::Medium, PotionTier::Major};
        for (int col = 0; col < 3; ++col) {
            int seen[101] = {};
            for (size_t i = 1; i < rows.size(); ++i) {
                const auto& cells = rows.at(i).at("cells");
                std::string range = cells.at(col).at("text").get<std::string>();
                if (range == "\xe2\x80\x94") continue;
                auto dash = range.find("\xe2\x80\x93");
                require(dash != std::string::npos);
                int first = std::stoi(range.substr(0, dash));
                int last = std::stoi(range.substr(dash + 3));
                int level = std::stoi(cells.at(3).at("text").get<std::string>());
                int caster = std::stoi(cells.at(4).at("text").get<std::string>());
                require(first >= 1 && last <= 100 && first <= last);
                for (int roll = first; roll <= last; ++roll) {
                    ++seen[roll];
                    auto result = resolve_potion_spell_level(SpellItemProfile::D20PFSRD, tiers[col], roll);
                    require(result.spell_level == level && result.caster_level == caster);
                    require(result.spell_selection_required);
                    require(result.source_url == page.at("url").get<std::string>());
                }
            }
            for (int roll = 1; roll <= 100; ++roll) require(seen[roll] == 1);
        }
        found = true;
    }
    require(found);
    for (int roll : {0, -1, 101}) invalid([&] { resolve_potion_spell_level(SpellItemProfile::D20PFSRD, PotionTier::Minor, roll); });
    invalid([] { resolve_potion_spell_level(SpellItemProfile::LegacyUnspecified, PotionTier::Minor, 1); });
    try { resolve_potion_spell_level(SpellItemProfile::UltimateEquipment, PotionTier::Minor, 1); require(false); }
    catch (const std::invalid_argument& e) { require(std::string(e.what()).find("Ultimate Equipment spell-level data is not independently verified; select d20PFSRD") != std::string::npos); }
    invalid([] { resolve_potion_spell_level(SpellItemProfile::D20PFSRD, static_cast<PotionTier>(99), 1); });
}
