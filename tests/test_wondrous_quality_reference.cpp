#include "pkkm/wondrous_quality_reference.hpp"
#ifdef NDEBUG
#error Wondrous quality checks must run in Release builds
#endif
#include <cassert>
#include <stdexcept>

int main() {
    using namespace pkkm;
    for (int roll = 1; roll <= 100; ++roll) {
        auto result = wondrous_quality_reference(roll, false);
        assert(result == (roll == 1 ? WondrousQuality::intelligent : roll <= 31 ? WondrousQuality::clue : WondrousQuality::no_special_qualities));
        auto charged = wondrous_quality_reference(roll, true);
        assert(charged == (roll == 1 ? WondrousQuality::charged_intelligence_unresolved : result));
    }
    for (int roll : {0, 101}) {
        bool rejected = false;
        try { (void)wondrous_quality_reference(roll, false); } catch (const std::invalid_argument&) { rejected = true; }
        assert(rejected);
    }
}
