#include "pkkm/wondrous_body_reference.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

int main() {
    for (const auto* tier : {"lesser-minor", "greater-minor", "lesser-medium", "greater-medium", "lesser-major", "greater-major"})
        for (int roll = 1; roll <= 100; ++roll)
            std::cout << pkkm::wondrous_body_reference(tier, roll).dump(-1, ' ', false) << '\n';
    for (const auto& input : {std::pair<std::string,int>{"invalid",1}, {"lesser-minor",0}, {"lesser-minor",101}}) {
        try { (void)pkkm::wondrous_body_reference(input.first, input.second); return 1; }
        catch (const std::invalid_argument&) {}
    }
}
