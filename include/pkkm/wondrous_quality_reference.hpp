#pragma once

#include <stdexcept>

namespace pkkm {
// Caller-selected reference only; this does not roll or change an item.
enum class WondrousQuality {
    intelligent,
    clue,
    no_special_qualities,
    charged_intelligence_unresolved
};

inline WondrousQuality wondrous_quality_reference(int roll, bool has_charges) {
    if (roll < 1 || roll > 100) throw std::invalid_argument("roll must be between 1 and 100");
    if (roll == 1) return has_charges ? WondrousQuality::charged_intelligence_unresolved : WondrousQuality::intelligent;
    if (roll <= 31) return WondrousQuality::clue;
    return WondrousQuality::no_special_qualities;
}
}
