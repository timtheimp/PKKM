#pragma once
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
namespace pkkm {
// Explicit caller-selected captured table only; no routing or state mutation.
inline nlohmann::json wondrous_slotless_reference(const std::string& tier, int roll) {
    if (roll < 1 || roll > 100) throw std::invalid_argument("roll must be between 1 and 100");
    static const nlohmann::json tables = [] {
        const char* chunks[] = {
#include "pkkm/wondrous_slotless_data.inc"
        };
        std::string encoded;
        for (const auto* chunk : chunks) encoded += chunk;
        return nlohmann::json::parse(encoded);
    }();
    const auto it = tables.find(tier);
    if (it == tables.end()) throw std::invalid_argument("unsupported slotless tier");
    auto result = it->at("metadata");
    result["roll"] = roll;
    const int index = it->at("index").at(roll - 1).get<int>();
    result["status"] = index < 0 ? "pending_source_gap" : "captured_row";
    result["row"] = index < 0 ? nlohmann::json(nullptr) : it->at("rows").at(index);
    return result;
}
}
