#pragma once
#include "pkkm/spell_item_profiles.hpp"
#include <string>
#include <optional>
#include <vector>

namespace pkkm {

enum class MagicItemTableType { Rod, Ring, Staff };

struct MagicItemTableEntry {
    int max_roll;
    std::string name;
    std::string price_gp;
    std::string source_code;
};

struct MagicItemTable {
    MagicItemTableType type;
    std::string tier_label;
    std::string source_url;
    std::vector<MagicItemTableEntry> entries;
    std::string capture_profile;
    std::string verification_status;
};

struct SourceAwareMagicItemResult {
    MagicItemTableEntry entry;
    std::string capture_profile;
    std::string source_url;
    std::string verification_status;
};

struct MetamagicRodRow {
    int low, high;
    std::string name, source_code;
};
struct MetamagicRodTable {
    int spell_level;
    std::string capture_profile, verification_status, source_url;
    std::vector<MetamagicRodRow> entries;
};
std::vector<MetamagicRodTable> load_metamagic_rod_tables();
std::optional<MetamagicRodRow> lookup_metamagic_rod_roll(
    const std::vector<MetamagicRodTable>& tables, const std::string& capture_profile,
    int spell_level, int roll);

struct MetamagicRodPreview {
    SourceAwareMagicItemResult parent;
    int spell_level;
    int nested_roll;
    MetamagicRodRow nested;
    std::string nested_source_url;
};
// Read-only capture lookup; the caller supplies both rolls. No item is generated.
std::optional<MetamagicRodPreview> preview_metamagic_rod(
    const std::vector<MagicItemTable>& parents, const std::vector<MetamagicRodTable>& nested,
    const std::string& capture_profile, const std::string& tier_label, int parent_roll, int nested_roll);

// This identifies a d20PFSRD capture, not independent Ultimate Equipment book parity.
// Returns no result for unsupported profiles, ambiguous/incomplete tables or unknown row sources.
std::optional<SourceAwareMagicItemResult> lookup_source_aware_magic_item_roll(
    const std::vector<MagicItemTable>& tables, const std::string& capture_profile,
    MagicItemTableType type, const std::string& tier_label, int roll);

// Load the magic-item-tables.json manifest at runtime.
// Throws if the file is missing or malformed.
std::vector<MagicItemTable> load_magic_item_tables();

// Look up a roll in a specific table; returns the matching entry.
// Throws if the table is not found or the roll is out of range.
MagicItemTableEntry lookup_magic_item_roll(const std::vector<MagicItemTable>& tables,
                                            MagicItemTableType type, const std::string& tier_label, int roll);

// Format a human-readable summary for the native preview dialog.
std::string format_magic_item_table_reference(const MagicItemTable& table, const MagicItemTableEntry& entry);

} // namespace pkkm