#include "pkkm/kingdom.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace pkkm;

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<class F> static void rejects(F f, const char* message) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        SettlementMagicItemStock stock;
        stock.tier = "minor"; stock.slot_index = 1; stock.state = "manual_resolution";
        stock.source_table = "Armor and shields";
        stock.audit = SettlementMagicItemAudit{42, 1, "Armor and shields", "greater", 81,
            "d20pfsrd-all-captured", "mt19937_64-std-uniform-int-distribution-two-stream-v1"};
        stock.source_validation_identity = "armor-source-category-v1";
        Kingdom k; Settlement city; city.name = "Divergence";
        city.random_magic_item_history.push_back(stock); k.settlements.push_back(city);

        rejects([&] { validate_random_magic_item_audit_category(stock.tier, *stock.audit); },
                "injected current validator did not diverge");
        validate(k);
        const auto bytes = serialize_kingdom(k);
        require(bytes.find("armor-source-category-v1") != std::string::npos, "missing saved identity");
        require(argc == 2, "expected scratch save path");
        save(k, argv[1]);
        auto loaded = load(argv[1]);
        require(loaded.settlements.at(0).random_magic_item_history.at(0).source_validation_identity == "armor-source-category-v1", "identity lost on load");
        validate(loaded);
        auto bad = k;
        bad.settlements[0].random_magic_item_history[0].audit->category_roll = 5;
        rejects([&] { validate(bad); }, "frozen v1 accepted invalid armor category roll");
        auto legacy = k;
        legacy.settlements[0].random_magic_item_history[0].source_validation_identity.clear();
        rejects([&] { validate(legacy); }, "unversioned history ignored current validator");
        auto current = legacy;
        auto& historical = current.settlements[0].random_magic_item_history[0];
        historical.audit->category = "Weapons"; historical.source_table = "Weapons";
        validate(current);
        current.settlements[0].random_magic_item_stock.push_back(historical);
        validate(current);
        current.settlements[0].random_magic_item_stock[0].audit->category = "Armor and shields";
        rejects([&] { validate(current); }, "unversioned active stock ignored current validator");
        std::cout << "PASS: frozen archived v1 survives changed current category validator; invalid v1 rejected; unversioned history and active stock follow current validator\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n'; return 1;
    }
}
