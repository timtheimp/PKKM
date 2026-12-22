#include "pkkm/wondrous_type_reference.hpp"
#include <iostream>
#include <stdexcept>
int main() {
    for (int roll = 1; roll <= 100; ++roll) {
        const auto r = pkkm::wondrous_type_reference(roll);
        std::cout << roll << '\t' << r.range << '\t' << r.item << '\t' << r.fragment << '\t' << r.fragment_status << '\t' << r.source_url << '\t' << r.table_heading << '\t' << r.table_index << '\t' << r.inventory_sha256 << '\t' << r.response_sha256 << '\t' << r.table_sha256 << '\n';
    }
    for (int roll : {0, 101}) {
        try { (void)pkkm::wondrous_type_reference(roll); return 1; }
        catch (const std::invalid_argument&) {}
    }
}
