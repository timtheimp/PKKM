#pragma once
#include <stdexcept>

namespace pkkm {
// Explicit caller-selected reference; fragments are observations, never routes.
struct WondrousTypeReference {
    const char* range;
    const char* item;
    const char* fragment;
    const char* fragment_status;
    const char* source_url;
    const char* table_heading;
    int table_index;
    const char* inventory_sha256;
    const char* response_sha256;
    const char* table_sha256;
};
inline WondrousTypeReference wondrous_type_reference(int roll) {
    if (roll < 1 || roll > 100) throw std::invalid_argument("roll must be between 1 and 100");
    struct Row { int end; const char* range; const char* item; const char* fragment; bool broken; };
    static constexpr Row rows[] = {
        {6,"01\xE2\x80\x93" "06","Belts","#table-belt-slot-wondrous-items",false},
        {12,"07\xE2\x80\x93" "12","Body","#table-body-slot-wondrous-items",false},
        {17,"13\xE2\x80\x93" "17","Chest","#table-chest-slot-wondrous-items",false},
        {22,"18\xE2\x80\x93" "22","Eyes","#table-eyes-slot-wondrous-items",false},
        {28,"23\xE2\x80\x93" "28","Feet","#table-feet-slot-wondrous-items",false},
        {34,"29\xE2\x80\x93" "34","Hands","#table-hands-slot-wondrous-items",true},
        {41,"35\xE2\x80\x93" "41","Head","#table-head-slot-wondrous-items",false},
        {47,"42\xE2\x80\x93" "47","Headband","#table-headband-slot-wondrous-items",false},
        {54,"48\xE2\x80\x93" "54","Neck","#table-neck-slot-wondrous-items",false},
        {61,"55\xE2\x80\x93" "61","Shoulders","#table-shoulders-slot-wondrous-items",false},
        {67,"62\xE2\x80\x93" "67","Wrists","#table-wrist-slot-wondrous-items",true},
        {100,"68\xE2\x80\x93" "100","Slotless","#table-slotless-wondrous-items",false}
    };
    for (const auto& row : rows) if (roll <= row.end) return {
        row.range, row.item, row.fragment, row.broken ? "broken_fragment" : "verified_fragment",
        "https://www.d20pfsrd.com/magic-items/wondrous-items/", "Table: Wondrous Item Types", 2,
        "001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66",
        "1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5",
        "dd0ee14c670734de2c3e3082f9338b09cfb9a9422bd1facbdc2edde3e6caef89"};
    throw std::logic_error("incomplete wondrous type reference");
}
}
