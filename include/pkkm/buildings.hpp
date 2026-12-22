#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace pkkm {

struct Settlement;
struct Kingdom;
struct MagicItemTable;
struct MetamagicRodTable;

enum class CatalogRowKind { Improvement, Basic, Town, City, District, Unclassified };
using CatalogCell = std::variant<std::monostate, bool, std::int64_t, double, std::string>;

struct BuildingCatalogEntry {
    int source_row = 0;
    CatalogRowKind kind = CatalogRowKind::Unclassified;
    std::string name;
    std::vector<CatalogCell> source_values;
    int cost = 0;
    int lots = 0;
    int economy = 0;
    int loyalty = 0;
    int stability = 0;
    int defense = 0;
    int unrest = 0;
    int base_value = 0;
    std::string discounts;
    std::string magic_item;
    std::string upgrade_from;
    std::string upgrade_to;
    int corruption = 0;
    int crime = 0;
    int law = 0;
    int lore = 0;
    int society = 0;
    int productivity = 0;
    int fame = 0;
};

struct SettlementSize {
    int lots = 0;
    int districts = 0;
    int population = 0;
};

struct SettlementBuildingTotals {
    int lots = 0;
    int economy = 0;
    int loyalty = 0;
    int stability = 0;
    int defense = 0;
    int unrest = 0;
    int consumption = 0;
    int corruption = 0;
    int crime = 0;
    int law = 0;
    int lore = 0;
    int society = 0;
    int productivity = 0;
    int fame = 0;
};

struct SettlementMarketReference {
    int base_value = 0;
    int buy_limit = 0;
    int sell_limit = 0;
    int spellcasting_level = 0;
};
struct SettlementMagicItemPreview {
    int minor_slots = 0;
    int medium_slots = 0;
    int major_slots = 0;
    int qualifying_buildings = 0;
    std::vector<std::string> sources;
};
enum class RandomMagicItemTier { Minor, Medium, Major };
struct SettlementRandomMagicItemCandidate {
    RandomMagicItemTier tier = RandomMagicItemTier::Minor;
    int slot_index = 0;
    int category_roll = 0;
    std::string category;
    std::string variant;
    std::string resolution_status;
};
struct SettlementRandomMagicItemPreview {
    std::uint64_t seed = 0;
    std::string source_profile = "d20pfsrd-all-captured";
    std::vector<SettlementRandomMagicItemCandidate> candidates;
};
struct RandomMagicItemCatalogReference {
    std::string source_profile;
    int record_count = 0;
    struct Record {
        std::string category;
        std::string tier;
        std::string variant;
        std::string table;
        int low = 0;
        int high = 0;
        std::string name;
        int price_gp = 0;
        std::string source_url;
        bool price_known = true;
    };
    std::vector<Record> records;
};
struct RandomMagicItemAvailability {
    std::string tier;
    int slot_index = 0;
    int roll = 0;
    bool available = false;
    std::string status;
    bool availability_known = true;
};
struct SettlementBuildingDiscountPreview {
    bool stacking_enabled = true;
    std::vector<std::string> source_buildings;
};

std::vector<BuildingCatalogEntry> load_building_catalog(const std::string& path);
std::vector<BuildingCatalogEntry> search_building_catalog(
    const std::vector<BuildingCatalogEntry>& catalog, const std::string& query);
SettlementSize calculate_settlement_size(
    const Settlement& settlement, const std::vector<BuildingCatalogEntry>& catalog);
SettlementBuildingTotals calculate_settlement_building_totals(
    const Settlement& settlement, const std::vector<BuildingCatalogEntry>& catalog);
SettlementBuildingTotals calculate_custom_settlement_building_totals(const Settlement& settlement);
int calculate_settlement_catalog_cost(
    const Settlement& settlement, const std::vector<BuildingCatalogEntry>& catalog);
SettlementMarketReference calculate_settlement_market_reference(
    const Settlement& settlement, const std::vector<BuildingCatalogEntry>& catalog);
SettlementMagicItemPreview preview_settlement_magic_items(
    const Settlement& settlement, const std::vector<BuildingCatalogEntry>& catalog);
SettlementRandomMagicItemPreview preview_settlement_random_magic_items(
    const SettlementMagicItemPreview& slots, std::uint64_t seed);
