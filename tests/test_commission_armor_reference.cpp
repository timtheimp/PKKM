#include "pkkm/commission_armor_reference.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

static void require(bool condition) {
    if (!condition) { std::cerr << "commission armor reference failure\n"; std::exit(1); }
}
int main(int argc, char** argv) {
    require(argc == 2);
    std::ifstream input(argv[1]);
    require(input.good());
    nlohmann::json capture; input >> capture;
    const std::string url = "https://www.d20pfsrd.com/magic-items/magic-armor/";
    bool found = false;
    for (const auto& page : capture.at("pages")) {
        if (page.at("url") != url) continue;
        const auto& table = page.at("tables").at(2);
        require(table.at("rows").at(0).at("cells").at(0).at("text") == "Armor or Shield Bonus");
        require(table.at("rows").at(0).at("cells").at(1).at("text") == "Base Price");
        for (int bonus = 1; bonus <= 5; ++bonus) {
            auto result = pkkm::commission_armor_enhancement_reference(bonus);
            const auto& cells = table.at("rows").at(bonus).at("cells");
            std::string price = cells.at(1).at("text").get<std::string>();
            price.erase(std::remove(price.begin(), price.end(), ','), price.end());
            require(cells.at(0).at("text") == "+" + std::to_string(bonus));
            require(result.enhancement_bonus == bonus && result.base_price_gp == std::stoi(price));
            require(result.source_url == url && result.source_sha256 == page.at("sha256").get<std::string>());
            require(result.captured_at_utc == capture.at("captured_at_utc").get<std::string>());
            require(result.table_index == 2 && result.row_index == bonus);
            require(result.captured_heading == table.at("heading").get<std::string>());
        }
        found = true;
    }
    require(found);
    for (int bonus : {std::numeric_limits<int>::min(), -1, 0, 6, 10, std::numeric_limits<int>::max()}) {
        try { (void)pkkm::commission_armor_enhancement_reference(bonus); }
        catch (const std::invalid_argument&) { continue; }
        require(false);
    }
}
