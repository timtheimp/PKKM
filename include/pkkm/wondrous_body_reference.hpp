#pragma once

#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

namespace pkkm {
// Read-only lookup in one caller-selected captured body table. No routing or mutation.
inline nlohmann::json wondrous_body_reference(const std::string& tier, int roll) {
    if (roll < 1 || roll > 100) throw std::invalid_argument("roll must be between 1 and 100");
    static const nlohmann::json tables = [] {
        const char* chunks[] = {
#include "pkkm/wondrous_body_data.inc"
        };
        std::string encoded;
        for (const auto* chunk : chunks) encoded += chunk;
        return nlohmann::json::parse(encoded);
    }();
    const auto it = tables.find(tier);
    if (it == tables.end()) throw std::invalid_argument("unsupported body tier");
    auto result = it->at("metadata");
    result["roll"] = roll;
    result["row"] = it->at("rows").at(it->at("index").at(roll - 1).get<std::size_t>());
    return result;
}
}