RandomMagicItemCatalogReference load_random_magic_item_catalog(const std::string& path);
enum class CityUpkeepStatus { Processed, AlreadyProcessed, LegacyAmbiguous, Unlinked };
// Classification is per settlement index, including invalid or duplicate IDs.
enum class CityUpkeepClassification { Ready, AlreadyProcessed, Unlinked, LegacyAmbiguous, BlankId, DuplicateId };
struct CityUpkeepQueryEntry {
    std::size_t settlement_index;
    std::string settlement_id;
    CityUpkeepClassification classification;
    bool acknowledged;
    bool blocks_progress;
};
struct CityUpkeepQuery {
    bool enabled = false;
    bool skipped_for_no_hexes = false;
    std::vector<CityUpkeepQueryEntry> cities;
};
// Pure current-turn assessment; no checklist-step or catalog preflight is implied.
CityUpkeepQuery query_city_magic_item_upkeep(const Kingdom& kingdom);
void validate_city_stock_option_change(const Kingdom& current, const Kingdom& candidate);
void acknowledge_city_magic_item_upkeep(Kingdom& kingdom, const std::string& settlement_id,
    int turn, CityUpkeepStatus status, const std::string& reason);
bool city_magic_item_upkeep_acknowledged(const Kingdom& kingdom, const std::string& settlement_id,
    int turn, CityUpkeepStatus status);
struct CityUpkeepResult {
    std::string settlement_id;
    CityUpkeepStatus status;
    int populated = 0;
    std::uint64_t seed = 0;
};
struct KingdomMagicItemUpkeepResult {
    bool enabled = false;
    std::vector<CityUpkeepResult> cities;
};
// No implicit unlinked override; the returned seed identifies each city's stream.
KingdomMagicItemUpkeepResult generate_kingdom_magic_items_upkeep(Kingdom& kingdom,
    const std::vector<BuildingCatalogEntry>& buildings, const RandomMagicItemCatalogReference& catalog,
    std::uint64_t seed, const std::vector<MagicItemTable>* capture_tables = nullptr);
// Atomically generate when enabled and complete the current magic-item step.
// Refuses unresolved city blockers and leaves the kingdom unchanged on failure.
void complete_magic_item_upkeep(Kingdom& kingdom,
    const std::vector<BuildingCatalogEntry>& buildings, const RandomMagicItemCatalogReference& catalog,
    std::uint64_t seed, const std::vector<MagicItemTable>* capture_tables = nullptr);
// Explicit Step 3 operation; automatic calls require the kingdom opt-in.
// allow_unlinked is an explicit GM decision for a city without a claimed linked hex.
int generate_city_magic_items_upkeep(Kingdom& kingdom, const std::string& settlement_id,
    const std::vector<BuildingCatalogEntry>& buildings, const RandomMagicItemCatalogReference& catalog,
    std::uint64_t seed, bool automatic, bool allow_unlinked,
    const std::vector<MagicItemTable>* capture_tables = nullptr);
int apply_random_magic_item_upkeep(Settlement& settlement,
    const SettlementMagicItemPreview& slots,
    const RandomMagicItemCatalogReference& catalog,
    std::uint64_t seed, int turn);
// Explicit opt-in capture path; only tables checked against retained capture resolve.
// Return value counts all newly populated slots, including manual-resolution slots.
int apply_capture_magic_item_upkeep(Settlement& settlement, const SettlementMagicItemPreview& slots,
    const std::vector<MagicItemTable>& tables, const std::string& capture_profile,
    std::uint64_t seed, int turn);
// Record an explicit nested capture roll only on a matching pending stock snapshot.
// The stock remains unresolved; this does not generate, price or resolve an item.
void record_metamagic_rod_roll(Kingdom& kingdom, const std::string& settlement_id,
    const std::string& tier, int slot_index, const std::vector<MagicItemTable>& parents,
    const std::vector<MetamagicRodTable>& nested, int roll, const std::string& expected_kingdom_snapshot);
// Resolves one pending slot using only GM-supplied facts; no transfer or sale.
void resolve_manual_magic_item_stock(Kingdom& kingdom, const std::string& settlement_id,
    const std::string& tier, int slot_index, const std::string& item_name,
    std::optional<int> price_gp, const std::string& provenance);
void remove_random_magic_item_stock(Settlement& settlement,
    const std::string& tier, int slot_index, int turn);
std::vector<RandomMagicItemAvailability> preview_random_magic_item_availability(
    const Settlement& settlement, int base_value, std::uint64_t seed);
SettlementBuildingDiscountPreview preview_settlement_building_discounts(
    const Settlement& settlement, const std::string& target_name,
    const std::vector<BuildingCatalogEntry>& catalog, bool stacking_enabled);

} // namespace pkkm
