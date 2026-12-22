#pragma once
#include <optional>
#include <string>

namespace pkkm {
enum class ArmorChoice { armor, shield };
enum class ArmorResolutionStatus { unresolved_other_branch, unresolved_specific_shield, requires_specific_armor_roll, specific_armor, requires_specific_shield_roll, specific_shield };
struct ArmorReferenceRow {
    int minimum = 0, maximum = 0, row_index = 0, roll = 0;
    std::string name, price_gp, source_code;
    // Exact captured review row, including literal links, conditions and flags.
    std::string provenance_json;
};
struct ArmorResolution {
    ArmorChoice choice;
    ArmorResolutionStatus status;
    ArmorReferenceRow parent, item;
    // Identifies the snapshot and records the independently observed, conditional binding.
    std::string provenance_json;
    std::string unresolved;
    // Separate table-level bindings; provenance_json retains legacy semantics.
    std::string parent_provenance_json, nested_provenance_json;
};
enum class ArmorTier { minor, medium, major };
enum class ArmorVariant { lesser, greater };
// Parent-only lookup; no inferred routing, price calculation, or item effects.
// Captured web tables are not independently compared to any book printing.
struct ArmorParentReference { ArmorReferenceRow row; std::string provenance_json; };
ArmorParentReference lookup_armor_parent(ArmorTier tier, ArmorVariant variant, int roll);
ArmorResolution resolve_greater_major_armor(int parent_roll, ArmorChoice choice,
                                            std::optional<int> item_roll = std::nullopt);
}
