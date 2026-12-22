#include "pkkm/magic_item_tables.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <utility>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace pkkm {

static std::filesystem::path magic_item_tables_path() {
    std::filesystem::path executable;
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size())
        throw std::runtime_error("Cannot determine executable path for magic-item tables");
    buffer.resize(length);
    executable = std::filesystem::path(buffer);
#elif defined(__linux__)
    std::error_code error;
    executable = std::filesystem::read_symlink("/proc/self/exe", error);
    if (error) throw std::runtime_error("Cannot determine executable path for magic-item tables");
#else
    throw std::runtime_error("Executable path for magic-item tables is unsupported on this platform");
#endif
    const auto path = executable.parent_path() / "magic-item-tables.json";
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("magic-item-tables.json not found");
    }
    return path;
}

std::vector<MagicItemTable> load_magic_item_tables() {
    std::ifstream f(magic_item_tables_path());
    if (!f.good()) throw std::runtime_error("cannot open magic-item-tables.json");
    auto data = nlohmann::json::parse(f);
    std::vector<MagicItemTable> result;
    if (!data.contains("tables") || !data.at("tables").is_object()) {
        throw std::runtime_error("magic-item-tables.json missing 'tables' object");
    }
    for (const auto& [type_str, tiers] : data.at("tables").items()) {
        MagicItemTableType type;
        if (type_str == "rods") type = MagicItemTableType::Rod;
        else if (type_str == "rings") type = MagicItemTableType::Ring;
        else if (type_str == "staves") type = MagicItemTableType::Staff;
        else continue;
        for (const auto& [tier_label, entries] : tiers.items()) {
            MagicItemTable table;
            table.type = type;
            table.tier_label = tier_label;
            table.source_url = "https://www.d20pfsrd.com/magic-items/" + type_str + "/";
            if (data.contains("capture")) {
                const auto& capture = data.at("capture");
                if (!capture.is_object()) throw std::runtime_error("Invalid magic-item capture metadata");
                table.capture_profile = capture.at("profile").get<std::string>();
                table.verification_status = capture.at("verification_status").get<std::string>();
            }
            int previous_max_roll = 0;
            for (const auto& entry : entries) {
                MagicItemTableEntry e;
                e.max_roll = entry.at("max_roll").get<int>();
                if (e.max_roll <= previous_max_roll || e.max_roll > 100)
                    throw std::runtime_error("Invalid d100 roll bounds in " + type_str + "/" + tier_label);
                previous_max_roll = e.max_roll;
                e.name = entry.at("name").get<std::string>();
                e.price_gp = entry.at("price_gp").get<std::string>();
                e.source_code = entry.at("source").get<std::string>();
                table.entries.push_back(e);
            }
            result.push_back(table);
        }
    }
    return result;
}

std::vector<MetamagicRodTable> load_metamagic_rod_tables() {
    std::ifstream input(magic_item_tables_path());
    if (!input) throw std::runtime_error("cannot open magic-item-tables.json");
    const auto data = nlohmann::json::parse(input);
    if (!data.contains("metamagic_rod_tables")) return {};
    const auto& groups = data.at("metamagic_rod_tables");
    if (!groups.is_object()) throw std::runtime_error("Invalid metamagic rod tables");
    std::vector<MetamagicRodTable> result;
    for (int level = 1; level <= 3; ++level) {
        const auto key = "+" + std::to_string(level);
        if (!groups.contains(key)) continue;
        const auto& rows = groups.at(key);
        if (!rows.is_array()) throw std::runtime_error("Invalid metamagic rod table rows");
        MetamagicRodTable table{level, {}, {}, "https://www.d20pfsrd.com/magic-items/rods/", {}};
        if (data.contains("capture")) {
            const auto& capture = data.at("capture");
            table.capture_profile = capture.at("profile").get<std::string>();
            table.verification_status = capture.at("verification_status").get<std::string>();
        }
        for (const auto& row : rows)
            table.entries.push_back({row.at("low").get<int>(), row.at("high").get<int>(),
                row.at("name").get<std::string>(), row.at("source").get<std::string>()});
        result.push_back(std::move(table));
    }
    return result;
}

