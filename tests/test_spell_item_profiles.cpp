#include "pkkm/spell_item_profiles.hpp"
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <iostream>

using namespace pkkm;
using nlohmann::json;

static void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template<class F> static void rejects(F f) {
    try { f(); } catch (const std::exception&) { return; }
    throw std::runtime_error("expected rejection");
}
int main() {
    try {
        json legacy = {{"settlements", {{{"random_magic_item_stock", {{{"item_name", "old"}}}}}}}};
        auto original = legacy;
        check(read_spell_item_profile(legacy) == SpellItemProfile::LegacyUnspecified, "missing selection must be legacy");
        check(legacy == original, "read must not change legacy stock");
        for (auto profile : {SpellItemProfile::LegacyUnspecified, SpellItemProfile::D20PFSRD, SpellItemProfile::UltimateEquipment}) {
            json doc = original;
            write_spell_item_profile(doc, profile);
            check(read_spell_item_profile(json::parse(doc.dump())) == profile, "selection roundtrip");
            check(doc["settlements"] == original["settlements"], "selection must not change stock");
        }
        check(spell_item_profile_name(SpellItemProfile::D20PFSRD) != spell_item_profile_name(SpellItemProfile::UltimateEquipment), "distinct identities");
        for (auto bad : {json(nullptr), json(5), json(""), json("unknown")}) {
            json doc = {{"spell_item_source_profile", bad}};
            rejects([&] { (void)read_spell_item_profile(doc); });
        }
        rejects([] { (void)read_spell_item_profile(json::array()); });
        rejects([] { json doc = json::object(); write_spell_item_profile(doc, static_cast<SpellItemProfile>(99)); });
        std::cout << "spell item profiles passed\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
