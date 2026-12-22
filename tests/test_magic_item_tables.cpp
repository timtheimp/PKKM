#ifdef NDEBUG
#undef NDEBUG
#endif
#include "pkkm/magic_item_tables.hpp"
#include <iostream>
#include <tuple>
#include <cassert>
#include <stdexcept>

using namespace pkkm;

void test_load_tables() {
    auto tables = load_magic_item_tables();
    assert(!tables.empty());
    assert(tables.front().capture_profile == "d20pfsrd-magic-item-tables-v1");
    assert(tables.front().verification_status == "capture-unverified");
    const auto nested = load_metamagic_rod_tables();
    assert(nested.size() == 3);
    const auto one = lookup_metamagic_rod_roll(nested, "d20pfsrd-magic-item-tables-v1", 1, 4);
    assert(one && one->name == "Bouncing spell" && one->low == 1 && one->high == 4 && one->source_code == "PRG:UE");
    assert(lookup_metamagic_rod_roll(nested, "d20pfsrd-magic-item-tables-v1", 1, 5)->name == "Disruptive spell");
    assert(lookup_metamagic_rod_roll(nested, "d20pfsrd-magic-item-tables-v1", 2, 100)->name == "Thundering spell");
    assert(lookup_metamagic_rod_roll(nested, "d20pfsrd-magic-item-tables-v1", 3, 100)->name == "Widen Spell");
    assert(!lookup_metamagic_rod_roll(nested, "ultimate-equipment-book", 1, 1));
    assert(!lookup_metamagic_rod_roll(nested, "d20pfsrd-magic-item-tables-v1", 4, 1));
    auto invalid_nested = nested;
    invalid_nested[0].entries[0].low = 2;
    assert(!lookup_metamagic_rod_roll(invalid_nested, "d20pfsrd-magic-item-tables-v1", invalid_nested[0].spell_level, 2));
    invalid_nested = nested; invalid_nested.push_back(nested[0]);
    assert(!lookup_metamagic_rod_roll(invalid_nested, "d20pfsrd-magic-item-tables-v1", nested[0].spell_level, 1));

    const auto preview = preview_metamagic_rod(tables, nested, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 2, 4);
    assert(preview && preview->parent.entry.name == "Metamagic (+1 spell level), minor"
        && preview->spell_level == 1 && preview->nested_roll == 4 && preview->nested.name == "Bouncing spell"
        && preview->nested.source_code == "PRG:UE" && !preview->nested_source_url.empty());
    assert(!preview_metamagic_rod(tables, nested, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 1, 4));
    assert(!preview_metamagic_rod(tables, nested, "ultimate-equipment-book", "lesser-medium", 2, 4));
    assert(!preview_metamagic_rod(tables, nested, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 2, 0));
    auto incomplete_preview = nested;
    incomplete_preview[0].entries[0].low = 2;
    assert(!preview_metamagic_rod(tables, incomplete_preview, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 2, 4));
    auto duplicated_preview = nested;
    duplicated_preview.push_back(nested[0]);
    assert(!preview_metamagic_rod(tables, duplicated_preview, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 2, 4));
    const std::vector<std::tuple<std::string, int, int>> preview_cases = {
        {"lesser-medium",34,1}, {"lesser-medium",71,2}, {"lesser-medium",86,1},
        {"greater-medium",55,3}, {"lesser-major",27,1}, {"lesser-major",70,2},
        {"greater-major",26,3}, {"greater-major",57,2}, {"greater-major",95,3}};
    for (const auto& [tier, roll, level] : preview_cases) {
        const auto value = preview_metamagic_rod(tables, nested, "d20pfsrd-magic-item-tables-v1", tier, roll, 100);
        assert(value && value->spell_level == level && value->nested_roll == 100);
    }
    auto wrong_source = nested;
    wrong_source[0].source_url = "https://example.invalid/";
    assert(!preview_metamagic_rod(tables, wrong_source, "d20pfsrd-magic-item-tables-v1", "lesser-medium", 2, 4));

    // Test rod lookup
    auto rod = lookup_magic_item_roll(tables, MagicItemTableType::Rod, "lesser-medium", 1);
    assert(rod.name == "Metamagic, merciful, minor");
    assert(rod.price_gp == "1,500");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Rod, "lesser-medium", 2).name == "Metamagic (+1 spell level), minor");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Rod, "lesser-medium", 35).price_gp == "5,000");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Rod, "lesser-medium", 82).name == "Metamagic (+1 spell level), normal");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Rod, "lesser-medium", 100).name == "Rod of cancellation");

    // Test ring lookup
    auto ring = lookup_magic_item_roll(tables, MagicItemTableType::Ring, "lesser-minor", 1);
    assert(ring.name == "Dungeon ring, prisoner\xE2\x80\x99s");
    assert(ring.price_gp == "250");

    // Test staff lookup
    auto staff = lookup_magic_item_roll(tables, MagicItemTableType::Staff, "lesser-medium", 1);
    assert(staff.name == "Staff of blessed relief");
    assert(staff.price_gp == "7,200");

    const auto captured = lookup_source_aware_magic_item_roll(tables, "d20pfsrd-magic-item-tables-v1",
        MagicItemTableType::Ring, "lesser-minor", 1);
    assert(captured && captured->entry.name == ring.name && captured->entry.source_code == ring.source_code);
    assert(captured->capture_profile == "d20pfsrd-magic-item-tables-v1" && !captured->source_url.empty());
    assert(captured->verification_status == "capture-unverified");
    assert(!lookup_source_aware_magic_item_roll(tables, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "lesser-minor", 0));
    assert(!lookup_source_aware_magic_item_roll(tables, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "lesser-minor", 101));
    assert(!lookup_source_aware_magic_item_roll(tables, "ultimate-equipment-book", MagicItemTableType::Ring, "lesser-minor", 1));
    assert(!lookup_source_aware_magic_item_roll(tables, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Staff, "unknown", 1));
    std::vector<MagicItemTable> ambiguous{{MagicItemTableType::Ring, "test", "capture", {{100, "One", "1", "PRG:UE"}}}};
    ambiguous[0].capture_profile = "d20pfsrd-magic-item-tables-v1";
    ambiguous[0].verification_status = "capture-unverified";
    ambiguous.push_back(ambiguous.front());
    assert(!lookup_source_aware_magic_item_roll(ambiguous, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "test", 1));
    ambiguous.pop_back(); ambiguous[0].entries[0].source_code.clear();
    assert(!lookup_source_aware_magic_item_roll(ambiguous, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "test", 1));
    ambiguous[0].entries[0].source_code = "CRB"; ambiguous[0].entries[0].max_roll = 99;
    assert(!lookup_source_aware_magic_item_roll(ambiguous, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "test", 1));
    ambiguous[0].entries[0].max_roll = 100; ambiguous[0].capture_profile = "different-capture";
    assert(!lookup_source_aware_magic_item_roll(ambiguous, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "test", 1));
    ambiguous[0].capture_profile = "d20pfsrd-magic-item-tables-v1"; ambiguous[0].verification_status.clear();
    assert(!lookup_source_aware_magic_item_roll(ambiguous, "d20pfsrd-magic-item-tables-v1", MagicItemTableType::Ring, "test", 1));

    // Boundaries from the captured d20PFSRD lesser-major staff table.
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Staff, "lesser-major", 33).name == "Staff of electricity");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Staff, "lesser-major", 36).name == "Staff of electricity");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Staff, "lesser-major", 94).name == "Animate staff");
    assert(lookup_magic_item_roll(tables, MagicItemTableType::Staff, "lesser-major", 100).name == "Staff of revelations");

    std::cout << "All magic_item_tables tests passed!\n";
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--expect-invalid") {
        try {
            (void)load_magic_item_tables();
        } catch (const std::exception& error) {
            std::cout << "Rejected invalid table: " << error.what() << '\n';
            return 0;
        }
        std::cerr << "Invalid roll bounds were accepted\n";
        return 1;
    }
    if (argc == 2) {
        const auto tables = load_magic_item_tables();
        const auto item = lookup_magic_item_roll(tables, MagicItemTableType::Ring, "lesser-minor", 1);
        if (item.name != argv[1]) {
            std::cerr << "Expected executable-adjacent table entry, got: " << item.name << '\n';
            return 1;
        }
        return 0;
    }
    test_load_tables();
    return 0;
}