std::optional<MetamagicRodRow> lookup_metamagic_rod_roll(
    const std::vector<MetamagicRodTable>& tables, const std::string& capture_profile,
    int spell_level, int roll) {
    if (capture_profile != "d20pfsrd-magic-item-tables-v1" || spell_level < 1 || spell_level > 3 || roll < 1 || roll > 100)
        return std::nullopt;
    const MetamagicRodTable* selected = nullptr;
    for (const auto& table : tables) {
        if (table.spell_level != spell_level) continue;
        if (selected) return std::nullopt;
        selected = &table;
    }
    if (!selected || selected->capture_profile != capture_profile || selected->verification_status != "capture-unverified"
        || selected->source_url.empty() || selected->entries.empty()) return std::nullopt;
    int previous = 0;
    const MetamagicRodRow* match = nullptr;
    for (const auto& row : selected->entries) {
        if (row.low != previous + 1 || row.high < row.low || row.high > 100
            || row.name.empty() || row.source_code != "PRG:UE") return std::nullopt;
        if (roll >= row.low && roll <= row.high) match = &row;
        previous = row.high;
    }
    if (previous != 100 || !match) return std::nullopt;
    return *match;
}

std::optional<MetamagicRodPreview> preview_metamagic_rod(
    const std::vector<MagicItemTable>& parents, const std::vector<MetamagicRodTable>& nested,
    const std::string& capture_profile, const std::string& tier_label, int parent_roll, int nested_roll) {
    const auto parent = lookup_source_aware_magic_item_roll(parents, capture_profile,
        MagicItemTableType::Rod, tier_label, parent_roll);
    if (!parent) return std::nullopt;
    int level = 0;
    for (int candidate = 1; candidate <= 3; ++candidate) {
        const auto prefix = "Metamagic (+" + std::to_string(candidate) + " spell level), ";
        for (const auto* size : {"minor", "normal", "greater"})
            if (parent->entry.name == prefix + size) level = candidate;
    }
    if (!level) return std::nullopt;
    const auto row = lookup_metamagic_rod_roll(nested, capture_profile, level, nested_roll);
    if (!row) return std::nullopt;
    const auto source = std::find_if(nested.begin(), nested.end(),
        [level](const MetamagicRodTable& table) { return table.spell_level == level; });
    if (source == nested.end() || source->source_url != parent->source_url) return std::nullopt;
    return MetamagicRodPreview{*parent, level, nested_roll, *row, source->source_url};
}

std::optional<SourceAwareMagicItemResult> lookup_source_aware_magic_item_roll(
    const std::vector<MagicItemTable>& tables, const std::string& capture_profile,
    MagicItemTableType type, const std::string& tier_label, int roll) {
    if (capture_profile != "d20pfsrd-magic-item-tables-v1" || roll < 1 || roll > 100)
        return std::nullopt;
    const MagicItemTable* selected = nullptr;
    for (const auto& table : tables) {
        if (table.type != type || table.tier_label != tier_label) continue;
        if (selected) return std::nullopt;
        selected = &table;
    }
    if (!selected || selected->source_url.empty() || selected->entries.empty()
        || selected->capture_profile != capture_profile
        || selected->verification_status != "capture-unverified") return std::nullopt;
    int prior = 0;
    const MagicItemTableEntry* match = nullptr;
    for (const auto& entry : selected->entries) {
        if (entry.max_roll <= prior || entry.max_roll > 100 || entry.name.empty() || entry.price_gp.empty()
            || (entry.source_code != "PRG:UE" && entry.source_code != "CRB")) return std::nullopt;
        if (!match && roll <= entry.max_roll) match = &entry;
        prior = entry.max_roll;
    }
    if (prior != 100 || !match) return std::nullopt;
    return SourceAwareMagicItemResult{*match, capture_profile, selected->source_url, selected->verification_status};
}

MagicItemTableEntry lookup_magic_item_roll(const std::vector<MagicItemTable>& tables,
                                            MagicItemTableType type, const std::string& tier_label, int roll) {
    if (roll < 1 || roll > 100) throw std::invalid_argument("roll must be 1-100");
    for (const auto& table : tables) {
        if (table.type == type && table.tier_label == tier_label) {
            for (const auto& entry : table.entries) {
                if (roll <= entry.max_roll) return entry;
            }
            throw std::logic_error("incomplete magic item table");
        }
    }
    throw std::invalid_argument("table not found");
}

std::string format_magic_item_table_reference(const MagicItemTable& table, const MagicItemTableEntry& entry) {
    std::string type_name = (table.type == MagicItemTableType::Rod) ? "Rod" :
                            (table.type == MagicItemTableType::Ring) ? "Ring" : "Staff";
    std::string text = type_name + " table: " + table.tier_label + " | Roll: " + std::to_string(entry.max_roll) + "\n";
    text += "Item: " + entry.name + "\n";
    text += "Price: " + entry.price_gp + " gp | Source: " + entry.source_code + "\n";
    text += "GM-selected informational reference; source routing unverified; stock remains unresolved.";
    return text;
}

} // namespace pkkm