#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <gdiplus.h>

#include "pkkm/kingdom.hpp"
#include "pkkm/buildings.hpp"
#include "pkkm/greenbelt.hpp"
#include "pkkm/map_editor.hpp"
#include "pkkm/city_layout_editor.hpp"
#include "pkkm/pending_spell_preview.hpp"
#include "pkkm/pending_armor_preview.hpp"
#include "pkkm/pending_weapon_preview.hpp"
#include "pkkm/commission_catalog.hpp"
#include "pkkm/commission_armor_reference.hpp"
#include "pkkm/commission_draft_guard.hpp"
#include "pkkm/magic_item_tables.hpp"
#include "pkkm/wondrous_eyes_reference.hpp"
#include "pkkm/wondrous_belt_reference.hpp"
#include "pkkm/wondrous_type_reference.hpp"
#include "pkkm/wondrous_body_reference.hpp"
#include "pkkm/wondrous_chest_reference.hpp"
#include "pkkm/wondrous_head_reference.hpp"
#include "pkkm/wondrous_feet_reference.hpp"
#include "pkkm/wondrous_neck_reference.hpp"
#include "pkkm/wondrous_shoulders_reference.hpp"
#include "pkkm/wondrous_hand_reference.hpp"
#include "pkkm/wondrous_wrists_reference.hpp"
#include "pkkm/wondrous_slotless_reference.hpp"
#include "pkkm/city_stock_report.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <functional>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
constexpr int kOpen = 1;
constexpr int kSave = 2;
constexpr int kNew = 3;
constexpr int kEditInputs = 4;
constexpr int kManageSettlements = 5;
constexpr int kTurnChecklist = 6;
constexpr int kCalendarTracker = 7;
constexpr int kGreenbeltMap = 8;

constexpr int kDisplay = 10;
constexpr int kAdvanceTurn = 11;
constexpr int kEditorApply = 3001;
constexpr int kEditorCancel = 3002;
constexpr int kEditorClose = 3003;
constexpr int kFieldIdBase = 4000;
constexpr int kColumnWidth = 325;
constexpr int kSettlementList = 5100;
constexpr int kSettlementName = 5101;
constexpr int kSettlementPopulation = 5102;
constexpr int kSettlementDistricts = 5103;
constexpr int kSettlementEffectiveDistricts = 5199;
constexpr int kSettlementEconomy = 5104;
constexpr int kSettlementLoyalty = 5105;
constexpr int kSettlementStability = 5106;
constexpr int kSettlementDefense = 5107;
constexpr int kSettlementApplyCatalogStats = 5108;
constexpr int kInventoryList = 5110;
constexpr int kCatalogChoice = 5111;
constexpr int kBuildingCount = 5112;
constexpr int kAddBuilding = 5113;
constexpr int kRemoveBuilding = 5114;
constexpr int kAddSettlement = 5115;
constexpr int kRemoveSettlement = 5116;
constexpr int kApplySettlements = 5117;
constexpr int kCancelSettlements = 5118;
constexpr int kCloseSettlements = 5121;
constexpr int kConstruction = 5122;
constexpr int kCityWorksheet = 5123;
constexpr int kInventoryDescription = 5124;
constexpr int kInventoryPromptDescription = 8300;
constexpr int kInventoryPromptApply = 8301;
constexpr int kInventoryPromptCancel = 8302;
constexpr int kAddCustomBuilding = 8303;
constexpr int kCustomBuildingName = 8310;
constexpr int kCustomBuildingCount = 8311;
constexpr int kCustomBuildingBpCost = 8312;
constexpr int kCustomBuildingDescription = 8313;
constexpr int kCustomBuildingEffectStatBase = 8320;
constexpr int kCustomBuildingEffectDeltaBase = 8330;
constexpr int kCustomBuildingApply = 8340;
constexpr int kCustomBuildingCancel = 8341;
constexpr int kArmyName = 7000;
constexpr int kArmyUnit = 7001;
constexpr int kArmySize = 7002;
constexpr int kArmyCr = 7003;
constexpr int kArmyHd = 7004;
constexpr int kArmySpeed = 7005;
constexpr int kArmyLeader = 7006;
constexpr int kArmyCha = 7007;
constexpr int kArmyRanged = 7008;
constexpr int kArmyWeapons = 7009;
constexpr int kArmyArmor = 7010;
constexpr int kArmyPotions = 7011;
constexpr int kArmyRangedWeapons = 7012;
constexpr int kArmySiege = 7013;
constexpr int kArmyApply = 7014;
constexpr int kArmyCancel = 7015;
constexpr int kArmyClose = 7016;
constexpr int kArmyStatus = 7017;
constexpr int kArmyMountCr = 7018;
constexpr int kArmyTactics = 7019;
constexpr int kArmyAbilities = 7020;
constexpr int kArmyPrerequisites = 7021;
constexpr int kArmyNotes = 7022;
constexpr int kMagicStockList = 5130;
constexpr int kRemoveMagicStock = 5125;
constexpr int kMagicAvailabilityBase = 5126;
constexpr int kMagicAvailabilitySeed = 5127;
constexpr int kMagicAvailabilityPreview = 5128;
constexpr int kMagicAvailabilityStatus = 5129;
constexpr int kConstructionTarget = 5200;
constexpr int kConstructionUpgradeFrom = 5201;
constexpr int kConstructionRow = 5202;
constexpr int kConstructionColumn = 5203;
constexpr int kConstructionWidth = 5204;
constexpr int kConstructionHeight = 5205;
constexpr int kConstructionTerrain = 5206;
constexpr int kConstructionLines = 5207;
constexpr int kConstructionAddLine = 5208;
constexpr int kConstructionLimitOverride = 5209;
constexpr int kConstructionFailureOverride = 5210;
constexpr int kConstructionPreview = 5211;
constexpr int kConstructionFinalize = 5212;
constexpr int kConstructionHistory = 5213;
constexpr int kConstructionReverse = 5214;
constexpr int kConstructionStatus = 5215;
constexpr int kEditMap = 5119;
constexpr int kMapSummary = 5120;
constexpr int kChecklistApply = 6201;
constexpr int kChecklistCancel = 6202;
constexpr int kChecklistClose = 6203;
constexpr int kChecklistApplyProgress = 6233;
constexpr int kChecklistEventLastTurn = 6204;
constexpr int kChecklistTransitionStatus = 6205;
constexpr int kChecklistCurrentStep = 6206;
constexpr int kChecklistCompleteCurrent = 6207;
constexpr int kChecklistSkipCurrent = 6208;
constexpr int kChecklistPhaseSummary = 6209;
constexpr int kChecklistBack = 6210;
constexpr int kChecklistOpenActions = 6211;
constexpr int kChecklistApplyClaimHex = 6212;
constexpr int kChecklistWithdrawalBp = 6213;
constexpr int kChecklistWithdrawalLoyalty = 6214;
constexpr int kChecklistApplyWithdrawal = 6215;
constexpr int kChecklistDepositGold = 6216;
constexpr int kChecklistApplyDeposit = 6217;
constexpr int kChecklistItemValue = 6218;
constexpr int kChecklistApplyItemDeposit = 6219;
constexpr int kChecklistTaxSuccess = 6220;
constexpr int kChecklistTaxResult = 6221;
constexpr int kChecklistTaxOther = 6222;
constexpr int kChecklistApplyTaxes = 6223;
constexpr int kChecklistEventOccurred = 6224;
constexpr int kChecklistEventRoll = 6225;
constexpr int kChecklistApplyEvent = 6226;
constexpr int kChecklistOpenEventResolution = 6227;
constexpr int kChecklistOpenConstruction = 6228;
constexpr int kChecklistOpenCity = 6229;
constexpr int kChecklistOpenArmy = 6230;
constexpr int kChecklistOpenInputs = 6231;
constexpr int kChecklistTurnRules = 6232;
constexpr int kChecklistControlBase = 6300;
constexpr int kActionChoice = 6400;
constexpr int kActionCount = 6401;
constexpr int kActionApply = 6402;
constexpr int kActionCancel = 6403;
constexpr int kActionClose = 6404;
constexpr int kActionHistory = 6405;
constexpr int kActionReverse = 6406;
constexpr int kActionFilter = 6407;
constexpr int kActionDetails = 6408;
constexpr int kActionFilterOriginal = 6409;
constexpr int kActionFilterReversal = 6410;
constexpr int kActionSkipOptional = 6600;
constexpr int kManualStockSpellRoll = 6720;
constexpr int kManualStockSpellPreview = 6721;
constexpr int kManualStockSpellStatus = 6722;
constexpr int kPreviewManualStockSpell = 6723;
constexpr int kManualStockSpellRun = 6724;
constexpr int kManualCityOpen = 6740;
constexpr int kManualCityChoice = 6741;
constexpr int kManualCitySeed = 6742;
constexpr int kManualCityGenerate = 6743;
constexpr int kManualCityStatus = 6744;
constexpr int kAutoCityStockGenerate = 6745;
constexpr int kManualStockName = 6750;
constexpr int kManualStockPrice = 6751;
constexpr int kManualStockProvenance = 6752;
constexpr int kManualStockCommit = 6753;
constexpr int kManualStockCancel = 6754;
constexpr int kManualStockStageRoll = 6755;
constexpr int kManualStockEyesTier = 6760;
constexpr int kManualStockEyesRoll = 6761;
constexpr int kManualStockEyesPreview = 6762;
constexpr int kManualStockEyesStatus = 6763;
constexpr int kManualStockSpellRollLabel = 6764;
constexpr int kManualStockWondrousRoll = 6770;
constexpr int kManualStockWondrousPreview = 6771;
constexpr int kManualStockWondrousStatus = 6772;
constexpr int kManualStockWondrousRollLabel = 6773;
constexpr int kManualStockBeltTier = 6780;
constexpr int kManualStockBeltRoll = 6781;
constexpr int kManualStockBeltPreview = 6782;
constexpr int kManualStockBeltStatus = 6783;
constexpr int kManualStockBodyTier = 6790;
constexpr int kManualStockBodyRoll = 6791;
constexpr int kManualStockBodyPreview = 6792;
constexpr int kManualStockBodyStatus = 6793;
constexpr int kManualStockChestTier = 6800;
constexpr int kManualStockChestRoll = 6801;
constexpr int kManualStockChestPreview = 6802;
constexpr int kManualStockChestStatus = 6803;
constexpr int kManualStockHeadTier = 6804;
constexpr int kManualStockHeadRoll = 6805;
constexpr int kManualStockHeadPreview = 6806;
constexpr int kManualStockHeadStatus = 6807;
constexpr int kManualStockFeetTier = 6808;
constexpr int kManualStockFeetRoll = 6809;
constexpr int kManualStockFeetPreview = 6810;
constexpr int kManualStockFeetStatus = 6811;
constexpr int kManualStockNeckTier = 6812;
constexpr int kManualStockNeckRoll = 6813;
constexpr int kManualStockNeckPreview = 6814;
constexpr int kManualStockNeckStatus = 6815;
constexpr int kManualStockShouldersTier = 6816;
constexpr int kManualStockShouldersRoll = 6817;
constexpr int kManualStockShouldersPreview = 6818;
constexpr int kManualStockShouldersStatus = 6819;
constexpr int kManualStockHandTier = 6820;
constexpr int kManualStockHandRoll = 6821;
constexpr int kManualStockHandPreview = 6822;
constexpr int kManualStockHandStatus = 6823;
constexpr int kManualStockWristsTier = 6824;
constexpr int kManualStockWristsRoll = 6825;
constexpr int kManualStockWristsPreview = 6826;
constexpr int kManualStockWristsStatus = 6827;
constexpr int kManualStockSlotlessTier = 6828;
constexpr int kManualStockSlotlessRoll = 6829;
constexpr int kManualStockSlotlessPreview = 6830;
constexpr int kManualStockSlotlessStatus = 6831;
constexpr int kManualStockWeaponRoll = 6832;
constexpr int kManualStockWeaponPreview = 6833;
constexpr int kManualStockWeaponStatus = 6834;
constexpr int kManualStockArmorChoice = 6840;
constexpr int kManualStockArmorRoll = 6841;
constexpr int kManualStockArmorPreview = 6842;
constexpr int kManualStockArmorStatus = 6843;
constexpr int kManualStockWondrousContentHeight = 6400;
constexpr int kManualStockArmorContentHeight = 600;
constexpr int kActionWorkflowStatus = 6601;
constexpr int kActionOpenGreenbelt = 6602;
constexpr int kCityStockOverviewButton = 6603;
constexpr int kCityStockOverviewText = 6604;
constexpr int kCityStockOverviewRefresh = 6605;
constexpr int kCityStockOverviewClose = 6606;
constexpr int kTaxSuccess = 6411;
constexpr int kTaxResult = 6412;
constexpr int kTaxOther = 6413;
constexpr int kTaxApply = 6414;
constexpr int kTaxStatus = 6415;
constexpr int kTaxHistory = 6416;
constexpr int kEconomyRoll = 6460;
constexpr int kEconomyModifier = 6461;
constexpr int kEconomyApply = 6462;
constexpr int kEconomyStatus = 6463;
constexpr int kEconomyHistory = 6464;
constexpr int kEconomyAutoRoll = 6465;
constexpr int kWithdrawalBp = 6417;
constexpr int kWithdrawalApply = 6418;
constexpr int kWithdrawalStatus = 6419;
constexpr int kWithdrawalHistory = 6420;
constexpr int kDepositGold = 6421;
constexpr int kDepositApply = 6422;
constexpr int kDepositStatus = 6423;
constexpr int kDepositHistory = 6424;
constexpr int kDepositItemValue = 6439;
constexpr int kDepositItemApply = 6440;
constexpr int kDepositItemStatus = 6441;
constexpr int kDepositItemHistory = 6442;
constexpr int kLoyaltySuccess = 6443;
constexpr int kLoyaltyApply = 6444;
constexpr int kLoyaltyStatus = 6445;
constexpr int kLoyaltyHistory = 6446;
constexpr int kCommissionItem = 6447;
constexpr int kCommissionRecipient = 6448;
constexpr int kCommissionCost = 6449;
constexpr int kCommissionCrafters = 6450;
constexpr int kCommissionApply = 6451;
constexpr int kCommissionStatus = 6452;
constexpr int kCommissionHistory = 6453;
constexpr int kCommissionPicker = 6510;
constexpr int kCommissionMarketPrice = 6511;
constexpr int kCommissionPreview = 6512;
constexpr int kRuleProfileChoice = 6454;
constexpr int kWithdrawalLoyaltySuccess = 6455;
constexpr int kMagicItemCategory = 6456;
// Preserve the three-row popup extent when responsive layout repositions a combo.
constexpr int kTurnActionsCategoryDropdownHeight = 120;
constexpr int kMagicItemSold = 6457;
constexpr int kMagicItemCommissioned = 6458;
constexpr int kMagicItemApply = 6459;
constexpr int kMagicItemStatus = 6700;
constexpr int kMagicItemHistory = 6701;
constexpr int kStabilitySuccess = 6425;
constexpr int kStabilityFailureBy = 6426;
constexpr int kStabilityRoll = 6427;
constexpr int kStabilityApply = 6428;
constexpr int kStabilityStatus = 6429;
constexpr int kStabilityHistory = 6430;
constexpr int kConsumptionBp = 6431;
constexpr int kConsumptionApply = 6432;
constexpr int kConsumptionStatus = 6433;
constexpr int kConsumptionHistory = 6434;
constexpr int kOptionalMineRule = 6702;
constexpr int kRoyalAssassinEmployed = 6703;
constexpr int kUpkeepPreview = 6704;
constexpr int kUpkeepStatus = 6705;
constexpr int kFoodStartingConsumption = 6466;
constexpr int kTurnResolutionApply = 6706;
constexpr int kFoodFarmCount = 6467;
constexpr int kFoodExtraReduction = 6468;
constexpr int kFoodPreview = 6469;
constexpr int kFoodStatus = 6470;
constexpr int kQuarryCount = 6471;
constexpr int kQuarryPreview = 6472;
constexpr int kQuarryStatus = 6473;
constexpr int kMineStartingValue = 6474;
constexpr int kMineMonthsElapsed = 6475;
constexpr int kMinePreview = 6476;
constexpr int kMineStatus = 6477;
constexpr int kEventRoll = 6478;
constexpr int kEventAutoRoll = 6479;
constexpr int kEventResolved = 6480;
constexpr int kEventLeader = 6481;
constexpr int kEventCity = 6482;
constexpr int kEventBlock = 6483;
constexpr int kEventHex = 6484;
constexpr int kEventPreview = 6485;
constexpr int kEventApply = 6486;
constexpr int kEventStatus = 6487;
constexpr int kEventHistory = 6488;
constexpr int kEventConsequenceNotes = 6489;
constexpr int kEventTreasuryDelta = 6490;
constexpr int kEventUnrestDelta = 6491;
constexpr int kEventSizeDelta = 6492;
constexpr int kEventHexLoss = 6493;
constexpr int kEventAnarchy = 6494;
constexpr int kEventApplyConsequence = 6495;
constexpr int kEventDetails = 6496;
constexpr int kSaleItemName = 6497;
constexpr int kSaleCityId = 6498;
constexpr int kSaleDistrict = 6499;
constexpr int kSaleItemValue = 6500;
constexpr int kSaleCategory = 6501;
constexpr int kSaleEconomyResult = 6502;
constexpr int kSaleApply = 6503;
constexpr int kSaleStatus = 6504;
constexpr int kSaleHistory = 6505;
constexpr int kUnrestNegativeStats = 6435;
constexpr int kUnrestApply = 6436;
constexpr int kUnrestStatus = 6437;
constexpr int kUnrestHistory = 6438;
constexpr int kCalendarEntryList = 7100;
constexpr int kCalendarEntryTitle = 7101;
constexpr int kCalendarHoliday = 7102;
constexpr int kCalendarUpgrades = 7103;
constexpr int kCalendarEvents = 7104;
constexpr int kCalendarOther = 7105;
constexpr int kCalendarApply = 7201;
constexpr int kCalendarCancel = 7202;
constexpr int kCalendarClose = 7203;
constexpr int kGreenbeltHexList = 8100;
constexpr int kGreenbeltQ = 8101;
constexpr int kGreenbeltR = 8102;
constexpr int kGreenbeltTerrain = 8103;
constexpr int kGreenbeltClaimed = 8104;
constexpr int kGreenbeltClaimTurn = 8105;
constexpr int kGreenbeltSettlement = 8106;
constexpr int kGreenbeltImprovement = 8107;
constexpr int kGreenbeltAddImprovement = 8108;
constexpr int kGreenbeltPreview = 8109;
constexpr int kGreenbeltOriginX = 8110;
constexpr int kGreenbeltOriginY = 8111;
constexpr int kGreenbeltHexWidth = 8112;
constexpr int kGreenbeltHexHeight = 8113;
constexpr int kGreenbeltScale = 8114;
constexpr int kGreenbeltSpecialList = 8115;
constexpr int kGreenbeltSpecialQ = 8116;
constexpr int kGreenbeltSpecialR = 8117;
constexpr int kGreenbeltSpecialType = 8118;
constexpr int kGreenbeltSpecialName = 8119;
constexpr int kGreenbeltSpecialNotes = 8120;
constexpr int kGreenbeltSpecialSave = 8121;
constexpr int kGreenbeltSpecialRemove = 8122;
constexpr int kGreenbeltCustomList = 8123;
constexpr int kGreenbeltCustomId = 8124;
constexpr int kGreenbeltCustomName = 8125;
constexpr int kGreenbeltCustomEffect = 8126;
constexpr int kGreenbeltCustomCost = 8127;
constexpr int kGreenbeltCustomManual = 8128;
constexpr int kGreenbeltCustomSave = 8129;
constexpr int kGreenbeltCustomRemove = 8130;
constexpr int kGreenbeltAddHex = 8131;
constexpr int kGreenbeltAutodetected = 8132;
constexpr int kGreenbeltOpenMap = 8133;
constexpr int kGreenbeltZoomIn = 8134;
constexpr int kGreenbeltZoomOut = 8135;
constexpr int kGreenbeltZoomFit = 8136;
constexpr int kGreenbeltPopoutClose = 8137;
constexpr int kGreenbeltAlignMode = 8138;
constexpr int kGreenbeltPanLeft = 8139;
constexpr int kGreenbeltPanRight = 8140;
constexpr int kGreenbeltPanUp = 8141;
constexpr int kGreenbeltPanDown = 8142;
constexpr int kGreenbeltGrowWidth = 8143;
constexpr int kGreenbeltShrinkWidth = 8144;
constexpr int kGreenbeltGrowHeight = 8145;
constexpr int kGreenbeltShrinkHeight = 8146;
constexpr int kGreenbeltResetPan = 8147;
constexpr int kGreenbeltAlignmentStatus = 8148;
constexpr int kGreenbeltTerrainNotes = 8149;
constexpr int kGreenbeltCustomOption = 8150;
constexpr int kGreenbeltCustomPopupId = 8151;
constexpr int kGreenbeltCustomPopupName = 8152;
constexpr int kGreenbeltCustomPopupEffect = 8153;
constexpr int kGreenbeltCustomPopupCost = 8154;
constexpr int kGreenbeltCustomPopupManual = 8155;
constexpr int kGreenbeltCustomPopupAdd = 8156;
constexpr int kGreenbeltCustomPopupCancel = 8157;
constexpr int kGreenbeltCustomPopupEffectCombo = 8158;
constexpr int kGreenbeltCustomPopupEffectList = 8159;
constexpr int kGreenbeltCustomPopupEffectAdd = 8160;
constexpr int kGreenbeltCustomPopupEffectRemove = 8161;
constexpr int kGreenbeltCustomPopupCostCombo = 8162;
constexpr int kGreenbeltCustomPopupCostList = 8163;
constexpr int kGreenbeltCustomPopupCostAdd = 8164;
constexpr int kGreenbeltCustomPopupCostRemove = 8165;
constexpr int kGreenbeltCustomPopupEffectUpdate = 8166;
constexpr int kGreenbeltCustomPopupCostUpdate = 8167;
constexpr int kGreenbeltCustomPopupBpCost = 8168;
constexpr int kGreenbeltCustomPopupSaveAdd = 8180;
constexpr int kGreenbeltApplyCalibration = 8181;
constexpr int kGreenbeltCalibrationOriginXLabel = 8182;
constexpr int kGreenbeltCalibrationOriginYLabel = 8183;
constexpr int kGreenbeltCalibrationWidthLabel = 8184;
constexpr int kGreenbeltCalibrationHeightLabel = 8185;
constexpr int kGreenbeltCalibrationScaleLabel = 8186;
constexpr int kGreenbeltFactWater = 8168;
constexpr int kGreenbeltFactRiver = 8169;
constexpr int kGreenbeltFactCanal = 8170;
constexpr int kGreenbeltFactEndpoint = 8171;
constexpr int kGreenbeltFactRoad = 8172;
constexpr int kGreenbeltFactCrossing = 8173;
constexpr int kGreenbeltFactFarms = 8174;
constexpr int kGreenbeltFactSize = 8175;
constexpr int kGreenbeltFactRoute = 8176;
constexpr int kGreenbeltRefreshPreview = 8177;
constexpr int kGreenbeltApply = 8201;
constexpr int kGreenbeltCancel = 8202;
constexpr int kGreenbeltClose = 8203;
constexpr int kGreenbeltViewportX = 20;
constexpr int kGreenbeltViewportY = 104;
constexpr int kGreenbeltViewportWidth = 700;
constexpr int kGreenbeltViewportHeight = 250;
constexpr int kGreenbeltContentHeight = 1310;
constexpr int kTurnActionsContentHeight = 3850;
constexpr UINT kTurnActionsDeferredLayout = WM_APP + 41;
constexpr UINT kTurnActionsPositionDropdown = WM_APP + 42;
constexpr int kWindowOriginX = 80;
constexpr int kWindowOriginY = 80;

pkkm::Kingdom kingdom;
pkkm::Kingdom edit_draft;
std::wstring current_path;
std::string editor_baseline_document;
std::wstring editor_baseline_path;
std::uint64_t document_generation = 0;
std::uint64_t editor_baseline_generation = 0;
struct CommissionSelection {
    HWND window = nullptr;
    std::uint64_t document = 0;
    std::string name;
    int market_price_gp = 0;
    std::optional<pkkm::CommissionSourceAssertion> source_assertion;
    void clear() {
        window = nullptr;
        document = 0;
        name.clear();
        market_price_gp = 0;
        source_assertion.reset();
    }
};
struct CommissionInputSnapshot {
    std::string item_name;
    std::string recipient;
    int market_price_gp = 0;
    int exotic_crafters = 0;
};
struct CommissionPreviewState {
    std::uint64_t document = 0;
    std::string kingdom_snapshot;
    CommissionInputSnapshot inputs;
    pkkm::CommissionPreview result;
};
CommissionSelection commission_selection;
std::optional<CommissionPreviewState> commission_preview;
std::uint64_t commission_revision = 0;
bool commission_picker_text_update = false;
HWND editor_window = nullptr;
HWND settlement_window = nullptr;
HWND construction_window = nullptr;
HWND checklist_window = nullptr;
HWND action_window = nullptr;
HWND turn_rules_window = nullptr;
HWND calendar_window = nullptr;
HWND greenbelt_window = nullptr;
HWND greenbelt_popout_window = nullptr;
HWND greenbelt_custom_popup_window = nullptr;
HWND inventory_description_prompt_window = nullptr;
HWND inventory_description_prompt_owner = nullptr;
std::string inventory_prompt_building_name;
int inventory_prompt_building_count = 0;
HWND custom_building_popup_window = nullptr;
HWND custom_building_popup_owner = nullptr;
int custom_building_popup_edit_index = -1;
int greenbelt_custom_popup_edit_index = -1;
double greenbelt_popout_zoom = 1.0;
double greenbelt_popout_pan_x = 0.0;
double greenbelt_popout_pan_y = 0.0;
bool greenbelt_popout_dragging = false;
POINT greenbelt_popout_drag_start{};
double greenbelt_popout_drag_origin_x = 0.0;
double greenbelt_popout_drag_origin_y = 0.0;
void preview_event_dialog(HWND window);
void apply_event_dialog(HWND window);
void apply_latest_event_consequence_dialog(HWND window);
void refresh_valuable_item_sale_history(HWND window);
bool greenbelt_alignment_mode = false;
HWND greenbelt_canvas = nullptr;
HWND army_window = nullptr;
HINSTANCE app_instance = nullptr;
bool dirty = false;
std::vector<pkkm::Settlement> settlement_draft;
std::vector<pkkm::Settlement> settlement_applied_baseline;
std::wstring settlement_baseline_path;
std::uint64_t settlement_baseline_generation = 0;
int settlement_baseline_turn = 0;
int manual_stock_settlement_index = -1;
int manual_stock_stock_index = -1;
pkkm::SpellItemProfile manual_stock_spell_profile = pkkm::SpellItemProfile::UltimateEquipment;
pkkm::Settlement manual_stock_snapshot;
std::string manual_stock_document_snapshot;
std::wstring manual_stock_document_path;
std::uint64_t manual_stock_document_generation = 0;
pkkm::SettlementMagicItemStock manual_stock_target_snapshot;
std::string manual_stock_settlement_id;
bool manual_stock_preview_context_ready = false;
std::optional<pkkm::MetamagicRodAudit> manual_stock_previewed_rod;
HWND manual_stock_window = nullptr;
HWND manual_stock_owner_snapshot = nullptr;
HWND manual_city_picker = nullptr;
std::vector<std::string> manual_city_picker_ids;
std::vector<pkkm::BuildingCatalogEntry> settlement_catalog;
std::vector<pkkm::BuildingCatalogEntry> building_catalog;
std::vector<HWND> checklist_controls;
std::vector<std::string> checklist_step_ids;
std::vector<std::string> checklist_skipped_step_ids;
std::vector<std::pair<HWND, RECT>> checklist_layout_rects;
int checklist_review_index = -1;
std::vector<pkkm::CalendarNote> calendar_note_draft;
int calendar_active_index = -1;
int settlement_active_index = -1;
int inventory_active_index = -1;
std::vector<pkkm::ConstructionLine> construction_lines;
std::string construction_settlement_id;
int greenbelt_active_index = -1;
int greenbelt_special_active_index = -1;
int greenbelt_custom_active_index = -1;
pkkm::GreenbeltMap greenbelt_draft;
std::vector<pkkm::GreenbeltImprovementDefinition> greenbelt_catalog;
std::vector<std::string> greenbelt_settlement_ids;
ULONG_PTR gdiplus_token = 0;
int greenbelt_scroll_y = 0;
int greenbelt_popout_scroll_y = 0;
int greenbelt_popout_layout_width = 1250;
int turn_actions_scroll_y = 0;
int manual_stock_scroll_y = 0;
int manual_stock_content_height = kManualStockWondrousContentHeight;
bool manual_stock_scroll_enabled = false;
int turn_action_filter = 0;
double turn_actions_layout_scale_y = 1.0;
int turn_actions_content_height = kTurnActionsContentHeight;
std::vector<std::pair<HWND, RECT>> turn_actions_layout_rects;
std::vector<std::pair<HWND, int>> turn_actions_control_sections;
std::vector<HWND> turn_actions_tab_order;
HWND city_stock_overview_window = nullptr;

void open_greenbelt_popout(HWND owner);
bool initialize_greenbelt_draft(HWND dashboard);
void open_pending_spell_preview(HWND owner);
void open_greenbelt_from_turn_actions(HWND owner);
void open_army_worksheet_from_checklist(HWND window);
void open_law_inputs_from_checklist(HWND window);
void open_turn_rules_window(HWND owner);
void refresh_open_applied_views(HWND display);
bool turn_checklist_draft_matches_applied();
void refresh_turn_checklist_controls();
void apply_turn_checklist(HWND window, bool advance = false, bool* committed = nullptr);
void create_army_worksheet_controls(HWND window);
void apply_army_worksheet(HWND window);
LRESULT CALLBACK army_worksheet_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK greenbelt_custom_popup_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK inventory_description_prompt_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK custom_building_popup_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
LRESULT CALLBACK manual_stock_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
void open_custom_building_popup(HWND owner, int edit_index = -1);
bool parse_custom_stat_effect_text(const std::string& value, pkkm::CustomStatEffect& result);
LRESULT CALLBACK turn_rules_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

void set_minimum_track_size(LPARAM lparam, int width, int height) {
    auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
    info->ptMinTrackSize.x = width;
    info->ptMinTrackSize.y = height;
}

enum class FieldKind { Text, Integer, Boolean, Choice };
struct EditorField {
    std::wstring label;
    int column = 0;
    FieldKind kind = FieldKind::Text;
    HWND control = nullptr;
    std::function<std::wstring()> read_text;
    std::function<void(const std::wstring&)> write_text;
    std::function<bool()> read_bool;
    std::function<void(bool)> write_bool;
    std::vector<std::wstring> options;
    std::vector<int> option_values;
    std::function<int()> read_choice;
    std::function<void(int)> write_choice;
};
std::vector<EditorField> editor_fields;

std::string narrow(const std::wstring& value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) throw std::runtime_error("Could not convert text to UTF-8");
    std::string result(static_cast<size_t>(size), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
            result.data(), size, nullptr, nullptr) <= 0) {
        throw std::runtime_error("Could not convert text to UTF-8");
    }
    return result;
}

std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) throw std::runtime_error("Could not convert text from UTF-8");
    std::wstring result(static_cast<size_t>(size), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()),
            result.data(), size) <= 0) {
        throw std::runtime_error("Could not convert text from UTF-8");
    }
    return result;
}

std::string next_settlement_id(const std::vector<pkkm::Settlement>& settlements) {
    for (size_t candidate = 1;; ++candidate) {
        const std::string id = "settlement." + std::to_string(candidate);
        const auto found = std::find_if(settlements.begin(), settlements.end(),
            [&id](const auto& settlement) { return settlement.id == id; });
        if (found == settlements.end()) return id;
    }
}

void ensure_settlement_ids(std::vector<pkkm::Settlement>& settlements) {
    for (auto& settlement : settlements)
        if (settlement.id.empty())
            settlement.id = next_settlement_id(settlements);
}

int parse_integer(const std::wstring& text) {
    if (text.empty())
        throw std::invalid_argument("Enter a whole number within the supported range.");
    size_t consumed = 0;
    const long long parsed = std::stoll(text, &consumed);
    if (consumed != text.size() || parsed < INT_MIN || parsed > INT_MAX) {
        throw std::invalid_argument("Enter a whole number within the supported range.");
    }
    return static_cast<int>(parsed);
}

double parse_decimal(const std::wstring& text) {
    size_t consumed = 0;
    const double parsed = std::stod(text, &consumed);
    if (consumed != text.size() || !std::isfinite(parsed))
        throw std::invalid_argument("Enter a finite decimal number.");
    return parsed;
}

void add_text_field(const wchar_t* label, int column, std::string& value) {
    auto* target = &value;
    EditorField field;
    field.label = label;
    field.column = column;
    field.kind = FieldKind::Text;
    field.read_text = [target] { return widen(*target); };
    field.write_text = [target](const std::wstring& text) { *target = narrow(text); };
    editor_fields.push_back(std::move(field));
}

void add_integer_field(const wchar_t* label, int column, int& value) {
    auto* target = &value;
    EditorField field;
    field.label = label;
    field.column = column;
    field.kind = FieldKind::Integer;
    field.read_text = [target] { return std::to_wstring(*target); };
    field.write_text = [target](const std::wstring& text) { *target = parse_integer(text); };
    editor_fields.push_back(std::move(field));
}

void add_boolean_field(const wchar_t* label, int column, bool& value) {
    auto* target = &value;
    EditorField field;
    field.label = label;
    field.column = column;
    field.kind = FieldKind::Boolean;
    field.read_bool = [target] { return *target; };
    field.write_bool = [target](bool checked) { *target = checked; };
    editor_fields.push_back(std::move(field));
}

void add_choice_field(const wchar_t* label, int column, std::vector<std::wstring> options,
                      std::vector<int> values, std::function<int()> read,
                      std::function<void(int)> write) {
    EditorField field;
    field.label = label;
    field.column = column;
    field.kind = FieldKind::Choice;
    field.options = std::move(options);
    field.option_values = std::move(values);
    field.read_choice = std::move(read);
    field.write_choice = std::move(write);
    editor_fields.push_back(std::move(field));
}

void capture_editor_baseline() {
    editor_baseline_document = pkkm::serialize_kingdom(kingdom);
    editor_baseline_path = current_path;
    editor_baseline_generation = document_generation;
}

void prepare_editor_fields() {
    edit_draft = kingdom;
    capture_editor_baseline();
    editor_fields.clear();
    auto& rules = edit_draft.rule_inputs;
    add_text_field(L"Kingdom name", 0, edit_draft.name);
    add_integer_field(L"Turn", 0, edit_draft.turn);
    add_integer_field(L"Treasury (BP)", 0, edit_draft.treasury_bp);
    add_integer_field(L"Unrest", 0, edit_draft.unrest);
    add_boolean_field(L"Automatic city magic items", 0, edit_draft.auto_generate_city_magic_items);
    add_choice_field(L"Spell item source", 1,
        {L"Legacy unspecified", L"d20PFSRD", L"Ultimate Equipment (unverified)"},
        {static_cast<int>(pkkm::SpellItemProfile::LegacyUnspecified),
         static_cast<int>(pkkm::SpellItemProfile::D20PFSRD),
         static_cast<int>(pkkm::SpellItemProfile::UltimateEquipment)},
        [] { return static_cast<int>(edit_draft.spell_item_source_profile); },
        [](int value) { edit_draft.spell_item_source_profile = static_cast<pkkm::SpellItemProfile>(value); });
    add_choice_field(L"City stock source", 0, {L"Legacy catalog", L"Captured tables (partial)"}, {0, 1},
        [] { return edit_draft.magic_item_upkeep_source == "capture-tables" ? 1
                  : edit_draft.magic_item_upkeep_source == "legacy-catalog" ? 0 : -1; },
        [](int value) {
            if (value != 0 && value != 1) throw std::invalid_argument("Unsupported city stock source");
            edit_draft.magic_item_upkeep_source = value == 1 ? "capture-tables" : "legacy-catalog";
        });
    add_text_field(L"Alignment code", 0, rules.alignment);
    add_integer_field(L"Kingdom size", 0, rules.kingdom_size);
    add_integer_field(L"City districts", 0, rules.total_city_districts);
    add_integer_field(L"Other Control DC", 0, rules.control_dc_other);
    add_integer_field(L"City count", 0, rules.city_count);
    add_integer_field(L"City population", 0, rules.total_city_population);
    add_integer_field(L"Economy events", 0, rules.economy.events);
    add_integer_field(L"Economy improvements", 0, rules.economy.improvements);
    add_integer_field(L"Economy other", 0, rules.economy.other);
    add_integer_field(L"Loyalty events", 0, rules.loyalty.events);
    add_integer_field(L"Loyalty improvements", 0, rules.loyalty.improvements);
    add_integer_field(L"Loyalty other", 0, rules.loyalty.other);
    add_integer_field(L"Stability events", 0, rules.stability.events);
    add_integer_field(L"Stability improvements", 0, rules.stability.improvements);
    add_integer_field(L"Stability other", 0, rules.stability.other);

    const std::vector<std::wstring> promotion_names{L"None", L"Token", L"Standard", L"Aggressive", L"Expansionist"};
    add_choice_field(L"Promotion law", 1, promotion_names, {0, 1, 2, 3, 4},
        [&rules] { return static_cast<int>(rules.laws.promotion); },
        [&rules](int value) { rules.laws.promotion = static_cast<pkkm::PromotionLaw>(value); });
    add_boolean_field(L"Cathedral present", 1, rules.laws.has_cathedral);
    const std::vector<std::wstring> taxation_names{L"None", L"Light", L"Normal", L"Heavy", L"Overwhelming"};
    add_choice_field(L"Taxation", 1, taxation_names, {0, 1, 2, 3, 4},
        [&rules] { return static_cast<int>(rules.laws.taxation); },
        [&rules](int value) { rules.laws.taxation = static_cast<pkkm::TaxationLaw>(value); });
    add_boolean_field(L"Waterfront present", 1, rules.laws.has_waterfront);
    add_choice_field(L"Holiday interval", 1, {L">None", L"1 month", L"6 months", L"12 months", L"24 months"},
        {0, 1, 6, 12, 24}, [&rules] { return rules.laws.holiday_interval_months; },
        [&rules](int value) { rules.laws.holiday_interval_months = value; });
    add_integer_field(L"Baron bonus", 1, rules.leadership.baron_bonus);
    add_boolean_field(L"Baron: Economy", 1, rules.leadership.baron_benefits.economy);
    add_boolean_field(L"Baron: Loyalty", 1, rules.leadership.baron_benefits.loyalty);
    add_boolean_field(L"Baron: Stability", 1, rules.leadership.baron_benefits.stability);
    add_choice_field(L"Spymaster benefit", 1, {L"Economy", L"Loyalty", L"Stability"}, {0, 1, 2},
        [&rules] { return static_cast<int>(rules.leadership.spymaster_benefit); },
        [&rules](int value) { rules.leadership.spymaster_benefit = static_cast<pkkm::KingdomStatFocus>(value); });

    auto add_slot = [](const wchar_t* role, pkkm::LeadershipSlot& slot) {
        std::wstring filled_label(role);
        filled_label += L" filled";
        add_boolean_field(filled_label.c_str(), 2, slot.filled);
        std::wstring bonus_label(role);
        bonus_label += L" bonus";
        add_integer_field(bonus_label.c_str(), 2, slot.bonus);
    };
    auto& leaders = rules.leadership;
    add_slot(L"Councilor", leaders.councilor);
    add_slot(L"General", leaders.general);
    add_slot(L"Grand Diplomat", leaders.grand_diplomat);
    add_slot(L"High Priest", leaders.high_priest);
    add_slot(L"Magister", leaders.magister);
    add_slot(L"Marshal", leaders.marshal);
    add_slot(L"Royal Enforcer", leaders.royal_enforcer);
    add_slot(L"Spymaster", leaders.spymaster);
    add_slot(L"Treasurer", leaders.treasurer);
    add_slot(L"Warden", leaders.warden);
}

void refresh(HWND display) {
    const auto summary = pkkm::calculate_kingdom_summary(
        kingdom.unrest, kingdom.rule_inputs, kingdom.settlements, &building_catalog, &kingdom.greenbelt_map);
    const auto signed_component = [](int value) {
        return value > 0 ? L"+" + std::to_wstring(value) : std::to_wstring(value);
    };
    const auto breakdown_line = [&signed_component](const pkkm::KingdomStatBreakdown& stat) {
        return L"\r\n  Modifiers: events " + signed_component(stat.events)
            + L", alignment " + signed_component(stat.alignment)
            + L", improvements " + signed_component(stat.improvements)
            + L", leadership " + signed_component(stat.leadership)
            + L", laws " + signed_component(stat.laws)
            + L", unrest " + signed_component(stat.unrest_adjustment)
            + L", vacancies " + signed_component(stat.vacancy_adjustment)
            + L", other " + signed_component(stat.other);
    };
    std::wstring text = widen(kingdom.name) + L" - Turn " + std::to_wstring(kingdom.turn)
        + L"\r\nTreasury: " + std::to_wstring(kingdom.treasury_bp) + L" BP"
        + L"\r\nUnrest: " + std::to_wstring(kingdom.unrest)
        + L"\r\nCalendar notes: " + std::to_wstring(kingdom.calendar_notes.size())
        + L" of " + std::to_wstring(pkkm::calendar_template_entries().size()) + L" source month entries"
        + L"\r\nAlignment: " + widen(kingdom.rule_inputs.alignment)
        + L"\r\nControl DC: " + std::to_wstring(summary.control_dc)
        + L" | Population: " + std::to_wstring(summary.population)
        + L"\r\n\r\nKingdom Statistics\r\nEconomy: " + std::to_wstring(summary.economy.total)
        + L" (" + std::to_wstring(summary.economy.check_threshold_percent) + L"% check)"
        + L"\r\nLoyalty: " + std::to_wstring(summary.loyalty.total)
        + L" (" + std::to_wstring(summary.loyalty.check_threshold_percent) + L"% check)"
        + L"\r\nStability: " + std::to_wstring(summary.stability.total)
        + L" (" + std::to_wstring(summary.stability.check_threshold_percent) + L"% check)"
        + breakdown_line(summary.economy) + breakdown_line(summary.loyalty) + breakdown_line(summary.stability)
        + L"\r\n\r\nSettlements\r\n";
    if (summary.settlement_totals.count > 0) {
        const auto& totals = summary.settlement_totals;
        text += L"Totals: " + std::to_wstring(totals.count) + L" settlements | population "
            + std::to_wstring(totals.population) + L" | districts " + std::to_wstring(totals.districts)
            + L" | lots " + std::to_wstring(totals.lots)
            + L" | Economy " + signed_component(totals.economy)
            + L" | Loyalty " + signed_component(totals.loyalty)
            + L" | Stability " + signed_component(totals.stability)
            + L" | Defense " + signed_component(totals.defense) + L"\r\n";
    }
    if (kingdom.settlements.empty()) text += L"(none)\r\n";
    for (const auto& settlement : kingdom.settlements) {
        const auto size = pkkm::calculate_settlement_size(settlement, building_catalog);
        const auto market = pkkm::calculate_settlement_market_reference(settlement, building_catalog);
        const auto catalog_cost = pkkm::calculate_settlement_catalog_cost(settlement, building_catalog);
        const auto magic_items = pkkm::preview_settlement_magic_items(settlement, building_catalog);
        text += L"- " + widen(settlement.name) + L" - population "
            + std::to_wstring(size.population) + L", districts " + std::to_wstring(size.districts)
            + L", lots " + std::to_wstring(size.lots)
            + L", Economy " + signed_component(settlement.economy)
            + L", Loyalty " + signed_component(settlement.loyalty)
            + L", Stability " + signed_component(settlement.stability)
            + L", Defense " + signed_component(settlement.defense) + L"\n"
            + L"  Market reference only: base value " + std::to_wstring(market.base_value)
            + L", buy limit " + std::to_wstring(market.buy_limit)
            + L", sell limit " + std::to_wstring(market.sell_limit)
            + L", spellcasting level " + std::to_wstring(market.spellcasting_level) + L"\n"
            + L"  Catalog cost reference only: " + std::to_wstring(catalog_cost) + L" BP\n"
            + L"  Magic-item slots preview: minor " + std::to_wstring(magic_items.minor_slots)
            + L", medium " + std::to_wstring(magic_items.medium_slots)
            + L", major " + std::to_wstring(magic_items.major_slots) + L"\n";
        if (!settlement.building_inventory.empty()) {
            text += L"  Building inventory: ";
            for (size_t index = 0; index < settlement.building_inventory.size(); ++index) {
                if (index > 0) text += L", ";
                const auto& building = settlement.building_inventory[index];
                text += widen(building.name) + L" x " + std::to_wstring(building.count);
            }
            text += L"\n";
            for (const auto& building : settlement.building_inventory) {
                const auto found = std::find_if(building_catalog.begin(), building_catalog.end(), [&building](const pkkm::BuildingCatalogEntry& entry) {
                    return entry.kind == pkkm::CatalogRowKind::Improvement && entry.name == building.name;
                });
                if (found == building_catalog.end()) continue;
                if (found->cost != 0 || found->lots != 0 || !found->upgrade_from.empty() || !found->upgrade_to.empty()
                    || !found->discounts.empty() || !found->magic_item.empty()) {
                    text += L"  Catalog reference: " + widen(found->name)
                        + L" | source row " + std::to_wstring(found->source_row)
                        + L" | cost " + std::to_wstring(found->cost) + L" BP"
                        + L" | lots " + std::to_wstring(found->lots);
                    if (!found->upgrade_from.empty()) text += L" | upgrades from " + widen(found->upgrade_from);
                    if (!found->upgrade_to.empty()) text += L" | upgrades to " + widen(found->upgrade_to);
                    if (!found->discounts.empty()) text += L" | discounts " + widen(found->discounts);
                    if (!found->magic_item.empty()) text += L" | magic item " + widen(found->magic_item);
                    text += L"\n";
                }
            }
            const auto effects = pkkm::calculate_settlement_building_totals(settlement, building_catalog);
            if (settlement.apply_catalog_stat_effects) {
                text += L"  Catalog stat bonuses applied to kingdom totals: Economy " + signed_component(effects.economy)
                    + L" | Loyalty " + signed_component(effects.loyalty)
                    + L" | Stability " + signed_component(effects.stability)
                    + L" | Defense/Unrest preview only: Defense " + signed_component(effects.defense)
                    + L" | Unrest " + signed_component(effects.unrest)
                    + L" | Other source previews: Corruption " + signed_component(effects.corruption)
                    + L" | Crime " + signed_component(effects.crime)
                    + L" | Law " + signed_component(effects.law)
                    + L" | Lore " + signed_component(effects.lore)
                    + L" | Society " + signed_component(effects.society)
                    + L" | Productivity " + signed_component(effects.productivity)
                    + L" | Fame " + signed_component(effects.fame) + L"\r\n";
            } else {
                text += L"  Catalog effects preview (not applied): Economy " + signed_component(effects.economy)
                    + L" | Loyalty " + signed_component(effects.loyalty)
                    + L" | Stability " + signed_component(effects.stability)
                    + L" | Defense " + signed_component(effects.defense)
                    + L" | Unrest " + signed_component(effects.unrest)
                    + L" | Other source previews: Corruption " + signed_component(effects.corruption)
                    + L" | Crime " + signed_component(effects.crime)
                    + L" | Law " + signed_component(effects.law)
                    + L" | Lore " + signed_component(effects.lore)
                    + L" | Society " + signed_component(effects.society)
                    + L" | Productivity " + signed_component(effects.productivity)
                    + L" | Fame " + signed_component(effects.fame) + L"\r\n";
            }
        }
    }
    SetWindowTextW(display, text.c_str());
    const HWND main = GetParent(display);
    SetWindowTextW(main, dirty ? L"PKKM - Kingdom Manager *" : L"PKKM - Kingdom Manager");
}

std::wstring choose_file(HWND owner, bool save) {
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = L"PKKM Kingdom JSON (*.json)\0*.json\0All files\0*.*\0\0";
    dialog.lpstrFile = file;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    dialog.lpstrDefExt = L"json";
    return (save ? GetSaveFileNameW(&dialog) : GetOpenFileNameW(&dialog)) ? file : L"";
}

void create_editor_controls(HWND window) {
    CreateWindowExW(0, L"STATIC", L"Edit the modeled kingdom inputs. Apply recalculates the dashboard; use File > Save to write the changes.",
        WS_CHILD | WS_VISIBLE, 20, 12, 960, 24, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Kingdom and statistics", WS_CHILD | WS_VISIBLE,
        20, 36, 300, 20, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Laws and benefits", WS_CHILD | WS_VISIBLE,
        345, 36, 300, 20, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Leadership", WS_CHILD | WS_VISIBLE,
        670, 36, 300, 20, window, nullptr, app_instance, nullptr);
    int rows[3] = {0, 0, 0};
    for (size_t index = 0; index < editor_fields.size(); ++index) {
        auto& field = editor_fields[index];
        const int x = 20 + field.column * kColumnWidth;
        const int y = 62 + rows[field.column]++ * 26;
        const int control_id = kFieldIdBase + static_cast<int>(index);
        if (field.kind == FieldKind::Boolean) {
            field.control = CreateWindowExW(0, L"BUTTON", field.label.c_str(),
                WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, 300, 23, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(control_id)), app_instance, nullptr);
            SendMessageW(field.control, BM_SETCHECK, field.read_bool() ? BST_CHECKED : BST_UNCHECKED, 0);
            continue;
        }
        CreateWindowExW(0, L"STATIC", field.label.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT,
            x, y + 4, 122, 20, window, nullptr, app_instance, nullptr);
        const int input_x = x + 124;
        if (field.kind == FieldKind::Choice) {
            field.control = CreateWindowExW(0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, input_x, y, 178, 220,
                window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(control_id)), app_instance, nullptr);
            int selection = CB_ERR;
            const int current_value = field.read_choice();
            for (size_t option = 0; option < field.options.size(); ++option) {
                SendMessageW(field.control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(field.options[option].c_str()));
                if (field.option_values[option] == current_value) selection = static_cast<int>(option);
            }
            SendMessageW(field.control, CB_SETCURSEL, selection, 0);
        } else {
            field.control = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", field.read_text().c_str(),
                WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, input_x, y, 178, 23, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(control_id)), app_instance, nullptr);
        }
    }
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        712, 615, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditorApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        810, 615, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditorCancel)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        908, 615, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditorClose)), app_instance, nullptr);
}

void refresh_editor_controls() {
    for (auto& field : editor_fields) {
        if (field.kind == FieldKind::Boolean) {
            SendMessageW(field.control, BM_SETCHECK, field.read_bool() ? BST_CHECKED : BST_UNCHECKED, 0);
        } else if (field.kind == FieldKind::Choice) {
            const int current_value = field.read_choice();
            LRESULT selection = CB_ERR;
            for (size_t index = 0; index < field.option_values.size(); ++index) {
                if (field.option_values[index] == current_value) {
                    selection = static_cast<LRESULT>(index);
                    break;
                }
            }
            SendMessageW(field.control, CB_SETCURSEL, selection, 0);
        } else {
            SetWindowTextW(field.control, field.read_text().c_str());
        }
    }
}

void cancel_editor() {
    edit_draft = kingdom;
    capture_editor_baseline();
    refresh_editor_controls();
}

void apply_editor(HWND window) {
    try {
        if (editor_baseline_generation != document_generation || editor_baseline_path != current_path ||
            editor_baseline_document != pkkm::serialize_kingdom(kingdom)) {
            MessageBoxW(window, L"The kingdom changed while this editor was open. Your draft has not been applied. Copy any needed inputs, then Cancel to reload the current kingdom.", L"Kingdom changed", MB_OK | MB_ICONWARNING);
            return;
        }
        for (auto& field : editor_fields) {
            switch (field.kind) {
                case FieldKind::Text:
                case FieldKind::Integer: {
                    const int length = GetWindowTextLengthW(field.control);
                    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
                    GetWindowTextW(field.control, text.data(), length + 1);
                    text.resize(static_cast<size_t>(length));
                    field.write_text(text);
                    break;
                }
                case FieldKind::Boolean:
                    field.write_bool(SendMessageW(field.control, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    break;
                case FieldKind::Choice: {
                    const LRESULT selected = SendMessageW(field.control, CB_GETCURSEL, 0, 0);
                    if (selected == CB_ERR) throw std::invalid_argument("Select a value for every drop-down field.");
                    field.write_choice(field.option_values[static_cast<size_t>(selected)]);
                    break;
                }
            }
        }
        pkkm::Kingdom candidate = edit_draft;
        const bool turn_changed = candidate.turn != kingdom.turn;
        if (turn_changed && checklist_window && IsWindow(checklist_window) &&
            !turn_checklist_draft_matches_applied()) {
            MessageBoxW(window,
                L"Apply or cancel the checklist draft before changing the turn. Neither draft was changed.",
                L"Checklist draft pending", MB_OK | MB_ICONWARNING);
            return;
        }
        pkkm::validate_city_stock_option_change(kingdom, candidate);
        pkkm::validate(candidate);
        (void)pkkm::calculate_kingdom_summary(
            candidate.unrest, candidate.rule_inputs, candidate.settlements, &building_catalog, &candidate.greenbelt_map);
        kingdom = std::move(candidate);
        dirty = true;
        edit_draft = kingdom;
        capture_editor_baseline();
        refresh_editor_controls();
        if (turn_changed && checklist_window && IsWindow(checklist_window)) {
            const auto progress = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
                [](const auto& item) { return item.turn == kingdom.turn; });
            checklist_skipped_step_ids = progress == kingdom.turn_progress.end()
                ? std::vector<std::string>{} : progress->skipped_step_ids;
            refresh_turn_checklist_controls();
            SetWindowTextW(checklist_window,
                (L"Turn Checklist - Turn " + std::to_wstring(kingdom.turn)).c_str());
        }
        refresh_open_applied_views(GetDlgItem(GetParent(window), kDisplay));
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Invalid kingdom input", MB_OK | MB_ICONWARNING);
    }
}

std::string bundled_catalog_path() {
    wchar_t module_path[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, module_path,
        static_cast<DWORD>(sizeof(module_path) / sizeof(module_path[0])));
    if (length == 0 || length >= sizeof(module_path) / sizeof(module_path[0]))
        throw std::runtime_error("Could not locate the application directory");
    const auto path = std::filesystem::path(std::wstring(module_path, length)).parent_path()
        / L"building_catalog.json";
    return path.u8string();
}

std::string bundled_greenbelt_path() {
    wchar_t module_path[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, module_path,
        static_cast<DWORD>(sizeof(module_path) / sizeof(module_path[0])));
    if (length == 0 || length >= sizeof(module_path) / sizeof(module_path[0]))
        throw std::runtime_error("Could not locate the application directory");
    const auto path = std::filesystem::path(std::wstring(module_path, length)).parent_path()
        / L"Kingmaker-Greenbelt-Map.jpg";
    return path.u8string();
}

void manager_label(HWND window, const wchar_t* text, int x, int y, int width = 130) {
    CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y + 4, width, 22, window, nullptr, app_instance, nullptr);
}

void manager_edit(HWND window, int id, const wchar_t* initial, int x, int y, int width = 130) {
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", initial,
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, width, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app_instance, nullptr);
}

void manager_multiline_edit(HWND window, int id, int x, int y, int width, int height) {
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
        x, y, width, height, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app_instance, nullptr);
}

void manager_value(HWND window, int id, const wchar_t* initial, int x, int y, int width = 130) {
    CreateWindowExW(0, L"STATIC", initial, WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y + 4, width, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app_instance, nullptr);
}

std::wstring manager_text(HWND window, int id) {
    const HWND control = GetDlgItem(window, id);
    const int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    GetWindowTextW(control, text.data(), length + 1);
    text.resize(static_cast<size_t>(length));
    return text;
}

void set_manager_text(HWND window, int id, const std::wstring& text) {
    const HWND control = GetDlgItem(window, id);
    wchar_t class_name[16]{};
    GetClassNameW(control, class_name, 16);
    if (std::wstring(class_name) == L"Edit"
            && (GetWindowLongPtrW(control, GWL_STYLE) & ES_MULTILINE)) {
        std::wstring display;
        display.reserve(text.size());
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == L'\n' && (i == 0 || text[i - 1] != L'\r')) display += L'\r';
            display += text[i];
        }
        SetWindowTextW(control, display.c_str());
    } else {
        SetWindowTextW(control, text.c_str());
    }
}

void create_settlement_controls(HWND window) {
    CreateWindowExW(0, L"STATIC",
        L"Manage settlements and inventories. Catalog Economy/Loyalty/Stability bonuses are opt-in; saved totals remain unchanged.",
        WS_CHILD | WS_VISIBLE, 18, 10, 1010, 25, window, nullptr, app_instance, nullptr);
    manager_label(window, L"Settlements", 20, 40, 180);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 20, 68, 200, 420, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSettlementList)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Add Settlement", WS_CHILD | WS_VISIBLE,
        20, 500, 98, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddSettlement)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Remove", WS_CHILD | WS_VISIBLE,
        122, 500, 98, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRemoveSettlement)), app_instance, nullptr);

    manager_label(window, L"Settlement details", 250, 40, 250);
    manager_label(window, L"Name", 250, 68); manager_edit(window, kSettlementName, L"", 380, 68);
    manager_label(window, L"Population override", 250, 100); manager_edit(window, kSettlementPopulation, L"0", 380, 100);
    manager_label(window, L"District override", 250, 132); manager_edit(window, kSettlementDistricts, L"0", 380, 132);
    manager_label(window, L"Saved Economy total", 250, 164); manager_edit(window, kSettlementEconomy, L"0", 380, 164);
    manager_label(window, L"Saved Loyalty total", 250, 196); manager_edit(window, kSettlementLoyalty, L"0", 380, 196);
    manager_label(window, L"Saved Stability total", 250, 228); manager_edit(window, kSettlementStability, L"0", 380, 228);
    manager_label(window, L"Saved Defense total", 250, 260); manager_edit(window, kSettlementDefense, L"0", 380, 260);
    CreateWindowExW(0, L"BUTTON", L"Apply catalog stat bonuses to kingdom totals",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 250, 294, 280, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSettlementApplyCatalogStats)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Off by default. Saved totals are never rewritten.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 250, 322, 280, 36, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Edit Map...", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        250, 365, 125, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditMap)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Construction...", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        250, 400, 125, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstruction)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"PDF Worksheet...", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        385, 400, 145, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCityWorksheet)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Map: none", WS_CHILD | WS_VISIBLE | SS_LEFT,
        385, 365, 145, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMapSummary)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Effective districts: --", WS_CHILD | WS_VISIBLE | SS_LEFT,
        250, 440, 280, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSettlementEffectiveDistricts)), app_instance, nullptr);

    manager_label(window, L"Building inventory", 540, 40, 240);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 540, 68, 480, 261, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInventoryList)), app_instance, nullptr);
    manager_label(window, L"Catalog improvement", 540, 341, 250);
    manager_label(window, L"Qty", 865, 341, 45);
    CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 540, 370, 310, 190,
        window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCatalogChoice)), app_instance, nullptr);
    manager_edit(window, kBuildingCount, L"1", 865, 370, 55);
    CreateWindowExW(0, L"BUTTON", L"Add", WS_CHILD | WS_VISIBLE,
        930, 370, 90, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddBuilding)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Remove Selected Building", WS_CHILD | WS_VISIBLE,
        540, 408, 190, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRemoveBuilding)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Custom Building...", WS_CHILD | WS_VISIBLE,
        740, 408, 150, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAddCustomBuilding)), app_instance, nullptr);
    manager_label(window, L"New or selected building description (Shop and custom notes)", 540, 446, 420);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL,
        540, 468, 480, 48, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInventoryDescription)), app_instance, nullptr);
    manager_label(window, L"Settlement magic-item stock", 540, 526, 260);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 540, 548, 480, 106, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicStockList)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Remove Selected Stock", WS_CHILD | WS_VISIBLE,
        540, 662, 190, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRemoveMagicStock)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Resolve Pending...", WS_CHILD | WS_VISIBLE,
        740, 662, 190, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPreviewManualStockSpell)), app_instance, nullptr);
    manager_label(window, L"Base value gp", 20, 540, 125);
    manager_edit(window, kMagicAvailabilityBase, L"0", 150, 540, 75);
    manager_label(window, L"Seed", 240, 540, 45);
    manager_edit(window, kMagicAvailabilitySeed, L"1", 290, 540, 90);
    CreateWindowExW(0, L"BUTTON", L"Preview Availability", WS_CHILD | WS_VISIBLE,
        20, 575, 170, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicAvailabilityPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No availability preview.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        200, 575, 330, 40, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicAvailabilityStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        732, 700, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kApplySettlements)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        830, 700, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCancelSettlements)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        928, 700, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCloseSettlements)), app_instance, nullptr);
}

void refresh_settlement_list(HWND window, int selection) {
    const HWND list = GetDlgItem(window, kSettlementList);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& settlement : settlement_draft) {
        const auto name = widen(settlement.name);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    }
    if (selection >= 0 && selection < static_cast<int>(settlement_draft.size()))
        SendMessageW(list, LB_SETCURSEL, selection, 0);
}

const pkkm::BuildingCatalogEntry* catalog_entry(const std::string& name) {
    for (const auto& entry : settlement_catalog) if (entry.name == name) return &entry;
    return nullptr;
}

void refresh_inventory_list(HWND window) {
    const HWND list = GetDlgItem(window, kInventoryList);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())) return;
    const auto& inventory = settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory;
    for (const auto& building : inventory) {
        std::wstring label = widen(building.name) + L" x " + std::to_wstring(building.count);
        if (!building.description.empty()) label += L" | " + widen(building.description);
        if (const auto* definition = catalog_entry(building.name)) {
            label += L" | " + std::to_wstring(definition->cost) + L" BP | "
                + std::to_wstring(definition->lots) + L" lots each";
        } else if (building.custom) {
            label += L" | custom | " + std::to_wstring(building.bp_cost) + L" BP | 1 lot each";
        }
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
}

void refresh_inventory_description(HWND window) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())
        || inventory_active_index < 0
        || inventory_active_index >= static_cast<int>(settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory.size())) {
        set_manager_text(window, kInventoryDescription, L"");
        return;
    }
    set_manager_text(window, kInventoryDescription,
        widen(settlement_draft[static_cast<size_t>(settlement_active_index)]
            .building_inventory[static_cast<size_t>(inventory_active_index)].description));
}

void save_inventory_description(HWND window) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())
        || inventory_active_index < 0
        || inventory_active_index >= static_cast<int>(settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory.size())) return;
    settlement_draft[static_cast<size_t>(settlement_active_index)]
        .building_inventory[static_cast<size_t>(inventory_active_index)].description =
        narrow(manager_text(window, kInventoryDescription));
}

void refresh_magic_stock_list(HWND window) {
    const HWND list = GetDlgItem(window, kMagicStockList);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())) return;
    for (const auto& stock : settlement_draft[static_cast<size_t>(settlement_active_index)].random_magic_item_stock) {
        std::wstring label = widen(stock.tier) + L" slot " + std::to_wstring(stock.slot_index);
        if (stock.state == "manual_resolution" && stock.audit && stock.audit->metamagic_rod) {
            const auto& draft_city = settlement_draft[static_cast<size_t>(settlement_active_index)];
            const auto live_city = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                [&](const auto& item) { return !draft_city.id.empty() && item.id == draft_city.id; });
            bool recorded = false;
            if (live_city != kingdom.settlements.end()) {
                const auto live_stock = std::find_if(live_city->random_magic_item_stock.begin(), live_city->random_magic_item_stock.end(),
                    [&](const auto& item) { return item.tier == stock.tier && item.slot_index == stock.slot_index; });
                recorded = live_stock != live_city->random_magic_item_stock.end() && live_stock->audit
                    && live_stock->audit->metamagic_rod == stock.audit->metamagic_rod;
            }
            label += recorded ? L" | pending | roll recorded" : L" | pending | roll staged: Apply";
        }
        if (stock.state == "manual_resolution") {
            if (stock.audit && !stock.audit->category.empty())
                label += L" | category: " + widen(stock.audit->category);
            else
                label += L" | category unknown";
        }
        label += L" | " + widen(stock.state);
        if (!stock.item_name.empty()) label += L" | " + widen(stock.item_name);
        if (!stock.item_name.empty()) {
            if (stock.price_known)
                label += L" | " + std::to_wstring(stock.price_gp) + L" gp";
            else
                label += L" | price unknown";
        }
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
}

void update_effective_district_display(HWND window) {
    if (!GetDlgItem(window, kSettlementEffectiveDistricts)) return;
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())) {
        set_manager_text(window, kSettlementEffectiveDistricts, L"Effective districts: --");
        return;
    }
    try {
        auto preview = settlement_draft[static_cast<std::size_t>(settlement_active_index)];
        preview.districts = parse_integer(manager_text(window, kSettlementDistricts));
        if (preview.districts < 0) throw std::invalid_argument("Negative district override");
        set_manager_text(window, kSettlementEffectiveDistricts,
            L"Effective districts: " + std::to_wstring(pkkm::effective_settlement_district_count(preview)));
    } catch (const std::exception&) {
        set_manager_text(window, kSettlementEffectiveDistricts, L"Effective districts: invalid override");
    }
}

void refresh_settlement_form(HWND window) {
    const bool has_selection = settlement_active_index >= 0
        && settlement_active_index < static_cast<int>(settlement_draft.size());
    const int field_ids[] = {kSettlementName, kSettlementPopulation, kSettlementDistricts,
        kSettlementEconomy, kSettlementLoyalty, kSettlementStability, kSettlementDefense,
        kSettlementApplyCatalogStats, kInventoryList, kCatalogChoice, kBuildingCount, kAddBuilding,
        kRemoveBuilding, kEditMap, kConstruction, kCityWorksheet, kMagicStockList, kRemoveMagicStock,
        kPreviewManualStockSpell,
        kInventoryDescription, kMagicAvailabilityBase, kMagicAvailabilitySeed,
        kMagicAvailabilityPreview, kMagicAvailabilityStatus};
    for (const int id : field_ids) EnableWindow(GetDlgItem(window, id), has_selection);
    if (!has_selection) {
        for (const int id : {kSettlementName, kSettlementPopulation, kSettlementDistricts,
                kSettlementEconomy, kSettlementLoyalty, kSettlementStability, kSettlementDefense})
            set_manager_text(window, id, L"");
        SendMessageW(GetDlgItem(window, kSettlementApplyCatalogStats), BM_SETCHECK, BST_UNCHECKED, 0);
        set_manager_text(window, kMapSummary, L"Map: none");
        inventory_active_index = -1;
        refresh_inventory_description(window);
        refresh_inventory_list(window);
        refresh_magic_stock_list(window);
        update_effective_district_display(window);
        return;
    }
    const auto& settlement = settlement_draft[static_cast<size_t>(settlement_active_index)];
    set_manager_text(window, kSettlementName, widen(settlement.name));
    set_manager_text(window, kSettlementPopulation, std::to_wstring(settlement.population));
    set_manager_text(window, kSettlementDistricts, std::to_wstring(settlement.districts));
    set_manager_text(window, kSettlementEconomy, std::to_wstring(settlement.economy));
    set_manager_text(window, kSettlementLoyalty, std::to_wstring(settlement.loyalty));
    set_manager_text(window, kSettlementStability, std::to_wstring(settlement.stability));
    set_manager_text(window, kSettlementDefense, std::to_wstring(settlement.defense));
    SendMessageW(GetDlgItem(window, kSettlementApplyCatalogStats), BM_SETCHECK,
        settlement.apply_catalog_stat_effects ? BST_CHECKED : BST_UNCHECKED, 0);
    set_manager_text(window, kMapSummary, settlement.map.rows > 0 && settlement.map.columns > 0
        ? L"Map: " + std::to_wstring(settlement.map.rows) + L"x" + std::to_wstring(settlement.map.columns)
            + L" | B" + std::to_wstring(settlement.map.placements.size())
            + L" L" + std::to_wstring(settlement.map.labels.size())
        : L"Map: none");
    inventory_active_index = -1;
    refresh_inventory_list(window);
    SendMessageW(GetDlgItem(window, kInventoryList), LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    refresh_inventory_description(window);
    refresh_magic_stock_list(window);
    update_effective_district_display(window);
}

void save_active_settlement(HWND window) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())) return;
    save_inventory_description(window);
    auto& settlement = settlement_draft[static_cast<size_t>(settlement_active_index)];
    settlement.name = narrow(manager_text(window, kSettlementName));
    settlement.population = parse_integer(manager_text(window, kSettlementPopulation));
    settlement.districts = parse_integer(manager_text(window, kSettlementDistricts));
    settlement.economy = parse_integer(manager_text(window, kSettlementEconomy));
    settlement.loyalty = parse_integer(manager_text(window, kSettlementLoyalty));
    settlement.stability = parse_integer(manager_text(window, kSettlementStability));
    settlement.defense = parse_integer(manager_text(window, kSettlementDefense));
    settlement.apply_catalog_stat_effects =
        SendMessageW(GetDlgItem(window, kSettlementApplyCatalogStats), BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (settlement.name.empty() || settlement.population < 0 || settlement.districts < 0)
        throw std::invalid_argument("Settlement name must be set; population and districts cannot be negative.");
}

void handle_inventory_selection(HWND window, bool begin_edit) {
    save_inventory_description(window);
    inventory_active_index = static_cast<int>(SendMessageW(
        GetDlgItem(window, kInventoryList), LB_GETCURSEL, 0, 0));
    refresh_inventory_description(window);
    if (begin_edit && inventory_active_index >= 0
        && inventory_active_index < static_cast<int>(settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory.size())
        && settlement_draft[static_cast<size_t>(settlement_active_index)]
            .building_inventory[static_cast<size_t>(inventory_active_index)].custom) {
        open_custom_building_popup(window, inventory_active_index);
    } else if (begin_edit) SetFocus(GetDlgItem(window, kInventoryDescription));
}

void handle_settlement_selection(HWND window) {
    const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kSettlementList), LB_GETCURSEL, 0, 0));
    if (selected == settlement_active_index || selected < 0) return;
    const int previous = settlement_active_index;
    try {
        save_active_settlement(window);
        settlement_active_index = selected;
        refresh_settlement_list(window, selected);
        refresh_settlement_form(window);
    } catch (const std::exception& error) {
        SendMessageW(GetDlgItem(window, kSettlementList), LB_SETCURSEL, previous, 0);
        MessageBoxW(window, widen(error.what()).c_str(), L"Invalid settlement", MB_OK | MB_ICONWARNING);
    }
}

void add_settlement(HWND window) {
    save_active_settlement(window);
    pkkm::Settlement settlement;
    settlement.name = "Settlement " + std::to_string(settlement_draft.size() + 1);
    settlement.id = next_settlement_id(settlement_draft);
    settlement_draft.push_back(std::move(settlement));
    settlement_active_index = static_cast<int>(settlement_draft.size()) - 1;
    refresh_settlement_list(window, settlement_active_index);
    refresh_settlement_form(window);
    SetFocus(GetDlgItem(window, kSettlementName));
}

void remove_settlement(HWND window) {
    save_active_settlement(window);
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size())) return;
    if (MessageBoxW(window, L"Remove the selected settlement and its inventory from this draft?",
            L"Remove settlement", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    settlement_draft.erase(settlement_draft.begin() + settlement_active_index);
    settlement_active_index = settlement_draft.empty() ? -1
        : std::min(settlement_active_index, static_cast<int>(settlement_draft.size()) - 1);
    refresh_settlement_list(window, settlement_active_index);
    refresh_settlement_form(window);
}

void commit_inventory_building(HWND window, const std::string& name, int count, const std::string& description) {
    auto& inventory = settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory;
    const auto found = std::find_if(inventory.begin(), inventory.end(), [&name](const pkkm::Building& item) {
        return item.name == name;
    });
    if (found == inventory.end()) inventory.push_back({name, count, description});
    else {
        if (count > std::numeric_limits<int>::max() - found->count)
            throw std::overflow_error("Building quantity exceeds the supported range.");
        if (!description.empty()) found->description = description;
        found->count += count;
    }
    set_manager_text(window, kBuildingCount, L"1");
    refresh_inventory_list(window);
    const auto active = std::find_if(inventory.begin(), inventory.end(), [&name](const pkkm::Building& item) {
        return item.name == name;
    });
    inventory_active_index = active == inventory.end() ? -1
        : static_cast<int>(active - inventory.begin());
    SendMessageW(GetDlgItem(window, kInventoryList), LB_SETCURSEL, inventory_active_index, 0);
    refresh_inventory_description(window);
}

void open_inventory_description_prompt(HWND owner, const std::string& name, int count,
                                       const std::string& initial_description) {
    if (inventory_description_prompt_window && IsWindow(inventory_description_prompt_window)) {
        SetForegroundWindow(inventory_description_prompt_window);
        return;
    }
    WNDCLASSW prompt_class{};
    if (!GetClassInfoW(app_instance, L"PKKMInventoryDescriptionPrompt", &prompt_class)) {
        prompt_class.lpfnWndProc = inventory_description_prompt_proc;
        prompt_class.hInstance = app_instance;
        prompt_class.lpszClassName = L"PKKMInventoryDescriptionPrompt";
        prompt_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
        prompt_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&prompt_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("Could not register the inventory description prompt class");
    }
    inventory_description_prompt_owner = owner;
    inventory_prompt_building_name = name;
    inventory_prompt_building_count = count;
    inventory_description_prompt_window = CreateWindowExW(WS_EX_DLGMODALFRAME,
        L"PKKMInventoryDescriptionPrompt", L"Building Description",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME,
        kWindowOriginX + 80, kWindowOriginY + 80, 520, 300,
        owner, nullptr, app_instance, nullptr);
    if (!inventory_description_prompt_window)
        throw std::runtime_error("Could not open the building description prompt");
    set_manager_text(inventory_description_prompt_window, kInventoryPromptDescription, widen(initial_description));
    EnableWindow(owner, FALSE);
    ShowWindow(inventory_description_prompt_window, SW_SHOW);
    UpdateWindow(inventory_description_prompt_window);
}

void add_inventory_building(HWND window) {
    if (settlement_active_index < 0) throw std::invalid_argument("Add or select a settlement first.");
    const std::string description_for_new_building = narrow(manager_text(window, kInventoryDescription));
    save_active_settlement(window);
    const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kCatalogChoice), CB_GETCURSEL, 0, 0));
    if (selected < 0 || selected >= static_cast<int>(settlement_catalog.size()))
        throw std::invalid_argument("Select an improvement from the catalog.");
    const int count = parse_integer(manager_text(window, kBuildingCount));
    if (count < 1) throw std::invalid_argument("Building quantity must be at least 1.");
    const std::string& name = settlement_catalog[static_cast<size_t>(selected)].name;
    if (name.rfind("Shop", 0) == 0) {
        open_inventory_description_prompt(window, name, count, description_for_new_building);
        return;
    }
    commit_inventory_building(window, name, count, description_for_new_building);
}

void remove_inventory_building(HWND window) {
    if (settlement_active_index < 0) return;
    const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kInventoryList), LB_GETCURSEL, 0, 0));
    auto& inventory = settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory;
    if (selected < 0 || selected >= static_cast<int>(inventory.size())) return;
    inventory.erase(inventory.begin() + selected);
    inventory_active_index = -1;
    refresh_inventory_list(window);
    refresh_inventory_description(window);
}

void preview_magic_availability(HWND window) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size()))
        throw std::invalid_argument("Select a settlement first.");
    const int base_value = parse_integer(manager_text(window, kMagicAvailabilityBase));
    const auto seed_text = manager_text(window, kMagicAvailabilitySeed);
    size_t consumed = 0;
    const auto seed = std::stoull(seed_text, &consumed);
    if (consumed != seed_text.size()) throw std::invalid_argument("Seed must be a non-negative integer.");
    const auto results = pkkm::preview_random_magic_item_availability(
        settlement_draft[static_cast<size_t>(settlement_active_index)], base_value, seed);
    int available = 0;
    int unavailable = 0;
    int always = 0;
    int deferred = 0;
    int unknown = 0;
    for (const auto& result : results) {
        if (result.status == "above_base_value_always_available") ++always;
        else if (result.status.rfind("at_or_below_base_value_available", 0) == 0) ++available;
        else if (result.status.rfind("at_or_below_base_value_unavailable", 0) == 0) ++unavailable;
        else if (result.status == "manual_resolution_required") ++deferred;
        else if (result.status == "price_unknown") ++unknown;
    }
    set_manager_text(window, kMagicAvailabilityStatus,
        L"Slots: " + std::to_wstring(results.size()) + L" | Available: " + std::to_wstring(available)
        + L" | Unavailable: " + std::to_wstring(unavailable) + L" | Always: " + std::to_wstring(always)
        + L" | Manual: " + std::to_wstring(deferred) + L" | Unknown: " + std::to_wstring(unknown));
}

void remove_magic_stock(HWND window) {
    save_active_settlement(window);
    if (settlement_active_index < 0) throw std::invalid_argument("Select a settlement first.");
    auto& stocks = settlement_draft[static_cast<size_t>(settlement_active_index)].random_magic_item_stock;
    const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kMagicStockList), LB_GETCURSEL, 0, 0));
    if (selected < 0 || selected >= static_cast<int>(stocks.size()))
        throw std::invalid_argument("Select a magic-item stock record first.");
    const auto stock = stocks[static_cast<size_t>(selected)];
    if (stock.state != "generated")
        throw std::invalid_argument("Only generated stock can be removed here; manual-resolution stock requires explicit resolution first.");
    if (MessageBoxW(window, L"Remove this generated item and return its slot to empty?",
            L"Remove magic-item stock", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    pkkm::remove_random_magic_item_stock(
        settlement_draft[static_cast<size_t>(settlement_active_index)],
        stock.tier, stock.slot_index, kingdom.turn);
    refresh_magic_stock_list(window);
}

void capture_settlement_apply_baseline() {
    settlement_applied_baseline = kingdom.settlements;
    settlement_baseline_path = current_path;
    settlement_baseline_generation = document_generation;
    settlement_baseline_turn = kingdom.turn;
}

bool settlement_apply_baseline_matches() {
    if (settlement_baseline_generation != document_generation || settlement_baseline_path != current_path ||
        settlement_baseline_turn != kingdom.turn) return false;
    try {
        auto candidate = kingdom;
        candidate.settlements = settlement_applied_baseline;
        return pkkm::serialize_kingdom(candidate) == pkkm::serialize_kingdom(kingdom);
    } catch (const std::exception&) { return false; }
}

bool apply_settlement_manager(HWND window) {
    try {
        if (!settlement_apply_baseline_matches())
            throw std::invalid_argument("Settlements changed since this editor opened. Copy any needed edits, then Cancel to reload before applying.");
        save_active_settlement(window);
        ensure_settlement_ids(settlement_draft);
        pkkm::Kingdom candidate = kingdom;
        candidate.settlements = settlement_draft;
        pkkm::validate(candidate);
        kingdom.settlements = settlement_draft;
        dirty = true;
        settlement_draft = kingdom.settlements;
        capture_settlement_apply_baseline();
        const HWND owner = GetWindow(window, GW_OWNER);
        if (owner) refresh_open_applied_views(GetDlgItem(owner, kDisplay));
        refresh_magic_stock_list(window);
        SetWindowTextW(window, L"Manage Settlements");
        return true;
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Invalid settlement data", MB_OK | MB_ICONWARNING);
        return false;
    }
}

void cancel_settlement_manager(HWND window) {
    const int selection = settlement_active_index;
    settlement_draft = kingdom.settlements;
    capture_settlement_apply_baseline();
    settlement_active_index = settlement_draft.empty() ? -1
        : std::min(selection, static_cast<int>(settlement_draft.size()) - 1);
    refresh_settlement_list(window, settlement_active_index);
    refresh_settlement_form(window);
    SetWindowTextW(window, L"Manage Settlements");
}

void refresh_construction_lines(HWND window) {
    const HWND list = GetDlgItem(window, kConstructionLines);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& line : construction_lines) {
        std::wstring label = widen(line.building_name) + L" x " + std::to_wstring(line.count)
            + L" @ " + std::to_wstring(line.row) + L"," + std::to_wstring(line.column)
            + L" " + std::to_wstring(line.width) + L"x" + std::to_wstring(line.height);
        if (!line.upgrade_from.empty()) label += L" from " + widen(line.upgrade_from);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
}

void refresh_construction_history(HWND window) {
    const HWND list = GetDlgItem(window, kConstructionHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (size_t index = 0; index < kingdom.construction_transactions.size(); ++index) {
        const auto& record = kingdom.construction_transactions[index];
        std::wstring label = L"#" + std::to_wstring(index) + L" | Turn " + std::to_wstring(record.turn)
            + L" | " + (record.successful ? L"success" : L"failed")
            + (record.reversal ? L" | reversal" : L"")
            + L" | " + std::to_wstring(record.bp_cost) + L" BP";
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
}

std::vector<std::string> construction_terrain_facts(HWND window) {
    std::vector<std::string> facts;
    const auto text = narrow(manager_text(window, kConstructionTerrain));
    std::string token;
    std::istringstream stream(text);
    while (std::getline(stream, token, ',')) {
        const auto first = token.find_first_not_of(" \t");
        const auto last = token.find_last_not_of(" \t");
        if (first != std::string::npos) facts.push_back(token.substr(first, last - first + 1));
    }
    return facts;
}

pkkm::ConstructionRequest construction_request(HWND window) {
    pkkm::ConstructionRequest request;
    request.settlement_id = construction_settlement_id;
    request.lines = construction_lines;
    request.override_building_limit = SendMessageW(GetDlgItem(window, kConstructionLimitOverride), BM_GETCHECK, 0, 0) == BST_CHECKED;
    request.override_failed_checks = SendMessageW(GetDlgItem(window, kConstructionFailureOverride), BM_GETCHECK, 0, 0) == BST_CHECKED;
    request.terrain_facts = construction_terrain_facts(window);
    return request;
}

pkkm::Kingdom construction_candidate() {
    pkkm::validate(kingdom);
    return kingdom;
}

bool settlement_state_matches(const pkkm::Settlement& left, const pkkm::Settlement& right) {
    const auto same_buildings = [](const auto& a, const auto& b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
            return x.name == y.name && x.count == y.count && x.description == y.description
                && x.bp_cost == y.bp_cost && x.custom == y.custom
                && x.stat_effects.size() == y.stat_effects.size()
                && std::equal(x.stat_effects.begin(), x.stat_effects.end(), y.stat_effects.begin(),
                    [](const auto& effect, const auto& other) {
                        return effect.stat == other.stat && effect.delta == other.delta;
                    });
        });
    };
    const auto same_placements = [](const auto& a, const auto& b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
            return x.building_name == y.building_name && x.row == y.row && x.column == y.column
                && x.width == y.width && x.height == y.height;
        });
    };
    const auto same_labels = [](const auto& a, const auto& b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
            return x.text == y.text && x.row == y.row && x.column == y.column
                && x.width == y.width && x.height == y.height;
        });
    };
    const auto same_armor_row = [](const auto& a, const auto& b) {
        return a.minimum == b.minimum && a.maximum == b.maximum && a.row_index == b.row_index
            && a.roll == b.roll && a.name == b.name && a.price_gp == b.price_gp
            && a.source_code == b.source_code && a.provenance_json == b.provenance_json;
    };
    const auto same_stock = [&](const auto& a, const auto& b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [&](const auto& x, const auto& y) {
            const bool audit_matches = x.audit.has_value() == y.audit.has_value()
                && (!x.audit || (x.audit->seed == y.audit->seed
                    && x.audit->category_roll == y.audit->category_roll && x.audit->category == y.audit->category
                    && x.audit->variant == y.audit->variant && x.audit->item_roll == y.audit->item_roll
                    && x.audit->source_profile == y.audit->source_profile && x.audit->algorithm == y.audit->algorithm
                    && x.audit->capture == y.audit->capture && x.audit->metamagic_rod == y.audit->metamagic_rod));
            const bool armor_matches = x.armor_resolution.has_value() == y.armor_resolution.has_value()
                && (!x.armor_resolution || (x.armor_resolution->choice == y.armor_resolution->choice
                    && x.armor_resolution->nested_roll == y.armor_resolution->nested_roll
                    && x.armor_resolution->source_profile == y.armor_resolution->source_profile
                    && x.armor_resolution->parent_provenance_json == y.armor_resolution->parent_provenance_json
                    && x.armor_resolution->nested_provenance_json == y.armor_resolution->nested_provenance_json
                    && x.armor_resolution->source_identity == y.armor_resolution->source_identity
                    && same_armor_row(x.armor_resolution->parent_row, y.armor_resolution->parent_row)
                    && same_armor_row(x.armor_resolution->selected_row, y.armor_resolution->selected_row)));
            return x.tier == y.tier && x.slot_index == y.slot_index && x.state == y.state
                && x.item_name == y.item_name && x.price_gp == y.price_gp && x.source_table == y.source_table
                && x.source_url == y.source_url && x.generated_turn == y.generated_turn
                && x.last_changed_turn == y.last_changed_turn && x.removal_turn == y.removal_turn
                && x.price_known == y.price_known && x.resolution_kind == y.resolution_kind
                && x.resolution_provenance == y.resolution_provenance
                && x.source_validation_identity == y.source_validation_identity && audit_matches && armor_matches;
        });
    };
    const auto same_acknowledgements = [](const auto& a, const auto& b) {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
            return x.settlement_id == y.settlement_id && x.turn == y.turn
                && x.status == y.status && x.reason == y.reason;
        });
    };
    return left.name == right.name && left.population == right.population
        && left.districts == right.districts && left.economy == right.economy
        && left.loyalty == right.loyalty && left.stability == right.stability
        && left.defense == right.defense && left.apply_catalog_stat_effects == right.apply_catalog_stat_effects
        && left.city_layout.north == right.city_layout.north && left.city_layout.south == right.city_layout.south
        && left.city_layout.west == right.city_layout.west && left.city_layout.east == right.city_layout.east
        && left.city_layout.base_value == right.city_layout.base_value
        && std::equal(std::begin(left.city_layout.item_columns), std::end(left.city_layout.item_columns),
            std::begin(right.city_layout.item_columns))
        && left.id == right.id
        && same_buildings(left.building_inventory, right.building_inventory)
        && same_stock(left.random_magic_item_stock, right.random_magic_item_stock)
        && same_stock(left.random_magic_item_history, right.random_magic_item_history)
        && left.magic_item_upkeep_turn == right.magic_item_upkeep_turn
        && same_acknowledgements(left.magic_item_upkeep_acknowledgements, right.magic_item_upkeep_acknowledgements)
        && left.map.rows == right.map.rows && left.map.columns == right.map.columns
        && left.map.template_id == right.map.template_id
        && same_placements(left.map.placements, right.map.placements)
        && same_labels(left.map.labels, right.map.labels);
}

bool settlement_draft_matches_live() {
    try {
        auto candidate = kingdom;
        candidate.settlements = settlement_draft;
        return pkkm::serialize_kingdom(candidate) == pkkm::serialize_kingdom(kingdom);
    } catch (const std::exception&) {
        return false;
    }
}

bool stock_snapshot_matches(const pkkm::SettlementMagicItemStock& left,
                            const pkkm::SettlementMagicItemStock& right) {
    const bool audit_matches = left.audit.has_value() == right.audit.has_value()
        && (!left.audit || (left.audit->seed == right.audit->seed
            && left.audit->category_roll == right.audit->category_roll
            && left.audit->category == right.audit->category
            && left.audit->variant == right.audit->variant
            && left.audit->item_roll == right.audit->item_roll
            && left.audit->source_profile == right.audit->source_profile
            && left.audit->algorithm == right.audit->algorithm
            && left.audit->capture == right.audit->capture
            && left.audit->metamagic_rod == right.audit->metamagic_rod));
    return left.tier == right.tier && left.slot_index == right.slot_index
        && left.state == right.state && left.item_name == right.item_name
        && left.price_gp == right.price_gp && left.source_table == right.source_table
        && left.source_url == right.source_url && left.generated_turn == right.generated_turn
        && left.last_changed_turn == right.last_changed_turn && left.removal_turn == right.removal_turn
        && left.price_known == right.price_known && left.resolution_kind == right.resolution_kind
        && left.resolution_provenance == right.resolution_provenance
        && left.source_validation_identity == right.source_validation_identity && audit_matches
        && !left.armor_resolution && !right.armor_resolution;
}

bool settlement_baseline_matches_live(const pkkm::Settlement& snapshot) {
    if (!settlement_draft_matches_live() || settlement_active_index < 0
        || settlement_active_index >= static_cast<int>(kingdom.settlements.size())) return false;
    return settlement_state_matches(snapshot,
        kingdom.settlements[static_cast<size_t>(settlement_active_index)]);
}

bool settlement_form_matches_snapshot(const pkkm::Settlement& snapshot) {
    if (!settlement_window || !IsWindow(settlement_window)) return false;
    try {
        if (narrow(manager_text(settlement_window, kSettlementName)) != snapshot.name
            || parse_integer(manager_text(settlement_window, kSettlementPopulation)) != snapshot.population
            || parse_integer(manager_text(settlement_window, kSettlementDistricts)) != snapshot.districts
            || parse_integer(manager_text(settlement_window, kSettlementEconomy)) != snapshot.economy
            || parse_integer(manager_text(settlement_window, kSettlementLoyalty)) != snapshot.loyalty
            || parse_integer(manager_text(settlement_window, kSettlementStability)) != snapshot.stability
            || parse_integer(manager_text(settlement_window, kSettlementDefense)) != snapshot.defense
            || (SendMessageW(GetDlgItem(settlement_window, kSettlementApplyCatalogStats), BM_GETCHECK, 0, 0)
                == BST_CHECKED) != snapshot.apply_catalog_stat_effects) return false;
        const int selected_inventory = static_cast<int>(SendMessageW(
            GetDlgItem(settlement_window, kInventoryList), LB_GETCURSEL, 0, 0));
        if (selected_inventory != inventory_active_index) return false;
        if (selected_inventory >= 0) {
            if (selected_inventory >= static_cast<int>(snapshot.building_inventory.size())
                || narrow(manager_text(settlement_window, kInventoryDescription))
                    != snapshot.building_inventory[static_cast<size_t>(selected_inventory)].description) return false;
        }
    } catch (...) {
        return false;
    }
    return true;
}

bool validate_manual_stock_preview_context() {
    try {
        if (manual_stock_document_generation != document_generation || manual_stock_document_path != current_path ||
            manual_stock_document_snapshot.empty() ||
            pkkm::serialize_kingdom(kingdom) != manual_stock_document_snapshot) return false;
    } catch (const std::exception&) {
        return false;
    }
    if (!manual_stock_preview_context_ready || !settlement_window || !IsWindow(settlement_window)
        || settlement_window != manual_stock_owner_snapshot
        || settlement_active_index != manual_stock_settlement_index
        || kingdom.spell_item_source_profile != manual_stock_spell_profile
        || !settlement_baseline_matches_live(manual_stock_snapshot)
        || !settlement_form_matches_snapshot(manual_stock_snapshot)
        || manual_stock_settlement_id.empty()) return false;
    const auto matches_id = [&id = manual_stock_settlement_id](const auto& city) { return city.id == id; };
    const auto found = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(), matches_id);
    if (found == kingdom.settlements.end()
        || std::count_if(kingdom.settlements.begin(), kingdom.settlements.end(), matches_id) != 1
        || !settlement_state_matches(manual_stock_snapshot, *found)) return false;
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(settlement_window, kMagicStockList), LB_GETCURSEL, 0, 0));
    if (selected != manual_stock_stock_index || selected < 0) return false;
    const auto live_index = static_cast<size_t>(found - kingdom.settlements.begin());
    const auto draft_index = static_cast<size_t>(settlement_active_index);
    if (manual_stock_stock_index >= static_cast<int>(found->random_magic_item_stock.size())
        || manual_stock_stock_index >= static_cast<int>(settlement_draft[draft_index].random_magic_item_stock.size())) return false;
    const auto& live_stock = found->random_magic_item_stock[static_cast<size_t>(manual_stock_stock_index)];
    const auto& draft_stock = settlement_draft[draft_index].random_magic_item_stock[static_cast<size_t>(manual_stock_stock_index)];
    return live_index == draft_index && stock_snapshot_matches(manual_stock_target_snapshot, live_stock)
        && stock_snapshot_matches(manual_stock_target_snapshot, draft_stock)
        && live_stock.state == "manual_resolution";
}

void preview_manual_stock_eyes(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockEyesTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit eyes tables.");
        const int roll = parse_integer(manager_text(window, kManualStockEyesRoll));
        const auto result = pkkm::wondrous_eyes_reference(tiers[selected], roll);
        std::wstring details = widen(result.at("caption").get<std::string>())
            + L" | roll " + std::to_wstring(roll);
        const auto& row = result.at("row");
        if (row.is_null()) {
            details += L" | Unresolved source gap; no captured row is available.";
        } else {
            details += L" | ";
            for (const auto& cell : row.at("cells")) {
                if (details.back() != L' ') details += L" | ";
                details += widen(cell.at("text").get<std::string>());
            }
        }
        details += L" | Anchor: " + widen(result.at("anchor").get<std::string>());
        details += L" | Source: " + widen(result.at("source_url").get<std::string>());
        details += L" | Manual reference only; not stock routing. No stock or audit changed.";
        set_manager_text(window, kManualStockEyesStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockEyesStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_wondrous(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        const int roll = parse_integer(manager_text(window, kManualStockWondrousRoll));
        const auto result = pkkm::wondrous_type_reference(roll);
        std::wstring details = L"Range: " + widen(result.range) + L" | Item: " + widen(result.item)
            + L"\nFragment: " + widen(result.fragment) + L" | Fragment status: "
            + widen(result.fragment_status);
        if (std::string(result.fragment_status) == "broken_fragment")
            details += L"\nBroken fragment: unresolved; literal value preserved as captured.";
        else
            details += L"\nVerified fragment: identifier appeared in the captured page; destination is unverified.";
        details += L"\nSource URL: " + widen(result.source_url)
            + L"\nTable heading: " + widen(result.table_heading)
            + L" | Table index: " + std::to_wstring(result.table_index)
            + L"\nManual reference only; not a stock route. No stock or audit changed.";
        set_manager_text(window, kManualStockWondrousStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockWondrousStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_belt(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockBeltTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit belt tables.");
        const int roll = parse_integer(manager_text(window, kManualStockBeltRoll));
        const auto result = pkkm::wondrous_belt_reference(tiers[selected], roll);
        const auto& cells = result.at("row").at("cells");
        if (!cells.is_array() || cells.size() != 3)
            throw std::invalid_argument("Captured belt row does not contain the expected three cells.");
        std::wstring details = L"GM manual | roll " + std::to_wstring(roll)
            + L" | capture status: " + widen(result.at("status").get<std::string>())
            + L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
            + L" | Item: " + widen(cells.at(1).at("text").get<std::string>())
            + L" | Price: " + widen(cells.at(2).at("text").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L" | index " + std::to_wstring(result.at("table_index").get<int>())
            + L" | tier " + widen(result.at("variant").get<std::string>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& links = cells.at(1).value("links", nlohmann::json::array());
        if (!links.is_array() || links.empty()) {
            details += L"\nItem link: no captured target.";
        } else {
            for (const auto& link : links) {
                const auto url = link.value("url", link.value("href", std::string{}));
                const auto status = link.value("status", std::string("unknown"));
                details += L"\nItem link: " + widen(url) + L" | status: " + widen(status);
                if (status == "unverified_target")
                    details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: "
            + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing. No stock or audit changed.";
        set_manager_text(window, kManualStockBeltStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockBeltStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_body(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockBodyTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit body tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockBodyRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        const auto result = pkkm::wondrous_body_reference(tiers[selected], roll);
        const auto& cells = result.at("row").at("cells");
        if (!cells.is_array() || cells.size() != 3)
            throw std::invalid_argument("Captured body row does not contain the expected three cells.");
        std::wstring details = L"GM manual | roll " + std::to_wstring(roll)
            + L" | capture status: " + widen(result.at("status").get<std::string>())
            + L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
            + L" | Item: " + widen(cells.at(1).at("text").get<std::string>())
            + L" | Price: " + widen(cells.at(2).at("text").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L" | Table index: " + std::to_wstring(result.at("table_index").get<int>())
            + L" | tier " + widen(result.at("tier").get<std::string>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& links = cells.at(1).value("links", nlohmann::json::array());
        if (!links.is_array() || links.empty()) {
            details += L"\nItem link: no captured target.";
        } else {
            for (const auto& link : links) {
                const auto url = link.value("url", link.value("href", std::string{}));
                const auto status = link.value("status", std::string("unknown"));
                details += L"\nItem link: " + widen(url) + L" | status: " + widen(status);
                if (status == "unverified_target")
                    details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: "
            + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing. No stock or audit changed.";
        set_manager_text(window, kManualStockBodyStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockBodyStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_chest(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockChestTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Chest tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockChestRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        const auto result = pkkm::wondrous_chest_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L" | Roll: " + std::to_wstring(roll)
            + L" | Lookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L" | Table index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto status = result.at("status").get<std::string>();
        const auto& row = result.at("row");
        if (status == "pending_source_gap") {
            if (!row.is_null())
                throw std::invalid_argument("Chest source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (status != "captured_row" || row.is_null())
                throw std::invalid_argument("Chest lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Chest row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) {
                details += L"\nItem link: no captured target.";
            } else {
                for (const auto& link : links) {
                    const auto link_text = link.value("text", std::string{});
                    const auto target = link.value("href", link.value("url", std::string{}));
                    const auto link_status = link.value("status", std::string("unknown"));
                    details += L"\nItem link text: " + widen(link_text)
                        + L"\nItem link target: " + widen(target)
                        + L"\nItem link status: " + widen(link_status);
                    if (link_status == "unverified_target")
                        details += L" (destination not verified)";
                }
            }
        }
        details += L"\nCapture response SHA-256: "
            + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing."
            + L"\nNo stock or audit changed.";
        set_manager_text(window, kManualStockChestStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockChestStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_head(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockHeadTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Head tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockHeadRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");

        const auto result = pkkm::wondrous_head_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto lookup_status = result.at("status").get<std::string>();
        const auto& row = result.at("row");
        if (lookup_status == "pending_source_gap") {
            if (!row.is_null())
                throw std::invalid_argument("Head source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (lookup_status != "captured_row" || row.is_null())
                throw std::invalid_argument("Head lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Head row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) {
                details += L"\nItem link: no captured target.";
            } else {
                for (const auto& link : links) {
                    const auto link_text = link.value("text", std::string{});
                    const auto target = link.value("href", link.value("url", std::string{}));
                    const auto link_status = link.value("status", std::string("unknown"));
                    details += L"\nItem link text: " + widen(link_text)
                        + L"\nItem link target: " + widen(target)
                        + L"\nItem link status: " + widen(link_status);
                    if (link_status == "unverified_target")
                        details += L" (destination not verified)";
                }
            }
        }
        details += L"\nCapture response SHA-256: "
            + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing."
            + L"\nNo stock or audit changed.";
        set_manager_text(window, kManualStockHeadStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockHeadStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_feet(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockFeetTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Feet tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockFeetRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");

        const auto result = pkkm::wondrous_feet_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto lookup_status = result.at("status").get<std::string>();
        const auto& row = result.at("row");
        if (lookup_status == "pending_source_gap") {
            if (!row.is_null())
                throw std::invalid_argument("Feet source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (lookup_status != "captured_row" || row.is_null())
                throw std::invalid_argument("Feet lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Feet row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) {
                details += L"\nItem link: no captured target.";
            } else {
                for (const auto& link : links) {
                    const auto link_text = link.value("text", std::string{});
                    const auto target = link.value("href", link.value("url", std::string{}));
                    const auto link_status = link.value("status", std::string("unknown"));
                    details += L"\nItem link text: " + widen(link_text)
                        + L"\nItem link target: " + widen(target)
                        + L"\nItem link status: " + widen(link_status);
                    if (link_status == "unverified_target")
                        details += L" (destination not verified)";
                }
            }
        }
        details += L"\nCapture response SHA-256: "
            + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing."
            + L"\nNo stock or audit changed.";
        set_manager_text(window, kManualStockFeetStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockFeetStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_neck(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockNeckTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Neck tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockNeckRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        const auto result = pkkm::wondrous_neck_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& row = result.at("row");
        if (result.at("status") == "pending_source_gap") {
            if (!row.is_null()) throw std::invalid_argument("Neck source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (result.at("status") != "captured_row" || row.is_null())
                throw std::invalid_argument("Neck lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Neck row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) details += L"\nItem link: no captured target.";
            else for (const auto& link : links) {
                const auto link_text = link.value("text", std::string{});
                const auto href = link.value("href", link.value("url", std::string{}));
                const auto link_status = link.value("status", std::string("unknown"));
                details += L"\nItem link text: " + widen(link_text)
                    + L"\nItem link target: " + widen(href)
                    + L"\nItem link status: " + widen(link_status);
                if (link_status == "unverified_target") details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: " + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing.\nNo stock or audit changed.";
        set_manager_text(window, kManualStockNeckStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockNeckStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_shoulders(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockShouldersTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Shoulders tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockShouldersRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        const auto result = pkkm::wondrous_shoulders_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& row = result.at("row");
        if (result.at("status") == "pending_source_gap") {
            if (!row.is_null()) throw std::invalid_argument("Shoulders source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (result.at("status") != "captured_row" || row.is_null())
                throw std::invalid_argument("Shoulders lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Shoulders row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) details += L"\nItem link: no captured target.";
            else for (const auto& link : links) {
                const auto link_text = link.value("text", std::string{});
                const auto href = link.value("href", link.value("url", std::string{}));
                const auto link_status = link.value("status", std::string("unknown"));
                details += L"\nItem link text: " + widen(link_text)
                    + L"\nItem link target: " + widen(href)
                    + L"\nItem link status: " + widen(link_status);
                if (link_status == "unverified_target") details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: " + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing.\nNo stock or audit changed.";
        set_manager_text(window, kManualStockShouldersStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockShouldersStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_hand(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockHandTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Hand tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockHandRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        const auto result = pkkm::wondrous_hand_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& row = result.at("row");
        if (result.at("status") == "pending_source_gap") {
            if (!row.is_null()) throw std::invalid_argument("Hand source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (result.at("status") != "captured_row" || row.is_null())
                throw std::invalid_argument("Hand lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Hand row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) details += L"\nItem link: no captured target.";
            else for (const auto& link : links) {
                const auto link_text = link.value("text", std::string{});
                const auto href = link.value("href", link.value("url", std::string{}));
                const auto link_status = link.value("status", std::string("unknown"));
                details += L"\nItem link text: " + widen(link_text)
                    + L"\nItem link target: " + widen(href)
                    + L"\nItem link status: " + widen(link_status);
                if (link_status == "unverified_target") details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: " + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing.\nNo stock or audit changed.";
        set_manager_text(window, kManualStockHandStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockHandStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_wrists(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockWristsTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Wrists tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockWristsRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        const auto result = pkkm::wondrous_wrists_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& row = result.at("row");
        if (result.at("status") == "pending_source_gap") {
            if (!row.is_null()) throw std::invalid_argument("Wrists source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (result.at("status") != "captured_row" || row.is_null())
                throw std::invalid_argument("Wrists lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Wrists row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) details += L"\nItem link: no captured target.";
            else for (const auto& link : links) {
                const auto link_text = link.value("text", std::string{});
                const auto href = link.value("href", link.value("url", std::string{}));
                const auto link_status = link.value("status", std::string("unknown"));
                details += L"\nItem link text: " + widen(link_text)
                    + L"\nItem link target: " + widen(href)
                    + L"\nItem link status: " + widen(link_status);
                if (link_status == "unverified_target") details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: " + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing.\nNo stock or audit changed.";
        set_manager_text(window, kManualStockWristsStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockWristsStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_slotless(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Wondrous items")
            throw std::invalid_argument("Select an audited pending Wondrous items row first.");
        static const char* tiers[] = {"lesser-minor", "greater-minor", "lesser-medium",
            "greater-medium", "lesser-major", "greater-major"};
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockSlotlessTier), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected >= static_cast<int>(std::size(tiers)))
            throw std::invalid_argument("Choose one of the six explicit Slotless tables.");
        int roll = 0;
        try {
            roll = parse_integer(manager_text(window, kManualStockSlotlessRoll));
        } catch (const std::invalid_argument&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");
        }
        if (roll < 1 || roll > 100)
            throw std::invalid_argument("Enter a whole-number d100 from 1 to 100.");

        const auto result = pkkm::wondrous_slotless_reference(tiers[selected], roll);
        std::wstring details = L"Selection: " + widen(result.at("selection").get<std::string>())
            + L"\nTier: " + widen(result.at("tier").get<std::string>())
            + L"\nRoll: " + std::to_wstring(roll)
            + L"\nLookup status: " + widen(result.at("status").get<std::string>())
            + L"\nTable: " + widen(result.at("caption").get<std::string>())
            + L"\nTable index: " + std::to_wstring(result.at("table_index").get<int>())
            + L"\nAnchor: #" + widen(result.at("anchor").get<std::string>())
            + L"\nSource URL: " + widen(result.at("source_url").get<std::string>());
        const auto& row = result.at("row");
        if (result.at("status") == "pending_source_gap") {
            if (!row.is_null())
                throw std::invalid_argument("Slotless source-gap result unexpectedly contains a row.");
            details += L"\nUnresolved source gap: no captured row exists for this roll.";
        } else {
            if (result.at("status") != "captured_row" || row.is_null())
                throw std::invalid_argument("Slotless lookup returned an incomplete captured row.");
            const auto& cells = row.at("cells");
            if (!cells.is_array() || cells.size() != 3)
                throw std::invalid_argument("Captured Slotless row does not contain the expected three cells.");
            details += L"\nRange: " + widen(cells.at(0).at("text").get<std::string>())
                + L"\nItem: " + widen(cells.at(1).at("text").get<std::string>())
                + L"\nPrice: " + widen(cells.at(2).at("text").get<std::string>());
            const auto& links = cells.at(1).value("links", nlohmann::json::array());
            if (!links.is_array() || links.empty()) details += L"\nItem link: no captured target.";
            else for (const auto& link : links) {
                const auto link_text = link.value("text", std::string{});
                const auto href = link.value("href", link.value("url", std::string{}));
                const auto link_status = link.value("status", std::string("unknown"));
                details += L"\nItem link text: " + widen(link_text)
                    + L"\nItem link target: " + widen(href)
                    + L"\nItem link status: " + widen(link_status);
                if (link_status == "unverified_target") details += L" (destination not verified)";
            }
        }
        details += L"\nCapture response SHA-256: " + widen(result.at("source_response_sha256").get<std::string>())
            + L"\nInventory SHA-256: " + widen(result.at("inventory_sha256").get<std::string>())
            + L"\nTable matrix SHA-256: " + widen(result.at("cell_matrix_sha256").get<std::string>())
            + L"\nTable links SHA-256: " + widen(result.at("cell_links_sha256").get<std::string>())
            + L"\nManual reference only; not stock routing.\nNo stock or audit changed.";
        set_manager_text(window, kManualStockSlotlessStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockSlotlessStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

void preview_manual_stock_weapon(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        if (stock.state != "manual_resolution" || !stock.audit
            || stock.audit->category != "Weapons" || stock.source_table != "Weapons"
            || stock.audit->source_profile != "d20pfsrd-all-captured"
            || stock.audit->item_roll < 1 || stock.audit->item_roll > 100)
            throw std::invalid_argument("Select an audited pending weapon from the supported captured profile.");

        std::optional<int> nested_roll;
        const auto entered_roll = manager_text(window, kManualStockWeaponRoll);
        if (!entered_roll.empty()) {
            int parsed_roll = 0;
            try {
                parsed_roll = parse_integer(entered_roll);
            } catch (const std::invalid_argument&) {
                throw std::invalid_argument("Enter a whole-number nested d100 from 1 to 100, or leave it blank.");
            } catch (const std::out_of_range&) {
                throw std::invalid_argument("Enter a whole-number nested d100 from 1 to 100, or leave it blank.");
            }
            if (parsed_roll < 1 || parsed_roll > 100)
                throw std::invalid_argument("Enter a whole-number nested d100 from 1 to 100, or leave it blank.");
            nested_roll = parsed_roll;
        }

        const auto result = pkkm::preview_pending_weapon(stock, nested_roll);
        const auto parent_row = nlohmann::json::parse(result.parent_row_json);
        std::wstring details = L"Tier: " + widen(stock.tier)
            + L" | Variant: " + widen(stock.audit->variant)
            + L" | Recorded parent d100: " + std::to_wstring(stock.audit->item_roll)
            + L"\nParent outcome: " + widen(parent_row.dump(2))
            + L"\nParent source provenance: " + widen(result.parent_provenance_json);
        if (result.nested_roll)
            details += L"\nNested d100: " + std::to_wstring(*result.nested_roll);
        if (!result.item_row_json.empty())
            details += L"\nSpecific-weapon outcome: " + widen(nlohmann::json::parse(result.item_row_json).dump(2))
                + L"\nNested source provenance: " + widen(result.nested_provenance_json);
        else if (result.status == pkkm::WeaponPreviewStatus::unresolved_source_gap)
            details += L"\nUnresolved captured source outcome; see source provenance.\nNested source provenance: "
                + widen(result.nested_provenance_json);
        else if (result.status == pkkm::WeaponPreviewStatus::requires_specific_roll)
            details += L"\nThis parent result requires an explicit nested d100 for the specific-weapon table.\nNested source provenance: "
                + widen(result.nested_provenance_json);
        else
            details += L"\nBase weapon branch remains unresolved; choose the weapon and properties manually.";
        if (!result.unresolved.empty()) details += L"\nUnresolved: " + widen(result.unresolved);
        details += L"\nRead-only preview; no stock or audit changed.";
        set_manager_text(window, kManualStockWeaponStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockWeaponStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

std::wstring ungroup_reference_price(const std::string& source_price) {
    std::string value = source_price;
    auto trim = [&value] {
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())))
            value.erase(value.begin());
        while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
            value.pop_back();
    };
    trim();
    if (value.size() >= 2 && value.compare(value.size() - 2, 2, "gp") == 0) {
        value.erase(value.size() - 2);
        trim();
    }
    bool comma_seen = false;
    std::size_t group_digits = 0;
    std::string digits;
    for (unsigned char character : value) {
        if (std::isdigit(character)) {
            digits.push_back(static_cast<char>(character));
            ++group_digits;
        } else if (character == ',') {
            if ((!comma_seen && (group_digits < 1 || group_digits > 3))
                || (comma_seen && group_digits != 3))
                return L"unavailable - verify source";
            comma_seen = true;
            group_digits = 0;
        } else {
            return L"unavailable - verify source";
        }
    }
    if (digits.empty() || (comma_seen && group_digits != 3))
        return L"unavailable - verify source";
    return widen(digits);
}

void invalidate_manual_stock_preview(HWND window) {
    if (!validate_manual_stock_preview_context()) {
        manual_stock_preview_context_ready = false;
        EnableWindow(GetDlgItem(window, kManualStockArmorPreview), FALSE);
        KillTimer(window, 1);
        set_manager_text(window, kManualStockArmorStatus,
            L"Preview unavailable: Settlement, stock selection, or unsaved form changed. Reopen the preview.");
        return;
    }
    set_manager_text(window, kManualStockArmorStatus, L"Inputs changed; preview again.");
}

void preview_manual_stock_armor(HWND window) {
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const auto& stock = manual_stock_target_snapshot;
        const int selected = static_cast<int>(SendMessageW(
            GetDlgItem(window, kManualStockArmorChoice), CB_GETCURSEL, 0, 0));
        if (selected < 0 || selected > 1)
            throw std::invalid_argument("Select Armor or Shield before previewing.");
        const auto choice = selected == 0 ? pkkm::ArmorChoice::armor : pkkm::ArmorChoice::shield;
        std::optional<int> nested_roll = std::nullopt;
        const auto nested_roll_text = manager_text(window, kManualStockArmorRoll);
        if (!nested_roll_text.empty()) nested_roll = parse_integer(nested_roll_text);
        const auto result = pkkm::preview_pending_armor(stock, choice, nested_roll);

        std::wstring details = L"Armor parent reference - all tiers (read-only)\r\n";
        details += L"Tier: " + widen(stock.tier) + L" | Variant: " + widen(stock.audit->variant)
            + L" | Saved parent d100: " + std::to_wstring(stock.audit->item_roll);
        details += L"\r\nParent d100 " + std::to_wstring(result.parent.minimum) + L"-"
            + std::to_wstring(result.parent.maximum) + L": " + widen(result.parent.name);
        if (!result.parent.source_code.empty())
            details += L" | source code: " + widen(result.parent.source_code);
        details += L"\r\nChoice: " + std::wstring(choice == pkkm::ArmorChoice::armor ? L"Armor" : L"Shield");
        if (nested_roll) details += L" | Specific d100: " + std::to_wstring(*nested_roll);
        details += L"\r\nSpecific item: "
            + (result.item.name.empty() ? std::wstring(L"not resolved") : widen(result.item.name));
        if (!result.item.source_code.empty())
            details += L" | source code: " + widen(result.item.source_code);
        auto source_price = result.item.price_gp.empty()
            ? std::wstring(L"not present in this branch") : widen(result.item.price_gp);
        const auto copyable_price = ungroup_reference_price(result.item.price_gp);
        const bool numeric_price = copyable_price != L"unavailable - verify source";
        if (numeric_price && source_price.find(L"gp") == std::wstring::npos) source_price += L" gp";
        details += L" | Source price: " + source_price + L" | Copyable price (gp): ";
        if (numeric_price) details += copyable_price;
        else details += L"unavailable - verify source";
        details += L"\r\nUnresolved: "
            + (result.unresolved.empty() ? std::wstring(L"none reported") : widen(result.unresolved));
        details += L"\r\n" + widen(pkkm::format_pending_armor_provenance(result));
        details += L"\r\nRead-only preview; no stock or audit changed. Item choice, price, legality, and item definition remain manual.";
        set_manager_text(window, kManualStockArmorStatus, details);
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockArmorStatus, L"Preview unavailable: " + widen(error.what()));
    }
}

int manual_stock_reference_window_width(HWND window) {
    // Fixed reference controls occupy 700 client pixels. Keep a margin and
    // account for the frame/scrollbar at the target window's actual DPI.
    RECT bounds{0, 0, 720, 420};
    const UINT dpi = GetDpiForWindow(window);
    AdjustWindowRectExForDpi(&bounds, static_cast<DWORD>(GetWindowLongPtrW(window, GWL_STYLE)),
        FALSE, static_cast<DWORD>(GetWindowLongPtrW(window, GWL_EXSTYLE)), dpi);
    // AdjustWindowRectExForDpi does not reserve a standard scrollbar.
    return bounds.right - bounds.left + GetSystemMetricsForDpi(SM_CXVSCROLL, dpi);
}

void update_manual_stock_scrollbar(HWND window) {
    RECT client{};
    if (!GetClientRect(window, &client)) return;
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = std::max(1, manual_stock_content_height) - 1;
    info.nPage = static_cast<UINT>(std::max(0L, client.bottom - client.top));
    ShowScrollBar(window, SB_VERT, info.nMax + 1 > static_cast<int>(info.nPage));
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int previous_position = manual_stock_scroll_y;
    manual_stock_scroll_y = std::clamp(manual_stock_scroll_y, 0, max_position);
    if (manual_stock_scroll_y != previous_position)
        ScrollWindowEx(window, 0, previous_position - manual_stock_scroll_y, nullptr, nullptr,
            nullptr, nullptr, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
    info.nPos = manual_stock_scroll_y;
    SetScrollInfo(window, SB_VERT, &info, TRUE);
}

void scroll_manual_stock_to(HWND window, int requested_position) {
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    GetScrollInfo(window, SB_VERT, &info);
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int position = std::clamp(requested_position, 0, max_position);
    const int delta = position - manual_stock_scroll_y;
    if (delta == 0) return;
    manual_stock_scroll_y = position;
    SetScrollPos(window, SB_VERT, manual_stock_scroll_y, TRUE);
    ScrollWindowEx(window, 0, -delta, nullptr, nullptr, nullptr, nullptr,
        SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
    InvalidateRect(window, nullptr, FALSE);
}

void manual_stock_ensure_focus_visible(HWND window) {
    if (!manual_stock_scroll_enabled || !window || !IsWindow(window)) return;
    const HWND focused = GetFocus();
    if (!focused || (focused != window && !IsChild(window, focused))) return;
    RECT client{}, focused_rect{};
    if (!GetClientRect(window, &client) || !GetWindowRect(focused, &focused_rect)) return;
    MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&focused_rect), 2);
    int requested_position = manual_stock_scroll_y;
    if (focused_rect.top < client.top)
        requested_position += focused_rect.top - client.top;
    else if (focused_rect.bottom > client.bottom)
        requested_position += focused_rect.bottom - client.bottom;
    if (requested_position != manual_stock_scroll_y)
        scroll_manual_stock_to(window, requested_position);
}

void open_pending_spell_preview(HWND owner) {
    if (manual_stock_window && IsWindow(manual_stock_window)) {
        SetForegroundWindow(manual_stock_window);
        return;
    }
    if (!settlement_draft_matches_live() || settlement_active_index < 0
        || settlement_active_index >= static_cast<int>(kingdom.settlements.size()))
        throw std::invalid_argument("Apply settlement changes before previewing pending stock.");
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(owner, kMagicStockList), LB_GETCURSEL, 0, 0));
    auto& city = kingdom.settlements[static_cast<size_t>(settlement_active_index)];
    if (city.id.empty())
        throw std::invalid_argument("Apply this legacy settlement once before previewing pending stock.");
    const auto& stocks = city.random_magic_item_stock;
    if (selected < 0 || selected >= static_cast<int>(stocks.size())
        || stocks[static_cast<size_t>(selected)].state != "manual_resolution")
        throw std::invalid_argument("Select a pending manual-resolution stock row first.");
    manual_stock_settlement_index = settlement_active_index;
    manual_stock_stock_index = selected;
    manual_stock_snapshot = city;
    manual_stock_document_snapshot = pkkm::serialize_kingdom(kingdom);
    manual_stock_document_generation = document_generation;
    manual_stock_document_path = current_path;
    manual_stock_target_snapshot = stocks[static_cast<size_t>(selected)];
    manual_stock_settlement_id = city.id;
    manual_stock_spell_profile = kingdom.spell_item_source_profile;
    manual_stock_owner_snapshot = owner;
    manual_stock_preview_context_ready = true;
    if (!validate_manual_stock_preview_context()) {
        manual_stock_preview_context_ready = false;
        throw std::invalid_argument("The selected stock or settlement form changed; refresh and select it again.");
    }
    const bool wondrous_reference = manual_stock_target_snapshot.state == "manual_resolution"
        && manual_stock_target_snapshot.audit
        && manual_stock_target_snapshot.audit->category == "Wondrous items";
    const bool weapon_reference = manual_stock_target_snapshot.state == "manual_resolution"
        && manual_stock_target_snapshot.audit
        && manual_stock_target_snapshot.audit->category == "Weapons"
        && manual_stock_target_snapshot.audit->source_profile == "d20pfsrd-all-captured"
        && manual_stock_target_snapshot.source_table == "Weapons"
        && (manual_stock_target_snapshot.tier == "minor" || manual_stock_target_snapshot.tier == "medium"
            || manual_stock_target_snapshot.tier == "major")
        && (manual_stock_target_snapshot.audit->variant == "lesser"
            || manual_stock_target_snapshot.audit->variant == "greater");
    const bool armor_reference = manual_stock_target_snapshot.state == "manual_resolution"
        && manual_stock_target_snapshot.audit
        && manual_stock_target_snapshot.audit->category == "Armor and shields"
        && manual_stock_target_snapshot.audit->source_profile == "d20pfsrd-all-captured"
        && manual_stock_target_snapshot.source_table == "Armor and shields"
        && (manual_stock_target_snapshot.tier == "minor" || manual_stock_target_snapshot.tier == "medium"
            || manual_stock_target_snapshot.tier == "major")
        && (manual_stock_target_snapshot.audit->variant == "lesser"
            || manual_stock_target_snapshot.audit->variant == "greater");
    const DWORD window_style = WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME
        | ((wondrous_reference || armor_reference) ? WS_VSCROLL : 0);
    manual_stock_scroll_y = 0;
    manual_stock_scroll_enabled = wondrous_reference || armor_reference;
    manual_stock_content_height = armor_reference
        ? kManualStockArmorContentHeight : kManualStockWondrousContentHeight;
    const std::wstring settlement_name = manual_stock_snapshot.name.empty()
        ? L"(unnamed settlement)" : widen(manual_stock_snapshot.name);
    const std::wstring resolution_title = L"Pending Stock Resolution - " + settlement_name
        + L" | tier " + widen(manual_stock_target_snapshot.tier)
        + L" | slot index " + std::to_wstring(manual_stock_target_snapshot.slot_index);
    manual_stock_window = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"PKKMManualStockPreview",
        resolution_title.c_str(), window_style,
        kWindowOriginX + 40, kWindowOriginY + 40,
        armor_reference ? 720 : (weapon_reference ? 700 : 520),
        armor_reference ? 640 : (weapon_reference ? 760 : 370), owner, nullptr, app_instance, nullptr);
    if (!manual_stock_window) {
        manual_stock_preview_context_ready = false;
        manual_stock_scroll_enabled = false;
        manual_stock_content_height = kManualStockWondrousContentHeight;
        throw std::runtime_error("Could not open the pending spell preview.");
    }
    ShowWindow(manual_stock_window, SW_SHOW);
    UpdateWindow(manual_stock_window);
}

void preview_manual_stock_spell(HWND window) {
    manual_stock_previewed_rod.reset();
    EnableWindow(GetDlgItem(window, kManualStockStageRoll), FALSE);
    try {
        if (!validate_manual_stock_preview_context())
            throw std::invalid_argument("Preview invalidated. Apply or reselect the settlement and stock row.");
        const int level_roll = parse_integer(manager_text(window, kManualStockSpellRoll));
        const auto& stock = manual_stock_target_snapshot;
        if (stock.audit && stock.audit->category == "Rods") {
            const auto& audit = *stock.audit;
            if (!audit.capture || audit.source_profile != audit.capture->profile
                || stock.source_url != audit.capture->source_url
                || stock.source_table != "rods/" + audit.variant + "-" + stock.tier)
                throw std::invalid_argument("Pending rod has inconsistent capture provenance.");
            const auto result = pkkm::preview_metamagic_rod(pkkm::load_magic_item_tables(),
                pkkm::load_metamagic_rod_tables(), audit.capture->profile,
                audit.variant + "-" + stock.tier, audit.item_roll, level_roll);
            if (!result || result->parent.capture_profile != audit.capture->profile
                || result->parent.verification_status != audit.capture->verification_status
                || result->parent.entry.source_code != audit.capture->source_code
                || result->parent.source_url != audit.capture->source_url)
                throw std::invalid_argument("No matching captured metamagic rod preview.");
            if (stock.audit->metamagic_rod)
                throw std::invalid_argument("This rod already has a recorded roll.");
            manual_stock_previewed_rod = pkkm::MetamagicRodAudit{result->spell_level, level_roll, result->nested.name,
                {result->parent.capture_profile, result->parent.verification_status,
                 result->nested.source_code, result->nested_source_url}};
            EnableWindow(GetDlgItem(window, kManualStockStageRoll), TRUE);
            set_manager_text(window, kManualStockSpellPreview, L"Rod: " + widen(result->nested.name) + L" | pending");
            set_manager_text(window, kManualStockSpellStatus,
                widen(result->parent.verification_status + " | " + result->nested.source_code +
                    std::string(1, char(13)) + char(10) + result->nested_source_url));
            return;
        }
        manual_stock_spell_profile = kingdom.spell_item_source_profile;
        const auto preview = pkkm::preview_pending_spell_level(
            manual_stock_target_snapshot, manual_stock_spell_profile, level_roll);
        std::wstring details = L"Spell level " + std::to_wstring(preview.spell_level);
        if (preview.caster_level) details += L" | caster level " + std::to_wstring(*preview.caster_level);
        details += preview.spell_selection_required ? L" | spell_selection_required" : L" | selection resolved";
        set_manager_text(window, kManualStockSpellPreview, details);
        set_manager_text(window, kManualStockSpellStatus, widen(preview.source_url));
    } catch (const std::exception& error) {
        set_manager_text(window, kManualStockSpellPreview, L"No preview available.");
        set_manager_text(window, kManualStockSpellStatus, widen(error.what()));
        MessageBoxW(window, widen(error.what()).c_str(), L"Spell Preview", MB_OK | MB_ICONWARNING);
    }
}

std::wstring construction_preview_text(const pkkm::ConstructionPreview& preview) {
    std::wstring text = L"Full cost " + std::to_wstring(preview.full_cost)
        + L" BP | Final cost " + std::to_wstring(preview.discounted_cost)
        + L" BP | Discounts " + std::to_wstring(preview.discounted_buildings)
        + L" | Count " + std::to_wstring(preview.construction_count);
    if (preview.failures.empty()) return text + (preview.successful ? L" | Ready to finalize" : L" | No changes");
    text += L" | Failures: ";
    for (size_t index = 0; index < preview.failures.size(); ++index) {
        if (index) text += L"; ";
        text += widen(preview.failures[index]);
    }
    return text;
}

void show_construction_preview(HWND window) {
    const auto request = construction_request(window);
    if (request.lines.empty()) throw std::invalid_argument("Add at least one construction line first.");
    auto candidate = construction_candidate();
    const auto preview = pkkm::apply_construction(candidate, request, settlement_catalog);
    set_manager_text(window, kConstructionStatus, construction_preview_text(preview));
}

void require_clean_construction_settlement(HWND window) {
    const HWND settlement_owner = GetWindow(window, GW_OWNER);
    if (!settlement_owner || !IsWindow(settlement_owner) || settlement_owner != settlement_window ||
        !settlement_apply_baseline_matches() || !settlement_draft_matches_live() ||
        settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size()) ||
        !settlement_form_matches_snapshot(settlement_draft[static_cast<std::size_t>(settlement_active_index)]))
        throw std::invalid_argument("Settlement changes or context changed. Close construction and apply or cancel the settlement draft before retrying.");
}

void finalize_construction(HWND window) {
    const auto request = construction_request(window);
    if (request.lines.empty()) throw std::invalid_argument("Add at least one construction line first.");
    require_clean_construction_settlement(window);
    // Finalization applies only the construction transaction to live state.
    // The guard above prevents this refresh from discarding settlement edits.
    auto candidate = kingdom;
    const auto preview = pkkm::apply_construction(candidate, request, settlement_catalog);
    dirty = true;
    kingdom = std::move(candidate);
    settlement_draft = kingdom.settlements;
    capture_settlement_apply_baseline();
    if (!preview.successful) {
        set_manager_text(window, kConstructionStatus, construction_preview_text(preview));
        refresh_construction_history(window);
        return;
    }
    refresh_construction_history(window);
    set_manager_text(window, kConstructionStatus, construction_preview_text(preview) + L" | Finalized");
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) {
        settlement_draft = kingdom.settlements;
        refresh_settlement_form(owner);
        refresh(GetDlgItem(GetWindow(owner, GW_OWNER), kDisplay));
    }
}

void reverse_selected_construction(HWND window) {
    const HWND history = GetDlgItem(window, kConstructionHistory);
    const int selected = static_cast<int>(SendMessageW(history, LB_GETCURSEL, 0, 0));
    if (selected < 0 || selected >= static_cast<int>(kingdom.construction_transactions.size()))
        throw std::invalid_argument("Select a construction transaction first.");
    require_clean_construction_settlement(window);
    const auto confirmed_document = pkkm::serialize_kingdom(kingdom);
    const auto confirmed_generation = document_generation;
    const auto confirmed_path = current_path;
    const auto confirmed_settlement_id = construction_settlement_id;
    const int confirmed_active_index = settlement_active_index;
    const HWND confirmed_owner = GetWindow(window, GW_OWNER);
    if (MessageBoxW(window, L"Reverse the selected successful construction transaction? This requires explicit confirmation.",
            L"Reverse construction", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    if (!IsWindow(window)) return;
    if (document_generation != confirmed_generation || current_path != confirmed_path ||
        construction_settlement_id != confirmed_settlement_id || settlement_active_index != confirmed_active_index ||
        GetWindow(window, GW_OWNER) != confirmed_owner || GetDlgItem(window, kConstructionHistory) != history ||
        !IsWindow(history) || SendMessageW(history, LB_GETCURSEL, 0, 0) != selected ||
        pkkm::serialize_kingdom(kingdom) != confirmed_document)
        throw std::invalid_argument("Construction context changed during confirmation. Review and retry.");
    require_clean_construction_settlement(window);
    auto candidate = kingdom;
    pkkm::reverse_construction(candidate, static_cast<size_t>(selected), settlement_catalog, true);
    kingdom = std::move(candidate);
    dirty = true;
    settlement_draft = kingdom.settlements;
    capture_settlement_apply_baseline();
    refresh_construction_history(window);
    const HWND settlement_owner = GetWindow(window, GW_OWNER);
    if (settlement_owner && IsWindow(settlement_owner)) {
        refresh_settlement_form(settlement_owner);
        const HWND main_owner = GetWindow(settlement_owner, GW_OWNER);
        if (main_owner && IsWindow(main_owner)) refresh(GetDlgItem(main_owner, kDisplay));
    }
    set_manager_text(window, kConstructionStatus, L"Construction reversal finalized.");
}

void create_construction_controls(HWND window) {
    CreateWindowExW(0, L"STATIC", L"Atomic construction transaction. Preview uses a candidate copy; only Finalize mutates the kingdom.",
        WS_CHILD | WS_VISIBLE, 18, 10, 820, 25, window, nullptr, app_instance, nullptr);
    manager_label(window, L"Building", 20, 48, 90);
    manager_edit(window, kConstructionTarget,
        settlement_catalog.empty() ? L"" : widen(settlement_catalog.front().name).c_str(), 115, 44, 260);
    manager_label(window, L"Upgrade From", 390, 48, 90); manager_edit(window, kConstructionUpgradeFrom, L"", 485, 44, 140);
    manager_label(window, L"Row", 640, 48, 35); manager_edit(window, kConstructionRow, L"0", 680, 44, 55);
    manager_label(window, L"Column", 750, 48, 50); manager_edit(window, kConstructionColumn, L"0", 805, 44, 55);
    manager_label(window, L"Width", 20, 82, 55); manager_edit(window, kConstructionWidth, L"1", 80, 78, 55);
    manager_label(window, L"Height", 150, 82, 55); manager_edit(window, kConstructionHeight, L"1", 210, 78, 55);
    manager_label(window, L"Terrain facts", 280, 82, 85); manager_edit(window, kConstructionTerrain, L"", 375, 78, 485);
    CreateWindowExW(0, L"BUTTON", L"Add line", WS_CHILD | WS_VISIBLE,
        20, 112, 100, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionAddLine)), app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        20, 150, 840, 140, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionLines)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Override building limit", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 300, 190, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionLimitOverride)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Override failed checks", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        220, 300, 180, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionFailureOverride)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview", WS_CHILD | WS_VISIBLE,
        20, 335, 95, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Finalize", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        125, 335, 95, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionFinalize)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
        230, 335, 630, 45, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionStatus)), app_instance, nullptr);
    manager_label(window, L"Construction history", 20, 395, 200);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
        20, 420, 700, 120, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reverse selected", WS_CHILD | WS_VISIBLE,
        735, 420, 125, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConstructionReverse)), app_instance, nullptr);
}

void add_construction_line(HWND window) {
    const std::string target_name = narrow(manager_text(window, kConstructionTarget));
    if (!catalog_entry(target_name))
        throw std::invalid_argument("Enter an exact building name from the catalog.");
    pkkm::ConstructionLine line;
    line.building_name = target_name;
    line.upgrade_from = narrow(manager_text(window, kConstructionUpgradeFrom));
    line.row = parse_integer(manager_text(window, kConstructionRow));
    line.column = parse_integer(manager_text(window, kConstructionColumn));
    line.width = parse_integer(manager_text(window, kConstructionWidth));
    line.height = parse_integer(manager_text(window, kConstructionHeight));
    construction_lines.push_back(std::move(line));
    refresh_construction_lines(window);
}

void open_construction_window(HWND settlement_owner) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size()))
        throw std::invalid_argument("Select a settlement first.");
    save_active_settlement(settlement_owner);
    if (!settlement_draft_matches_live())
        throw std::invalid_argument("Apply settlement changes before opening construction.");
    const std::string settlement_id = settlement_draft[static_cast<size_t>(settlement_active_index)].id;
    const auto live_settlement = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
        [&settlement_id](const auto& settlement) { return settlement.id == settlement_id; });
    if (live_settlement == kingdom.settlements.end())
        throw std::invalid_argument("Apply settlement changes before opening construction.");
    if (!settlement_state_matches(settlement_draft[static_cast<size_t>(settlement_active_index)], *live_settlement))
        throw std::invalid_argument("Apply settlement changes before opening construction.");
    construction_candidate();
    construction_lines.clear();
    construction_settlement_id = settlement_id;
    construction_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMConstruction", L"Construction Transactions",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 900, 600, settlement_owner, nullptr, app_instance, nullptr);
    if (!construction_window) throw std::runtime_error("Could not open construction transactions");
    EnableWindow(settlement_owner, FALSE);
    ShowWindow(construction_window, SW_SHOW);
}

LRESULT CALLBACK construction_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 900, 600);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            create_construction_controls(window);
            refresh_construction_history(window);
            return 0;
        }
        case WM_COMMAND: {
            try {
                const int id = LOWORD(wparam);
                if (id == kConstructionAddLine) add_construction_line(window);
                else if (id == kConstructionPreview) show_construction_preview(window);
                else if (id == kConstructionFinalize) finalize_construction(window);
                else if (id == kConstructionReverse) reverse_selected_construction(window);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Construction transaction", MB_OK | MB_ICONWARNING);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            construction_window = nullptr;
            construction_lines.clear();
            construction_settlement_id.clear();
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK army_worksheet_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 760, 650);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            create_army_worksheet_controls(window);
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            if (id == kArmyApply) apply_army_worksheet(window);
            else if (id == kArmyCancel) SetWindowTextW(GetDlgItem(window, kArmyStatus), L"Draft cancelled. No army mutation was applied.");
            else if (id == kArmyClose) DestroyWindow(window);
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            army_window = nullptr;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK inventory_description_prompt_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 520, 300);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            const std::wstring title = L"Description for " + widen(inventory_prompt_building_name);
            manager_label(window, title.c_str(), 20, 18, 460);
            manager_multiline_edit(window, kInventoryPromptDescription, 20, 52, 460, 150);
            CreateWindowExW(0, L"BUTTON", L"Add Building", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                250, 225, 110, 30, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInventoryPromptApply)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
                375, 225, 105, 30, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kInventoryPromptCancel)), app_instance, nullptr);
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            if (id == kInventoryPromptApply) {
                try {
                    const HWND owner = inventory_description_prompt_owner;
                    if (!owner || !IsWindow(owner)) throw std::runtime_error("Settlement editor is no longer available.");
                    commit_inventory_building(owner, inventory_prompt_building_name,
                        inventory_prompt_building_count, narrow(manager_text(window, kInventoryPromptDescription)));
                    DestroyWindow(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Building description", MB_OK | MB_ICONWARNING);
                }
            } else if (id == kInventoryPromptCancel) {
                DestroyWindow(window);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            const HWND owner = inventory_description_prompt_owner;
            inventory_description_prompt_window = nullptr;
            inventory_description_prompt_owner = nullptr;
            inventory_prompt_building_name.clear();
            inventory_prompt_building_count = 0;
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void open_custom_building_popup(HWND owner, int edit_index) {
    if (settlement_active_index < 0 || settlement_active_index >= static_cast<int>(settlement_draft.size()))
        throw std::invalid_argument("Select a settlement first.");
    if (custom_building_popup_window && IsWindow(custom_building_popup_window)) {
        SetForegroundWindow(custom_building_popup_window);
        return;
    }
    save_active_settlement(owner);
    WNDCLASSW popup_class{};
    if (!GetClassInfoW(app_instance, L"PKKMCustomBuilding", &popup_class)) {
        popup_class.lpfnWndProc = custom_building_popup_proc;
        popup_class.hInstance = app_instance;
        popup_class.lpszClassName = L"PKKMCustomBuilding";
        popup_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
        popup_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&popup_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("Could not register the custom building dialog class");
    }
    custom_building_popup_owner = owner;
    custom_building_popup_edit_index = edit_index;
    custom_building_popup_window = CreateWindowExW(WS_EX_DLGMODALFRAME,
        L"PKKMCustomBuilding", edit_index >= 0 ? L"Edit Custom Building" : L"Custom Building",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME,
        kWindowOriginX + 40, kWindowOriginY + 40, 640, 520,
        owner, nullptr, app_instance, nullptr);
    if (!custom_building_popup_window)
        throw std::runtime_error("Could not open the custom building dialog");
    EnableWindow(owner, FALSE);
    ShowWindow(custom_building_popup_window, SW_SHOW);
    UpdateWindow(custom_building_popup_window);
}

LRESULT CALLBACK custom_building_popup_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 640, 520);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            manager_label(window, L"Name", 20, 18, 110);
            manager_edit(window, kCustomBuildingName, L"", 140, 18, 430);
            manager_label(window, L"Quantity", 20, 50, 110);
            manager_edit(window, kCustomBuildingCount, L"1", 140, 50, 70);
            manager_label(window, L"BP cost each", 240, 50, 100);
            manager_edit(window, kCustomBuildingBpCost, L"0", 345, 50, 75);
            manager_label(window, L"Description", 20, 84, 110);
            manager_multiline_edit(window, kCustomBuildingDescription, 140, 84, 430, 90);
            manager_label(window, L"Structured effects (automatic, max 5)", 20, 184, 260);
            static const std::vector<std::string> stats{
                "Economy", "Loyalty", "Stability", "Defense", "Unrest", "Consumption"};
            for (int index = 0; index < 5; ++index) {
                const int y = 214 + index * 38;
                CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                    140, y, 180, 150, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCustomBuildingEffectStatBase + index)),
                    app_instance, nullptr);
                for (const auto& stat : stats) {
                    const auto label = widen(stat);
                    SendMessageW(GetDlgItem(window, kCustomBuildingEffectStatBase + index), CB_ADDSTRING, 0,
                        reinterpret_cast<LPARAM>(label.c_str()));
                }
                manager_edit(window, kCustomBuildingEffectDeltaBase + index, L"", 340, y, 75);
                manager_label(window, L"delta", 425, y + 2, 55);
            }
            CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                355, 440, 95, 30, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCustomBuildingApply)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
                465, 440, 95, 30, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCustomBuildingCancel)), app_instance, nullptr);
            if (custom_building_popup_edit_index >= 0
                && custom_building_popup_edit_index < static_cast<int>(settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory.size())) {
                const auto& building = settlement_draft[static_cast<size_t>(settlement_active_index)]
                    .building_inventory[static_cast<size_t>(custom_building_popup_edit_index)];
                set_manager_text(window, kCustomBuildingName, widen(building.name));
                set_manager_text(window, kCustomBuildingCount, std::to_wstring(building.count));
                set_manager_text(window, kCustomBuildingBpCost, std::to_wstring(building.bp_cost));
                set_manager_text(window, kCustomBuildingDescription, widen(building.description));
                for (size_t index = 0; index < building.stat_effects.size() && index < 5; ++index) {
                    const auto& effect = building.stat_effects[index];
                    const auto label = widen(effect.stat);
                    SendMessageW(GetDlgItem(window, kCustomBuildingEffectStatBase + static_cast<int>(index)),
                        CB_SELECTSTRING, static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(label.c_str()));
                    set_manager_text(window, kCustomBuildingEffectDeltaBase + static_cast<int>(index),
                        std::to_wstring(effect.delta));
                }
            }
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wparam) == kCustomBuildingApply) {
                try {
                    const HWND owner = custom_building_popup_owner;
                    if (!owner || !IsWindow(owner)) throw std::runtime_error("Settlement editor is no longer available.");
                    pkkm::Building building;
                    building.name = narrow(manager_text(window, kCustomBuildingName));
                    building.count = parse_integer(manager_text(window, kCustomBuildingCount));
                    building.bp_cost = parse_integer(manager_text(window, kCustomBuildingBpCost));
                    building.description = narrow(manager_text(window, kCustomBuildingDescription));
                    building.custom = true;
                    if (building.name.empty()) throw std::invalid_argument("Custom building needs a name.");
                    if (building.count < 1) throw std::invalid_argument("Custom building quantity must be at least 1.");
                    if (building.bp_cost < 0) throw std::invalid_argument("Custom building BP cost cannot be negative.");
                    for (int index = 0; index < 5; ++index) {
                        const std::string stat = narrow(manager_text(window, kCustomBuildingEffectStatBase + index));
                        const std::string delta = narrow(manager_text(window, kCustomBuildingEffectDeltaBase + index));
                        if (delta.empty()) continue;
                        pkkm::CustomStatEffect effect;
                        if (!parse_custom_stat_effect_text(stat + " " + delta, effect))
                            throw std::invalid_argument("Each custom building effect must use a supported stat and signed delta.");
                        building.stat_effects.push_back(std::move(effect));
                    }
                    auto& inventory = settlement_draft[static_cast<size_t>(settlement_active_index)].building_inventory;
                    const auto duplicate = std::find_if(inventory.begin(), inventory.end(),
                        [&](const pkkm::Building& existing) {
                            return existing.name == building.name
                                && (&existing - inventory.data()) != custom_building_popup_edit_index;
                        });
                    if (duplicate != inventory.end()) throw std::invalid_argument("A building with that name already exists.");
                    if (custom_building_popup_edit_index < 0) {
                        inventory.push_back(std::move(building));
                        inventory_active_index = static_cast<int>(inventory.size()) - 1;
                    } else {
                        if (custom_building_popup_edit_index >= static_cast<int>(inventory.size()))
                            throw std::invalid_argument("Selected custom building no longer exists.");
                        inventory[static_cast<size_t>(custom_building_popup_edit_index)] = std::move(building);
                        inventory_active_index = custom_building_popup_edit_index;
                    }
                    refresh_inventory_list(owner);
                    SendMessageW(GetDlgItem(owner, kInventoryList), LB_SETCURSEL, inventory_active_index, 0);
                    refresh_inventory_description(owner);
                    DestroyWindow(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Custom building", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kCustomBuildingCancel) {
                DestroyWindow(window);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            const HWND owner = custom_building_popup_owner;
            custom_building_popup_window = nullptr;
            custom_building_popup_owner = nullptr;
            custom_building_popup_edit_index = -1;
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK settlement_manager_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 760, 810);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            create_settlement_controls(window);
            capture_settlement_apply_baseline();
            const HWND combo = GetDlgItem(window, kCatalogChoice);
            for (const auto& entry : settlement_catalog) {
                const auto label = widen(entry.name) + L" | " + std::to_wstring(entry.cost) + L" BP | "
                    + std::to_wstring(entry.lots) + L" lots";
                SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
            }
            if (!settlement_catalog.empty()) SendMessageW(combo, CB_SETCURSEL, 0, 0);
            settlement_active_index = settlement_draft.empty() ? -1 : 0;
            refresh_settlement_list(window, settlement_active_index);
            refresh_settlement_form(window);
            return 0;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            try {
                if (id == kSettlementDistricts && HIWORD(wparam) == EN_CHANGE) update_effective_district_display(window);
                else if (id == kSettlementList && HIWORD(wparam) == LBN_SELCHANGE) handle_settlement_selection(window);
                else if (id == kInventoryList && HIWORD(wparam) == LBN_SELCHANGE) handle_inventory_selection(window, false);
                else if (id == kInventoryList && HIWORD(wparam) == LBN_DBLCLK) handle_inventory_selection(window, true);
                else if (id == kAddSettlement) add_settlement(window);
                else if (id == kRemoveSettlement) remove_settlement(window);
                else if (id == kAddBuilding) add_inventory_building(window);
                else if (id == kAddCustomBuilding) open_custom_building_popup(window);
                else if (id == kRemoveBuilding) remove_inventory_building(window);
                else if (id == kRemoveMagicStock) remove_magic_stock(window);
                else if (id == kPreviewManualStockSpell) open_pending_spell_preview(window);
                else if (id == kMagicAvailabilityPreview) preview_magic_availability(window);
                else if (id == kEditMap) {
                    save_active_settlement(window);
                    if (settlement_active_index < 0) throw std::invalid_argument("Select a settlement first.");
                    const int index = settlement_active_index;
                    const auto& settlement = settlement_draft[static_cast<size_t>(index)];
                    const auto settlement_snapshot = settlement;
                    const auto baseline = pkkm::serialize_kingdom(kingdom);
                    const auto generation = document_generation;
                    const auto path = current_path;
                    pkkm::ui::open_map_editor(window, app_instance, settlement.map,
                        settlement.building_inventory, settlement_catalog,
                        [window, index, settlement_snapshot, baseline, generation, path](pkkm::SettlementMap map) {
                            if (!IsWindow(window) || settlement_window != window ||
                                document_generation != generation || current_path != path ||
                                pkkm::serialize_kingdom(kingdom) != baseline ||
                                index < 0 || index >= static_cast<int>(settlement_draft.size()) ||
                                settlement_active_index != index ||
                                !settlement_state_matches(settlement_snapshot, settlement_draft[static_cast<size_t>(index)]))
                                throw std::invalid_argument("Settlement or kingdom changed; close and reopen the map editor.");
                            settlement_draft[static_cast<size_t>(index)].map = std::move(map);
                            refresh_settlement_form(window);
                        });
                }
                else if (id == kConstruction) {
                    open_construction_window(window);
                }
                else if (id == kCityWorksheet) {
                    save_active_settlement(window);
                    if (settlement_active_index < 0) throw std::invalid_argument("Select a settlement first.");
                    const int index = settlement_active_index;
                    pkkm::ui::open_city_layout_worksheet(window, app_instance,
                        settlement_draft[static_cast<size_t>(index)].city_layout,
                        [window, index](pkkm::CityLayoutWorksheet worksheet) {
                            if (!IsWindow(window) || index < 0 || index >= static_cast<int>(settlement_draft.size())) return;
                            auto candidate = kingdom;
                            candidate.settlements = settlement_draft;
                            candidate.settlements[static_cast<size_t>(index)].city_layout = std::move(worksheet);
                            pkkm::validate(candidate);
                            settlement_draft[static_cast<size_t>(index)].city_layout = candidate.settlements[static_cast<size_t>(index)].city_layout;
                        });
                }
                else if (id == kApplySettlements) apply_settlement_manager(window);
                else if (id == kCancelSettlements) cancel_settlement_manager(window);
                else if (id == kCloseSettlements) DestroyWindow(window);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Settlement editor", MB_OK | MB_ICONWARNING);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            if (manual_stock_window && IsWindow(manual_stock_window)) DestroyWindow(manual_stock_window);
            pkkm::ui::close_map_editor(window);
            pkkm::ui::close_city_layout_worksheet(window);
            settlement_window = nullptr;
            settlement_draft.clear();
            settlement_catalog.clear();
            settlement_active_index = -1;
            inventory_active_index = -1;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

bool dashboard_has_open_workflows(HWND owner) {
    struct Search { HWND owner; bool found; } search{owner, false};
    EnumThreadWindows(GetCurrentThreadId(), [](HWND candidate, LPARAM parameter) -> BOOL {
        auto& state = *reinterpret_cast<Search*>(parameter);
        if (candidate == state.owner) return TRUE;
        wchar_t class_name[128]{};
        GetClassNameW(candidate, class_name, static_cast<int>(std::size(class_name)));
        if (std::wstring(class_name).rfind(L"PKKM", 0) != 0) return TRUE;
        HWND ancestor = GetWindow(candidate, GW_OWNER);
        while (ancestor && ancestor != state.owner) ancestor = GetWindow(ancestor, GW_OWNER);
        if (ancestor == state.owner) {
            state.found = true;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.found;
}

bool dashboard_confirmation_active = false;

class DocumentReplacementGuard {
public:
    explicit DocumentReplacementGuard(HWND) noexcept : acquired_(!dashboard_confirmation_active) {
        if (acquired_) dashboard_confirmation_active = true;
    }

    ~DocumentReplacementGuard() {
        if (acquired_) dashboard_confirmation_active = false;
    }

    DocumentReplacementGuard(const DocumentReplacementGuard&) = delete;
    DocumentReplacementGuard& operator=(const DocumentReplacementGuard&) = delete;

    bool acquired() const noexcept { return acquired_; }

private:
    bool acquired_ = false;
};

bool guard_document_workflows(HWND owner) {
    if (!dashboard_has_open_workflows(owner)) return true;
    MessageBoxW(owner, L"Close open PKKM workflow windows before changing the kingdom or advancing the turn.",
        L"PKKM", MB_OK | MB_ICONWARNING);
    return false;
}

bool confirm_discard_applied_changes(HWND owner) {
    if (!dirty) return true;
    return MessageBoxW(owner,
        L"The current kingdom has unsaved changes. Discard them and continue?",
        L"Unsaved Changes", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}

std::string auto_city_stock_blockers(const pkkm::Kingdom& state) {
    const auto query = pkkm::query_city_magic_item_upkeep(state);
    if (!query.enabled || query.skipped_for_no_hexes) return {};
    std::ostringstream report;
    const auto status = pkkm::turn_checklist_status(state, state.turn);
    if (std::find(status.completed_step_ids.begin(), status.completed_step_ids.end(), "upkeep.magic_items")
        == status.completed_step_ids.end())
        report << "Upkeep Step 3 is not complete";
    for (const auto& entry : query.cities) {
        if (!entry.blocks_progress) continue;
        if (report.tellp() > 0) report << "; ";
        const std::string name = entry.settlement_index < state.settlements.size()
            ? state.settlements[entry.settlement_index].name : "Unknown settlement";
        const char* classification = "Unknown";
        switch (entry.classification) {
            case pkkm::CityUpkeepClassification::Ready: classification = "Ready"; break;
            case pkkm::CityUpkeepClassification::AlreadyProcessed: classification = "AlreadyProcessed"; break;
            case pkkm::CityUpkeepClassification::Unlinked: classification = "Unlinked"; break;
            case pkkm::CityUpkeepClassification::LegacyAmbiguous: classification = "LegacyAmbiguous"; break;
            case pkkm::CityUpkeepClassification::BlankId: classification = "BlankId"; break;
            case pkkm::CityUpkeepClassification::DuplicateId: classification = "DuplicateId"; break;
        }
        report << name << " [" << entry.settlement_id << ", index " << entry.settlement_index
            << "]: " << classification;
    }
    return report.str();
}

bool auto_city_stock_unprocessed(const pkkm::Kingdom& state) {
    if (!state.auto_generate_city_magic_items) return false;
    const auto query = pkkm::query_city_magic_item_upkeep(state);
    if (query.skipped_for_no_hexes) return false;
    const auto status = pkkm::turn_checklist_status(state, state.turn);
    const bool step_complete = std::find(status.completed_step_ids.begin(), status.completed_step_ids.end(),
        "upkeep.magic_items") != status.completed_step_ids.end();
    return !step_complete || !auto_city_stock_blockers(state).empty();
}

bool guard_auto_city_stock_before_advance(HWND window, const pkkm::Kingdom& state) {
    if (!auto_city_stock_unprocessed(state)) return true;
    const auto blockers = auto_city_stock_blockers(state);
    std::wstring message = L"Automatic city stock is temporarily unavailable. Complete Upkeep Step 3 and resolve the listed city-stock conditions before advancing.";
    if (!blockers.empty()) message += L"\n\n" + widen(blockers);
    MessageBoxW(window, message.c_str(), L"Automatic City Stock", MB_OK | MB_ICONWARNING);
    return false;
}

void command(HWND window, int id) {
    try {
        if (id == kAdvanceTurn && !guard_document_workflows(window)) return;
        if (id == kAdvanceTurn && !guard_auto_city_stock_before_advance(window, kingdom)) return;
        if (id == kOpen) {
            DocumentReplacementGuard replacement_guard(window);
            if (!replacement_guard.acquired() || !guard_document_workflows(window)) return;
            const auto path = choose_file(window, false);
            if (!path.empty()) {
                if (!guard_document_workflows(window)) return;
                auto candidate = pkkm::load(narrow(path));
                if (!guard_document_workflows(window)) return;
                if (!confirm_discard_applied_changes(window)) return;
                kingdom = std::move(candidate);
                ++document_generation;
                current_path = path;
                dirty = false;
                refresh(GetDlgItem(window, kDisplay));
            }
        } else if (id == kSave) {
            const auto path = current_path.empty() ? choose_file(window, true) : current_path;
            if (!path.empty()) {
                pkkm::save(kingdom, narrow(path));
                current_path = path;
                dirty = false;
                refresh(GetDlgItem(window, kDisplay));
                MessageBoxW(window, L"Kingdom saved.", L"PKKM", MB_OK | MB_ICONINFORMATION);
            }
        } else if (id == kNew) {
            DocumentReplacementGuard replacement_guard(window);
            if (!replacement_guard.acquired() || !guard_document_workflows(window)) return;
            if (!confirm_discard_applied_changes(window)) return;
            kingdom = pkkm::Kingdom{};
            ++document_generation;
            current_path.clear();
            dirty = false;
            refresh(GetDlgItem(window, kDisplay));
        } else if (id == kAdvanceTurn) {
            if (kingdom.turn == std::numeric_limits<int>::max()) {
                MessageBoxW(window, L"The current turn is already at the maximum supported value.",
                    L"Advance Turn", MB_OK | MB_ICONERROR);
                return;
            }
            const int confirmed_turn = kingdom.turn;
            const auto confirmed_document = pkkm::serialize_kingdom(kingdom);
            const auto confirmed_path = current_path;
            const auto prompt = L"Advance from Turn " + std::to_wstring(kingdom.turn)
                + L" to Turn " + std::to_wstring(kingdom.turn + 1)
                + L"? Previous checklist history will be preserved. No event outcomes or automatic rules will be resolved.";
            if (MessageBoxW(window, prompt.c_str(), L"Advance Turn", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                if (dashboard_has_open_workflows(window) || kingdom.turn != confirmed_turn ||
                    current_path != confirmed_path || pkkm::serialize_kingdom(kingdom) != confirmed_document)
                    throw std::logic_error("The kingdom or its open workflows changed during confirmation; advance cancelled.");
                if (!guard_auto_city_stock_before_advance(window, kingdom)) return;
                pkkm::advance_turn(kingdom);
                dirty = true;
                refresh(GetDlgItem(window, kDisplay));
            }
        } else if (id == kEditInputs) {
            if (editor_window && IsWindow(editor_window)) {
                SetForegroundWindow(editor_window);
                return;
            }
            prepare_editor_fields();
            editor_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMEditor", L"Edit Kingdom Inputs",
                WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX, kWindowOriginX, kWindowOriginY, 1025, 700,
                window, nullptr, app_instance, nullptr);
            if (editor_window) {
                EnableWindow(window, FALSE);
                ShowWindow(editor_window, SW_SHOW);
                UpdateWindow(editor_window);
            }
        } else if (id == kManageSettlements) {
            if (settlement_window && IsWindow(settlement_window)) {
                SetForegroundWindow(settlement_window);
                return;
            }
            settlement_draft = kingdom.settlements;
            settlement_catalog = pkkm::search_building_catalog(building_catalog, "");
            settlement_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMSettlements", L"Manage Settlements",
                WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX, kWindowOriginX, kWindowOriginY, 1075, 820,
                window, nullptr, app_instance, nullptr);
            if (!settlement_window) throw std::runtime_error("Could not open the settlement manager");
            EnableWindow(window, FALSE);
            ShowWindow(settlement_window, SW_SHOW);
            UpdateWindow(settlement_window);
        } else if (id == kTurnChecklist) {
            if (checklist_window && IsWindow(checklist_window)) {
                SetForegroundWindow(checklist_window);
                return;
            }
            checklist_controls.clear();
            checklist_step_ids.clear();
            checklist_skipped_step_ids.clear();
            checklist_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMTurnChecklist",
                L"Turn Checklist", WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
                kWindowOriginX, kWindowOriginY, 1010, 710, window, nullptr, app_instance, nullptr);
            if (!checklist_window) throw std::runtime_error("Could not open the turn checklist");
            EnableWindow(window, FALSE);
            ShowWindow(checklist_window, SW_SHOW);
            UpdateWindow(checklist_window);
        } else if (id == kCalendarTracker) {
            if (calendar_window && IsWindow(calendar_window)) {
                SetForegroundWindow(calendar_window);
                return;
            }
            calendar_note_draft = kingdom.calendar_notes;
            calendar_active_index = -1;
            calendar_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMCalendarTracker",
                L"Calendar Notes", WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
                kWindowOriginX, kWindowOriginY, 1050, 760, window, nullptr, app_instance, nullptr);
            if (!calendar_window) throw std::runtime_error("Could not open the calendar notes tracker");
            EnableWindow(window, FALSE);
            ShowWindow(calendar_window, SW_SHOW);
            UpdateWindow(calendar_window);
        } else if (id == kGreenbeltMap) {
            if (greenbelt_popout_window && IsWindow(greenbelt_popout_window)) {
                SetForegroundWindow(greenbelt_popout_window);
                return;
            }
            if (!initialize_greenbelt_draft(window)) return;
            open_greenbelt_popout(window);
        }
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"PKKM error", MB_OK | MB_ICONERROR);
    }
}

std::wstring turn_rules_text() {
    std::wstring text = LR"RULES(
HOW TO CONDUCT A KINGDOM TURN

A kingdom's growth and fortunes are resolved once each month in four phases. Resolve them in order: Upkeep, Improvement, Income, then Event. The PDF recommends choosing a consistent day each month, commonly the last day, so the month's accomplishments are included. The group may decide who rolls kingdom checks; the rules give the example of the Ruler, Treasurer, or Warden, but the choice is yours.

PHASE 1 - UPKEEP
If the kingdom controls no hexes, skip Upkeep and proceed to Improvement. Otherwise:
Step 1 - Determine Kingdom Stability: Make a Stability check against the Command DC. On a success, reduce Unrest by 1; if Unrest is already 0, gain 1 BP instead. On a failure by 5 or more, increase Unrest by 2.
Step 2 - Pay Consumption: Deduct the kingdom's Consumption from Treasury BP. The Treasury may become negative. Each Upkeep that ends with negative BP increases Unrest by 2.
Step 3 - Fill Vacant Magic Item Slots: Randomly fill vacant magic-item slots in the kingdom's cities.
Step 4 - Unrest: If Unrest is 11 or higher, the kingdom loses one hex selected by its leaders. Improvements in that hex, including farmland and roads, are lost and must be rebuilt after reclamation. Settlements in the lost hex become towns and must be annexed again. If the kingdom employs a Royal Assassin, reduce total Unrest by 1 at the end of Upkeep.

PHASE 2 - IMPROVEMENT
The number of improvements allowed during one Improvement phase is limited by kingdom size. Resolve the following actions:
Step 1 - Select Leadership: Assign leaders to vacant roles. Leaders must be PCs or closely allied NPCs. Leaders may be changed without directly changing kingdom statistics, except for the bonuses supplied by the new leaders' abilities.
Step 2 - Claim Hexes: Each Stolen Lands hex is 12 miles across. Explore and clear a hex of monsters or dangerous hazards, and ensure it is adjacent to an existing kingdom hex unless it is the first hex. Spend 1 BP to claim it, increasing kingdom Size and Consumption by 1. A hex may be abandoned; this reduces Size and increases Unrest by 1, or by 4 if the abandoned hex contained a city.
Step 3 - Establish and Improve Cities: Prepare land for city districts and purchase buildings for the kingdom's cities. Building adjustments apply immediately. Buildings may be destroyed to clear space, but their kingdom-statistic benefits must also be removed.
Step 4 - Build Roads: A road costs 1 BP through ordinary terrain, 2 BP in forests, and 4 BP in swamps or mountains. A river crossing requires a bridge and doubles the road cost.
Step 5 - Establish Farmlands: A grassland or hill hex with roads may become farmland. Grassland farmland costs 2 BP; hill farmland costs 4 BP. A farmland hex cannot contain a city, and each farmland hex reduces Consumption by 2 BP.
Step 6 - Edicts: Select or adjust the kingdom's edict levels.

PHASE 3 - INCOME
Step 1 - Deposits: The kingdom may receive coins, gems, jewelry, weapons, armor, magic items, and other valuables. Each full 4,000 gp deposited increases Treasury by 1 BP. An individual item worth more than 4,000 gp is handled through the sale procedure instead.
Step 2 - Withdrawals: A withdrawal increases Unrest by 1 and requires a Loyalty check against Command DC plus the BP withdrawn. On a failed check, add Unrest equal to the total BP withdrawn. Each BP withdrawn converts to 2,000 gp.
Step 3 - Sell Valuable Items: Items worth more than 4,000 gp may be sold through city markets. Make one Economy check per city district during the phase: DC 20 for minor items, DC 35 for moderate items, and DC 50 for major items. A failure means the item does not sell. A success adds 2 BP for a minor item, 8 BP for a moderate item, or 15 BP for a major item.
Step 4 - Generate Income: At the end of Income, make an Economy check against Command DC. On a success, divide the result by 5, dropping fractions, and add that many BP to the Treasury.

PHASE 4 - EVENT
Roll once on the Kingdom Events table to determine whether an event occurs. Adventure-specific kingdom events also occur during this phase. After identifying the event, follow its rules to determine its effect on the kingdom or its cities.
Chance of an Event: A random event occurs on a 25% chance. If no event occurred during the previous Event phase, the chance increases to 75%.
Continuous events continue to affect the kingdom during later Event phases until resolved with the appropriate check. Harmful events may be reduced or negated by a successful Economy, Loyalty, or Stability check when the event specifies one. Those checks use the kingdom Command DC, equal to 20 plus kingdom Size.

CHECKLIST AND MANUAL BOUNDARY
Use the checklist in the same phase order. Complete each represented step after recording its source-defined result, or explicitly skip an optional step. PKKM preserves caller-supplied rolls, map choices, city placement, purchases, commissions, event interpretation, and unresolved branches instead of inventing unsupported outcomes. PKKM applies each completed checklist step in memory; Next Turn finalizes the current turn and advances the month. Save the kingdom separately when you are ready to persist it.
)RULES";
    std::wstring wrapped;
    wrapped.reserve(text.size() + 128);
    for (const wchar_t character : text) {
        if (character == L'\n') { wrapped += wchar_t(13); wrapped += wchar_t(10); }
        else wrapped += character;
    }
    return wrapped;
}

void open_turn_rules_window(HWND owner) {
    if (turn_rules_window && IsWindow(turn_rules_window)) {
        SetForegroundWindow(turn_rules_window);
        return;
    }
    WNDCLASSW rules_class{};
    if (!GetClassInfoW(app_instance, L"PKKMTurnRules", &rules_class)) {
        rules_class.lpfnWndProc = turn_rules_proc;
        rules_class.hInstance = app_instance;
        rules_class.lpszClassName = L"PKKMTurnRules";
        rules_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
        rules_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&rules_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("Could not register the turn rules window class");
    }
    turn_rules_window = CreateWindowExW(0, L"PKKMTurnRules", L"Turn Rules",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        kWindowOriginX + 80, kWindowOriginY + 40, 780, 700,
        owner, nullptr, app_instance, nullptr);
    if (!turn_rules_window) throw std::runtime_error("Could not open the turn rules window");
    ShowWindow(turn_rules_window, SW_SHOW);
    UpdateWindow(turn_rules_window);
}

LRESULT CALLBACK turn_rules_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 560, 480);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            CreateWindowExW(0, L"STATIC", L"Turn Rules - conduct the phases in source order",
                WS_CHILD | WS_VISIBLE | SS_LEFT, 18, 14, 700, 24,
                window, nullptr, app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", turn_rules_text().c_str(),
                WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY
                    | WS_VSCROLL | ES_WANTRETURN,
                18, 44, 728, 570, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistTurnRules)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                658, 626, 88, 30, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistClose)), app_instance, nullptr);
            return 0;
        case WM_SIZE: {
            RECT client{};
            GetClientRect(window, &client);
            const int width = std::max(1L, client.right - client.left);
            const int height = std::max(1L, client.bottom - client.top);
            HWND text = GetDlgItem(window, kChecklistTurnRules);
            HWND close = GetDlgItem(window, kChecklistClose);
            SetWindowPos(text, nullptr, 18, 44, std::max(1, width - 36),
                std::max(1, height - 126), SWP_NOZORDER | SWP_NOACTIVATE);
            SetWindowPos(close, nullptr, std::max(18, width - 106),
                std::max(44, height - 74), 88, 30, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_COMMAND:
            if (LOWORD(wparam) == kChecklistClose) {
                DestroyWindow(window);
                return 0;
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            turn_rules_window = nullptr;
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void create_turn_checklist_controls(HWND window) {
    const auto record = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
        [](const auto& progress) { return progress.turn == kingdom.turn; });
    const std::vector<std::string> completed = record == kingdom.turn_progress.end()
        ? std::vector<std::string>{} : record->completed_step_ids;
    checklist_skipped_step_ids = record == kingdom.turn_progress.end()
        ? std::vector<std::string>{} : record->skipped_step_ids;

    const auto& steps = pkkm::turn_checklist_steps();
    std::vector<std::string> phase_names;
    std::vector<int> phase_counts;
    for (const auto& step : steps) {
        auto phase = std::find(phase_names.begin(), phase_names.end(), step.phase);
        if (phase == phase_names.end()) {
            phase_names.push_back(step.phase);
            phase_counts.push_back(0);
        }
    }
    for (size_t phase_index = 0; phase_index < phase_names.size(); ++phase_index) {
        const int x = phase_index % 2 == 0 ? 24 : 500;
        const int y = phase_index < 2 ? 60 : 300;
        CreateWindowExW(0, L"STATIC", widen(phase_names[phase_index]).c_str(),
            WS_CHILD | WS_VISIBLE | SS_LEFT, x, y, 450, 22, window, nullptr, app_instance, nullptr);
    }
    CreateWindowExW(0, L"BUTTON", L"Event occurred last turn",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
        24, 20, 220, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistEventLastTurn)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
        250, 20, 720, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistTransitionStatus)), app_instance, nullptr);
    for (const auto& step : steps) {
        const auto phase = std::find(phase_names.begin(), phase_names.end(), step.phase);
        const size_t phase_index = static_cast<size_t>(phase - phase_names.begin());
        const int x = phase_index % 2 == 0 ? 24 : 500;
        const int y = (phase_index < 2 ? 85 : 325) + phase_counts[phase_index]++ * 26;
        std::wstring label = widen(step.marker) + L": " + widen(step.label);
        const int control_id = kChecklistControlBase + static_cast<int>(checklist_controls.size());
        HWND control = CreateWindowExW(0, L"BUTTON", label.c_str(),
            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, 450, 23, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(control_id)), app_instance, nullptr);
        const bool checked = std::find(completed.begin(), completed.end(), step.id) != completed.end();
        SendMessageW(control, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
        checklist_controls.push_back(control);
        checklist_step_ids.push_back(step.id);
    }
    // Turn Actions owns all mutation and auxiliary action controls. The checklist
    // remains a navigation/status surface; its launch button is the sole handoff.
    CreateWindowExW(0, L"BUTTON", L"Complete Step", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        24, 535, 180, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistCompleteCurrent)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Skip Optional Step", WS_CHILD | WS_VISIBLE,
        214, 535, 160, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistSkipCurrent)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Previous Step", WS_CHILD | WS_VISIBLE,
        384, 535, 175, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistBack)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
        24, 580, 950, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistPhaseSummary)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Turn Actions", WS_CHILD | WS_VISIBLE,
        570, 535, 150, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenActions)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Turn Rules", WS_CHILD | WS_VISIBLE,
        730, 535, 150, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistTurnRules)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Progress", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        550, 625, 130, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistApplyProgress)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Next Turn", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        692, 625, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        790, 625, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistCancel)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        888, 625, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistClose)), app_instance, nullptr);
}

void capture_turn_checklist_layout(HWND window) {
    checklist_layout_rects.clear();
    for (HWND child = GetWindow(window, GW_CHILD); child != nullptr;
         child = GetWindow(child, GW_HWNDNEXT)) {
        RECT screen_rect{};
        GetWindowRect(child, &screen_rect);
        POINT points[2] = {{screen_rect.left, screen_rect.top},
                           {screen_rect.right, screen_rect.bottom}};
        MapWindowPoints(nullptr, window, points, 2);
        checklist_layout_rects.push_back({child, RECT{points[0].x, points[0].y, points[1].x, points[1].y}});
    }
}

void layout_turn_checklist_controls(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const double scale_x = static_cast<double>(std::max(1010L, client.right - client.left)) / 1010.0;
    const double scale_y = static_cast<double>(std::max(650L, client.bottom - client.top - 24)) / 650.0;
    for (const auto& item : checklist_layout_rects) {
        const RECT& base = item.second;
        const int x = static_cast<int>(std::lround(base.left * scale_x));
        const int y = static_cast<int>(std::lround(base.top * scale_y));
        const int width = static_cast<int>(std::lround((base.right - base.left) * scale_x));
        const int height = static_cast<int>(std::lround((base.bottom - base.top) * scale_y));
        SetWindowPos(item.first, nullptr, x, y, std::max(1, width), std::max(1, height),
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

void refresh_turn_transition_preview(HWND window) {
    const bool event_occurred_last_turn = SendMessageW(
        GetDlgItem(window, kChecklistEventLastTurn), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const auto preview = pkkm::preview_turn_transition(kingdom, event_occurred_last_turn);
    const auto status = L"Next turn: " + std::to_wstring(preview.next_turn)
        + L" | Event chance: " + std::to_wstring(preview.event_trigger_percent)
        + L"% | Event resolution: manual";
    SetWindowTextW(GetDlgItem(window, kChecklistTransitionStatus), status.c_str());
}

void refresh_turn_checklist_controls() {
    const auto record = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
        [](const auto& progress) { return progress.turn == kingdom.turn; });
    const std::vector<std::string> completed = record == kingdom.turn_progress.end()
        ? std::vector<std::string>{} : record->completed_step_ids;
    for (size_t index = 0; index < checklist_controls.size(); ++index) {
        const bool checked = std::find(completed.begin(), completed.end(), checklist_step_ids[index])
            != completed.end();
        SendMessageW(checklist_controls[index], BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

std::wstring turn_checklist_manual_note(const pkkm::TurnChecklistStep& step) {
    if (step.id == "upkeep.magic_items") return kingdom.auto_generate_city_magic_items
        ? L"Automatic city stock runs on completion; unresolved branches require caller input."
        : L"Manual mode: use settlement stock; unresolved branches require caller input.";
    if (step.id == "edicts.claim_hexes" || step.id == "edicts.abandon_hexes") return L"Manual boundary: map selection and claim decisions remain caller-controlled.";
    if (step.id == "edicts.build_improvements") return L"Manual boundary: use construction records; terrain facts and exceptions remain explicit.";
    if (step.id == "edicts.city") return L"Manual boundary: city placement, layout, and city choices remain caller-controlled.";
    if (step.id == "events.roll_d100") return L"Manual boundary: enter the roll; event consequences and affected entities remain caller-supplied.";
    if (step.id == "income.buy_magic_item" || step.id == "income.buy_for_kingdom") return L"Manual boundary: purchase, buyer, and inventory resolution remain caller-supplied.";
    if (step.id == "income.deposit_items") return L"Manual boundary: confirm the item transfer and inventory ownership before recording it.";
    return L"Manual boundary: record the source result; PKKM does not invent unsupported rule outcomes.";
}

bool turn_checklist_draft_matches_applied() {
    const auto record = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
        [](const auto& progress) { return progress.turn == kingdom.turn; });
    std::vector<std::string> completed;
    for (std::size_t index = 0; index < checklist_controls.size() && index < checklist_step_ids.size(); ++index) {
        if (SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED)
            completed.push_back(checklist_step_ids[index]);
    }
    std::vector<std::string> applied_completed = record == kingdom.turn_progress.end()
        ? std::vector<std::string>{} : record->completed_step_ids;
    std::vector<std::string> applied_skipped = record == kingdom.turn_progress.end()
        ? std::vector<std::string>{} : record->skipped_step_ids;
    auto draft_skipped = checklist_skipped_step_ids;
    const auto normalize = [](std::vector<std::string>& values) {
        std::sort(values.begin(), values.end());
        return std::adjacent_find(values.begin(), values.end()) == values.end();
    };
    if (!normalize(completed) || !normalize(applied_completed) ||
        !normalize(draft_skipped) || !normalize(applied_skipped)) return false;
    const auto overlaps = [](const auto& left, const auto& right) {
        return std::any_of(left.begin(), left.end(), [&](const auto& id) {
            return std::binary_search(right.begin(), right.end(), id);
        });
    };
    if (overlaps(completed, draft_skipped) || overlaps(applied_completed, applied_skipped)) return false;
    return completed == applied_completed && draft_skipped == applied_skipped;
}

void refresh_turn_checklist_guidance(HWND window);
void refresh_turn_checklist_phase_summary(HWND window);
void refresh_turn_action_workflow_status(HWND window);

void refresh_one_applied_checklist_step(const std::string& step_id) {
    if (!checklist_window || !IsWindow(checklist_window)) return;
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const bool completed = std::find(status.completed_step_ids.begin(), status.completed_step_ids.end(), step_id)
        != status.completed_step_ids.end();
    const bool skipped = std::find(status.skipped_step_ids.begin(), status.skipped_step_ids.end(), step_id)
        != status.skipped_step_ids.end();
    const auto step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), step_id);
    if (step != checklist_step_ids.end()) {
        const auto index = static_cast<std::size_t>(step - checklist_step_ids.begin());
        if (index < checklist_controls.size())
            SendMessageW(checklist_controls[index], BM_SETCHECK, completed ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    checklist_skipped_step_ids.erase(
        std::remove(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), step_id),
        checklist_skipped_step_ids.end());
    if (skipped) checklist_skipped_step_ids.push_back(step_id);
}

bool complete_turn_action_checklist_step(const std::string& step_id) {
    if (!pkkm::complete_current_turn_checklist_step(kingdom, kingdom.turn, step_id))
        return false;
    if (checklist_window && IsWindow(checklist_window)) {
        refresh_one_applied_checklist_step(step_id);
        refresh_turn_checklist_guidance(checklist_window);
        refresh_turn_checklist_phase_summary(checklist_window);
    }
    if (action_window && IsWindow(action_window)) refresh_turn_action_workflow_status(action_window);
    return true;
}

void refresh_turn_action_workflow_status(HWND window) {
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    std::wstring text = L"Current: ";
    if (status.next_step_id.empty()) {
        text += L"all steps resolved";
    } else if (const auto* step = pkkm::find_turn_checklist_step(status.next_step_id)) {
        text += widen(step->marker) + L": " + widen(step->label);
        if (step->optional) text += L" (optional)";
    } else {
        text += L"unknown";
    }
    SetWindowTextW(GetDlgItem(window, kActionWorkflowStatus), text.c_str());
    if (const HWND generate = GetDlgItem(window, kAutoCityStockGenerate))
        EnableWindow(generate, kingdom.auto_generate_city_magic_items
            && status.next_step_id == "upkeep.magic_items");
}

void refresh_open_applied_views(HWND display) {
    if (display && IsWindow(display)) refresh(display);
    if (checklist_window && IsWindow(checklist_window)) {
        refresh_turn_checklist_guidance(checklist_window);
        refresh_turn_checklist_phase_summary(checklist_window);
    }
    if (action_window && IsWindow(action_window))
        refresh_turn_action_workflow_status(action_window);
}

void skip_optional_turn_action_step(HWND window) {
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id.empty()) {
        MessageBoxW(window, L"All checklist steps are already resolved.", L"Turn Actions", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto* step = pkkm::find_turn_checklist_step(status.next_step_id);
    if (step == nullptr || !step->optional) {
        MessageBoxW(window, L"The current checklist step is required and cannot be skipped.",
            L"Turn Actions", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!pkkm::skip_current_turn_checklist_step(kingdom, kingdom.turn, step->id)) return;
    dirty = true;
    if (checklist_window && IsWindow(checklist_window)) {
        refresh_one_applied_checklist_step(step->id);
        refresh_turn_checklist_guidance(checklist_window);
        refresh_turn_checklist_phase_summary(checklist_window);
    }
    refresh_turn_action_workflow_status(window);
    refresh(GetDlgItem(GetWindow(checklist_window, GW_OWNER), kDisplay));
}

void open_turn_actions_from_checklist(HWND checklist) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(checklist, L"Apply the checklist draft before opening Turn Actions.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (action_window && IsWindow(action_window)) {
        SetForegroundWindow(action_window);
        return;
    }
    action_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMTurnActions",
        L"Turn Actions", WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_VSCROLL,
        kWindowOriginX, kWindowOriginY, 620, 720, checklist, nullptr, app_instance, nullptr);
    if (!action_window) throw std::runtime_error("Could not open the Turn Actions manager");
    refresh_valuable_item_sale_history(action_window);
    // Keep the checklist actionable while Turn Actions is open. The action
    // window is owned by the checklist, but it is intentionally modeless.
    ShowWindow(action_window, SW_SHOW);
    UpdateWindow(action_window);
}

void refresh_turn_checklist_guidance(HWND window);
void refresh_turn_checklist_phase_summary(HWND window);

void apply_claim_hex_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Claim Hex adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.claim_hexes") {
        MessageBoxW(window, L"Claim Hex is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    pkkm::apply_turn_action(kingdom, pkkm::TurnAction::ClaimHex, 1);
    if (!complete_turn_action_checklist_step("edicts.claim_hexes")) return;
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void apply_withdrawal_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Withdrawal adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "income.withdraw_gold") {
        MessageBoxW(window, L"Withdrawal is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    int bp_withdrawn = 0;
    try {
        bp_withdrawn = std::stoi(manager_text(window, kChecklistWithdrawalBp));
    } catch (...) {
        MessageBoxW(window, L"Enter a valid positive BP withdrawal amount.",
            L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    const bool loyalty_success = SendMessageW(
        GetDlgItem(window, kChecklistWithdrawalLoyalty), BM_GETCHECK, 0, 0) == BST_CHECKED;
    try {
        pkkm::apply_gold_withdrawal(kingdom, bp_withdrawn, loyalty_success);
        if (!complete_turn_action_checklist_step("income.withdraw_gold")) return;
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void apply_deposit_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Deposit adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "income.deposit_gold") {
        MessageBoxW(window, L"Deposit is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    int gold_deposited = 0;
    try {
        gold_deposited = std::stoi(manager_text(window, kChecklistDepositGold));
    } catch (...) {
        MessageBoxW(window, L"Enter a valid positive gold deposit amount.",
            L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    try {
        pkkm::apply_gold_deposit(kingdom, gold_deposited);
        if (!complete_turn_action_checklist_step("income.deposit_gold")) return;
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void apply_item_deposit_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Item Deposit adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "income.deposit_items") {
        MessageBoxW(window, L"Item Deposit is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    int item_value = 0;
    try {
        item_value = std::stoi(manager_text(window, kChecklistItemValue));
    } catch (...) {
        MessageBoxW(window, L"Enter a valid positive item value in gp.",
            L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    try {
        pkkm::apply_item_deposit(kingdom, item_value);
        if (!complete_turn_action_checklist_step("income.deposit_items")) return;
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void apply_taxes_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Taxes adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "income.taxes") {
        MessageBoxW(window, L"Taxes is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    int result_input = 0;
    int other_bp_gained = 0;
    try {
        result_input = std::stoi(manager_text(window, kChecklistTaxResult));
        other_bp_gained = std::stoi(manager_text(window, kChecklistTaxOther));
    } catch (...) {
        MessageBoxW(window, L"Enter valid non-negative tax inputs.",
            L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    const bool economy_success = SendMessageW(
        GetDlgItem(window, kChecklistTaxSuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    try {
        pkkm::apply_tax_action(kingdom, economy_success, result_input, other_bp_gained);
        if (!complete_turn_action_checklist_step("income.taxes")) return;
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
        return;
    }
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void apply_event_roll_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before using the Event adapter.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "events.roll_d100") {
        MessageBoxW(window, L"Event Roll is available only when it is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const bool event_occurred = SendMessageW(
        GetDlgItem(window, kChecklistEventOccurred), BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (event_occurred) {
        int roll = 0;
        try {
            roll = std::stoi(manager_text(window, kChecklistEventRoll));
        } catch (...) {
            MessageBoxW(window, L"Enter a d100 roll from 1 to 100.",
                L"Turn checklist", MB_OK | MB_ICONWARNING);
            return;
        }
        try {
            pkkm::record_kingdom_event(kingdom, roll);
        } catch (const std::exception& error) {
            MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
            return;
        }
    }
    if (!complete_turn_action_checklist_step("events.roll_d100")) return;
    checklist_review_index = -1;
    dirty = true;
    refresh_turn_checklist_controls();
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
    const HWND owner = GetWindow(window, GW_OWNER);
    if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
}

void open_event_resolution_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before opening Event Resolution.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto record = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
        [](const auto& progress) { return progress.turn == kingdom.turn; });
    const bool event_step_completed = record != kingdom.turn_progress.end()
        && std::find(record->completed_step_ids.begin(), record->completed_step_ids.end(), "events.roll_d100")
            != record->completed_step_ids.end();
    if (!event_step_completed) {
        MessageBoxW(window, L"Apply Event Roll before opening Event Resolution.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    open_turn_actions_from_checklist(window);
}

void open_construction_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before opening Construction.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.build_improvements") {
        MessageBoxW(window, L"Construction is available only when Build Improvements is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (settlement_window && IsWindow(settlement_window)) {
        SetForegroundWindow(settlement_window);
        return;
    }
    settlement_draft = kingdom.settlements;
    settlement_catalog = pkkm::search_building_catalog(building_catalog, "");
    settlement_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMSettlements", L"Manage Settlements - Construction Context",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 1075, 820, window, nullptr, app_instance, nullptr);
    if (!settlement_window) throw std::runtime_error("Could not open the construction settlement context");
    EnableWindow(window, FALSE);
    ShowWindow(settlement_window, SW_SHOW);
    UpdateWindow(settlement_window);
}

void open_city_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before opening the City Worksheet.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.city") {
        MessageBoxW(window, L"City Worksheet is available only when Create/Improve City is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (settlement_window && IsWindow(settlement_window)) {
        SetForegroundWindow(settlement_window);
        return;
    }
    settlement_draft = kingdom.settlements;
    settlement_catalog = pkkm::search_building_catalog(building_catalog, "");
    settlement_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMSettlements", L"Manage Settlements - City Context",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 1075, 820, window, nullptr, app_instance, nullptr);
    if (!settlement_window) throw std::runtime_error("Could not open the city settlement context");
    EnableWindow(window, FALSE);
    ShowWindow(settlement_window, SW_SHOW);
    UpdateWindow(settlement_window);
}

void create_army_worksheet_controls(HWND window) {
    manager_label(window, L"Source-faithful army creation. Combat resolution and special effects remain manual.", 20, 16, 700);
    manager_label(window, L"Army name", 20, 55); manager_edit(window, kArmyName, L"", 150, 55, 250);
    manager_label(window, L"Unit description", 20, 87); manager_edit(window, kArmyUnit, L"", 150, 87, 400);
    manager_label(window, L"Size", 20, 119);
    const HWND size = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        150, 119, 160, 180, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmySize)), app_instance, nullptr);
    for (const wchar_t* value : {L"fine", L"diminutive", L"tiny", L"small", L"medium", L"large", L"huge", L"gargantuan", L"colossal"})
        SendMessageW(size, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value));
    SendMessageW(size, CB_SETCURSEL, 4, 0);
    manager_label(window, L"Individual CR", 340, 119); manager_edit(window, kArmyCr, L"1", 450, 119);
    manager_label(window, L"HD average (tenths)", 20, 151); manager_edit(window, kArmyHd, L"45", 150, 151);
    manager_label(window, L"Speed", 340, 151); manager_edit(window, kArmySpeed, L"2", 450, 151);
    manager_label(window, L"Leader", 20, 183); manager_edit(window, kArmyLeader, L"", 150, 183, 250);
    manager_label(window, L"Leader Cha", 340, 183); manager_edit(window, kArmyCha, L"0", 450, 183);
    CreateWindowExW(0, L"BUTTON", L"Ranged capability", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 215, 180, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmyRanged)), app_instance, nullptr);
    manager_label(window, L"Weapons 0/1/2", 20, 247); manager_edit(window, kArmyWeapons, L"0", 150, 247);
    manager_label(window, L"Armor 0/1/2", 340, 247); manager_edit(window, kArmyArmor, L"0", 450, 247);
    manager_label(window, L"Healing potions", 20, 279); manager_edit(window, kArmyPotions, L"0", 150, 279);
    manager_label(window, L"Ranged weapons", 340, 279); manager_edit(window, kArmyRangedWeapons, L"0", 450, 279);
    manager_label(window, L"Siege engines", 20, 311); manager_edit(window, kArmySiege, L"0", 150, 311);
    manager_label(window, L"Mount CR", 340, 311); manager_edit(window, kArmyMountCr, L"0", 450, 311);
    manager_label(window, L"Tactics", 20, 347); manager_multiline_edit(window, kArmyTactics, 150, 347, 250, 70);
    manager_label(window, L"Abilities", 420, 347, 120); manager_multiline_edit(window, kArmyAbilities, 540, 347, 180, 70);
    manager_label(window, L"Prerequisites", 20, 427); manager_multiline_edit(window, kArmyPrerequisites, 150, 427, 250, 55);
    manager_label(window, L"Notes / GM approval", 420, 427, 120); manager_multiline_edit(window, kArmyNotes, 540, 427, 180, 55);
    CreateWindowExW(0, L"STATIC", L"Derived values appear after Apply. Combat outcomes, tactics during combat, and special effects remain manual.",
        WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 20, 495, 700, 38, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmyStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        430, 555, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmyApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        528, 555, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmyCancel)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        626, 555, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kArmyClose)), app_instance, nullptr);
}

int army_hd_tenths(const std::wstring& value) {
    if (value == L"d6") return 35;
    if (value == L"d8") return 45;
    if (value == L"d10") return 55;
    if (value == L"d12") return 65;
    return std::stoi(value);
}

std::vector<std::string> army_lines(const std::wstring& value) {
    std::vector<std::string> lines;
    std::wistringstream stream(value);
    std::wstring line;
    while (std::getline(stream, line)) {
        if (!line.empty()) lines.push_back(narrow(line));
    }
    return lines;
}

void apply_army_worksheet(HWND window) {
    try {
        pkkm::ArmyCreationRequest request;
        request.name = narrow(manager_text(window, kArmyName));
        request.unit_description = narrow(manager_text(window, kArmyUnit));
        request.size_category = narrow(manager_text(window, kArmySize));
        request.individual_cr = std::stoi(manager_text(window, kArmyCr));
        request.hd_average_tenths = army_hd_tenths(manager_text(window, kArmyHd));
        request.speed = std::stoi(manager_text(window, kArmySpeed));
        request.leader = narrow(manager_text(window, kArmyLeader));
        request.leader_charisma = std::stoi(manager_text(window, kArmyCha));
        request.ranged = SendMessageW(GetDlgItem(window, kArmyRanged), BM_GETCHECK, 0, 0) == BST_CHECKED;
        request.improved_weapons = std::stoi(manager_text(window, kArmyWeapons));
        request.improved_armor = std::stoi(manager_text(window, kArmyArmor));
        request.healing_potions = std::stoi(manager_text(window, kArmyPotions));
        request.ranged_weapons = std::stoi(manager_text(window, kArmyRangedWeapons));
        request.siege_engines = std::stoi(manager_text(window, kArmySiege));
        request.mount_cr = std::stoi(manager_text(window, kArmyMountCr));
        request.tactics = army_lines(manager_text(window, kArmyTactics));
        request.special_abilities = army_lines(manager_text(window, kArmyAbilities));
        request.prerequisites = army_lines(manager_text(window, kArmyPrerequisites));
        request.notes = narrow(manager_text(window, kArmyNotes));
        pkkm::apply_army_creation(kingdom, request);
        const auto& army = kingdom.armies.back();
        std::wstring summary = L"Applied: " + widen(army.request.name)
            + L" | soldiers " + std::to_wstring(army.soldiers)
            + L" | CR " + std::to_wstring(army.army_cr)
            + L" | HP " + std::to_wstring(army.hit_points)
            + L" | DV " + std::to_wstring(army.defense_value)
            + L" | OM " + std::to_wstring(army.offense_modifier)
            + L" | Consumption " + std::to_wstring(army.weekly_consumption)
            + L" | BP " + std::to_wstring(army.bp_cost);
        set_manager_text(window, kArmyStatus, summary);
        dirty = true;
        const HWND owner = GetWindow(window, GW_OWNER);
        if (owner && IsWindow(owner)) refresh(GetDlgItem(owner, kDisplay));
    } catch (const std::exception& error) {
        MessageBoxW(window, widen(error.what()).c_str(), L"Army worksheet", MB_OK | MB_ICONWARNING);
    }
}

void open_army_worksheet_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before opening the Army Worksheet.", L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.armies") {
        MessageBoxW(window, L"Army Worksheet is available only when Create Armies is the current guided step.", L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (army_window && IsWindow(army_window)) { SetForegroundWindow(army_window); return; }
    army_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMArmyWorksheet", L"Army Worksheet - Turn Context",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 760, 650, window, nullptr, app_instance, nullptr);
    if (!army_window) throw std::runtime_error("Could not open the Army Worksheet");
    EnableWindow(window, FALSE);
    ShowWindow(army_window, SW_SHOW);
    UpdateWindow(army_window);
}

void open_law_inputs_from_checklist(HWND window) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply the checklist draft before opening Law Inputs.", L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.adjust_laws") {
        MessageBoxW(window, L"Law Inputs are available only when Adjust Edict Laws is the current guided step.",
            L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (editor_window && IsWindow(editor_window)) { SetForegroundWindow(editor_window); return; }
    prepare_editor_fields();
    editor_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMEditor", L"Edit Kingdom Inputs - Turn Context",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 1025, 700, window, nullptr, app_instance, nullptr);
    if (!editor_window) throw std::runtime_error("Could not open Law Inputs");
    EnableWindow(window, FALSE);
    ShowWindow(editor_window, SW_SHOW);
    UpdateWindow(editor_window);
}

void refresh_turn_checklist_guidance(HWND window) {
    if (!GetDlgItem(window, kChecklistCurrentStep)) return;
    const auto& steps = pkkm::turn_checklist_steps();
    std::wstring text = L"Guided step: ";
    if (checklist_review_index >= 0 && static_cast<std::size_t>(checklist_review_index) < steps.size()) {
        const auto& step = steps[static_cast<std::size_t>(checklist_review_index)];
        text += L"reviewing " + widen(step.phase) + L" / " + widen(step.marker) + L": " + widen(step.label)
            + L". " + turn_checklist_manual_note(step) + L" Current state is preserved until you change it.";
        SetWindowTextW(GetDlgItem(window, kChecklistCurrentStep), text.c_str());
        return;
    }
    std::size_t next_index = steps.size();
    for (std::size_t index = 0; index < steps.size() && index < checklist_controls.size(); ++index) {
        const bool checked = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (!checked && !skipped) {
            next_index = index;
            break;
        }
    }
    if (next_index == steps.size()) {
        text += L"all checklist steps are marked complete for this turn.";
    } else {
        const auto& step = steps[next_index];
        text += widen(step.phase) + L" / " + widen(step.marker) + L": " + widen(step.label)
            + L". " + turn_checklist_manual_note(step);
    }
    SetWindowTextW(GetDlgItem(window, kChecklistCurrentStep), text.c_str());
}

void refresh_turn_checklist_phase_summary(HWND window) {
    const auto& steps = pkkm::turn_checklist_steps();
    std::vector<std::string> phases;
    std::vector<int> total;
    std::vector<int> finished;
    for (std::size_t index = 0; index < steps.size() && index < checklist_controls.size(); ++index) {
        auto phase = std::find(phases.begin(), phases.end(), steps[index].phase);
        if (phase == phases.end()) {
            phases.push_back(steps[index].phase);
            total.push_back(0);
            finished.push_back(0);
            phase = phases.end() - 1;
        }
        const auto phase_index = static_cast<std::size_t>(phase - phases.begin());
        ++total[phase_index];
        const bool completed = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (completed || skipped) ++finished[phase_index];
    }
    std::wstring text = L"Phase progress: ";
    for (std::size_t index = 0; index < phases.size(); ++index) {
        if (index != 0) text += L" | ";
        text += widen(phases[index]) + L" " + std::to_wstring(finished[index]) + L"/" + std::to_wstring(total[index]);
    }
    SetWindowTextW(GetDlgItem(window, kChecklistPhaseSummary), text.c_str());
}

void complete_current_turn_checklist_step(HWND window) {
    std::vector<LRESULT> original_checks;
    original_checks.reserve(checklist_controls.size());
    for (HWND control : checklist_controls)
        original_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
    auto original_skipped = checklist_skipped_step_ids;
    const int original_review_index = checklist_review_index;
    checklist_review_index = -1;
    const auto& steps = pkkm::turn_checklist_steps();
    for (std::size_t index = 0; index < checklist_controls.size() && index < steps.size(); ++index) {
        const bool checked = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (!checked && !skipped) {
            bool committed = false;
            try {
                SendMessageW(checklist_controls[index], BM_SETCHECK, BST_CHECKED, 0);
                checklist_skipped_step_ids.erase(
                    std::remove(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), checklist_step_ids[index]),
                    checklist_skipped_step_ids.end());
                refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
                apply_turn_checklist(window, false, &committed);
            } catch (...) {
                if (!committed) {
                    for (std::size_t i = 0; i < checklist_controls.size() && i < original_checks.size(); ++i)
                        SendMessageW(checklist_controls[i], BM_SETCHECK, original_checks[i], 0);
                    checklist_skipped_step_ids.swap(original_skipped);
                    checklist_review_index = original_review_index;
                    // Preserve the original failure if repaint preparation also fails.
                    try {
                        refresh_turn_checklist_guidance(window);
                        refresh_turn_checklist_phase_summary(window);
                    } catch (...) {}
                }
                throw;
            }
            return;
        }
    }
    refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
}

void skip_current_turn_checklist_step(HWND window) {
    checklist_review_index = -1;
    const auto& steps = pkkm::turn_checklist_steps();
    for (std::size_t index = 0; index < checklist_controls.size() && index < steps.size(); ++index) {
        const bool checked = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (!checked && !skipped) {
            if (!steps[index].optional) {
                MessageBoxW(window, L"Only optional checklist steps can be skipped.", L"Turn checklist", MB_OK | MB_ICONINFORMATION);
                return;
            }
            checklist_skipped_step_ids.push_back(steps[index].id);
            refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
            return;
        }
    }
    refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
}

void return_to_previous_turn_checklist_step(HWND window) {
    const auto& steps = pkkm::turn_checklist_steps();
    std::size_t pending_index = steps.size();
    for (std::size_t index = 0; index < steps.size() && index < checklist_controls.size(); ++index) {
        const bool completed = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (!completed && !skipped) {
            pending_index = index;
            break;
        }
    }
    const std::size_t previous_index = pending_index == steps.size()
        ? steps.size() - 1 : pending_index == 0 ? steps.size() : pending_index - 1;
    if (previous_index >= steps.size() || previous_index >= checklist_controls.size()) {
        MessageBoxW(window, L"There is no previous checklist step to revisit.", L"Turn checklist", MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::vector<LRESULT> original_checks;
    original_checks.reserve(checklist_controls.size());
    for (HWND control : checklist_controls)
        original_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
    const auto original_skipped = checklist_skipped_step_ids;
    const int original_review_index = checklist_review_index;
    SendMessageW(checklist_controls[previous_index], BM_SETCHECK, BST_UNCHECKED, 0);
    checklist_skipped_step_ids.erase(
        std::remove(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[previous_index].id),
        checklist_skipped_step_ids.end());
    checklist_review_index = static_cast<int>(previous_index);
    SetFocus(checklist_controls[previous_index]);
    bool committed = false;
    try {
        apply_turn_checklist(window, false, &committed);
    } catch (...) {
        if (!committed) {
            for (std::size_t i = 0; i < checklist_controls.size() && i < original_checks.size(); ++i)
                SendMessageW(checklist_controls[i], BM_SETCHECK, original_checks[i], 0);
            checklist_skipped_step_ids = original_skipped;
            checklist_review_index = original_review_index;
            refresh_turn_checklist_guidance(window);
            refresh_turn_checklist_phase_summary(window);
        }
        throw;
    }
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
}

bool turn_checklist_has_unresolved_required_steps() {
    const auto& steps = pkkm::turn_checklist_steps();
    for (std::size_t index = 0; index < steps.size() && index < checklist_controls.size(); ++index) {
        const bool completed = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
            != checklist_skipped_step_ids.end();
        if (!steps[index].optional && !completed && !skipped) return true;
    }
    return false;
}

void advance_to_next_turn_from_checklist(HWND window) {
    if (kingdom.turn == std::numeric_limits<int>::max()) {
        MessageBoxW(window, L"The current turn is already at the maximum supported value.",
            L"Next Turn", MB_OK | MB_ICONERROR);
        return;
    }
    if (turn_checklist_has_unresolved_required_steps()) {
        const auto confirmed_document = pkkm::serialize_kingdom(kingdom);
        const auto confirmed_generation = document_generation;
        const auto confirmed_path = current_path;
        const auto confirmed_skipped = checklist_skipped_step_ids;
        std::vector<LRESULT> confirmed_checks;
        confirmed_checks.reserve(checklist_controls.size());
        for (const HWND control : checklist_controls)
            confirmed_checks.push_back(SendMessageW(control, BM_GETCHECK, 0, 0));
        const int answer = MessageBoxW(window,
            L"One or more required checklist steps are incomplete. Continue to the next turn anyway?",
            L"Incomplete turn checklist", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (answer != IDYES) return;
        if (!IsWindow(window)) return;
        if (document_generation != confirmed_generation || current_path != confirmed_path ||
            pkkm::serialize_kingdom(kingdom) != confirmed_document || checklist_skipped_step_ids != confirmed_skipped ||
            checklist_controls.size() != confirmed_checks.size())
            throw std::logic_error("The kingdom or checklist changed during confirmation; review and retry.");
        for (std::size_t index = 0; index < confirmed_checks.size(); ++index)
            if (!IsWindow(checklist_controls[index]) ||
                SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) != confirmed_checks[index])
                throw std::logic_error("The kingdom or checklist changed during confirmation; review and retry.");
    }
    // Do not jump over the automatic city-magic checkpoint. When this draft
    // advances only the earlier checklist steps to the checkpoint, apply
    // those choices and leave the user at Step 3 without generating stock.
    if (kingdom.auto_generate_city_magic_items &&
        !pkkm::query_city_magic_item_upkeep(kingdom).skipped_for_no_hexes) {
        const auto applied = pkkm::turn_checklist_status(kingdom, kingdom.turn);
        const auto& steps = applied.steps;
        const auto magic = std::find_if(steps.begin(), steps.end(), [](const auto& step) {
            return step.id == "upkeep.magic_items";
        });
        const auto before = std::find_if(steps.begin(), steps.end(), [&](const auto& step) {
            return step.id == applied.next_step_id;
        });
        if (magic == steps.end() || checklist_controls.size() != steps.size())
            throw std::logic_error("Checklist controls are incomplete; reopen the checklist.");
        const auto magic_index = static_cast<std::size_t>(magic - steps.begin());
        if (before != steps.end() && before < magic) {
            std::size_t draft_next = steps.size();
            for (std::size_t index = 0; index < steps.size(); ++index) {
                const bool checked = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
                const bool skipped = std::find(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), steps[index].id)
                    != checklist_skipped_step_ids.end();
                if (!checked && !skipped) { draft_next = index; break; }
            }
            if (draft_next >= magic_index) {
                if (draft_next != magic_index)
                    throw std::logic_error("Complete the earlier Upkeep steps, then review Step 3 before advancing.");
                auto draft_skipped = checklist_skipped_step_ids;
                auto applied_skipped = applied.skipped_step_ids;
                std::sort(draft_skipped.begin(), draft_skipped.end());
                std::sort(applied_skipped.begin(), applied_skipped.end());
                if (draft_skipped != applied_skipped)
                    throw std::logic_error("Apply or cancel other checklist changes before entering Step 3.");
                for (std::size_t index = 0; index < steps.size(); ++index) {
                    const bool checked = SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED;
                    const bool was_checked = std::find(applied.completed_step_ids.begin(), applied.completed_step_ids.end(), steps[index].id)
                        != applied.completed_step_ids.end();
                    if ((index >= magic_index && checked != was_checked) || (index < magic_index && was_checked && !checked))
                        throw std::logic_error("Apply or cancel other checklist changes before entering Step 3.");
                }
                apply_turn_checklist(window, false);
                checklist_review_index = -1;
                refresh_turn_transition_preview(window);
                refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
                MessageBoxW(window, L"Earlier Upkeep steps were applied. Complete Step 3 before advancing; no city stock was generated.",
                    L"Magic-item upkeep checkpoint", MB_OK | MB_ICONINFORMATION);
                return;
            }
        }
    }
    bool committed = false;
    apply_turn_checklist(window, true, &committed);
    if (!committed) return;
    checklist_review_index = -1;
    checklist_skipped_step_ids.clear();
    for (HWND control : checklist_controls)
        SendMessageW(control, BM_SETCHECK, BST_UNCHECKED, 0);
    CheckDlgButton(window, kChecklistEventLastTurn, BST_UNCHECKED);
    SetWindowTextW(window, (L"Turn Checklist - Turn " + std::to_wstring(kingdom.turn)).c_str());
    refresh(GetDlgItem(GetParent(window), kDisplay));
    refresh_turn_transition_preview(window);
    refresh_turn_checklist_guidance(window);
    refresh_turn_checklist_phase_summary(window);
}

void apply_turn_checklist(HWND window, bool advance, bool* committed) {
    if (committed) *committed = false;
    std::vector<std::string> completed;
    for (size_t index = 0; index < checklist_controls.size(); ++index) {
        if (SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED)
            completed.push_back(checklist_step_ids[index]);
    }
    pkkm::Kingdom candidate = kingdom;
    const auto old_status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    const bool was_magic_complete = std::find(old_status.completed_step_ids.begin(),
        old_status.completed_step_ids.end(), "upkeep.magic_items") != old_status.completed_step_ids.end();
    const bool wants_magic_complete = std::find(completed.begin(), completed.end(),
        "upkeep.magic_items") != completed.end();
    if (candidate.auto_generate_city_magic_items && wants_magic_complete && !was_magic_complete) {
        // Stage prior checklist choices without the target step, so the domain
        // operation sees its required current step before any generation.
        auto staged_completed = completed;
        staged_completed.erase(std::remove(staged_completed.begin(), staged_completed.end(),
            "upkeep.magic_items"), staged_completed.end());
        auto staged = std::find_if(candidate.turn_progress.begin(), candidate.turn_progress.end(),
            [&](const auto& progress) { return progress.turn == candidate.turn; });
        if (staged == candidate.turn_progress.end())
            candidate.turn_progress.push_back({candidate.turn, staged_completed, checklist_skipped_step_ids});
        else {
            staged->completed_step_ids = staged_completed;
            staged->skipped_step_ids = checklist_skipped_step_ids;
        }
        std::random_device random;
        const std::uint64_t seed = (static_cast<std::uint64_t>(random()) << 32) ^ random();
        if (pkkm::query_city_magic_item_upkeep(candidate).skipped_for_no_hexes) {
            pkkm::complete_magic_item_upkeep(candidate, building_catalog, {}, seed);
        } else if (candidate.magic_item_upkeep_source == "capture-tables") {
            const auto tables = pkkm::load_magic_item_tables();
            pkkm::complete_magic_item_upkeep(candidate, building_catalog, {}, seed, &tables);
        } else {
            const auto path = std::filesystem::u8path(bundled_catalog_path()).parent_path() /
                L"random_magic_item_catalog.json";
            const auto catalog = pkkm::load_random_magic_item_catalog(path.u8string());
            pkkm::complete_magic_item_upkeep(candidate, building_catalog, catalog, seed);
        }
    }
    auto record = std::find_if(candidate.turn_progress.begin(), candidate.turn_progress.end(),
        [](const auto& progress) { return progress.turn == kingdom.turn; });
    bool changed = false;
    if (completed.empty() && checklist_skipped_step_ids.empty()) {
        if (record != candidate.turn_progress.end()) {
            candidate.turn_progress.erase(record);
            changed = true;
        }
    } else if (record == candidate.turn_progress.end()) {
        candidate.turn_progress.push_back({candidate.turn, std::move(completed), checklist_skipped_step_ids});
        changed = true;
    } else if (record->completed_step_ids != completed || record->skipped_step_ids != checklist_skipped_step_ids) {
        record->completed_step_ids = std::move(completed);
        record->skipped_step_ids = checklist_skipped_step_ids;
        changed = true;
    }
    if (changed || advance || (candidate.auto_generate_city_magic_items && wants_magic_complete && !was_magic_complete)) {
        pkkm::validate_city_stock_option_change(kingdom, candidate);
        pkkm::validate(candidate);
        if (advance && !guard_auto_city_stock_before_advance(window, candidate)) return;
        if (advance) pkkm::advance_turn(candidate);
        kingdom = std::move(candidate);
        if (committed) *committed = true;
        dirty = true;
        refresh_open_applied_views(GetDlgItem(GetParent(window), kDisplay));
    }
}

void refresh_manual_city_choices(HWND window) {
    const HWND choice = GetDlgItem(window, kManualCityChoice);
    if (!choice) return;
    const int selection = static_cast<int>(SendMessageW(choice, CB_GETCURSEL, 0, 0));
    const std::string selected_id = selection >= 0 && selection < static_cast<int>(manual_city_picker_ids.size())
        ? manual_city_picker_ids[static_cast<std::size_t>(selection)] : std::string{};
    SendMessageW(choice, CB_RESETCONTENT, 0, 0);
    manual_city_picker_ids.clear();
    for (const auto& city : kingdom.settlements) {
        if (city.id.empty()) continue;
        const auto count = std::count_if(kingdom.settlements.begin(), kingdom.settlements.end(),
            [&](const auto& item) { return item.id == city.id; });
        const std::wstring label = widen(city.name + " [" + city.id + "]") + (count > 1 ? L" (duplicate ID)" : L"");
        const auto index = SendMessageW(choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        if (index >= 0) {
            manual_city_picker_ids.push_back(city.id);
            if (city.id == selected_id && count == 1) SendMessageW(choice, CB_SETCURSEL, index, 0);
        }
    }
}

LRESULT CALLBACK manual_city_picker_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_CREATE: {
        CreateWindowExW(0, L"STATIC", L"City", WS_CHILD | WS_VISIBLE, 18, 20, 70, 22, window, nullptr, app_instance, nullptr);
        CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            90, 16, 335, 180, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualCityChoice)), app_instance, nullptr);
        refresh_manual_city_choices(window);
        CreateWindowExW(0, L"STATIC", L"Seed", WS_CHILD | WS_VISIBLE, 18, 58, 70, 22, window, nullptr, app_instance, nullptr);
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER,
            90, 54, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualCitySeed)), app_instance, nullptr);
        CreateWindowExW(0, L"BUTTON", L"Generate", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            260, 52, 165, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualCityGenerate)), app_instance, nullptr);
        CreateWindowExW(0, L"STATIC", L"Select a city and seed. Checklist completion remains separate.",
            WS_CHILD | WS_VISIBLE | SS_LEFT, 18, 96, 410, 70, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualCityStatus)), app_instance, nullptr);
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wparam) != WA_INACTIVE) refresh_manual_city_choices(window);
        break;
    case WM_COMMAND:
        if (LOWORD(wparam) == kManualCityGenerate && HIWORD(wparam) == BN_CLICKED &&
            reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualCityGenerate)) {
            try {
                if (pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id != "upkeep.magic_items")
                    throw std::invalid_argument("City stock requires Upkeep Step 3.");
                if (checklist_window && IsWindow(checklist_window) && !turn_checklist_draft_matches_applied())
                    throw std::invalid_argument("Apply or cancel the checklist draft first.");
                if ((settlement_window && IsWindow(settlement_window)) || (editor_window && IsWindow(editor_window)) ||
                    (greenbelt_window && IsWindow(greenbelt_window)) || (construction_window && IsWindow(construction_window)))
                    throw std::invalid_argument("Close open kingdom and settlement editors before generating stock.");
                const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kManualCityChoice), CB_GETCURSEL, 0, 0));
                if (selected < 0 || selected >= static_cast<int>(manual_city_picker_ids.size()))
                    throw std::invalid_argument("Select a city.");
                const std::string id = manual_city_picker_ids[static_cast<std::size_t>(selected)];
                const auto city = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&](const auto& item) { return item.id == id; });
                if (city == kingdom.settlements.end() || std::count_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&](const auto& item) { return item.id == id; }) != 1)
                    throw std::invalid_argument("The selected city no longer identifies exactly one settlement.");
                const auto seed_text = manager_text(window, kManualCitySeed);
                if (seed_text.empty() || !std::all_of(seed_text.begin(), seed_text.end(),
                    [](wchar_t c) { return c >= L'0' && c <= L'9'; }))
                    throw std::invalid_argument("Enter an unsigned seed.");
                std::size_t parsed = 0;
                unsigned long long seed = 0;
                try { seed = std::stoull(seed_text, &parsed); }
                catch (const std::out_of_range&) { throw std::invalid_argument("Seed is too large (maximum 18446744073709551615)."); }
                if (parsed != seed_text.size()) throw std::invalid_argument("Enter an unsigned seed.");
                const int previous_marker = city->magic_item_upkeep_turn;
                const bool allow_unlinked = std::none_of(kingdom.greenbelt_map.hexes.begin(), kingdom.greenbelt_map.hexes.end(),
                    [&](const auto& hex) { return hex.claimed && hex.settlement_id == id; });
                if (allow_unlinked) {
                    const std::uint64_t confirmed_document = document_generation;
                    const int confirmed_turn = kingdom.turn;
                    const std::wstring confirmed_path = current_path;
                    const std::string confirmed_state = pkkm::serialize_kingdom(kingdom);
                    const std::wstring prompt = L"Generate stock for " + widen(city->name) + L" [" + widen(id) +
                        L"] even though it is not linked to a claimed hex?\n\nThis explicit manual generation does not clear the city-linkage blocker. When automatic city upkeep applies, it will remain blocked until the city is linked.";
#ifdef PKKM_TEST_UNLINKED_CONFIRMATION
                    const int answer = ::pkkm_test_confirm_unlinked_city(window, prompt.c_str());
#else
                    const int answer = MessageBoxW(window, prompt.c_str(), L"Unlinked city stock",
                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
#endif
                    if (confirmed_document != document_generation || confirmed_turn != kingdom.turn ||
                        current_path != confirmed_path || pkkm::serialize_kingdom(kingdom) != confirmed_state)
                        throw std::invalid_argument("The document changed while confirmation was open; review the city and retry.");
                    if (pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id != "upkeep.magic_items")
                        throw std::invalid_argument("The checklist changed while confirmation was open; retry at Upkeep Step 3.");
                    if (checklist_window && IsWindow(checklist_window) && !turn_checklist_draft_matches_applied())
                        throw std::invalid_argument("The checklist draft changed while confirmation was open; apply or cancel it first.");
                    if ((settlement_window && IsWindow(settlement_window)) || (editor_window && IsWindow(editor_window)) ||
                        (greenbelt_window && IsWindow(greenbelt_window)) || (construction_window && IsWindow(construction_window)))
                        throw std::invalid_argument("A kingdom or settlement editor opened during confirmation; close it and retry.");
                    const auto revalidated = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                        [&](const auto& item) { return item.id == id; });
                    if (revalidated == kingdom.settlements.end() || std::count_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                        [&](const auto& item) { return item.id == id; }) != 1)
                        throw std::invalid_argument("The selected city no longer identifies exactly one settlement; retry.");
                    const bool still_unlinked = std::none_of(kingdom.greenbelt_map.hexes.begin(), kingdom.greenbelt_map.hexes.end(),
                        [&](const auto& hex) { return hex.claimed && hex.settlement_id == id; });
                    if (!still_unlinked)
                        throw std::invalid_argument("The selected city link state changed while confirmation was open; review and retry.");
                    if (answer != IDYES) {
                        set_manager_text(window, kManualCityStatus, L"Not generated: explicit unlinked-city confirmation declined.");
                        return 0;
                    }
                }
                int generated = 0;
                if (kingdom.magic_item_upkeep_source == "capture-tables") {
                    const auto tables = pkkm::load_magic_item_tables();
                    generated = pkkm::generate_city_magic_items_upkeep(kingdom, id, building_catalog, {}, seed, false, allow_unlinked, &tables);
                } else {
                    const auto path = std::filesystem::u8path(bundled_catalog_path()).parent_path() / L"random_magic_item_catalog.json";
                    const auto catalog = pkkm::load_random_magic_item_catalog(path.u8string());
                    generated = pkkm::generate_city_magic_items_upkeep(kingdom, id, building_catalog, catalog, seed, false, allow_unlinked);
                }
                const auto updated = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&](const auto& item) { return item.id == id; });
                const bool newly_processed = previous_marker != kingdom.turn && updated != kingdom.settlements.end()
                    && updated->magic_item_upkeep_turn == kingdom.turn;
                if (newly_processed) dirty = true;
                const std::wstring status = newly_processed
                    ? L"Processed: " + std::to_wstring(generated) + L" slots. Seed " + std::to_wstring(seed) + L"." +
                        (allow_unlinked ? L" If automatic upkeep applies, it remains blocked until this city is linked." : L"")
                    : L"Already processed or legacy-ambiguous; no stock changed.";
                set_manager_text(window, kManualCityStatus, status);
                if (newly_processed) {
                    try {
                        HWND display = nullptr;
                        if (checklist_window && IsWindow(checklist_window))
                            display = GetDlgItem(GetWindow(checklist_window, GW_OWNER), kDisplay);
                        refresh_open_applied_views(display);
                    } catch (const std::exception&) {
                        set_manager_text(window, kManualCityStatus, status + L" View refresh failed; reopen the view.");
                    }
                }
            } catch (const std::exception& error) {
                set_manager_text(window, kManualCityStatus, L"Not generated: " + widen(error.what()));
            }
            return 0;
        }
        break;
    case WM_CLOSE: DestroyWindow(window); return 0;
    case WM_DESTROY:
        if (manual_city_picker == window) manual_city_picker = nullptr;
        manual_city_picker_ids.clear();
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void open_manual_city_picker(HWND owner) {
    if (manual_city_picker && IsWindow(manual_city_picker)) {
        refresh_manual_city_choices(manual_city_picker);
        SetForegroundWindow(manual_city_picker);
        return;
    }
    WNDCLASSW cls{};
    cls.hInstance = app_instance; cls.lpfnWndProc = manual_city_picker_proc;
    cls.lpszClassName = L"PKKMManualCityStock";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        throw std::runtime_error("Could not register city-stock selector.");
    manual_city_picker = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, cls.lpszClassName, L"Generate City Stock",
        WS_CAPTION | WS_SYSMENU | WS_POPUP, kWindowOriginX, kWindowOriginY, 465, 220,
        owner, nullptr, app_instance, nullptr);
    if (!manual_city_picker) throw std::runtime_error("Could not open city-stock selector.");
    ShowWindow(manual_city_picker, SW_SHOW);
}

void generate_auto_city_stock(HWND window) {
    if (!kingdom.auto_generate_city_magic_items)
        throw std::invalid_argument("Enable Automatic city magic items in Kingdom Inputs first.");
    if (!checklist_window || !IsWindow(checklist_window) || !turn_checklist_draft_matches_applied())
        throw std::invalid_argument("Apply or cancel the checklist draft before generating automatic city stock.");
    if (pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id != "upkeep.magic_items")
        throw std::invalid_argument("Automatic city stock requires Upkeep Step 3.");
    if ((settlement_window && IsWindow(settlement_window)) || (editor_window && IsWindow(editor_window)) ||
        (greenbelt_popout_window && IsWindow(greenbelt_popout_window)) ||
        (greenbelt_window && IsWindow(greenbelt_window)) ||
        (construction_window && IsWindow(construction_window)) ||
        (manual_stock_window && IsWindow(manual_stock_window)) ||
        (manual_city_picker && IsWindow(manual_city_picker)))
        throw std::invalid_argument("Close open settlement, construction, and Greenbelt editors before generating city stock.");

    const auto query = pkkm::query_city_magic_item_upkeep(kingdom);
    if (query.skipped_for_no_hexes) {
        const std::wstring message = L"Automatic city stock skipped: no hexes are claimed. No stock or checklist progress changed.";
        set_manager_text(window, kUpkeepStatus, message);
        MessageBoxW(window, message.c_str(), L"Automatic City Stock", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const bool hard_blocker = std::any_of(query.cities.begin(), query.cities.end(), [](const auto& entry) {
        return entry.blocks_progress && entry.classification != pkkm::CityUpkeepClassification::Ready;
    });
    if (hard_blocker) {
        const std::wstring message = L"Automatic city stock was not generated. Resolve these city-stock conditions first:\n\n"
            + widen(auto_city_stock_blockers(kingdom));
        set_manager_text(window, kUpkeepStatus, L"Blocked: resolve city-stock conditions before generating.");
        MessageBoxW(window, message.c_str(), L"Automatic City Stock", MB_OK | MB_ICONWARNING);
        return;
    }
    if (query.cities.empty()) {
        const std::wstring message = L"No settlements are available for automatic city stock. Upkeep Step 3 remains current.";
        set_manager_text(window, kUpkeepStatus, message);
        MessageBoxW(window, message.c_str(), L"Automatic City Stock", MB_OK | MB_ICONINFORMATION);
        return;
    }

    pkkm::Kingdom candidate = kingdom;
    std::random_device random;
    const std::uint64_t seed = (static_cast<std::uint64_t>(random()) << 32) ^ random();
    pkkm::KingdomMagicItemUpkeepResult result;
    if (candidate.magic_item_upkeep_source == "capture-tables") {
        const auto tables = pkkm::load_magic_item_tables();
        result = pkkm::generate_kingdom_magic_items_upkeep(candidate, building_catalog, {}, seed, &tables);
    } else if (candidate.magic_item_upkeep_source == "legacy-catalog") {
        const auto path = std::filesystem::u8path(bundled_catalog_path()).parent_path()
            / L"random_magic_item_catalog.json";
        const auto catalog = pkkm::load_random_magic_item_catalog(path.u8string());
        result = pkkm::generate_kingdom_magic_items_upkeep(candidate, building_catalog, catalog, seed);
    } else {
        throw std::invalid_argument("The selected city-stock source is unsupported.");
    }
    const auto candidate_query = pkkm::query_city_magic_item_upkeep(candidate);
    if (std::any_of(candidate_query.cities.begin(), candidate_query.cities.end(),
        [](const auto& entry) { return entry.blocks_progress; }))
        throw std::invalid_argument(auto_city_stock_blockers(candidate));
    pkkm::validate(candidate);

    std::ostringstream report;
    report << "Automatic city stock results for Turn " << candidate.turn << ":";
    int processed = 0;
    int pending_manual = 0;
    for (const auto& city_result : result.cities) {
        const auto city = std::find_if(candidate.settlements.begin(), candidate.settlements.end(),
            [&](const auto& item) { return item.id == city_result.settlement_id; });
        const std::string city_name = city == candidate.settlements.end()
            ? "Unknown settlement" : city->name;
        report << "\n" << city_name << " [" << city_result.settlement_id << "]: ";
        switch (city_result.status) {
            case pkkm::CityUpkeepStatus::Processed:
                ++processed;
                report << "Processed " << city_result.populated << " slots";
                break;
            case pkkm::CityUpkeepStatus::AlreadyProcessed:
                report << "AlreadyProcessed; no additional stock generated";
                break;
            case pkkm::CityUpkeepStatus::LegacyAmbiguous:
                report << "LegacyAmbiguous; manual review required";
                break;
            case pkkm::CityUpkeepStatus::Unlinked:
                report << "Unlinked; link the city or use explicit manual generation";
                break;
        }
        if (city != candidate.settlements.end()) {
            for (const auto& stock : city->random_magic_item_stock) {
                if (stock.generated_turn != candidate.turn || stock.state != "manual_resolution") continue;
                ++pending_manual;
                report << "\n  pending manual_resolution: " << stock.tier
                    << " slot " << stock.slot_index;
            }
        }
    }
    if (result.cities.empty()) report << "\nNo settlement results were returned.";
    report << "\nUpkeep Step 3 remains current; complete it separately after reviewing the stock.";
    const std::wstring result_text = widen(report.str());
    if (pkkm::serialize_kingdom(candidate) == pkkm::serialize_kingdom(kingdom)) {
        set_manager_text(window, kUpkeepStatus, L"Automatic city stock already processed; no additional rows were created.");
        MessageBoxW(window, result_text.c_str(), L"Automatic City Stock", MB_OK | MB_ICONINFORMATION);
        return;
    }
    pkkm::validate_city_stock_option_change(kingdom, candidate);
    kingdom = std::move(candidate);
    dirty = true;
    const HWND checklist = GetWindow(window, GW_OWNER);
    const HWND dashboard = checklist && IsWindow(checklist) ? GetWindow(checklist, GW_OWNER) : nullptr;
    if (dashboard && IsWindow(dashboard)) refresh(GetDlgItem(dashboard, kDisplay));
    if (checklist && IsWindow(checklist)) {
        refresh_turn_checklist_guidance(checklist);
        refresh_turn_checklist_phase_summary(checklist);
    }
    refresh_turn_action_workflow_status(window);
    set_manager_text(window, kUpkeepStatus,
        L"Processed " + std::to_wstring(processed) + L" city result(s); "
        + std::to_wstring(pending_manual) + L" slot(s) require manual_resolution. Step 3 remains current.");
    SetWindowTextW(window, L"Turn Actions - Auto City Stock Generated; Step 3 remains current");
    MessageBoxW(window, result_text.c_str(), L"Automatic City Stock", MB_OK | MB_ICONINFORMATION);
}

void create_turn_action_controls(HWND window) {
    CreateWindowExW(0, L"STATIC", L"Workflow order: Upkeep -> Improvement -> Income -> Event. Existing rule boundaries remain manual.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 18, 390, 24, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Rules", WS_CHILD | WS_VISIBLE | SS_LEFT,
        420, 18, 45, 22, window, nullptr, app_instance, nullptr);
    HWND profile = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        468, 14, 105, 120, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRuleProfileChoice)), app_instance, nullptr);
    SendMessageW(profile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"PDF"));
    SendMessageW(profile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Workbook"));
    SendMessageW(profile, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"City Info"));
    const int profile_index = kingdom.rule_profile == pkkm::RuleProfile::Pdf ? 0
        : kingdom.rule_profile == pkkm::RuleProfile::Workbook ? 1 : 2;
    SendMessageW(profile, CB_SETCURSEL, profile_index, 0);
    CreateWindowExW(0, L"STATIC", L"Phase 2 Improvement action", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 62, 120, 22, window, nullptr, app_instance, nullptr);
    HWND choice = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        150, 58, 270, 130, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionChoice)), app_instance, nullptr);
    for (const wchar_t* label : {L"Claim Hex (-1 BP, +1 kingdom size)",
                                 L"Abandon Hex (-1 kingdom size, +1 unrest)",
                                 L"Abandon City (-1 kingdom size, +4 unrest)"})
        SendMessageW(choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    SendMessageW(choice, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"STATIC", L"Count", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 104, 120, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        150, 100, 100, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionCount)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Skip Optional Step", WS_CHILD | WS_VISIBLE,
        475, 100, 155, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionSkipOptional)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Action", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        120, 150, 125, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reverse Selected", WS_CHILD | WS_VISIBLE,
        255, 150, 125, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionReverse)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        390, 150, 90, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionCancel)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        490, 150, 60, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionClose)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Current checklist step: loading...", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 180, 250, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionWorkflowStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Open Construction", WS_CHILD | WS_VISIBLE,
        20, 390, 130, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenConstruction)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Open City", WS_CHILD | WS_VISIBLE,
        155, 390, 100, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenCity)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Open Army", WS_CHILD | WS_VISIBLE,
        260, 390, 100, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenArmy)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Open Law Inputs", WS_CHILD | WS_VISIBLE,
        365, 390, 120, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenInputs)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Event Resolution", WS_CHILD | WS_VISIBLE,
        490, 390, 110, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kChecklistOpenEventResolution)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Claim Hex", WS_CHILD | WS_VISIBLE,
        20, 425, 160, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionOpenGreenbelt)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"City Stock Overview",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP, 190, 425, 190, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCityStockOverviewButton)), app_instance, nullptr);

    CreateWindowExW(0, L"STATIC", L"Recorded actions", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 205, 200, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Filter", WS_CHILD | WS_VISIBLE | SS_LEFT,
        280, 190, 70, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"All records", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
        345, 185, 115, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionFilter)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Original actions", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
        345, 211, 140, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionFilterOriginal)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reversal records", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
        345, 237, 140, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionFilterReversal)), app_instance, nullptr);
    SendMessageW(GetDlgItem(window, kActionFilter), BM_SETCHECK, BST_CHECKED, 0);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 270, 560, 110, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Selected action details", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 390, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Select a recorded action to inspect its audit details.",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 415, 560, 35, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kActionDetails)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 3 Income - Economy Check",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 465, 275, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"d20 roll", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 492, 80, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        105, 490, 55, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Roll d20", WS_CHILD | WS_VISIBLE,
        170, 490, 100, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyAutoRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Extra mod", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 525, 80, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE,
        105, 523, 55, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyModifier)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Income", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        175, 520, 115, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No Economy Check recorded.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 555, 275, 22, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Economy Check history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 580, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 605, 275, 50, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEconomyHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 3 Income - Tax Economy Check",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 310, 465, 285, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Econ success", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        310, 492, 140, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxSuccess)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Roll", WS_CHILD | WS_VISIBLE | SS_LEFT,
        310, 525, 45, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        360, 523, 55, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxResult)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Other BP", WS_CHILD | WS_VISIBLE | SS_LEFT,
        420, 525, 55, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        480, 523, 50, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxOther)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Taxes", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        525, 520, 70, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No tax action applied.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        310, 555, 285, 22, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Tax collection history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        310, 580, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        310, 605, 285, 50, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTaxHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 3 Income - Gold withdrawal (2,000 gp per BP; +1 unrest per BP; failed Loyalty adds BP withdrawn again)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 665, 450, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"BP to withdraw", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 695, 110, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        135, 693, 80, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWithdrawalBp)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Withdrawal", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        230, 690, 145, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWithdrawalApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Loyalty Check succeeded", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        230, 722, 185, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWithdrawalLoyaltySuccess)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No gold withdrawal applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 752, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWithdrawalStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Gold withdrawal history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 782, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 807, 575, 55, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kWithdrawalHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 3 Income - Gold/item deposit (profile conversion; exact units only)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 875, 450, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Gold to deposit", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 905, 110, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"4000", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        135, 903, 100, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositGold)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Deposit", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        250, 900, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No gold deposit applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 940, 340, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Gold deposit history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 970, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 995, 350, 75, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Item base value", WS_CHILD | WS_VISIBLE | SS_LEFT,
        380, 875, 105, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"8000", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        485, 873, 75, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositItemValue)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Item", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        380, 905, 115, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositItemApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No item deposit applied.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        380, 945, 200, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDepositItemStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 1 Upkeep - Optional Loyalty Check", WS_CHILD | WS_VISIBLE | SS_LEFT,
        380, 970, 150, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Loyalty Check result: success", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        380, 995, 135, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLoyaltySuccess)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Record Loyalty Check", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        380, 1025, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLoyaltyApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Loyalty Check: not recorded this turn.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        380, 1060, 200, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLoyaltyStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Loyalty Check history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        380, 1090, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        380, 1115, 200, 75, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kLoyaltyHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 1 Upkeep - Stability Check (failure by 4 is not used by this rule set)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1085, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Check succeeded", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 1112, 160, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilitySuccess)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Failure by", WS_CHILD | WS_VISIBLE | SS_LEFT,
        195, 1114, 75, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        270, 1111, 65, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityFailureBy)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Ignored roll input", WS_CHILD | WS_VISIBLE | SS_LEFT,
        350, 1114, 75, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        425, 1111, 65, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Stability", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        250, 1145, 140, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No Stability Check applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1180, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Stability Check history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1210, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 1235, 575, 75, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kStabilityHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Use optional GM mine rule", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 1310, 220, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kOptionalMineRule)), app_instance, nullptr);
    SendMessageW(GetDlgItem(window, kOptionalMineRule), BM_SETCHECK,
        kingdom.use_optional_mine_rule ? BST_CHECKED : BST_UNCHECKED, 0);
    CreateWindowExW(0, L"STATIC", L"Phase 1 Upkeep - Pay Consumption (amount is caller-supplied)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1325, 400, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Consumption BP", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1355, 110, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        135, 1353, 80, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionBp)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Consumption", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        230, 1350, 150, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No consumption action applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1385, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Consumption history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1415, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 1440, 575, 75, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kConsumptionHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 1 Upkeep - Modify Unrest (caller supplies negative-stat count)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1530, 450, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Negative stats", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1560, 110, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        135, 1558, 80, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnrestNegativeStats)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Unrest", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        230, 1555, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnrestApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No unrest modification applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1590, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnrestStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Unrest modification history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1620, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 1645, 575, 75, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUnrestHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Commissioned item (market-price preview; distribution remains manual)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1740, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Item name", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1770, 80, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        105, 1768, 190, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionItem)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Reference...", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        305, 1766, 120, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionPicker)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Recipient", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1805, 80, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        105, 1803, 200, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionRecipient)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Market price (gp)", WS_CHILD | WS_VISIBLE | SS_LEFT,
        320, 1805, 105, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL,
        430, 1803, 135, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionMarketPrice)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Available exotic crafters", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1838, 155, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL,
        180, 1835, 75, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionCrafters)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Commission", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        275, 1832, 120, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionPreview)), app_instance, nullptr);
    HWND commission_apply = CreateWindowExW(0, L"BUTTON", L"Apply Commission", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
        405, 1832, 165, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionApply)), app_instance, nullptr);
    EnableWindow(commission_apply, FALSE);
    CreateWindowExW(0, L"STATIC", L"Preview before applying. Formula rounds down; 1 BP minimum; No Unrest.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1870, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Commission history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 1900, 250, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 1925, 575, 40, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCommissionHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Upkeep - Magic Item Outcomes",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 1968, 350, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Generate Auto City Stock", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        190, 1992, 195, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAutoCityStockGenerate)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Generate City Stock...", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
        390, 1992, 190, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualCityOpen)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Category", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2020, 70, 22, window, nullptr, app_instance, nullptr);
    HWND category = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        95, 2017, 100, 120, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemCategory)), app_instance, nullptr);
    SendMessageW(category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Minor"));
    SendMessageW(category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Medium"));
    SendMessageW(category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Major"));
    SendMessageW(category, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"BUTTON", L"Sold", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        210, 2017, 75, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemSold)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Commissioned", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        295, 2017, 105, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemCommissioned)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Item Outcome", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        410, 2014, 170, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No magic-item outcome applied this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2052, 575, 22, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Magic-item outcome history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2082, 280, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 2107, 575, 85, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMagicItemHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Upkeep preview (non-mutating)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2215, 300, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Royal Assassin employed", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 2245, 180, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kRoyalAssassinEmployed)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Upkeep", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        230, 2240, 135, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUpkeepPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply Monthly Turn", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        380, 2240, 175, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kTurnResolutionApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No Upkeep preview generated this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2275, 575, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUpkeepStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Food resource preview (non-mutating; each Farm reduces Consumption by 2)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2325, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Starting Consumption", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2355, 125, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        150, 2353, 70, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFoodStartingConsumption)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Farms", WS_CHILD | WS_VISIBLE | SS_LEFT,
        235, 2355, 45, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        285, 2353, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFoodFarmCount)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Extra reduction", WS_CHILD | WS_VISIBLE | SS_LEFT,
        360, 2355, 95, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        460, 2353, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFoodExtraReduction)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Food", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        20, 2388, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFoodPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No food-resource preview generated this session.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 160, 2392, 420, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kFoodStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Quarry income preview (non-mutating; +1 BP per Quarry)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2435, 500, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Quarries", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2465, 65, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        90, 2463, 70, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kQuarryCount)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Quarry", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        180, 2458, 135, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kQuarryPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No quarry-income preview generated this session.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 325, 2462, 255, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kQuarryStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Optional GM mine preview (non-mutating; unresolved accounting remains manual)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2490, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Starting BP", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2518, 75, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"20", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        100, 2516, 70, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMineStartingValue)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Months elapsed", WS_CHILD | WS_VISIBLE | SS_LEFT,
        190, 2518, 100, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        295, 2516, 70, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMineMonthsElapsed)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Mine", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        385, 2513, 120, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMinePreview)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No mine preview generated this session.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2550, 560, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kMineStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Phase 4 Event - Roll d% (roll/effects remain GM-controlled)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2590, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"d100 roll", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2620, 70, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        95, 2618, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Automatic roll (opt-in)", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        170, 2618, 160, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventAutoRoll)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Resolved", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        340, 2618, 90, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventResolved)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Leader", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2655, 55, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        80, 2653, 130, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventLeader)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"City", WS_CHILD | WS_VISIBLE | SS_LEFT,
        225, 2655, 35, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        265, 2653, 130, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventCity)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Block", WS_CHILD | WS_VISIBLE | SS_LEFT,
        410, 2655, 45, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        460, 2653, 120, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventBlock)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Hex", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2690, 35, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        60, 2688, 150, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventHex)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Preview Event", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        225, 2685, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventPreview)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Record Event", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        365, 2685, 125, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No event record created this session.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2725, 560, 38, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventStatus)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Event history", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2770, 200, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        20, 2795, 560, 100, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventHistory)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Select an event to inspect its consequence details.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2900, 560, 22, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventDetails)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Manual consequence record (not applied automatically)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 2930, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Notes", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2960, 45, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        70, 2958, 510, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventConsequenceNotes)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Treasury", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 2995, 65, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        90, 2993, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventTreasuryDelta)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Unrest", WS_CHILD | WS_VISIBLE | SS_LEFT,
        170, 2995, 55, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        230, 2993, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventUnrestDelta)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Size", WS_CHILD | WS_VISIBLE | SS_LEFT,
        310, 2995, 35, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        350, 2993, 60, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventSizeDelta)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Hex loss completed", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        20, 3035, 145, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventHexLoss)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Anarchy completed", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        180, 3035, 135, 24, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventAnarchy)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Apply selected numeric consequence", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        330, 3032, 250, 30, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEventApplyConsequence)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Sell valuable item (PDF rule; one check per city district per Income phase)",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 3080, 560, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Item", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 3110, 35, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        60, 3108, 145, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleItemName)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"City ID", WS_CHILD | WS_VISIBLE | SS_LEFT,
        215, 3110, 50, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        270, 3108, 125, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleCityId)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"District", WS_CHILD | WS_VISIBLE | SS_LEFT,
        405, 3110, 55, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        465, 3108, 45, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleDistrict)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Value gp", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 3145, 55, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"4001", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        80, 3143, 75, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleItemValue)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Category", WS_CHILD | WS_VISIBLE | SS_LEFT,
        170, 3145, 55, 22, window, nullptr, app_instance, nullptr);
    HWND sale_category = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
        230, 3142, 95, 120, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleCategory)), app_instance, nullptr);
    SendMessageW(sale_category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Minor"));
    SendMessageW(sale_category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Medium"));
    SendMessageW(sale_category, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Major"));
    SendMessageW(sale_category, CB_SETCURSEL, 0, 0);
    CreateWindowExW(0, L"STATIC", L"Economy result", WS_CHILD | WS_VISIBLE | SS_LEFT,
        340, 3145, 90, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"20", WS_CHILD | WS_VISIBLE | ES_NUMBER,
        435, 3143, 55, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleEconomyResult)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Record Sale", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        500, 3140, 80, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleApply)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"No valuable-item sale recorded this session.", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 3180, 560, 22, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleStatus)), app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", nullptr,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        20, 3205, 560, 45, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kSaleHistory)), app_instance, nullptr);
}

const wchar_t* turn_action_label(pkkm::TurnAction action) {
    switch (action) {
        case pkkm::TurnAction::ClaimHex: return L"Claim Hex";
        case pkkm::TurnAction::AbandonHex: return L"Abandon Hex";
        case pkkm::TurnAction::AbandonCity: return L"Abandon City";
    }
    return L"Unknown action";
}

std::wstring turn_action_checklist_label(pkkm::TurnAction action) {
    const std::string step_id = pkkm::turn_action_checklist_step(action);
    const auto& steps = pkkm::turn_checklist_steps();
    const auto step = std::find_if(steps.begin(), steps.end(),
        [&step_id](const auto& candidate) { return candidate.id == step_id; });
    if (step == steps.end()) return L"Unmapped checklist step";
    return widen(step->phase) + L" / " + widen(step->marker) + L": " + widen(step->label);
}

void refresh_turn_action_history(HWND window) {
    HWND list = GetDlgItem(window, kActionHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    const int filter = turn_action_filter;
    std::vector<std::size_t> visible_indices;
    for (std::size_t index = 0; index < kingdom.turn_actions.size(); ++index) {
        const auto& record = kingdom.turn_actions[index];
        if ((filter == 1 && record.reversal) || (filter == 2 && !record.reversal)) continue;
        visible_indices.push_back(index);
    }
    const auto& checklist_steps = pkkm::turn_checklist_steps();
    std::stable_sort(visible_indices.begin(), visible_indices.end(),
        [&checklist_steps](std::size_t left, std::size_t right) {
            const auto step_index = [&checklist_steps](pkkm::TurnAction action) {
                const std::string id = pkkm::turn_action_checklist_step(action);
                const auto step = std::find_if(checklist_steps.begin(), checklist_steps.end(),
                    [&id](const auto& candidate) { return candidate.id == id; });
                return step == checklist_steps.end()
                    ? checklist_steps.size() : static_cast<std::size_t>(step - checklist_steps.begin());
            };
            return step_index(kingdom.turn_actions[left].action) < step_index(kingdom.turn_actions[right].action);
        });
    for (const std::size_t index : visible_indices) {
        const auto& record = kingdom.turn_actions[index];
        const auto& delta = record.applied;
        const std::wstring prefix = record.reversal
            ? L"REVERSAL of #" + std::to_wstring(record.reverses_index + 1) + L" - " : L"";
        const auto line = L"[" + turn_action_checklist_label(record.action) + L"] "
            + prefix + L"Turn " + std::to_wstring(record.turn) + L": "
            + turn_action_label(record.action) + L" x" + std::to_wstring(record.count)
            + L" | BP " + std::to_wstring(delta.treasury_delta)
            + L" | Size " + std::to_wstring(delta.kingdom_size_delta)
            + L" | Unrest " + std::to_wstring(delta.unrest_delta);
        const auto item = SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        SendMessageW(list, LB_SETITEMDATA, item, static_cast<LPARAM>(index));
    }
    SendMessageW(list, LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
    SetWindowTextW(GetDlgItem(window, kActionDetails), L"Select a recorded action to inspect its audit details.");
}

void refresh_turn_action_details(HWND window) {
    HWND list = GetDlgItem(window, kActionHistory);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected < 0) {
        SetWindowTextW(GetDlgItem(window, kActionDetails), L"Select a recorded action to inspect its audit details.");
        return;
    }
    const auto index = static_cast<std::size_t>(SendMessageW(list, LB_GETITEMDATA, selected, 0));
    if (index >= kingdom.turn_actions.size()) return;
    const auto& record = kingdom.turn_actions[index];
    const auto& delta = record.applied;
    std::wstring details = L"Record #" + std::to_wstring(index + 1)
        + L" | Turn " + std::to_wstring(record.turn)
        + L" | Action: " + turn_action_label(record.action)
        + L" | Count: " + std::to_wstring(record.count)
        + L" | BP " + std::to_wstring(delta.treasury_delta)
        + L" | Size " + std::to_wstring(delta.kingdom_size_delta)
        + L" | Unrest " + std::to_wstring(delta.unrest_delta);
    if (record.reversal)
        details += L" | Status: reversal of record #" + std::to_wstring(record.reverses_index + 1);
    else
        details += L" | Status: original action";
    SetWindowTextW(GetDlgItem(window, kActionDetails), details.c_str());
}

void refresh_tax_history(HWND window) {
    HWND list = GetDlgItem(window, kTaxHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.tax_actions) {
        const bool city_info = record.rule_profile == pkkm::RuleProfile::CityInfo;
        const bool pdf = record.rule_profile == pkkm::RuleProfile::Pdf;
        const std::wstring profile = city_info ? L"City Info" : pdf ? L"PDF" : L"Workbook";
        const std::wstring input_label = city_info || pdf ? L"Economy result/5 " : L"Result ";
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + (record.economy_check_success ? L"Economy success" : L"Economy failure")
            + L" | " + input_label + std::to_wstring(record.result_input)
            + L" | Other BP " + std::to_wstring(record.other_bp_gained)
            + L" | Treasury " + std::to_wstring(record.treasury_delta)
            + L" | Profile " + profile;
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_economy_history(HWND window) {
    HWND list = GetDlgItem(window, kEconomyHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.economy_checks) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | d20 " + std::to_wstring(record.d20_roll)
            + L" + mod " + std::to_wstring(record.check_modifier)
            + L" = " + std::to_wstring(record.roll_total)
            + L" / DC " + std::to_wstring(record.command_dc)
            + L" | " + (record.success ? L"Success" : L"Failure")
            + L" | BP " + std::to_wstring(record.treasury_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_gold_withdrawal_history(HWND window) {
    HWND list = GetDlgItem(window, kWithdrawalHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.gold_withdrawals) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | BP " + std::to_wstring(record.bp_withdrawn)
            + L" | Gold received " + std::to_wstring(record.gold_received)
            + L" | Treasury " + std::to_wstring(record.treasury_delta)
            + L" | Unrest " + std::to_wstring(record.unrest_delta)
            + L" | Loyalty " + (record.loyalty_check_success ? L"success" : L"failure");
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_gold_deposit_history(HWND window) {
    HWND list = GetDlgItem(window, kDepositHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.gold_deposits) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | Gold deposited " + std::to_wstring(record.gold_deposited)
            + L" | BP received " + std::to_wstring(record.bp_received)
            + L" | Treasury " + std::to_wstring(record.treasury_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_stability_history(HWND window) {
    HWND list = GetDlgItem(window, kStabilityHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.stability_checks) {
        const std::wstring branch = record.success ? L"Success" : L"Failure by " + std::to_wstring(record.failure_by);
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + branch
            + L" | BP " + std::to_wstring(record.treasury_delta)
            + L" | Unrest " + std::to_wstring(record.unrest_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_loyalty_history(HWND window) {
    HWND list = GetDlgItem(window, kLoyaltyHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.loyalty_checks) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + (record.success ? L"Success" : L"Failure")
            + L" | Loyalty " + std::to_wstring(record.loyalty_delta)
            + L" | Unrest " + std::to_wstring(record.unrest_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_consumption_history(HWND window) {
    HWND list = GetDlgItem(window, kConsumptionHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.consumption_actions) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | BP " + std::to_wstring(record.consumption_bp)
            + L" | " + (record.paid ? L"Paid" : L"Insufficient BP")
            + L" | Treasury " + std::to_wstring(record.treasury_delta)
            + L" | Unrest " + std::to_wstring(record.unrest_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_unrest_history(HWND window) {
    HWND list = GetDlgItem(window, kUnrestHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.unrest_modifications) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | Negative stats " + std::to_wstring(record.negative_stat_count)
            + L" | Unrest " + std::to_wstring(record.unrest_delta);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_commission_history(HWND window) {
    HWND list = GetDlgItem(window, kCommissionHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.commissions) {
        std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + widen(record.item_name)
            + L" | Recipient " + widen(record.recipient)
            + L" | Crafters " + std::to_wstring(record.exotic_crafters_available);
        if (record.market_price_gp)
            line += L" | Market " + std::to_wstring(*record.market_price_gp) + L" gp";
        else
            line += L" | Legacy BP entry";
        line += L" | Cost " + std::to_wstring(record.cost_bp) + L" BP";
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_magic_item_history(HWND window) {
    HWND list = GetDlgItem(window, kMagicItemHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.magic_item_outcomes) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + widen(pkkm::magic_item_category_name(record.category))
            + L" | " + (record.commissioned ? L"Commissioned" : record.sold ? L"Sold" : L"Unsold / lost")
            + L" | BP " + std::to_wstring(record.bp_received);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_valuable_item_sale_history(HWND window) {
    HWND list = GetDlgItem(window, kSaleHistory);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& record : kingdom.valuable_item_sales) {
        const std::wstring line = L"Turn " + std::to_wstring(record.turn)
            + L" | " + widen(record.item_name)
            + L" | City " + widen(record.city_id)
            + L" district " + std::to_wstring(record.district)
            + L" | " + widen(pkkm::magic_item_category_name(record.category))
            + L" | Economy " + std::to_wstring(record.economy_check_result)
            + L"/" + std::to_wstring(record.economy_check_dc)
            + L" | " + (record.sold ? L"Sold" : L"Unsold")
            + L" | BP " + std::to_wstring(record.bp_received);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

void refresh_event_history(HWND window) {
    HWND list = GetDlgItem(window, kEventHistory);
    const LRESULT selected_item = SendMessageW(list, LB_GETCURSEL, 0, 0);
    const std::size_t selected_index = selected_item == LB_ERR
        ? std::numeric_limits<std::size_t>::max()
        : static_cast<std::size_t>(SendMessageW(list, LB_GETITEMDATA, selected_item, 0));
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (std::size_t index = 0; index < kingdom.kingdom_events.size(); ++index) {
        const auto& event = kingdom.kingdom_events[index];
        const std::wstring line = L"Turn " + std::to_wstring(event.turn)
            + L" | d100 " + std::to_wstring(event.d100_roll)
            + L" | " + widen(pkkm::kingdom_event_kind_name(event.kind))
            + L" | " + (event.resolved ? L"Resolved" : L"Unresolved")
            + L" | Continuous " + (event.continuous_active ? L"active" : L"inactive")
            + L" | Leader " + widen(event.affected_leader)
            + L" | City " + widen(event.affected_city)
            + L" | Block " + widen(event.affected_block)
            + L" | Hex " + widen(event.affected_hex)
            + L" | BP " + std::to_wstring(event.treasury_delta)
            + L" | Unrest " + std::to_wstring(event.unrest_delta)
            + L" | Size " + std::to_wstring(event.kingdom_size_delta)
            + L" | Hex loss " + (event.hex_loss_confirmed ? L"yes" : L"no")
            + L" | Anarchy " + (event.anarchy_confirmed ? L"yes" : L"no")
            + L" | Applied " + (event.consequences_applied ? L"yes" : L"no");
        const auto item = SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        SendMessageW(list, LB_SETITEMDATA, item,
            static_cast<LPARAM>(index));
        if (index == selected_index)
            SendMessageW(list, LB_SETCURSEL, item, 0);
    }
}

void refresh_event_details(HWND window) {
    HWND list = GetDlgItem(window, kEventHistory);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected == LB_ERR) {
        set_manager_text(window, kEventDetails, L"Select an event to inspect its consequence details.");
        return;
    }
    const auto index = static_cast<std::size_t>(SendMessageW(list, LB_GETITEMDATA, selected, 0));
    if (index >= kingdom.kingdom_events.size()) return;
    const auto& event = kingdom.kingdom_events[index];
    set_manager_text(window, kEventDetails,
        L"Selected event " + std::to_wstring(index + 1) + L" | Treasury "
        + std::to_wstring(kingdom.treasury_bp) + L" -> "
        + std::to_wstring(static_cast<long long>(kingdom.treasury_bp) + event.treasury_delta)
        + L" | Unrest " + std::to_wstring(kingdom.unrest) + L" -> "
        + std::to_wstring(static_cast<long long>(kingdom.unrest) + event.unrest_delta)
        + L" | Applied " + (event.consequences_applied ? L"yes" : L"no"));
}

void apply_magic_item_dialog(HWND window) {
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(window, kMagicItemCategory), CB_GETCURSEL, 0, 0));
    if (selected < 0 || selected > 2) throw std::invalid_argument("Select a magic-item category.");
    const bool sold = SendMessageW(GetDlgItem(window, kMagicItemSold), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool commissioned = SendMessageW(GetDlgItem(window, kMagicItemCommissioned), BM_GETCHECK, 0, 0) == BST_CHECKED;
    pkkm::apply_magic_item_outcome(kingdom, static_cast<pkkm::MagicItemCategory>(selected), sold, commissioned);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.magic_item_outcomes.back();
    const std::wstring status = L"Item outcome recorded on Turn " + std::to_wstring(record.turn)
        + L" | " + widen(pkkm::magic_item_category_name(record.category))
        + L" | BP received " + std::to_wstring(record.bp_received)
        + (record.lost ? L" | Ordinary item lost" : record.commissioned ? L" | Commissioned exemption" : L" | Sold");
    SetWindowTextW(GetDlgItem(window, kMagicItemStatus), status.c_str());
    refresh_magic_item_history(window);
    SetWindowTextW(window, L"Turn Actions - Magic-Item Outcome Recorded");
}

void apply_valuable_item_sale_dialog(HWND window) {
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(window, kSaleCategory), CB_GETCURSEL, 0, 0));
    if (selected < 0 || selected > 2) throw std::invalid_argument("Select a valuable-item category.");
    pkkm::ValuableItemSaleRequest request;
    request.item_name = narrow(manager_text(window, kSaleItemName));
    request.city_id = narrow(manager_text(window, kSaleCityId));
    request.district = parse_integer(manager_text(window, kSaleDistrict));
    request.item_value_gp = parse_integer(manager_text(window, kSaleItemValue));
    request.category = static_cast<pkkm::MagicItemCategory>(selected);
    request.economy_check_result = parse_integer(manager_text(window, kSaleEconomyResult));
    pkkm::apply_valuable_item_sale(kingdom, request);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.valuable_item_sales.back();
    const std::wstring status = L"Valuable-item sale recorded on Turn " + std::to_wstring(record.turn)
        + L" | " + widen(record.item_name)
        + L" | Economy " + std::to_wstring(record.economy_check_result)
        + L"/" + std::to_wstring(record.economy_check_dc)
        + (record.sold ? L" | Sold" : L" | Unsold")
        + L" | BP received " + std::to_wstring(record.bp_received);
    SetWindowTextW(GetDlgItem(window, kSaleStatus), status.c_str());
    refresh_valuable_item_sale_history(window);
    SetWindowTextW(window, L"Turn Actions - Valuable Item Sale Recorded");
}

CommissionInputSnapshot read_commission_inputs(HWND window) {
    const std::wstring market_price_text = manager_text(window, kCommissionMarketPrice);
    const std::wstring crafter_text = manager_text(window, kCommissionCrafters);
    return {
        narrow(manager_text(window, kCommissionItem)),
        narrow(manager_text(window, kCommissionRecipient)),
        market_price_text.empty() ? 0 : parse_integer(market_price_text),
        crafter_text.empty() ? 0 : parse_integer(crafter_text)};
}

bool same_commission_inputs(const CommissionInputSnapshot& left,
                            const CommissionInputSnapshot& right) {
    return left.item_name == right.item_name && left.recipient == right.recipient
        && left.market_price_gp == right.market_price_gp
        && left.exotic_crafters == right.exotic_crafters;
}

void invalidate_commission_preview(HWND window, const std::wstring& status) {
    commission_preview.reset();
    if (HWND apply = GetDlgItem(window, kCommissionApply)) EnableWindow(apply, FALSE);
    if (HWND control = GetDlgItem(window, kCommissionStatus))
        SetWindowTextW(control, status.c_str());
}

bool handle_commission_input_change(HWND window, WPARAM wparam, LPARAM lparam) {
    if (HIWORD(wparam) != EN_CHANGE) return false;
    const int id = LOWORD(wparam);
    const HWND sender = reinterpret_cast<HWND>(lparam);
    if ((id != kCommissionItem && id != kCommissionRecipient
            && id != kCommissionMarketPrice && id != kCommissionCrafters)
        || sender != GetDlgItem(window, id)) return false;
    if (!commission_picker_text_update) {
        if (id == kCommissionItem) commission_selection.clear();
        ++commission_revision;
    }
    invalidate_commission_preview(window, L"Inputs changed; preview again.");
    return true;
}

std::optional<pkkm::CommissionSourceAssertion> commission_source_assertion(
    const CommissionInputSnapshot& values) {
    if (commission_selection.window != action_window
        || commission_selection.document != document_generation
        || commission_selection.name != values.item_name
        || commission_selection.market_price_gp != values.market_price_gp)
        return std::nullopt;
    const auto* item = pkkm::find_commission_reference(values.item_name);
    if (!item || item->market_price_gp != values.market_price_gp)
        return std::nullopt;
    return commission_selection.source_assertion;
}

void show_commission_armor_reference(HWND window, int bonus) {
    if (bonus < 1 || bonus > 5) return;
    const auto reference = pkkm::commission_armor_enhancement_reference(bonus);
    std::wstring details = L"Armor enhancement reference +"
        + std::to_wstring(reference.enhancement_bonus)
        + L" | Base price " + std::to_wstring(reference.base_price_gp) + L" gp"
        + L" | Source: " + widen(std::string(reference.source_url))
        + L" | Capture SHA-256: " + widen(std::string(reference.source_sha256))
        + L" | Captured UTC: " + widen(std::string(reference.captured_at_utc))
        + L" | Table " + std::to_wstring(reference.table_index) + L", row "
        + std::to_wstring(reference.row_index) + L" (zero-based)"
        + L" | Captured heading (not verified): " + widen(std::string(reference.captured_heading))
        + L" | Informational only; not an item price, commission cost, BP conversion, or eligibility determination.";
    MessageBoxW(window, details.c_str(), L"Armor Enhancement Reference", MB_OK | MB_ICONINFORMATION);
}

void show_commission_reference_picker(HWND window) {
    constexpr UINT kNamedItemBase = 1000;
    constexpr UINT kArmorReferenceBase = 1100;
    const auto& catalog = pkkm::commission_reference_catalog();
    HMENU menu = CreatePopupMenu();
    if (!menu) throw std::runtime_error("Could not create the commission reference menu.");
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, L"Limited item and armor reference");
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, L"Named items: market gp; armor: base gp");
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, L"Craft eligibility and BP cost are manual");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (std::size_t index = 0; index < catalog.size(); ++index) {
        const auto& item = catalog[index];
        const std::wstring label = widen(item.name) + L" - market "
            + std::to_wstring(item.market_price_gp) + L" gp";
        AppendMenuW(menu, MF_STRING, kNamedItemBase + static_cast<UINT>(index), label.c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    for (int bonus = 1; bonus <= 5; ++bonus) {
        const auto reference = pkkm::commission_armor_enhancement_reference(bonus);
        const std::wstring label = L"Armor enhancement reference +" + std::to_wstring(bonus)
            + L" - base " + std::to_wstring(reference.base_price_gp) + L" gp";
        AppendMenuW(menu, MF_STRING, kArmorReferenceBase + static_cast<UINT>(bonus), label.c_str());
    }
    RECT button_rect{};
    GetWindowRect(GetDlgItem(window, kCommissionPicker), &button_rect);
    const std::uint64_t document_token = document_generation;
    const unsigned long long revision_token = commission_revision;
    const CommissionInputSnapshot before = read_commission_inputs(window);
    const pkkm::CommissionDraftGuard guard(document_token);
    const auto selection_token = guard.begin_selection(revision_token);
    const UINT choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
        button_rect.left, button_rect.bottom, 0, window, nullptr);
    DestroyMenu(menu);
    if (!choice) return;
    if (choice >= kNamedItemBase
        && choice < kNamedItemBase + static_cast<UINT>(catalog.size())) {
        if (!guard.usable(document_generation, IsWindow(window) != FALSE)
            || commission_revision != revision_token
            || !same_commission_inputs(read_commission_inputs(window), before))
            return;
        const auto& item = catalog[choice - kNamedItemBase];
        commission_picker_text_update = true;
        SetWindowTextW(GetDlgItem(window, kCommissionItem), widen(item.name).c_str());
        SetWindowTextW(GetDlgItem(window, kCommissionMarketPrice), L"");
        commission_picker_text_update = false;
        ++commission_revision;
        const CommissionInputSnapshot after = read_commission_inputs(window);
        const bool text_matches = after.item_name == item.name
            && after.recipient == before.recipient
            && after.market_price_gp == 0
            && after.exotic_crafters == before.exotic_crafters;
        if (!guard.finish_selection(selection_token, document_generation,
                IsWindow(window) != FALSE, commission_revision, text_matches)) {
            commission_selection.clear();
            invalidate_commission_preview(window, L"Reference selection changed; preview again.");
            return;
        }
        const auto& source = item.source;
        commission_selection.window = window;
        commission_selection.document = document_generation;
        commission_selection.name = item.name;
        commission_selection.market_price_gp = item.market_price_gp;
        commission_selection.source_assertion = pkkm::CommissionSourceAssertion{
            1, item.name, item.market_price_gp, source.page_url, source.page_sha256,
            source.captured_at_utc, source.table_index, source.row_index,
            source.table_heading, source.table_column, source.book_label};
        invalidate_commission_preview(window,
            L"Reference selected; enter its market price (gp). Eligibility remains manual.");
        return;
    }
    if (choice >= kArmorReferenceBase) {
        const int bonus = static_cast<int>(choice - kArmorReferenceBase);
        if (bonus >= 1 && bonus <= 5 && guard.usable(document_generation, IsWindow(window) != FALSE))
            show_commission_armor_reference(window, bonus);
    }
}

void preview_commission_dialog(HWND window) {
    const CommissionInputSnapshot values = read_commission_inputs(window);
    const auto source = commission_source_assertion(values);
    const auto result = pkkm::preview_market_price_commission(kingdom, values.item_name,
        values.recipient, values.market_price_gp, values.exotic_crafters, source);
    commission_preview = CommissionPreviewState{
        document_generation, pkkm::serialize_kingdom(kingdom), values, result};
    const std::wstring status = L"Preview: " + std::to_wstring(values.market_price_gp)
        + L" gp rounds down to " + std::to_wstring(result.cost_bp)
        + L" BP; Treasury " + std::to_wstring(result.remaining_treasury_bp) + L"; No Unrest.";
    SetWindowTextW(GetDlgItem(window, kCommissionStatus), status.c_str());
    EnableWindow(GetDlgItem(window, kCommissionApply), TRUE);
}

void apply_commission_dialog(HWND window) {
    const CommissionInputSnapshot values = read_commission_inputs(window);
    if (!commission_preview
        || commission_preview->document != document_generation
        || !same_commission_inputs(commission_preview->inputs, values)
        || commission_preview->kingdom_snapshot != pkkm::serialize_kingdom(kingdom)) {
        invalidate_commission_preview(window, L"Commission preview is stale; preview again.");
        throw std::invalid_argument("Preview the current commission inputs before applying.");
    }
    const auto source = commission_source_assertion(values);
    commission_preview.reset();
    EnableWindow(GetDlgItem(window, kCommissionApply), FALSE);
    pkkm::apply_market_price_commission(kingdom, values.item_name, values.recipient,
        values.market_price_gp, values.exotic_crafters, source);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.commissions.back();
    const std::wstring status = L"Commission recorded on Turn " + std::to_wstring(record.turn)
        + L" | " + widen(record.item_name)
        + L" | Market " + std::to_wstring(record.market_price_gp.value_or(0)) + L" gp"
        + L" | BP " + std::to_wstring(record.cost_bp)
        + L" | Distribution remains manual";
    SetWindowTextW(GetDlgItem(window, kCommissionStatus), status.c_str());
    refresh_commission_history(window);
    SetWindowTextW(window, L"Turn Actions - Commission Recorded");
}

void reverse_turn_action_dialog(HWND window) {
    HWND list = GetDlgItem(window, kActionHistory);
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(window, kActionHistory), LB_GETCURSEL, 0, 0));
    if (selected < 0)
        throw std::invalid_argument("Select a recorded Turn Action to reverse.");
    if (MessageBoxW(window,
            L"Reverse the selected Turn Action? The original record will remain and an inverse audit record will be appended.",
            L"Confirm Turn Action Reversal", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;
    const auto index = static_cast<std::size_t>(SendMessageW(list, LB_GETITEMDATA, selected, 0));
    pkkm::reverse_turn_action(kingdom, index);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    refresh_turn_action_history(window);
    SetWindowTextW(window, L"Turn Actions - Reversed");
}

void apply_turn_action_dialog(HWND window) {
    const int selected = static_cast<int>(SendMessageW(GetDlgItem(window, kActionChoice), CB_GETCURSEL, 0, 0));
    if (selected < 0 || selected > 2) throw std::invalid_argument("Select a Turn action.");
    const int count = parse_integer(manager_text(window, kActionCount));
    const auto action = static_cast<pkkm::TurnAction>(selected);
    const std::string step_id = pkkm::turn_action_checklist_step(action);
    if (pkkm::turn_checklist_status(kingdom, kingdom.turn).next_step_id != step_id) {
        MessageBoxW(window, L"This action is not the current Turn Checklist step.",
            L"Turn Actions", MB_OK | MB_ICONINFORMATION);
        return;
    }
    pkkm::apply_turn_action(kingdom, action, count);
    if (!complete_turn_action_checklist_step(step_id)) return;
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    refresh_turn_action_history(window);
    SetWindowTextW(window, L"Turn Actions - Applied");
}

void apply_economy_check_dialog(HWND window) {
    const int d20_roll = parse_integer(manager_text(window, kEconomyRoll));
    const int check_specific_modifiers = parse_integer(manager_text(window, kEconomyModifier));
    pkkm::apply_economy_check(kingdom, d20_roll, check_specific_modifiers, &building_catalog);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.economy_checks.back();
    const std::wstring status = L"Economy Check recorded on Turn " + std::to_wstring(record.turn)
        + L" | Score " + std::to_wstring(record.economy_score)
        + L" | Modifier " + std::to_wstring(record.check_modifier)
        + L" | Total " + std::to_wstring(record.roll_total)
        + L" / DC " + std::to_wstring(record.command_dc)
        + (record.success ? L" | Success | BP +" : L" | Failure | BP +")
        + std::to_wstring(record.treasury_delta);
    SetWindowTextW(GetDlgItem(window, kEconomyStatus), status.c_str());
    refresh_economy_history(window);
    if (checklist_window && IsWindow(checklist_window)) {
        const auto step = std::find(checklist_step_ids.begin(), checklist_step_ids.end(), "income.economy_check");
        if (step != checklist_step_ids.end()) {
            const auto index = static_cast<std::size_t>(step - checklist_step_ids.begin());
            if (index < checklist_controls.size())
                SendMessageW(checklist_controls[index], BM_SETCHECK, BST_CHECKED, 0);
        }
        refresh_turn_checklist_guidance(checklist_window);
        refresh_turn_checklist_phase_summary(checklist_window);
    }
    refresh_turn_action_workflow_status(window);
    SetWindowTextW(window, L"Turn Actions - Economy Check Applied");
}

void roll_economy_d20(HWND window) {
    static std::random_device device;
    static std::mt19937 generator(device());
    std::uniform_int_distribution<int> distribution(1, 20);
    const int roll = distribution(generator);
    SetWindowTextW(GetDlgItem(window, kEconomyRoll), std::to_wstring(roll).c_str());
    SetWindowTextW(window, L"Turn Actions - d20 Rolled");
}

void apply_tax_action_dialog(HWND window) {
    const bool success = SendMessageW(GetDlgItem(window, kTaxSuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const int result_input = parse_integer(manager_text(window, kTaxResult));
    const int other_bp_gained = parse_integer(manager_text(window, kTaxOther));
    pkkm::apply_tax_action(kingdom, success, result_input, other_bp_gained);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const int delta = pkkm::resolve_tax_bp_delta(
        kingdom.rule_profile, success, result_input, other_bp_gained);
    const std::wstring status = L"Tax action applied on Turn " + std::to_wstring(kingdom.turn)
        + L" | BP delta " + std::to_wstring(delta)
        + (success ? L" | Economy branch: success" : L" | Economy branch: failure");
    SetWindowTextW(GetDlgItem(window, kTaxStatus), status.c_str());
    refresh_tax_history(window);
    SetWindowTextW(window, L"Turn Actions - Tax Applied");
}

void apply_gold_withdrawal_dialog(HWND window) {
    const int bp_withdrawn = parse_integer(manager_text(window, kWithdrawalBp));
    const bool loyalty_success = SendMessageW(
        GetDlgItem(window, kWithdrawalLoyaltySuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    pkkm::apply_gold_withdrawal(kingdom, bp_withdrawn, loyalty_success);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.gold_withdrawals.back();
    const std::wstring status = L"Withdrawal applied on Turn " + std::to_wstring(record.turn)
        + L" | Gold received " + std::to_wstring(record.gold_received)
        + L" | Treasury " + std::to_wstring(record.treasury_delta)
        + L" | Unrest " + std::to_wstring(record.unrest_delta)
        + L" | Loyalty " + (record.loyalty_check_success ? L"success" : L"failure");
    SetWindowTextW(GetDlgItem(window, kWithdrawalStatus), status.c_str());
    refresh_gold_withdrawal_history(window);
    SetWindowTextW(window, L"Turn Actions - Withdrawal Applied");
}

void apply_gold_deposit_dialog(HWND window) {
    const int gold_deposited = parse_integer(manager_text(window, kDepositGold));
    pkkm::apply_gold_deposit(kingdom, gold_deposited);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.gold_deposits.back();
    const std::wstring status = L"Deposit applied on Turn " + std::to_wstring(record.turn)
        + L" | Gold deposited " + std::to_wstring(record.gold_deposited)
        + L" | BP received " + std::to_wstring(record.bp_received)
        + L" | Treasury " + std::to_wstring(record.treasury_delta);
    SetWindowTextW(GetDlgItem(window, kDepositStatus), status.c_str());
    refresh_gold_deposit_history(window);
    SetWindowTextW(window, L"Turn Actions - Deposit Applied");
}

void apply_item_deposit_dialog(HWND window) {
    const int item_value = parse_integer(manager_text(window, kDepositItemValue));
    pkkm::apply_item_deposit(kingdom, item_value);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.item_deposits.back();
    const std::wstring status = L"Item deposit applied on Turn " + std::to_wstring(record.turn)
        + L" | Base value " + std::to_wstring(record.item_value)
        + L" | BP received " + std::to_wstring(record.bp_received);
    SetWindowTextW(GetDlgItem(window, kDepositItemStatus), status.c_str());
    SetWindowTextW(window, L"Turn Actions - Item Deposit Applied");
}

void apply_loyalty_dialog(HWND window) {
    const bool success = SendMessageW(GetDlgItem(window, kLoyaltySuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    pkkm::apply_loyalty_check(kingdom, success);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.loyalty_checks.back();
    const std::wstring status = L"Loyalty Check recorded on Turn " + std::to_wstring(record.turn)
        + L" | Result: " + (record.success ? L"success" : L"failure")
        + L" | Unrest " + std::to_wstring(record.unrest_delta)
        + L" | Permanent Loyalty " + std::to_wstring(record.loyalty_delta);
    SetWindowTextW(GetDlgItem(window, kLoyaltyStatus), status.c_str());
    refresh_loyalty_history(window);
    SetWindowTextW(window, L"Turn Actions - Loyalty Check Applied");
}

void apply_stability_dialog(HWND window) {
    const bool success = SendMessageW(GetDlgItem(window, kStabilitySuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const int failure_by = parse_integer(manager_text(window, kStabilityFailureBy));
    const int rolled_unrest = parse_integer(manager_text(window, kStabilityRoll));
    const auto preview = pkkm::preview_stability_check(
        kingdom.rule_profile, success, kingdom.unrest, failure_by, rolled_unrest);
    pkkm::apply_stability_check(kingdom, success, failure_by, rolled_unrest);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.stability_checks.back();
    const std::wstring status = L"Stability Check applied on Turn " + std::to_wstring(record.turn)
        + L" | BP " + std::to_wstring(record.treasury_delta)
        + L" | Unrest " + std::to_wstring(record.unrest_delta)
        + L" | Branch " + (preview.success ? L"success" : L"explicit failure");
    SetWindowTextW(GetDlgItem(window, kStabilityStatus), status.c_str());
    refresh_stability_history(window);
    SetWindowTextW(window, L"Turn Actions - Stability Applied");
}

void apply_consumption_dialog(HWND window) {
    const int consumption_bp = parse_integer(manager_text(window, kConsumptionBp));
    pkkm::apply_consumption_action(kingdom, consumption_bp);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.consumption_actions.back();
    const std::wstring status = L"Consumption applied on Turn " + std::to_wstring(record.turn)
        + L" | " + (record.paid ? L"Paid" : L"Insufficient BP; +2 unrest")
        + L" | Treasury " + std::to_wstring(record.treasury_delta)
        + L" | Unrest " + std::to_wstring(record.unrest_delta);
    SetWindowTextW(GetDlgItem(window, kConsumptionStatus), status.c_str());
    refresh_consumption_history(window);
    SetWindowTextW(window, L"Turn Actions - Consumption Applied");
}

void preview_upkeep_dialog(HWND window) {
    const bool stability_success = SendMessageW(
        GetDlgItem(window, kStabilitySuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const int failure_by = parse_integer(manager_text(window, kStabilityFailureBy));
    const int rolled_unrest = parse_integer(manager_text(window, kStabilityRoll));
    const int consumption_bp = parse_integer(manager_text(window, kConsumptionBp));
    const bool royal_assassin_employed = SendMessageW(
        GetDlgItem(window, kRoyalAssassinEmployed), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const auto preview = pkkm::preview_upkeep(kingdom, stability_success, consumption_bp,
        royal_assassin_employed, failure_by, rolled_unrest);
    std::wstring status;
    if (preview.skipped_for_no_hexes) {
        status = L"Upkeep skipped: kingdom controls no hexes";
    } else {
        status = L"Upkeep preview | Treasury " + std::to_wstring(preview.projected_treasury)
            + L" | Unrest " + std::to_wstring(preview.projected_unrest)
            + L" | Consumption " + (preview.consumption_paid ? L"paid" : L"insufficient")
            + L" | Negative Treasury threat: "
            + (preview.negative_treasury_threat ? L"yes; +2 Unrest at phase end" : L"no")
            + L" | Threshold threat before Royal Assassin: hex "
            + (preview.threshold_threat_before_royal_assassin ? L"yes" : L"no")
            + L", anarchy "
            + (preview.anarchy_threat_before_royal_assassin ? L"yes" : L"no")
            + L" | Royal Assassin "
            + (preview.royal_assassin_unrest_delta ? L"-1 Unrest at phase end" : L"inactive")
            + L" | Lose hex: " + (preview.loses_hex ? L"yes" : L"no")
            + L" | Anarchy: " + (preview.anarchy ? L"yes" : L"no");
    }
    SetWindowTextW(GetDlgItem(window, kUpkeepStatus), status.c_str());
    const std::wstring title = L"Turn Actions - Upkeep Preview | " + status;
    SetWindowTextW(window, title.c_str());
}

void apply_turn_resolution_dialog(HWND window) {
    if (checklist_window && IsWindow(checklist_window) && !turn_checklist_draft_matches_applied()) {
        MessageBoxW(window, L"Apply or cancel the Turn Checklist draft before resolving the monthly turn.",
            L"Checklist draft pending", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!guard_auto_city_stock_before_advance(window, kingdom)) return;
    pkkm::TurnResolutionRequest request;
    request.stability_success = SendMessageW(
        GetDlgItem(window, kStabilitySuccess), BM_GETCHECK, 0, 0) == BST_CHECKED;
    request.failure_by = parse_integer(manager_text(window, kStabilityFailureBy));
    request.rolled_unrest = parse_integer(manager_text(window, kStabilityRoll));
    request.consumption_bp = parse_integer(manager_text(window, kConsumptionBp));
    request.royal_assassin_employed = SendMessageW(
        GetDlgItem(window, kRoyalAssassinEmployed), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const auto preview = pkkm::preview_turn_resolution(kingdom, request);
    pkkm::apply_turn_resolution(kingdom, request);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    refresh_stability_history(window);
    refresh_consumption_history(window);
    refresh_turn_action_history(window);
    const std::wstring status = preview.upkeep.skipped_for_no_hexes
        ? L"Monthly turn applied | Upkeep skipped because no hexes are controlled | Turn "
            + std::to_wstring(kingdom.turn)
        : L"Monthly turn applied | Treasury " + std::to_wstring(preview.upkeep.projected_treasury)
            + L" | Unrest " + std::to_wstring(preview.upkeep.projected_unrest)
            + L" | Turn " + std::to_wstring(kingdom.turn);
    SetWindowTextW(GetDlgItem(window, kUpkeepStatus), status.c_str());
    SetWindowTextW(window, (L"Turn Actions - Monthly Turn Applied | Turn "
        + std::to_wstring(kingdom.turn)).c_str());
}

void preview_food_resource_dialog(HWND window) {
    const int starting_consumption = parse_integer(manager_text(window, kFoodStartingConsumption));
    const int farm_count = parse_integer(manager_text(window, kFoodFarmCount));
    const int extra_reduction = parse_integer(manager_text(window, kFoodExtraReduction));
    const auto preview = pkkm::preview_food_resource(
        starting_consumption, farm_count, extra_reduction);
    const std::wstring status = L"Food preview | Effective Consumption "
        + std::to_wstring(preview.effective_consumption)
        + L" | Surplus BP " + std::to_wstring(preview.surplus_bp);
    SetWindowTextW(GetDlgItem(window, kFoodStatus), status.c_str());
    SetWindowTextW(window, L"Turn Actions - Food Resource Preview");
}

void preview_quarry_income_dialog(HWND window) {
    const int quarry_count = parse_integer(manager_text(window, kQuarryCount));
    const int income = pkkm::preview_quarry_income(quarry_count);
    const std::wstring status = L"Quarry preview | Income +"
        + std::to_wstring(income) + L" BP";
    SetWindowTextW(GetDlgItem(window, kQuarryStatus), status.c_str());
    SetWindowTextW(window, L"Turn Actions - Quarry Income Preview");
}

void preview_optional_mine_dialog(HWND window) {
    const int starting_bp = parse_integer(manager_text(window, kMineStartingValue));
    const int months_elapsed = parse_integer(manager_text(window, kMineMonthsElapsed));
    const auto preview = pkkm::preview_optional_mine_rule(starting_bp, months_elapsed);
    std::wstring status = L"Mine preview | Remaining " + std::to_wstring(preview.remaining_bp)
        + L" BP | Player share " + std::to_wstring(preview.player_share_bp)
        + L" BP | Remainder " + std::to_wstring(preview.unresolved_remainder_bp)
        + L" BP manual | Exhausted " + (preview.exhausted ? L"yes" : L"no")
        + L" | Zero behavior manual";
    SetWindowTextW(GetDlgItem(window, kMineStatus), status.c_str());
    SetWindowTextW(window, (L"Turn Actions - Optional Mine Preview | " + status).c_str());
}

void apply_unrest_dialog(HWND window) {
    const int negative_stat_count = parse_integer(manager_text(window, kUnrestNegativeStats));
    const auto preview = pkkm::preview_unrest_modification(kingdom, negative_stat_count);
    pkkm::apply_unrest_modification(kingdom, negative_stat_count);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    const auto& record = kingdom.unrest_modifications.back();
    const std::wstring status = L"Unrest modification applied on Turn " + std::to_wstring(record.turn)
        + L" | Unrest +" + std::to_wstring(record.unrest_delta)
        + L" | Projected unrest " + std::to_wstring(preview.projected_unrest)
        + L" | Lose hex: " + (preview.loses_hex ? L"yes" : L"no")
        + L" | Anarchy: " + (preview.anarchy ? L"yes" : L"no")
        + L" | Consequences remain manual";
    SetWindowTextW(GetDlgItem(window, kUnrestStatus), status.c_str());
    refresh_unrest_history(window);
    SetWindowTextW(window, L"Turn Actions - Unrest Modified");
}


void create_turn_action_phase_frames(HWND window) {
    struct PhaseFrame {
        const wchar_t* title;
        int top;
        int height;
    };
    constexpr PhaseFrame frames[] = {
        {L"Phase 1 - Upkeep", 220, 1600},
        {L"Phase 2 - Improvement", 1850, 240},
        {L"Phase 3 - Income", 2095, 650},
        {L"Phase 4 - Event", 2745, 720},
        {L"Audit history and reversals", 3480, 400},
    };
    for (const auto& frame : frames) {
        HWND group = CreateWindowExW(0, L"BUTTON", frame.title,
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            10, frame.top, 600, frame.height, window, nullptr, app_instance, nullptr);
        SetWindowPos(group, HWND_BOTTOM, 10, frame.top, 600, frame.height,
            SWP_NOACTIVATE);
    }
}


void capture_turn_actions_layout(HWND window) {
    turn_actions_layout_rects.clear();
    for (HWND child = GetWindow(window, GW_CHILD); child != nullptr;
         child = GetWindow(child, GW_HWNDNEXT)) {
        RECT screen_rect{};
        GetWindowRect(child, &screen_rect);
        POINT points[2] = {{screen_rect.left, screen_rect.top},
                           {screen_rect.right, screen_rect.bottom}};
        MapWindowPoints(nullptr, window, points, 2);
        turn_actions_layout_rects.push_back({child,
            RECT{points[0].x, points[0].y, points[1].x, points[1].y}});
    }
}

void layout_turn_actions_controls(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const int client_width = client.right - client.left;
    const int client_height = client.bottom - client.top;
    struct RulerGeometry {
        int width;
        int inner_padding;
        int row_height;
        int label_height;
        int row_gap;
        int history_title_gap;
        int history_list_height;
        int section_gap;
    };
    // Stability Check and Pay Consumption both use this standard content
    // envelope. Future subsections must derive their width and vertical bands
    // from this ruler instead of preserving legacy coordinate gaps.
    constexpr RulerGeometry ruler{575, 10, 30, 22, 8, 8, 75, 24};

    const double top_scale = std::min(1.0,
        static_cast<double>(std::max(620, client_width)) / 620.0);
    constexpr int section_count = 5;
    const int section_gap = ruler.section_gap;
    constexpr int content_top = 220;
    const auto text_of = [](HWND child) {
        wchar_t buffer[256]{};
        GetWindowTextW(child, buffer, static_cast<int>(std::size(buffer)));
        return std::wstring(buffer);
    };
    const auto is_id = [](int id, std::initializer_list<int> ids) {
        return std::find(ids.begin(), ids.end(), id) != ids.end();
    };
    const auto section_for = [&](const auto& item) {
        const HWND child = item.first;
        const RECT& base = item.second;
        const int id = GetDlgCtrlID(child);
        const std::wstring text = text_of(child);
        const bool frame = text == L"Phase 1 - Upkeep" || text == L"Phase 2 - Improvement"
            || text == L"Phase 3 - Income" || text == L"Phase 4 - Event"
            || text == L"Audit history and reversals";
        if (frame) {
            if (text == L"Phase 1 - Upkeep") return 0;
            if (text == L"Phase 2 - Improvement") return 1;
            if (text == L"Phase 3 - Income") return 2;
            if (text == L"Phase 4 - Event") return 3;
            return 4;
        }
        if (is_id(id, {kActionChoice, kActionCount, kActionApply, kActionReverse,
                       kActionCancel, kActionClose, kChecklistOpenConstruction,
                       kChecklistOpenCity, kChecklistOpenArmy, kChecklistOpenInputs,
                       kChecklistOpenEventResolution, kActionOpenGreenbelt,
                       kCityStockOverviewButton})
            || text == L"Phase 2 Improvement action" || text == L"Count") return 1;
        if (is_id(id, {kActionHistory, kActionFilter, kActionFilterOriginal,
                       kActionFilterReversal, kActionDetails})
            || text == L"Recorded actions" || text == L"Filter"
            || text == L"All records" || text == L"Original actions"
            || text == L"Reversal records" || text == L"Selected action details"
            || text == L"Select a recorded action to inspect its audit details.") return 4;
        if (is_id(id, {kEventRoll, kEventAutoRoll, kEventResolved, kEventLeader,
                       kEventCity, kEventBlock, kEventHex, kEventPreview, kEventApply,
                       kEventStatus, kEventHistory, kEventConsequenceNotes,
                       kEventTreasuryDelta, kEventUnrestDelta, kEventSizeDelta,
                       kEventHexLoss, kEventAnarchy, kEventApplyConsequence, kEventDetails})
            || (base.top >= 2590 && base.top < 3080)) return 3;
        if (is_id(id, {kEconomyRoll, kEconomyModifier, kEconomyAutoRoll, kEconomyApply, kEconomyStatus,
                       kEconomyHistory, kTaxSuccess, kTaxResult, kTaxOther, kTaxApply, kTaxStatus,
                       kTaxHistory, kWithdrawalBp, kWithdrawalApply, kWithdrawalStatus,
                       kWithdrawalHistory, kWithdrawalLoyaltySuccess, kDepositGold,
                       kDepositApply, kDepositStatus, kDepositHistory,
                       kDepositItemValue, kDepositItemApply, kDepositItemStatus,
                       kSaleItemName, kSaleCityId, kSaleDistrict, kSaleItemValue,
                       kSaleCategory, kSaleEconomyResult, kSaleApply, kSaleStatus,
                       kSaleHistory})
            || (base.top >= 465 && base.top < 1085 && !(base.top >= 970 && base.left >= 350))
            || base.top >= 3080) return 2;
        if (is_id(id, {kLoyaltySuccess, kLoyaltyApply, kLoyaltyStatus, kLoyaltyHistory,
                       kStabilitySuccess, kStabilityFailureBy, kStabilityRoll,
                       kStabilityApply, kStabilityStatus, kStabilityHistory,
                       kOptionalMineRule, kRoyalAssassinEmployed, kUpkeepPreview,
                       kUpkeepStatus, kFoodStartingConsumption, kFoodFarmCount,
                       kFoodExtraReduction, kFoodPreview, kFoodStatus, kQuarryCount,
                       kQuarryPreview, kQuarryStatus, kMineStartingValue,
                       kMineMonthsElapsed, kMinePreview, kMineStatus, kConsumptionBp,
                       kConsumptionApply, kConsumptionStatus, kConsumptionHistory,
                       kUnrestNegativeStats, kUnrestApply, kUnrestStatus, kUnrestHistory,
                       kCommissionItem, kCommissionRecipient, kCommissionCost,
                       kCommissionCrafters, kCommissionApply, kCommissionStatus,
                       kCommissionHistory, kMagicItemCategory, kMagicItemSold,
                       kMagicItemCommissioned, kMagicItemApply, kMagicItemStatus,
                       kMagicItemHistory, kTurnResolutionApply})
            || (base.top >= 970 && base.left >= 350)
            || (base.top >= 1085 && base.top < 2590)) return 0;
        return -1;
    };
    const auto canonical_rect = [&section_for, &text_of, &ruler](const auto& item) {
        RECT rect = item.second;
        const int section = section_for(item);
        if (section == 1) {
            // Keep the action controls together with the auxiliary-window
            // buttons. Their legacy creation coordinates left an unnecessary
            // blank band between Apply/Reverse/Cancel/Close and Open...
            const int top = rect.top;
            if (top >= 390 && top < 460) {
                const int target_top = 200 + (top - 390);
                rect.bottom = target_top + (rect.bottom - top);
                rect.top = target_top;
            }
        } else if (section == 0) {
            // Preserve the checklist order inside Phase 1. The legacy control
            // creation order placed Loyalty first and Modify Unrest before
            // Magic Items; layout now derives the visual order explicitly.
            const int top = rect.top;
            int target_top = top;
            const int id = GetDlgCtrlID(item.first);
            if (top >= 970 && top < 1085 && rect.left >= 350) {
                // Loyalty was created as a narrow right-hand block. Keep the
                // checklist order, but give the section its normal left edge.
                rect.left -= 360;
                rect.right -= 360;
                target_top = 1450 + (top - 970);
                if (text_of(item.first) == L"Phase 1 Upkeep - Optional Loyalty Check") {
                    target_top = 1450;
                    rect.right = rect.left + 420;
                } else if (id == kLoyaltySuccess) {
                    target_top = 1500;
                    rect.right = rect.left + 240;
                } else if (id == kLoyaltyApply) {
                    target_top = 1550;
                    rect.right = rect.left + 200;
                } else if (id == kLoyaltyStatus) {
                    target_top = 1600;
                    rect.right = rect.left + 420;
                }
            } else if (id == kLoyaltyHistory || text_of(item.first) == L"Loyalty Check history") {
                rect.left -= 360;
                rect.right = rect.left + ruler.width;
                target_top = id == kLoyaltyHistory ? 1660 : 1630;
            } else if (top >= 1310 && top < 1325) {
                target_top = 445 + (top - 1310);
            } else if (top >= 1085 && top < 1310) {
                target_top = 220 + (top - 1085);
            } else if (top >= 1325 && top < 1530) {
                target_top = 480 + (top - 1325);
            } else if (top >= 1530 && top < 1740) {
                target_top = 700 + (top - 1530);
            } else if (top >= 1740 && top < 1990) {
                target_top = 930 + (top - 1740);
            } else if (top >= 1990 && top < 2215) {
                target_top = 1205 + (top - 1990);
            } else if (top >= 2215 && top < 2590) {
                target_top = 1740 + (top - 2215);
            }
            rect.bottom = target_top + (rect.bottom - top);
            rect.top = target_top;
            if (text_of(item.first) == L"Starting Consumption") {
                // Keep the complete label visible and reserve a distinct row
                // band for each food-preview input.
                rect.left = 20;
                rect.right = 180;
            } else if (id == kFoodStartingConsumption) {
                rect.left = 190;
                rect.right = 260;
            } else if (text_of(item.first) == L"Farms") {
                rect.left = 265;
                rect.right = 310;
            } else if (id == kFoodFarmCount) {
                rect.left = 315;
                rect.right = 375;
            } else if (text_of(item.first) == L"Extra reduction") {
                rect.left = 385;
                rect.right = 480;
            } else if (id == kFoodExtraReduction) {
                rect.left = 490;
                rect.right = 550;
            }
            if (id == kLoyaltySuccess || id == kLoyaltyApply || id == kLoyaltyStatus
                || id == kLoyaltyHistory) {
                rect.right = rect.left + ruler.width;
            }
        } else if (section == 2) {
            // Phase 3 follows the checklist sequence: withdrawal, gold
            // deposit, item deposit, Economy Check, Taxes, then the
            // valuable-item sale record. Each subsection gets a full row so
            // the inputs remain legible at every responsive width.
            const int top = rect.top;
            int target_top = top;
            const int id = GetDlgCtrlID(item.first);
            const std::wstring text = text_of(item.first);
            if (top >= 3080) {
                // Valuable-item sale follows Taxes with the same standard gap.
                target_top = 1450 + (top - 3080);
            } else if (top >= 870 && top < 1085 && rect.left >= 350) {
                // Item deposit follows the gold-deposit subsection.
                target_top = 720 + (top - 870);
                if (text == L"Item base value") target_top = 720;
                else if (id == kDepositItemValue) target_top = 718;
                else if (id == kDepositItemApply) target_top = 770;
                else if (id == kDepositItemStatus) target_top = 820;
            } else if (top >= 665 && top < 875) {
                // Gold withdrawal is the first Phase 3 subsection.
                target_top = 220 + (top - 665);
            } else if (top >= 875 && top < 1085) {
                // Gold deposit occupies the next standard subsection.
                target_top = 450 + (top - 875);
            } else if (top >= 465 && top < 665 && rect.left >= 300) {
                // Taxes follow Economy Check with one standard gap.
                target_top = 1120 + (top - 465);
                if (text == L"Phase 3 Income - Tax Economy Check") target_top = 1120;
                else if (id == kTaxSuccess) target_top = 1170;
                else if (text == L"Roll" || text == L"Other BP") target_top = 1210;
                else if (id == kTaxResult || id == kTaxOther) target_top = 1208;
                else if (id == kTaxApply) target_top = 1205;
                else if (id == kTaxStatus) target_top = 1260;
                else if (text == L"Tax collection history") target_top = 1300;
                else if (id == kTaxHistory) target_top = 1325;
            } else {
                // Economy Check follows Item Deposit with a standard gap.
                target_top = 850 + (top - 465);
                if (text == L"Phase 3 Income - Economy Check") target_top = 850;
                else if (id == kEconomyRoll || id == kEconomyAutoRoll) target_top = 900;
                else if (id == kEconomyModifier) target_top = 950;
                else if (id == kEconomyApply) target_top = 945;
                else if (id == kEconomyStatus) target_top = 1000;
                else if (text == L"Economy Check history") target_top = 1040;
                else if (id == kEconomyHistory) target_top = 1065;
            }
            rect.bottom = target_top + (rect.bottom - top);
            rect.top = target_top;
            if (top >= 870 && top < 1085 && rect.left >= 350) {
                // Item-deposit controls follow the gold-deposit controls.
                rect.left -= 360;
                rect.right -= 360;
            } else if (top >= 465 && top < 665 && rect.left >= 300) {
                // Tax controls occupy the full-width row below Economy Check.
                rect.left -= 290;
                rect.right -= 290;
                if (GetDlgCtrlID(item.first) == kTaxApply) {
                    rect.left += 15;
                    rect.right += 15;
                }
            }
            const bool standard_surface = id == kWithdrawalStatus || id == kWithdrawalHistory
                || id == kDepositStatus || id == kDepositHistory
                || id == kDepositItemStatus || id == kEconomyStatus || id == kEconomyHistory
                || id == kTaxStatus || id == kTaxHistory || id == kSaleStatus || id == kSaleHistory
                || text == L"Gold deposit history" || text == L"Economy Check history"
                || text == L"Tax collection history" || text.rfind(L"Phase 3 Income", 0) == 0
                || text == L"Sell valuable item (PDF rule; one check per city district per Income phase)";
            if (standard_surface) rect.right = rect.left + ruler.width;
        }
        return rect;
    };
    struct SectionBounds { int min_left = 0; int min_top = 0; int max_right = 1; int max_bottom = 1; bool present = false; };
    std::vector<SectionBounds> bounds(static_cast<size_t>(section_count));
    for (const auto& item : turn_actions_layout_rects) {
        const int section = section_for(item);
        if (section < 0) continue;
        const RECT base = canonical_rect(item);
        if (text_of(item.first) == L"Phase 1 - Upkeep" || text_of(item.first) == L"Phase 2 - Improvement"
            || text_of(item.first) == L"Phase 3 - Income" || text_of(item.first) == L"Phase 4 - Event"
            || text_of(item.first) == L"Audit history and reversals") continue;
        auto& group = bounds[static_cast<size_t>(section)];
        if (!group.present) {
            group = {base.left, base.top, base.right, base.bottom, true};
        } else {
            group.min_left = std::min(group.min_left, static_cast<int>(base.left));
            group.min_top = std::min(group.min_top, static_cast<int>(base.top));
            group.max_right = std::max(group.max_right, static_cast<int>(base.right));
            group.max_bottom = std::max(group.max_bottom, static_cast<int>(base.bottom));
        }
    }
    // Derive breakpoints from the minimum usable column width rather than
    // unrelated fixed window sizes. This guarantees a real 1 -> 2 -> 3
    // progression while preserving the ruler content envelope.
    constexpr int minimum_column_width = 700;
    const int two_column_threshold = minimum_column_width * 2 + 24 + 20;
    const int three_column_threshold = minimum_column_width * 3 + 18 * 2 + 20;
    const int column_count = client_width >= three_column_threshold ? 3
        : client_width >= two_column_threshold ? 2 : 1;
    const bool use_three_columns = column_count == 3;
    const bool use_columns = column_count >= 2;
    const int column_gap = use_three_columns ? 18 : 24;
    const int column_width = use_columns ? std::max(1,
        (client_width - column_gap * (column_count - 1)) / column_count)
        : std::max(1, client_width - 20);
    std::vector<double> scale_x(static_cast<size_t>(section_count), 0.0);
    std::vector<double> scale_y(static_cast<size_t>(section_count), 1.0);
    std::vector<int> target_x(static_cast<size_t>(section_count), 0);
    std::vector<int> target_y(static_cast<size_t>(section_count), 0);
    std::vector<int> target_height(static_cast<size_t>(section_count), 0);
    for (int section = 0; section < section_count; ++section) {
        const auto& group = bounds[static_cast<size_t>(section)];
        if (!group.present) continue;
        const int base_width = std::max(1, group.max_right - group.min_left);
        const int base_height = std::max(1, group.max_bottom - group.min_top);
        scale_x[static_cast<size_t>(section)] = std::clamp(
            static_cast<double>(std::max(1, column_width - 16)) / base_width,
            0.78, 1.25);
        const double window_height_scale = std::clamp(
            static_cast<double>(std::max(1, client_height - content_top - 24)) / 700.0,
            0.92, 1.15);
        // Do not compress vertical bands merely because a narrow column needs
        // horizontal scaling. Narrow windows scroll; their labels and history
        // panels remain readable instead of becoming visibly squashed.
        scale_y[static_cast<size_t>(section)] = std::max(1.0, window_height_scale);
        target_height[static_cast<size_t>(section)] = static_cast<int>(std::lround(
            base_height * scale_y[static_cast<size_t>(section)])) + 28;
    }
    if (bounds[1].present) {
        // Phase 2 contains a compact command bar plus auxiliary-window
        // buttons. Reserve room for their responsive rows rather than
        // shrinking captions until they become unreadable.
        target_height[1] = std::max(target_height[1], use_three_columns ? 300 : 340);
    }
    if (bounds[0].present) {
        target_height[0] = std::max(target_height[0], use_three_columns ? 1720 : 1780);
    }
    if (bounds[2].present) {
        target_height[2] = std::max(target_height[2], use_three_columns ? 1650 : 1750);
    }
    if (bounds[3].present) {
        target_height[3] = std::max(target_height[3], use_three_columns ? 650 : 700);
    }
    if (bounds[4].present) {
        target_height[4] = std::max(target_height[4], use_three_columns ? 500 : 540);
    }
    if (!use_columns) {
        int y = content_top;
        for (int section = 0; section < section_count; ++section) {
            if (!bounds[static_cast<size_t>(section)].present) continue;
            target_x[static_cast<size_t>(section)] = 10;
            target_y[static_cast<size_t>(section)] = y;
            y += target_height[static_cast<size_t>(section)] + section_gap;
        }
        turn_actions_content_height = y + 24;
    } else if (use_three_columns) {
        // The wide layout gets three balanced lanes: the long upkeep and
        // income phases no longer leave a short, mostly empty opposite side.
        // Preserve phase order across the wide layout: Phase 1, Phase 2,
        // Phase 3 from left to right. Phase 4 and audit follow Phase 3 in
        // the right-hand lane; audit remains visually outside the phases.
        target_x[0] = 10;
        target_x[1] = 10 + column_width + column_gap;
        target_x[2] = 10 + 2 * (column_width + column_gap);
        target_x[3] = target_x[2];
        target_x[4] = target_x[2];
        target_y[0] = target_y[1] = target_y[2] = content_top;
        target_y[3] = target_y[2] + target_height[2] + section_gap;
        target_y[4] = target_y[3] + target_height[3] + section_gap;
        target_height[4] = std::max(target_height[4], 300);
        turn_actions_content_height = std::max(
            target_y[0] + target_height[0],
            std::max(target_y[2] + target_height[2], target_y[4] + target_height[4])) + 24;
    } else {
        target_x[0] = 10; target_x[1] = column_width + column_gap;
        target_x[2] = 10; target_x[3] = column_width + column_gap;
        target_y[0] = target_y[1] = content_top;
        target_y[2] = target_y[0] + target_height[0] + section_gap;
        target_y[3] = target_y[1] + target_height[1] + section_gap;
        target_y[4] = std::max(target_y[2] + target_height[2], target_y[3] + target_height[3]) + section_gap;
        target_x[4] = 10;
        target_height[4] = std::max(target_height[4], 300);
        turn_actions_content_height = target_y[4] + target_height[4] + 24;
    }
    const auto is_frame_text = [](const std::wstring& text) {
        return text == L"Phase 1 - Upkeep" || text == L"Phase 2 - Improvement"
            || text == L"Phase 3 - Income" || text == L"Phase 4 - Event"
            || text == L"Audit history and reversals";
    };
    for (const auto& item : turn_actions_layout_rects) {
        const RECT base = canonical_rect(item);
        const int section = section_for(item);
        const std::wstring text = text_of(item.first);
        if (section < 0) {
            const int x = static_cast<int>(std::lround(base.left * top_scale));
            const int y = base.top - turn_actions_scroll_y;
            const int width = static_cast<int>(std::lround((base.right - base.left) * top_scale));
            SetWindowPos(item.first, nullptr, x, y, std::max(1, width),
                std::max(1, static_cast<int>(base.bottom - base.top)),
                SWP_NOZORDER | SWP_NOACTIVATE);
            continue;
        }
        if (section == 1) {
            const int lane_left = target_x[1] + 8;
            const int lane_top = target_y[1];
            const bool wide_lane = column_width >= 650;
            int x = lane_left;
            int y = lane_top + 95;
            int width = 100;
            int height = 30;
            const int id = GetDlgCtrlID(item.first);
            if (text == L"Phase 2 Improvement action") {
                x = lane_left; y = lane_top + 20; width = 100; height = 22;
            } else if (text == L"Count") {
                x = lane_left; y = lane_top + 55; width = 90; height = 22;
            } else if (id == kActionChoice) {
                x = lane_left + 105; y = lane_top + 18;
                width = std::min(270, std::max(180, column_width - 120)); height = 28;
            } else if (id == kActionCount) {
                x = lane_left + 100; y = lane_top + 53; width = 100; height = 24;
            } else if (id == kActionApply) {
                x = lane_left; width = 115;
            } else if (id == kActionReverse) {
                x = lane_left + 123; width = 140;
            } else if (id == kActionCancel) {
                x = lane_left + 271; width = 80;
            } else if (id == kActionClose) {
                x = lane_left + 359; width = 60;
            } else if (id == kChecklistOpenConstruction) {
                x = lane_left; y = lane_top + 135; width = 155;
            } else if (id == kChecklistOpenCity) {
                x = wide_lane ? lane_left + 163 : lane_left + 163;
                y = lane_top + 135; width = 105;
            } else if (id == kChecklistOpenArmy) {
                x = wide_lane ? lane_left + 276 : lane_left;
                y = wide_lane ? lane_top + 135 : lane_top + 170; width = 105;
            } else if (id == kChecklistOpenInputs) {
                x = wide_lane ? lane_left + 389 : lane_left + 113;
                y = wide_lane ? lane_top + 135 : lane_top + 170; width = 130;
            } else if (id == kChecklistOpenEventResolution) {
                x = wide_lane ? lane_left + 527 : lane_left + 251;
                y = wide_lane ? lane_top + 135 : lane_top + 170; width = 130;
            } else if (id == kActionOpenGreenbelt) {
                x = lane_left;
                y = lane_top + (wide_lane ? 170 : 205);
                width = 160;
            } else {
                // The choice, count, and other Phase 2 controls retain their
                // proportional placement within the section.
                goto default_turn_actions_layout;
            }
            SetWindowPos(item.first, nullptr, x, y - turn_actions_scroll_y, width, height,
                SWP_NOZORDER | SWP_NOACTIVATE);
            continue;
        }
default_turn_actions_layout:
        const auto& group = bounds[static_cast<size_t>(section)];
        const double group_scale_x = scale_x[static_cast<size_t>(section)];
        const double group_scale_y = scale_y[static_cast<size_t>(section)];
        if (is_frame_text(text)) {
            SetWindowPos(item.first, HWND_BOTTOM, target_x[static_cast<size_t>(section)],
                target_y[static_cast<size_t>(section)] - turn_actions_scroll_y,
                column_width, target_height[static_cast<size_t>(section)],
                SWP_NOACTIVATE);
            continue;
        }
        const int x = target_x[static_cast<size_t>(section)] + 8
            + static_cast<int>(std::lround((base.left - group.min_left) * group_scale_x));
        const int inner_top_padding = section == 2 ? 32 : 18;
        const int y = target_y[static_cast<size_t>(section)] + inner_top_padding
            + static_cast<int>(std::lround((base.top - group.min_top) * group_scale_y))
            - turn_actions_scroll_y;
        const int width = static_cast<int>(std::lround((base.right - base.left) * group_scale_x));
        int height = static_cast<int>(std::lround((base.bottom - base.top) * group_scale_y));
        const int id = GetDlgCtrlID(item.first);
        if (id == kMagicItemCategory || id == kSaleCategory)
            height = std::max(height, kTurnActionsCategoryDropdownHeight);
        SetWindowPos(item.first, nullptr, x, y, std::max(1, width), std::max(1, height),
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    turn_actions_layout_scale_y = 1.0;
}

void update_turn_actions_scrollbar(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = static_cast<int>(std::lround(
        turn_actions_content_height * turn_actions_layout_scale_y)) - 1;
    info.nPage = static_cast<UINT>(std::max(0L, client.bottom - client.top));
    ShowScrollBar(window, SB_VERT, info.nMax + 1 > static_cast<int>(info.nPage));
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int previous_position = turn_actions_scroll_y;
    turn_actions_scroll_y = std::clamp(turn_actions_scroll_y, 0, max_position);
    if (turn_actions_scroll_y != previous_position) {
        ScrollWindowEx(window, 0, previous_position - turn_actions_scroll_y, nullptr, nullptr,
            nullptr, nullptr, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
    }
    info.nPos = turn_actions_scroll_y;
    SetScrollInfo(window, SB_VERT, &info, TRUE);
}

void scroll_turn_actions_to(HWND window, int requested_position) {
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    GetScrollInfo(window, SB_VERT, &info);
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int position = std::clamp(requested_position, 0, max_position);
    const int delta = position - turn_actions_scroll_y;
    if (delta == 0) return;
    turn_actions_scroll_y = position;
    SetScrollPos(window, SB_VERT, turn_actions_scroll_y, TRUE);
    ScrollWindowEx(window, 0, -delta, nullptr, nullptr, nullptr, nullptr,
        SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
    InvalidateRect(window, nullptr, FALSE);
}

using TurnActionTabDependency = std::pair<HWND, HWND>;

std::vector<HWND> order_tab_dependencies(
    const std::vector<HWND>& controls,
    const std::vector<TurnActionTabDependency>& dependencies) {
    std::unordered_map<HWND, std::size_t> positions;
    positions.reserve(controls.size());
    for (std::size_t index = 0; index < controls.size(); ++index) {
        if (!controls[index] || !positions.emplace(controls[index], index).second) return {};
    }
    std::vector<std::vector<std::size_t>> outgoing(controls.size());
    std::vector<std::size_t> incoming(controls.size(), 0);
    for (const auto& dependency : dependencies) {
        const auto before = positions.find(dependency.first);
        const auto after = positions.find(dependency.second);
        if (before == positions.end() || after == positions.end()) return {};
        auto& edges = outgoing[before->second];
        if (std::find(edges.begin(), edges.end(), after->second) != edges.end()) continue;
        edges.push_back(after->second);
        ++incoming[after->second];
    }
    std::vector<bool> emitted(controls.size(), false);
    std::vector<HWND> ordered;
    ordered.reserve(controls.size());
    while (ordered.size() < controls.size()) {
        std::size_t next = controls.size();
        for (std::size_t index = 0; index < controls.size(); ++index) {
            if (!emitted[index] && incoming[index] == 0) {
                next = index;
                break;
            }
        }
        if (next == controls.size()) return {};
        emitted[next] = true;
        ordered.push_back(controls[next]);
        for (const std::size_t dependent : outgoing[next]) --incoming[dependent];
    }
    return ordered;
}

bool rebuild_turn_actions_tab_order(HWND window) {
    std::vector<std::pair<HWND, RECT>> positioned;
    for (HWND child = GetWindow(window, GW_CHILD); child != nullptr;
         child = GetWindow(child, GW_HWNDNEXT)) {
        if ((GetWindowLongPtrW(child, GWL_STYLE) & WS_TABSTOP) == 0) continue;
        RECT screen{};
        GetWindowRect(child, &screen);
        POINT corners[2] = {{screen.left, screen.top}, {screen.right, screen.bottom}};
        MapWindowPoints(nullptr, window, corners, 2);
        positioned.push_back({child, RECT{corners[0].x, corners[0].y,
            corners[1].x, corners[1].y}});
    }
    std::stable_sort(positioned.begin(), positioned.end(), [](const auto& left, const auto& right) {
        if (left.second.top != right.second.top) return left.second.top < right.second.top;
        if (left.second.left != right.second.left) return left.second.left < right.second.left;
        if (left.second.bottom != right.second.bottom) return left.second.bottom < right.second.bottom;
        return GetDlgCtrlID(left.first) < GetDlgCtrlID(right.first);
    });
    std::vector<HWND> controls;
    controls.reserve(positioned.size());
    for (const auto& entry : positioned) controls.push_back(entry.first);
    const std::vector<TurnActionTabDependency> dependencies{
        {GetDlgItem(window, kCommissionItem), GetDlgItem(window, kCommissionPicker)},
        {GetDlgItem(window, kCommissionPicker), GetDlgItem(window, kCommissionRecipient)},
        {GetDlgItem(window, kCommissionRecipient), GetDlgItem(window, kCommissionMarketPrice)},
        {GetDlgItem(window, kCommissionMarketPrice), GetDlgItem(window, kCommissionCrafters)},
        {GetDlgItem(window, kCommissionCrafters), GetDlgItem(window, kCommissionPreview)},
        {GetDlgItem(window, kCommissionPreview), GetDlgItem(window, kCommissionApply)}};
    turn_actions_tab_order = order_tab_dependencies(controls, dependencies);
    return !turn_actions_tab_order.empty();
}

bool turn_actions_handle_tab(HWND window, const MSG& message) {
    if (message.message != WM_KEYDOWN || message.wParam != VK_TAB || !IsWindow(window)) return false;
    const HWND focused = GetFocus();
    if (!focused || (focused != window && !IsChild(window, focused))) return false;
    const LRESULT dialog_code = SendMessageW(focused, WM_GETDLGCODE, VK_TAB,
        reinterpret_cast<LPARAM>(&message));
    if (dialog_code & DLGC_WANTTAB) return false;
    const auto current = std::find(turn_actions_tab_order.begin(), turn_actions_tab_order.end(), focused);
    if (current == turn_actions_tab_order.end() || turn_actions_tab_order.empty()) return false;
    const std::size_t count = turn_actions_tab_order.size();
    const std::size_t current_index = static_cast<std::size_t>(current - turn_actions_tab_order.begin());
    const bool reverse = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    for (std::size_t step = 1; step < count; ++step) {
        const std::size_t index = reverse
            ? (current_index + count - step) % count
            : (current_index + step) % count;
        const HWND candidate = turn_actions_tab_order[index];
        const LONG_PTR style = GetWindowLongPtrW(candidate, GWL_STYLE);
        if (!IsWindow(candidate) || !IsWindowVisible(candidate) || !IsWindowEnabled(candidate)
            || (style & WS_TABSTOP) == 0) continue;
        SetFocus(candidate);
        if (GetFocus() != candidate) continue;
        RECT screen{};
        RECT client{};
        if (GetWindowRect(candidate, &screen) && GetClientRect(window, &client)) {
            POINT corners[2] = {{screen.left, screen.top}, {screen.right, screen.bottom}};
            MapWindowPoints(nullptr, window, corners, 2);
            constexpr int margin = 8;
            int requested_position = turn_actions_scroll_y;
            if (corners[0].y < client.top + margin)
                requested_position += corners[0].y - client.top - margin;
            else if (corners[1].y > client.bottom - margin)
                requested_position += corners[1].y - client.bottom + margin;
            scroll_turn_actions_to(window, requested_position);
        }
        return true;
    }
    return false;
}

bool turn_actions_handle_button_enter(HWND window, const MSG& message) {
    if (message.message != WM_KEYDOWN || message.wParam != VK_RETURN || !IsWindow(window)) return false;
    const HWND focused = GetFocus();
    if (!focused || GetParent(focused) != window || !IsWindowEnabled(focused)
        || !IsWindowVisible(focused)) return false;
    wchar_t class_name[32]{};
    if (!GetClassNameW(focused, class_name, static_cast<int>(std::size(class_name)))
        || std::wstring(class_name) != L"Button") return false;
    const LONG_PTR type = GetWindowLongPtrW(focused, GWL_STYLE) & BS_TYPEMASK;
    if (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON) return false;
    if ((message.lParam & (1LL << 30)) == 0) SendMessageW(focused, BM_CLICK, 0, 0);
    return true;
}

std::wstring city_stock_state_label(const std::string& state) {
    if (state == "manual_resolution") return L"pending manual resolution";
    if (state == "generated") return L"generated";
    if (state == "sold") return L"sold";
    if (state == "empty") return L"empty";
    return widen(state);
}

std::wstring city_stock_district_ranges_text(
    const std::vector<std::pair<int, int>>& ranges) {
    std::wostringstream out;
    for (std::size_t index = 0; index < ranges.size(); ++index) {
        if (index != 0) out << L", ";
        out << ranges[index].first;
        if (ranges[index].second != ranges[index].first)
            out << L"-" << ranges[index].second;
    }
    return out.str();
}

constexpr wchar_t kCityStockReportLineBreak[] = {13, 10, 0};

std::wstring city_stock_overview_text() {
    const pkkm::KingdomCityStockReport report =
        pkkm::preview_city_stock_report(kingdom, building_catalog);
    std::wostringstream out;
    out << L"Applied kingdom snapshot - turn " << report.turn << kCityStockReportLineBreak
        << L"Select Refresh after changes; open drafts are not included."
        << kCityStockReportLineBreak
        << L"Capacity is building-derived; stock rows are actual inventory."
        << kCityStockReportLineBreak
        << L"Sale eligibility and item transfer remain manual."
        << kCityStockReportLineBreak << kCityStockReportLineBreak;
    if (report.cities.empty())
        out << L"No settlements in the applied snapshot." << kCityStockReportLineBreak;

    for (const auto& city : report.cities) {
        out << L"City: " << widen(city.city_name);
        if (city.city_id.empty()) out << L" [no ID]";
        else out << L" [" << widen(city.city_id) << L"]";
        if (!city.identity_attributable) out << L" [identity unavailable]";
        out << kCityStockReportLineBreak
            << L"Established districts: " << city.districts_total << kCityStockReportLineBreak
            << L"Capacity: " << city.capacity.minor_slots << L" minor, "
            << city.capacity.medium_slots << L" medium, "
            << city.capacity.major_slots << L" major ("
            << city.capacity.qualifying_buildings << L" qualifying buildings)"
            << kCityStockReportLineBreak;
        if (!city.capacity.sources.empty()) {
            out << L"Capacity sources: ";
            for (std::size_t index = 0; index < city.capacity.sources.size(); ++index) {
                if (index != 0) out << L", ";
                out << widen(city.capacity.sources[index]);
            }
            out << kCityStockReportLineBreak;
        }

        if (!city.identity_attributable) {
            out << L"Sale checks unknown: city ID missing or not unique." << kCityStockReportLineBreak;
        } else if (city.sale_checks_unknown) {
            out << L"WARNING: " << widen(city.attribution_warning) << kCityStockReportLineBreak
                << L"Sale check counts are unknown; no partial counts are shown."
                << kCityStockReportLineBreak;
        } else {
            if (city.checks_not_recorded)
                out << L"Sale checks not recorded: " << *city.checks_not_recorded
                    << kCityStockReportLineBreak;
            else
                out << L"Sale checks not recorded: unknown" << kCityStockReportLineBreak;
            if (!city.unrecorded_district_ranges.empty())
                out << L"Unrecorded district ranges: "
                    << city_stock_district_ranges_text(city.unrecorded_district_ranges)
                    << kCityStockReportLineBreak;
            int total_checks = 0;
            int failed_checks = 0;
            for (const auto& district : city.districts) {
                if (!district.checks_unknown) {
                    total_checks += district.checks_used;
                    failed_checks += district.failed_checks;
                }
            }
            out << L"Recorded sale checks: " << total_checks - failed_checks
                << L" successful, " << failed_checks << L" failed, " << total_checks << L" total"
                << kCityStockReportLineBreak;
            for (const auto& district : city.districts) {
                if (district.checks_unknown) {
                    out << L"District " << district.district << L": checks unknown"
                        << kCityStockReportLineBreak;
                } else {
                    out << L"District " << district.district << L": checks used "
                        << district.checks_used << L", remaining " << district.checks_remaining
                        << L", failed " << district.failed_checks << kCityStockReportLineBreak;
                }
            }
        }

        out << L"Actual stock:" << kCityStockReportLineBreak;
        if (city.stock.empty())
            out << L"  No stock entries recorded." << kCityStockReportLineBreak;
        for (const auto& item : city.stock) {
            out << L"  Slot " << item.slot_index << L" (" << widen(item.category) << L", "
                << city_stock_state_label(item.state) << L"): " << widen(item.name);
            if (item.price_known && item.price_gp)
                out << L" - " << *item.price_gp << L" gp";
            else
                out << L" - price unknown";
            if (item.reference_bp_if_sold)
                out << L"; category reference if sold: " << *item.reference_bp_if_sold
                    << L" BP (not guaranteed proceeds)";
            out << L"; sale eligibility remains manual" << kCityStockReportLineBreak;
        }
        out << kCityStockReportLineBreak;
    }
    return out.str();
}

void layout_city_stock_overview_controls(HWND window) {
    RECT client{};
    if (!GetClientRect(window, &client)) return;
    const int width = std::max(1, static_cast<int>(client.right - client.left));
    const int height = std::max(1, static_cast<int>(client.bottom - client.top));
    constexpr int margin = 12;
    constexpr int button_height = 28;
    constexpr int refresh_width = 88;
    constexpr int close_width = 76;
    constexpr int button_gap = 8;
    const int button_top = std::max(margin, height - margin - button_height);
    const int close_left = std::max(margin, width - margin - close_width);
    const int refresh_left = std::max(margin, close_left - button_gap - refresh_width);
    const int text_bottom = std::max(margin + 80, button_top - 12);
    if (const HWND text = GetDlgItem(window, kCityStockOverviewText))
        SetWindowPos(text, nullptr, margin, margin, std::max(80, width - margin * 2),
            std::max(80, text_bottom - margin), SWP_NOZORDER | SWP_NOACTIVATE);
    if (const HWND refresh = GetDlgItem(window, kCityStockOverviewRefresh))
        SetWindowPos(refresh, nullptr, refresh_left, button_top, refresh_width, button_height,
            SWP_NOZORDER | SWP_NOACTIVATE);
    if (const HWND close = GetDlgItem(window, kCityStockOverviewClose))
        SetWindowPos(close, nullptr, close_left, button_top, close_width, button_height,
            SWP_NOZORDER | SWP_NOACTIVATE);
}

void refresh_city_stock_overview(HWND window) {
    const HWND text_control = GetDlgItem(window, kCityStockOverviewText);
    if (!text_control) return;
    std::wstring text;
    try {
        text = city_stock_overview_text();
    } catch (const std::exception& error) {
        text = L"City Stock Overview could not be refreshed.";
        text += kCityStockReportLineBreak;
        text += widen(error.what());
    }
    SetWindowTextW(text_control, text.c_str());
    SendMessageW(text_control, EM_SETSEL, 0, 0);
    SendMessageW(text_control, EM_SCROLLCARET, 0, 0);
}

LRESULT CALLBACK city_stock_overview_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 520, 360);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            const HWND text = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY
                    | ES_AUTOVSCROLL | WS_VSCROLL,
                12, 12, 700, 420, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCityStockOverviewText)),
                app_instance, nullptr);
            const HWND refresh = CreateWindowExW(0, L"BUTTON", L"Refresh",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP, 560, 450, 88, 28, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCityStockOverviewRefresh)),
                app_instance, nullptr);
            const HWND close = CreateWindowExW(0, L"BUTTON", L"Close",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP, 656, 450, 76, 28, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCityStockOverviewClose)),
                app_instance, nullptr);
            if (!text || !refresh || !close) return -1;
            SendMessageW(text, EM_SETLIMITTEXT, 1048576, 0);
            layout_city_stock_overview_controls(window);
            refresh_city_stock_overview(window);
            return 0;
        }
        case WM_SIZE:
            layout_city_stock_overview_controls(window);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == kCityStockOverviewRefresh && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCityStockOverviewRefresh)) {
                refresh_city_stock_overview(window);
                return 0;
            }
            if (LOWORD(wparam) == kCityStockOverviewClose && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCityStockOverviewClose)) {
                DestroyWindow(window);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_NCDESTROY:
            if (city_stock_overview_window == window) city_stock_overview_window = nullptr;
            break;
        default:
            break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void open_city_stock_overview(HWND owner) {
    if (city_stock_overview_window && IsWindow(city_stock_overview_window)) {
        if (GetWindow(city_stock_overview_window, GW_OWNER) == owner) {
            ShowWindow(city_stock_overview_window, SW_SHOW);
            SetForegroundWindow(city_stock_overview_window);
            return;
        }
        DestroyWindow(city_stock_overview_window);
        city_stock_overview_window = nullptr;
    }
    WNDCLASSW report_class{};
    report_class.lpfnWndProc = city_stock_overview_proc;
    report_class.hInstance = app_instance;
    report_class.lpszClassName = L"PKKMCityStockOverview";
    report_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    report_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&report_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        throw std::runtime_error("Could not register the City Stock Overview window class");
    HWND report = CreateWindowExW(0, report_class.lpszClassName, L"City Stock Overview",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, 80, 80, 760, 520, owner, nullptr, app_instance, nullptr);
    if (!report) throw std::runtime_error("Could not open City Stock Overview");
    city_stock_overview_window = report;
    ShowWindow(report, SW_SHOW);
    UpdateWindow(report);
}

LRESULT CALLBACK turn_actions_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 760, 650);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            turn_action_filter = 0;
            turn_actions_scroll_y = 0;
            action_window = window;
            commission_selection.clear();
            commission_preview.reset();
            commission_picker_text_update = false;
            ++commission_revision;
                    create_turn_action_controls(window);
                    create_turn_action_phase_frames(window);
                    capture_turn_actions_layout(window);
            layout_turn_actions_controls(window);
            refresh_turn_action_history(window);
            refresh_tax_history(window);
            refresh_economy_history(window);
            refresh_gold_withdrawal_history(window);
            refresh_gold_deposit_history(window);
            refresh_stability_history(window);
            refresh_loyalty_history(window);
            refresh_consumption_history(window);
            refresh_unrest_history(window);
            refresh_commission_history(window);
            refresh_magic_item_history(window);
            refresh_event_history(window);
            refresh_event_details(window);
            refresh_turn_action_workflow_status(window);
            update_turn_actions_scrollbar(window);
            const bool tab_order_ready = rebuild_turn_actions_tab_order(window);
            SetWindowTextW(window, (L"Turn Actions - Turn " + std::to_wstring(kingdom.turn)).c_str());
            if (!tab_order_ready)
                SetWindowTextW(window, L"Turn Actions - Keyboard order unavailable");
            return 0;
        }
        case WM_SIZE:
            layout_turn_actions_controls(window);
            update_turn_actions_scrollbar(window);
            if (!rebuild_turn_actions_tab_order(window))
                SetWindowTextW(window, L"Turn Actions - Keyboard order unavailable");
            PostMessageW(window, kTurnActionsDeferredLayout, 0, 0);
            return 0;
        case kTurnActionsDeferredLayout:
            layout_turn_actions_controls(window);
            update_turn_actions_scrollbar(window);
            if (!rebuild_turn_actions_tab_order(window))
                SetWindowTextW(window, L"Turn Actions - Keyboard order unavailable");
            return 0;
        case kTurnActionsPositionDropdown: {
            const int id = static_cast<int>(wparam);
            if (id != kMagicItemCategory && id != kSaleCategory) return 0;
            HWND combo = GetDlgItem(window, id);
            COMBOBOXINFO info{sizeof(info)};
            RECT popup{};
            MONITORINFO monitor{sizeof(monitor)};
            if (combo && SendMessageW(combo, CB_GETDROPPEDSTATE, 0, 0) &&
                GetComboBoxInfo(combo, &info) && info.hwndList &&
                GetWindowRect(info.hwndList, &popup) &&
                GetMonitorInfoW(MonitorFromWindow(combo, MONITOR_DEFAULTTONEAREST), &monitor)) {
                // Native combo placement can include the taskbar on small displays.
                // Move the existing list after it opens; retain all selectable rows.
                const int x = std::max(monitor.rcWork.left,
                    std::min(popup.left, monitor.rcWork.right - (popup.right - popup.left)));
                const int y = std::max(monitor.rcWork.top,
                    std::min(popup.top, monitor.rcWork.bottom - (popup.bottom - popup.top)));
                if (x != popup.left || y != popup.top)
                    SetWindowPos(info.hwndList, nullptr, x, y, 0, 0,
                        SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;
        }
        case WM_VSCROLL: {
            SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS};
            GetScrollInfo(window, SB_VERT, &info);
            int position = info.nPos;
            switch (LOWORD(wparam)) {
                case SB_TOP: position = info.nMin; break;
                case SB_BOTTOM: position = info.nMax; break;
                case SB_LINEUP: position -= 40; break;
                case SB_LINEDOWN: position += 40; break;
                case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
                case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
                case SB_THUMBTRACK: position = info.nTrackPos; break;
                default: break;
            }
            scroll_turn_actions_to(window, position);
            return 0;
        }
        case WM_MOUSEWHEEL:
            scroll_turn_actions_to(window, turn_actions_scroll_y
                - static_cast<int>(GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA) * 40);
            return 0;
        case WM_KEYDOWN: {
            MSG key_message{};
            key_message.hwnd = GetFocus();
            key_message.message = message;
            key_message.wParam = wparam;
            key_message.lParam = lparam;
            if (turn_actions_handle_tab(window, key_message)
                || turn_actions_handle_button_enter(window, key_message)) return 0;
            break;
        }
        case WM_COMMAND:
            try {
                if ((LOWORD(wparam) == kMagicItemCategory || LOWORD(wparam) == kSaleCategory) &&
                    HIWORD(wparam) == CBN_DROPDOWN &&
                    reinterpret_cast<HWND>(lparam) == GetDlgItem(window, LOWORD(wparam))) {
                    PostMessageW(window, kTurnActionsPositionDropdown, LOWORD(wparam), 0);
                    return 0;
                }
                if (handle_commission_input_change(window, wparam, lparam)) return 0;
                else if (LOWORD(wparam) == kCommissionPicker && HIWORD(wparam) == BN_CLICKED
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCommissionPicker))
                    show_commission_reference_picker(window);
                else if (LOWORD(wparam) == kCommissionPreview && HIWORD(wparam) == BN_CLICKED
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCommissionPreview))
                    preview_commission_dialog(window);
                else if (LOWORD(wparam) == kCommissionApply && HIWORD(wparam) == BN_CLICKED
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCommissionApply))
                    apply_commission_dialog(window);
                else if (LOWORD(wparam) == kRuleProfileChoice && HIWORD(wparam) == CBN_SELCHANGE) {
                    const int selected = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kRuleProfileChoice), CB_GETCURSEL, 0, 0));
                    kingdom.rule_profile = selected == 0 ? pkkm::RuleProfile::Pdf
                        : selected == 1 ? pkkm::RuleProfile::Workbook : pkkm::RuleProfile::CityInfo;
                    dirty = true;
                    refresh(GetDlgItem(GetParent(window), kDisplay));
                    SetWindowTextW(window, L"Turn Actions - Rule Profile Updated");
                } else if (LOWORD(wparam) == kActionSkipOptional) skip_optional_turn_action_step(window);
                else if (LOWORD(wparam) == kAutoCityStockGenerate && HIWORD(wparam) == BN_CLICKED &&
                    reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kAutoCityStockGenerate))
                    generate_auto_city_stock(window);
                else if (LOWORD(wparam) == kActionOpenGreenbelt) open_greenbelt_from_turn_actions(window);
                else if (LOWORD(wparam) == kCityStockOverviewButton
                    && HIWORD(wparam) == BN_CLICKED
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kCityStockOverviewButton))
                    open_city_stock_overview(window);
                else if (LOWORD(wparam) == kChecklistOpenConstruction) open_construction_from_checklist(window);
                else if (LOWORD(wparam) == kChecklistOpenCity) open_city_from_checklist(window);
                else if (LOWORD(wparam) == kChecklistOpenArmy) open_army_worksheet_from_checklist(window);
                else if (LOWORD(wparam) == kChecklistOpenInputs) open_law_inputs_from_checklist(window);
                else if (LOWORD(wparam) == kChecklistOpenEventResolution) open_event_resolution_from_checklist(window);
                else if (LOWORD(wparam) == kActionApply) apply_turn_action_dialog(window);
                else if (LOWORD(wparam) == kActionReverse) reverse_turn_action_dialog(window);
                else if (LOWORD(wparam) == kEconomyAutoRoll) roll_economy_d20(window);
                else if (LOWORD(wparam) == kEconomyApply) apply_economy_check_dialog(window);
                else if (LOWORD(wparam) == kTaxApply) apply_tax_action_dialog(window);
                else if (LOWORD(wparam) == kWithdrawalApply) apply_gold_withdrawal_dialog(window);
                else if (LOWORD(wparam) == kDepositApply) apply_gold_deposit_dialog(window);
                else if (LOWORD(wparam) == kDepositItemApply) apply_item_deposit_dialog(window);
                else if (LOWORD(wparam) == kLoyaltyApply) apply_loyalty_dialog(window);
                else if (LOWORD(wparam) == kStabilityApply) apply_stability_dialog(window);
                else if (LOWORD(wparam) == kOptionalMineRule && HIWORD(wparam) == BN_CLICKED) {
                    kingdom.use_optional_mine_rule = !kingdom.use_optional_mine_rule;
                    SendMessageW(GetDlgItem(window, kOptionalMineRule), BM_SETCHECK,
                        kingdom.use_optional_mine_rule ? BST_CHECKED : BST_UNCHECKED, 0);
                    dirty = true;
                    SetWindowTextW(window, kingdom.use_optional_mine_rule
                        ? L"Turn Actions - Optional mine rule enabled"
                        : L"Turn Actions - Optional mine rule disabled");
                }
                else if (LOWORD(wparam) == kRoyalAssassinEmployed && HIWORD(wparam) == BN_CLICKED) {
                    const bool employed = SendMessageW(
                        GetDlgItem(window, kRoyalAssassinEmployed), BM_GETCHECK, 0, 0) == BST_CHECKED;
                    SendMessageW(GetDlgItem(window, kRoyalAssassinEmployed), BM_SETCHECK,
                        employed ? BST_CHECKED : BST_UNCHECKED, 0);
                    SetWindowTextW(window, employed
                        ? L"Turn Actions - Royal Assassin enabled"
                        : L"Turn Actions - Royal Assassin disabled");
                }
                else if (LOWORD(wparam) == kConsumptionApply) apply_consumption_dialog(window);
                else if (LOWORD(wparam) == kUpkeepPreview) preview_upkeep_dialog(window);
                else if (LOWORD(wparam) == kTurnResolutionApply) apply_turn_resolution_dialog(window);
                else if (LOWORD(wparam) == kFoodPreview) preview_food_resource_dialog(window);
                else if (LOWORD(wparam) == kQuarryPreview) preview_quarry_income_dialog(window);
                else if (LOWORD(wparam) == kMinePreview) preview_optional_mine_dialog(window);
                else if (LOWORD(wparam) == kEventPreview) preview_event_dialog(window);
                else if (LOWORD(wparam) == kEventApply) apply_event_dialog(window);
                else if (LOWORD(wparam) == kEventApplyConsequence) apply_latest_event_consequence_dialog(window);
                else if (LOWORD(wparam) == kUnrestApply) apply_unrest_dialog(window);
                else if (LOWORD(wparam) == kMagicItemApply) apply_magic_item_dialog(window);
                else if (LOWORD(wparam) == kManualCityOpen && HIWORD(wparam) == BN_CLICKED &&
                    reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualCityOpen)) open_manual_city_picker(window);
                else if (LOWORD(wparam) == kSaleApply) apply_valuable_item_sale_dialog(window);
                else if (LOWORD(wparam) == kChecklistTurnRules)
                    open_turn_rules_window(window);
                else if (LOWORD(wparam) == kActionFilter ||
                         LOWORD(wparam) == kActionFilterOriginal ||
                         LOWORD(wparam) == kActionFilterReversal) {
                    turn_action_filter = LOWORD(wparam) == kActionFilter ? 0
                        : LOWORD(wparam) == kActionFilterOriginal ? 1 : 2;
                    refresh_turn_action_history(window);
                } else if (LOWORD(wparam) == kEventHistory && HIWORD(wparam) == LBN_SELCHANGE) {
                    refresh_event_details(window);
                } else if (LOWORD(wparam) == kActionHistory && HIWORD(wparam) == LBN_SELCHANGE) {
                    refresh_turn_action_details(window);
                }
                else if (LOWORD(wparam) == kActionCancel) {
                    SendMessageW(GetDlgItem(window, kActionChoice), CB_SETCURSEL, 0, 0);
                    SetWindowTextW(GetDlgItem(window, kActionCount), L"1");
                } else if (LOWORD(wparam) == kActionClose) DestroyWindow(window);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Turn Action", MB_OK | MB_ICONWARNING);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            action_window = nullptr;
            commission_selection.clear();
            commission_preview.reset();
            commission_picker_text_update = false;
            ++commission_revision;
            turn_actions_tab_order.clear();
            turn_actions_layout_rects.clear();
            turn_actions_layout_scale_y = 1.0;
            turn_actions_content_height = kTurnActionsContentHeight;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void refresh_greenbelt_preview(HWND window) {
    const std::wstring profile = widen(pkkm::rule_profile_name(kingdom.rule_profile));
    if (greenbelt_active_index < 0
        || greenbelt_active_index >= static_cast<int>(greenbelt_draft.hexes.size())) {
        set_manager_text(window, kGreenbeltPreview,
            L"Select a hex for an improvement preview. Rule profile: " + profile + L".");
        return;
    }
    const auto& hex = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)];
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(window, kGreenbeltImprovement), CB_GETCURSEL, 0, 0));
    if (selected <= 0 || selected > static_cast<int>(greenbelt_catalog.size())) {
        set_manager_text(window, kGreenbeltPreview,
            L"Select an improvement. Preview only; BP and kingdom totals remain unchanged. Rule profile: "
            + profile + L".");
        return;
    }
    const auto& item = greenbelt_catalog[static_cast<size_t>(selected - 1)];
    pkkm::GreenbeltImprovementPreviewFacts facts;
    facts.terrain = hex.terrain;
    facts.claimed = hex.claimed;
    facts.rule_profile = kingdom.rule_profile;
    const auto checked = [window](int id) {
        const HWND control = GetDlgItem(window, id);
        return control && SendMessageW(control, BM_GETCHECK, 0, 0) == BST_CHECKED;
    };
    const auto integer_or_zero = [window](int id) {
        const HWND control = GetDlgItem(window, id);
        return control ? parse_integer(manager_text(window, id)) : 0;
    };
    facts.water_adjacent = checked(kGreenbeltFactWater);
    facts.river_adjacent = checked(kGreenbeltFactRiver);
    facts.canal_adjacent = checked(kGreenbeltFactCanal);
    facts.settlement_endpoint = checked(kGreenbeltFactEndpoint);
    facts.connected_road = checked(kGreenbeltFactRoad);
    facts.river_crossing = checked(kGreenbeltFactCrossing);
    facts.neighboring_farms = integer_or_zero(kGreenbeltFactFarms);
    facts.kingdom_size = integer_or_zero(kGreenbeltFactSize);
    facts.route_length = integer_or_zero(kGreenbeltFactRoute);
    facts.existing_improvements = hex.improvements;
    facts.requested_upgrade = item.id;
    const auto preview = pkkm::preview_greenbelt_improvement(
        greenbelt_catalog, item.id, facts, false);
    std::wstring text = widen(preview.summary);
    for (const auto& warning : preview.warnings) text += L"\r\nWarning: " + widen(warning);
    set_manager_text(window, kGreenbeltPreview, text);
}

int event_roll_from_dialog(HWND window) {
    const std::wstring entered = manager_text(window, kEventRoll);
    if (!entered.empty()) return parse_integer(entered);
    if (SendMessageW(GetDlgItem(window, kEventAutoRoll), BM_GETCHECK, 0, 0) != BST_CHECKED)
        throw std::invalid_argument("Enter a player d100 roll or enable the opt-in automatic roll.");
    static std::random_device device;
    static std::mt19937 generator(device());
    std::uniform_int_distribution<int> distribution(1, 100);
    const int generated = distribution(generator);
    SetWindowTextW(GetDlgItem(window, kEventRoll), std::to_wstring(generated).c_str());
    return generated;
}

void preview_event_dialog(HWND window) {
    const int roll = event_roll_from_dialog(window);
    const auto& definition = pkkm::kingdom_event_from_d100(roll);
    const bool active = definition.continuous &&
        SendMessageW(GetDlgItem(window, kEventResolved), BM_GETCHECK, 0, 0) != BST_CHECKED;
    std::wstring status = L"Turn " + std::to_wstring(kingdom.turn) + L" | d100 "
        + std::to_wstring(roll) + L" | " + widen(definition.name)
        + (definition.continuous ? L" | Continuous event" : L" | One-time event")
        + (active ? L" | Continuous status active" : L" | Continuous status inactive")
        + L" | No effects applied";
    set_manager_text(window, kEventStatus, status);
}

void apply_event_dialog(HWND window) {
    const int roll = event_roll_from_dialog(window);
    const auto& definition = pkkm::kingdom_event_from_d100(roll);
    const bool resolved = SendMessageW(GetDlgItem(window, kEventResolved), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool active = definition.continuous && !resolved;
    pkkm::KingdomEventRecord record;
    record.turn = kingdom.turn;
    record.d100_roll = roll;
    record.kind = definition.kind;
    record.resolved = resolved;
    record.continuous_active = active;
    record.affected_leader = narrow(manager_text(window, kEventLeader));
    record.affected_city = narrow(manager_text(window, kEventCity));
    record.affected_block = narrow(manager_text(window, kEventBlock));
    record.affected_hex = narrow(manager_text(window, kEventHex));
    record.consequence_notes = narrow(manager_text(window, kEventConsequenceNotes));
    record.treasury_delta = parse_integer(manager_text(window, kEventTreasuryDelta));
    record.unrest_delta = parse_integer(manager_text(window, kEventUnrestDelta));
    record.kingdom_size_delta = parse_integer(manager_text(window, kEventSizeDelta));
    record.hex_loss_confirmed = SendMessageW(GetDlgItem(window, kEventHexLoss), BM_GETCHECK, 0, 0) == BST_CHECKED;
    record.anarchy_confirmed = SendMessageW(GetDlgItem(window, kEventAnarchy), BM_GETCHECK, 0, 0) == BST_CHECKED;
    kingdom.kingdom_events.push_back(std::move(record));
    dirty = true;
    set_manager_text(window, kEventStatus,
        L"Recorded turn " + std::to_wstring(kingdom.turn) + L" | d100 " + std::to_wstring(roll)
        + L" | " + widen(definition.name) + L" | GM selections preserved | No effects applied");
    refresh_event_history(window);
    SetWindowTextW(window, L"Turn Actions - Event Recorded");
}

void apply_latest_event_consequence_dialog(HWND window) {
    HWND list = GetDlgItem(window, kEventHistory);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected == LB_ERR)
        throw std::invalid_argument("Select an event history record before applying a manual consequence.");
    const auto index = static_cast<std::size_t>(SendMessageW(list, LB_GETITEMDATA, selected, 0));
    if (index >= kingdom.kingdom_events.size())
        throw std::invalid_argument("Selected event history record is no longer available.");
    const auto& pending = kingdom.kingdom_events[index];
    const std::wstring prompt = L"Apply Treasury delta " + std::to_wstring(pending.treasury_delta)
        + L" and Unrest delta " + std::to_wstring(pending.unrest_delta)
        + L" to the kingdom? Kingdom Size, hex loss, and Anarchy remain manual.";
    if (MessageBoxW(window, prompt.c_str(), L"Confirm Event Consequence", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;
    pkkm::apply_manual_event_consequence(kingdom, index);
    dirty = true;
    refresh(GetDlgItem(GetParent(window), kDisplay));
    refresh_event_history(window);
    refresh_event_details(window);
    const auto& event = kingdom.kingdom_events[index];
    set_manager_text(window, kEventStatus,
        L"Applied selected numeric consequence | Treasury delta " + std::to_wstring(event.treasury_delta)
        + L" | Unrest delta " + std::to_wstring(event.unrest_delta)
        + L" | Kingdom Size/hex/anarchy decisions remain GM-controlled");
    SetWindowTextW(window, L"Turn Actions - Event Consequence Applied");
}

void load_greenbelt_form(HWND window) {
    const bool has_selection = greenbelt_active_index >= 0
        && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size());
    for (const int id : {kGreenbeltQ, kGreenbeltR, kGreenbeltTerrain, kGreenbeltTerrainNotes, kGreenbeltClaimed,
            kGreenbeltClaimTurn, kGreenbeltSettlement, kGreenbeltImprovement,
            kGreenbeltAddImprovement, kGreenbeltFactWater, kGreenbeltFactRiver, kGreenbeltFactCanal,
            kGreenbeltFactEndpoint, kGreenbeltFactRoad, kGreenbeltFactCrossing, kGreenbeltFactFarms,
            kGreenbeltFactSize, kGreenbeltFactRoute, kGreenbeltRefreshPreview})
        EnableWindow(GetDlgItem(window, id), has_selection);
    if (!has_selection) {
        for (const int id : {kGreenbeltQ, kGreenbeltR, kGreenbeltTerrain, kGreenbeltTerrainNotes, kGreenbeltClaimTurn})
            set_manager_text(window, id, L"");
        set_manager_text(window, kGreenbeltAutodetected,
            L"Auto-detection unavailable until a map hex is selected; output is advisory and editable.");
        SendMessageW(GetDlgItem(window, kGreenbeltClaimed), BM_SETCHECK, BST_UNCHECKED, 0);
        SendMessageW(GetDlgItem(window, kGreenbeltSettlement), CB_SETCURSEL, 0, 0);
        refresh_greenbelt_preview(window);
        return;
    }
    const auto& hex = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)];
    set_manager_text(window, kGreenbeltQ, std::to_wstring(hex.q));
    set_manager_text(window, kGreenbeltR, std::to_wstring(hex.r));
    set_manager_text(window, kGreenbeltTerrain, widen(hex.terrain));
    set_manager_text(window, kGreenbeltTerrainNotes, widen(hex.terrain_notes));
    set_manager_text(window, kGreenbeltClaimTurn, std::to_wstring(hex.claim_turn));
    SendMessageW(GetDlgItem(window, kGreenbeltClaimed), BM_SETCHECK,
        hex.claimed ? BST_CHECKED : BST_UNCHECKED, 0);
    int settlement_selection = hex.settlement_id.empty() ? 0 : -1;
    const HWND settlement_combo = GetDlgItem(window, kGreenbeltSettlement);
    const int settlement_count = static_cast<int>(SendMessageW(
        settlement_combo, CB_GETCOUNT, 0, 0));
    if (!hex.settlement_id.empty()) {
        for (int item = 0; item < settlement_count; ++item) {
            const LRESULT item_data = SendMessageW(settlement_combo, CB_GETITEMDATA, item, 0);
            if (item_data > 0 && item_data <= static_cast<LRESULT>(greenbelt_settlement_ids.size())
                && greenbelt_settlement_ids[static_cast<size_t>(item_data - 1)] == hex.settlement_id) {
                settlement_selection = item;
                break;
            }
        }
    }
    SendMessageW(GetDlgItem(window, kGreenbeltSettlement), CB_SETCURSEL, settlement_selection, 0);
    refresh_greenbelt_preview(window);
}

void refresh_greenbelt_hex_list(HWND window) {
    const HWND list = GetDlgItem(window, kGreenbeltHexList);
    if (list) {
        SendMessageW(list, LB_RESETCONTENT, 0, 0);
        for (const auto& hex : greenbelt_draft.hexes) {
            std::wstring label = L"(" + std::to_wstring(hex.q) + L", " + std::to_wstring(hex.r) + L") "
                + widen(hex.terrain) + (hex.claimed ? L" | claimed" : L" | unclaimed")
                + L" | I" + std::to_wstring(hex.improvements.size());
            if (!hex.settlement_id.empty()) {
                const auto found = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&hex](const auto& settlement) { return settlement.id == hex.settlement_id; });
                if (found != kingdom.settlements.end())
                    label += L" | settlement: " + widen(found->name);
            }
            SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        }
        if (greenbelt_active_index >= 0
            && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size()))
            SendMessageW(list, LB_SETCURSEL, greenbelt_active_index, 0);
    }
    load_greenbelt_form(window);
}

void save_greenbelt_form(HWND window) {
    if (greenbelt_active_index < 0
        || greenbelt_active_index >= static_cast<int>(greenbelt_draft.hexes.size())) return;
    auto& target = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)];
    auto hex = target;
    hex.terrain = narrow(manager_text(window, kGreenbeltTerrain));
    hex.terrain_notes = narrow(manager_text(window, kGreenbeltTerrainNotes));
    hex.claimed = SendMessageW(GetDlgItem(window, kGreenbeltClaimed), BM_GETCHECK, 0, 0) == BST_CHECKED;
    const std::wstring claim_turn_text = manager_text(window, kGreenbeltClaimTurn);
    hex.claim_turn = claim_turn_text.empty() ? 0 : parse_integer(claim_turn_text);
    const HWND settlement_combo = GetDlgItem(window, kGreenbeltSettlement);
    const int settlement_selection = static_cast<int>(SendMessageW(
        settlement_combo, CB_GETCURSEL, 0, 0));
    const LRESULT settlement_item = settlement_selection < 0 ? CB_ERR
        : SendMessageW(settlement_combo, CB_GETITEMDATA, settlement_selection, 0);
    if (settlement_selection >= 0) {
        if (settlement_item == 0) {
            hex.settlement_id.clear();
        } else if (settlement_item < 1
            || settlement_item > static_cast<LRESULT>(greenbelt_settlement_ids.size())) {
            throw std::invalid_argument("The selected settlement is no longer available; reopen the Greenbelt map and retry.");
        } else {
            const std::string& selected_id = greenbelt_settlement_ids[static_cast<size_t>(settlement_item - 1)];
            if (selected_id.empty() || std::none_of(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&selected_id](const auto& settlement) { return settlement.id == selected_id; }))
                throw std::invalid_argument("The selected settlement changed; reopen the Greenbelt map and retry.");
            if (std::count_if(kingdom.settlements.begin(), kingdom.settlements.end(),
                    [&selected_id](const auto& settlement) { return settlement.id == selected_id; }) != 1)
                throw std::invalid_argument("The selected settlement ID is no longer unique; reopen the Greenbelt map and retry.");
            hex.settlement_id = greenbelt_settlement_ids[static_cast<size_t>(settlement_item - 1)];
        }
    }
    if (hex.terrain.empty()) throw std::invalid_argument("Greenbelt terrain must not be empty.");
    target = std::move(hex);
}

void add_greenbelt_hex(HWND window) {
    if (greenbelt_active_index >= 0
        && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size()))
        save_greenbelt_form(window);
    greenbelt_draft.hexes.push_back(pkkm::make_next_greenbelt_hex(greenbelt_draft.hexes));
    greenbelt_active_index = static_cast<int>(greenbelt_draft.hexes.size()) - 1;
    set_manager_text(window, kGreenbeltAutodetected,
        L"Auto-detection was not run for this manually added hex. Enter or confirm terrain below.");
    refresh_greenbelt_hex_list(window);
}

struct GreenbeltDetectionResult {
    std::string terrain;
    std::wstring note;
};

GreenbeltDetectionResult detect_greenbelt_terrain(
    const std::filesystem::path& image_path, double center_x, double center_y,
    double radius_x, double radius_y) {
    try {
        Gdiplus::Image image(image_path.wstring().c_str());
        if (image.GetLastStatus() != Gdiplus::Ok || image.GetWidth() == 0 || image.GetHeight() == 0)
            return {{}, L"Auto-detection unavailable: the map image could not be loaded."};
        Gdiplus::Bitmap bitmap(image_path.wstring().c_str(), FALSE);
        int water = 0;
        int forest = 0;
        int mountain = 0;
        int samples = 0;
        const int min_x = std::max(0, static_cast<int>(std::floor(center_x - radius_x * 0.55)));
        const int max_x = std::min(static_cast<int>(image.GetWidth()) - 1,
            static_cast<int>(std::ceil(center_x + radius_x * 0.55)));
        const int min_y = std::max(0, static_cast<int>(std::floor(center_y - radius_y * 0.55)));
        const int max_y = std::min(static_cast<int>(image.GetHeight()) - 1,
            static_cast<int>(std::ceil(center_y + radius_y * 0.55)));
        const int step_x = std::max(1, (max_x - min_x) / 12);
        const int step_y = std::max(1, (max_y - min_y) / 12);
        for (int y = min_y; y <= max_y; y += step_y) {
            for (int x = min_x; x <= max_x; x += step_x) {
                Gdiplus::Color color;
                if (bitmap.GetPixel(x, y, &color) != Gdiplus::Ok) continue;
                const int red = color.GetRed();
                const int green = color.GetGreen();
                const int blue = color.GetBlue();
                if (blue > green + 18 && blue > red + 18) ++water;
                if (green > red + 18 && green > blue + 8 && green < 145) ++forest;
                if (std::abs(red - green) < 14 && std::abs(green - blue) < 14 && red < 150) ++mountain;
                ++samples;
            }
        }
        if (samples == 0) return {{}, L"Auto-detection unavailable: the selected map region is empty."};
        const auto fraction = [samples](int count) {
            return static_cast<double>(count) / static_cast<double>(samples);
        };
        if (fraction(water) >= 0.18)
            return {"water", L"Auto-detected: Water (confidence: low; confirm or correct)"};
        if (fraction(water) >= 0.04)
            return {"river", L"Auto-detected: River feature (confidence: low; confirm or correct)"};
        if (fraction(forest) >= 0.28)
            return {"forest", L"Auto-detected: Forest (confidence: low; confirm or correct)"};
        if (fraction(mountain) >= 0.30)
            return {"mountains", L"Auto-detected: Mountains (confidence: low; confirm or correct)"};
        return {{}, L"Auto-detection unavailable: no reliable terrain signature was found."};
    } catch (...) {
        return {{}, L"Auto-detection unavailable: the selected map region could not be read."};
    }
}

std::filesystem::path greenbelt_image_path() {
    std::filesystem::path image_path = std::filesystem::u8path(greenbelt_draft.asset_path);
    if (image_path.empty() || !image_path.is_absolute())
        image_path = std::filesystem::u8path(bundled_greenbelt_path());
    return image_path;
}

void seed_greenbelt_calibration_if_empty() {
    const auto& calibration = greenbelt_draft.calibration;
    if (calibration.hex_width > 0.0 && calibration.hex_height > 0.0) return;
    // Calibrated from the 2048x679 reference image and converted to the
    // bundled 7865x2610 asset's pixel coordinates.
    greenbelt_draft.calibration.origin_x = 548.783447265625;
    greenbelt_draft.calibration.origin_y = 327.499263622975;
    greenbelt_draft.calibration.hex_width = 279.128005126953;
    greenbelt_draft.calibration.hex_height = 323.450496318115;
    greenbelt_draft.calibration.scale = 1.0;
}

void migrate_legacy_greenbelt_calibration_if_default() {
    auto& calibration = greenbelt_draft.calibration;
    constexpr double epsilon = 1e-9;
    const auto matches = [epsilon](double actual, double expected) {
        return std::abs(actual - expected) <= epsilon;
    };
    if (!matches(calibration.origin_x, 132.0)
        || !matches(calibration.origin_y, 93.0)
        || !matches(calibration.hex_width, 279.0)
        || !matches(calibration.hex_height, 322.0)
        || !matches(calibration.scale, 1.0))
        return;
    calibration.origin_x = 548.783447265625;
    calibration.origin_y = 327.499263622975;
    calibration.hex_width = 279.128005126953;
    calibration.hex_height = 323.450496318115;
    calibration.scale = 1.0;
}

void select_greenbelt_hex_at(HWND window, int q, int r) {
    if (greenbelt_active_index >= 0
        && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size()))
        save_greenbelt_form(window);
    const auto found = std::find_if(greenbelt_draft.hexes.begin(), greenbelt_draft.hexes.end(),
        [q, r](const auto& hex) { return hex.q == q && hex.r == r; });
    if (found == greenbelt_draft.hexes.end()) return;
    greenbelt_active_index = static_cast<int>(std::distance(greenbelt_draft.hexes.begin(), found));
    set_manager_text(window, kGreenbeltAutodetected,
        L"Auto-detection is advisory. Existing terrain was preserved; confirm or edit it below.");
    refresh_greenbelt_hex_list(window);
    if (greenbelt_window && window != greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_hex_list(greenbelt_window);
}

void toggle_greenbelt_hex_at(HWND window, int q, int r, double image_x, double image_y) {
    if (greenbelt_active_index >= 0
        && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size()))
        save_greenbelt_form(window);
    const auto found = std::find_if(greenbelt_draft.hexes.begin(), greenbelt_draft.hexes.end(),
        [q, r](const auto& hex) { return hex.q == q && hex.r == r; });
    if (found != greenbelt_draft.hexes.end()) {
        if (found->claimed || !found->settlement_id.empty()) {
            const int result = MessageBoxW(window,
                L"This hex is claimed or linked to a settlement. Remove it from the Greenbelt map?",
                L"Remove Greenbelt Hex", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
            if (result != IDYES) return;
        }
        const int removed_index = static_cast<int>(std::distance(greenbelt_draft.hexes.begin(), found));
        greenbelt_draft.hexes.erase(found);
        if (greenbelt_draft.hexes.empty()) greenbelt_active_index = -1;
        else greenbelt_active_index = std::min(removed_index, static_cast<int>(greenbelt_draft.hexes.size()) - 1);
        refresh_greenbelt_hex_list(window);
        if (greenbelt_window && window != greenbelt_window && IsWindow(greenbelt_window))
            refresh_greenbelt_hex_list(greenbelt_window);
        return;
    }
    {
        pkkm::GreenbeltHex hex;
        hex.q = q;
        hex.r = r;
        const auto detected = detect_greenbelt_terrain(
            greenbelt_image_path(), image_x, image_y,
            greenbelt_draft.calibration.hex_width * greenbelt_draft.calibration.scale / 1.73205080756887729353,
            greenbelt_draft.calibration.hex_height * greenbelt_draft.calibration.scale * 0.5);
        hex.terrain = detected.terrain.empty() ? "unresolved" : detected.terrain;
        greenbelt_draft.hexes.push_back(std::move(hex));
        greenbelt_active_index = static_cast<int>(greenbelt_draft.hexes.size()) - 1;
        set_manager_text(window, kGreenbeltAutodetected, detected.note);
    }
    refresh_greenbelt_hex_list(window);
    if (greenbelt_window && window != greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_hex_list(greenbelt_window);
}

void load_greenbelt_special_form(HWND window) {
    const bool selected = greenbelt_special_active_index >= 0
        && greenbelt_special_active_index < static_cast<int>(greenbelt_draft.special_terrain.size());
    for (const int id : {kGreenbeltSpecialQ, kGreenbeltSpecialR, kGreenbeltSpecialType,
            kGreenbeltSpecialName, kGreenbeltSpecialNotes, kGreenbeltSpecialSave,
            kGreenbeltSpecialRemove}) EnableWindow(GetDlgItem(window, id), TRUE);
    if (!selected) {
        set_manager_text(window, kGreenbeltSpecialQ, L"0");
        set_manager_text(window, kGreenbeltSpecialR, L"0");
        set_manager_text(window, kGreenbeltSpecialType, L"river");
        set_manager_text(window, kGreenbeltSpecialName, L"");
        set_manager_text(window, kGreenbeltSpecialNotes, L"");
        EnableWindow(GetDlgItem(window, kGreenbeltSpecialRemove), FALSE);
        return;
    }
    const auto& item = greenbelt_draft.special_terrain[static_cast<size_t>(greenbelt_special_active_index)];
    set_manager_text(window, kGreenbeltSpecialQ, std::to_wstring(item.q));
    set_manager_text(window, kGreenbeltSpecialR, std::to_wstring(item.r));
    set_manager_text(window, kGreenbeltSpecialType, widen(item.type));
    set_manager_text(window, kGreenbeltSpecialName, widen(item.name));
    set_manager_text(window, kGreenbeltSpecialNotes, widen(item.notes));
}

void refresh_greenbelt_special_list(HWND window) {
    const HWND list = GetDlgItem(window, kGreenbeltSpecialList);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& item : greenbelt_draft.special_terrain) {
        const auto label = L"(" + std::to_wstring(item.q) + L", " + std::to_wstring(item.r)
            + L") " + widen(item.type) + L": " + widen(item.name);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    if (greenbelt_special_active_index >= 0
        && greenbelt_special_active_index < static_cast<int>(greenbelt_draft.special_terrain.size()))
        SendMessageW(list, LB_SETCURSEL, greenbelt_special_active_index, 0);
    load_greenbelt_special_form(window);
}

void save_greenbelt_special_form(HWND window) {
    pkkm::GreenbeltSpecialTerrain item;
    item.q = parse_integer(manager_text(window, kGreenbeltSpecialQ));
    item.r = parse_integer(manager_text(window, kGreenbeltSpecialR));
    item.type = narrow(manager_text(window, kGreenbeltSpecialType));
    item.name = narrow(manager_text(window, kGreenbeltSpecialName));
    item.notes = narrow(manager_text(window, kGreenbeltSpecialNotes));
    if (item.type.empty() || item.name.empty())
        throw std::invalid_argument("Special terrain needs a type and name.");
    if (greenbelt_special_active_index < 0) {
        greenbelt_draft.special_terrain.push_back(std::move(item));
        greenbelt_special_active_index = static_cast<int>(greenbelt_draft.special_terrain.size()) - 1;
    } else {
        greenbelt_draft.special_terrain[static_cast<size_t>(greenbelt_special_active_index)] = std::move(item);
    }
    refresh_greenbelt_special_list(window);
}

void remove_greenbelt_special(HWND window) {
    if (greenbelt_special_active_index < 0) return;
    greenbelt_draft.special_terrain.erase(greenbelt_draft.special_terrain.begin() + greenbelt_special_active_index);
    greenbelt_special_active_index = -1;
    refresh_greenbelt_special_list(window);
}

void load_greenbelt_custom_form(HWND window) {
    const bool selected = greenbelt_custom_active_index >= 0
        && greenbelt_custom_active_index < static_cast<int>(greenbelt_draft.custom_improvements.size());
    if (!selected) {
        set_manager_text(window, kGreenbeltCustomId, L"");
        set_manager_text(window, kGreenbeltCustomName, L"");
        set_manager_text(window, kGreenbeltCustomEffect, L"");
        set_manager_text(window, kGreenbeltCustomCost, L"");
        SendMessageW(GetDlgItem(window, kGreenbeltCustomManual), BM_SETCHECK, BST_CHECKED, 0);
        EnableWindow(GetDlgItem(window, kGreenbeltCustomRemove), FALSE);
        return;
    }
    const auto& item = greenbelt_draft.custom_improvements[static_cast<size_t>(greenbelt_custom_active_index)];
    set_manager_text(window, kGreenbeltCustomId, widen(item.id));
    set_manager_text(window, kGreenbeltCustomName, widen(item.name));
    set_manager_text(window, kGreenbeltCustomEffect, widen(item.effect_preview));
    set_manager_text(window, kGreenbeltCustomCost, widen(item.cost_description));
    SendMessageW(GetDlgItem(window, kGreenbeltCustomManual), BM_SETCHECK,
        item.manual_only ? BST_CHECKED : BST_UNCHECKED, 0);
    EnableWindow(GetDlgItem(window, kGreenbeltCustomRemove), TRUE);
}

void refresh_greenbelt_custom_list(HWND window) {
    const HWND list = GetDlgItem(window, kGreenbeltCustomList);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& item : greenbelt_draft.custom_improvements) {
        const auto label = widen(item.id) + L": " + widen(item.name)
            + (item.manual_only ? L" [manual]" : L"");
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    if (greenbelt_custom_active_index >= 0
        && greenbelt_custom_active_index < static_cast<int>(greenbelt_draft.custom_improvements.size()))
        SendMessageW(list, LB_SETCURSEL, greenbelt_custom_active_index, 0);
    load_greenbelt_custom_form(window);
}

void save_greenbelt_custom_form(HWND window) {
    pkkm::GreenbeltCustomImprovement item;
    item.id = narrow(manager_text(window, kGreenbeltCustomId));
    item.name = narrow(manager_text(window, kGreenbeltCustomName));
    item.effect_preview = narrow(manager_text(window, kGreenbeltCustomEffect));
    item.cost_description = narrow(manager_text(window, kGreenbeltCustomCost));
    if (!item.effect_preview.empty()) item.effects.push_back(item.effect_preview);
    if (!item.cost_description.empty()) item.costs.push_back(item.cost_description);
    item.manual_only = SendMessageW(GetDlgItem(window, kGreenbeltCustomManual), BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (item.id.empty() || item.name.empty())
        throw std::invalid_argument("Custom improvements need an ID and name.");
    if (greenbelt_custom_active_index < 0) {
        greenbelt_draft.custom_improvements.push_back(std::move(item));
        greenbelt_custom_active_index = static_cast<int>(greenbelt_draft.custom_improvements.size()) - 1;
    } else {
        greenbelt_draft.custom_improvements[static_cast<size_t>(greenbelt_custom_active_index)] = std::move(item);
    }
    refresh_greenbelt_custom_list(window);
}

void remove_greenbelt_custom(HWND window) {
    if (greenbelt_custom_active_index < 0) return;
    greenbelt_draft.custom_improvements.erase(
        greenbelt_draft.custom_improvements.begin() + greenbelt_custom_active_index);
    greenbelt_custom_active_index = -1;
    refresh_greenbelt_custom_list(window);
}

void update_greenbelt_scrollbar(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = std::max(0, kGreenbeltContentHeight - 1);
    info.nPage = static_cast<UINT>(std::max(0L, client.bottom - client.top));
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    greenbelt_scroll_y = std::clamp(greenbelt_scroll_y, 0, max_position);
    info.nPos = greenbelt_scroll_y;
    SetScrollInfo(window, SB_VERT, &info, TRUE);
}

void scroll_greenbelt_to(HWND window, int requested_position) {
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    GetScrollInfo(window, SB_VERT, &info);
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int position = std::clamp(requested_position, 0, max_position);
    const int delta = position - greenbelt_scroll_y;
    if (delta == 0) return;
    greenbelt_scroll_y = position;
    SetScrollPos(window, SB_VERT, greenbelt_scroll_y, TRUE);
    ScrollWindowEx(window, 0, -delta, nullptr, nullptr, nullptr, nullptr,
        SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
    InvalidateRect(window, nullptr, FALSE);
}

Gdiplus::Color greenbelt_improvement_color(const std::string& id) {
    if (id == "road" || id == "highway") return Gdiplus::Color(255, 130, 75, 35);
    if (id == "bridge" || id == "canal" || id == "aqueduct") return Gdiplus::Color(255, 30, 110, 210);
    if (id == "fort" || id == "watchtower") return Gdiplus::Color(255, 130, 45, 155);
    if (id == "farm" || id == "fishery") return Gdiplus::Color(255, 30, 130, 55);
    if (id == "mine" || id == "quarry") return Gdiplus::Color(255, 120, 75, 35);
    if (id == "sawmill" || id == "lumber_camp") return Gdiplus::Color(255, 85, 55, 25);
    if (id == "vineyard") return Gdiplus::Color(255, 145, 35, 115);
    return Gdiplus::Color(255, 70, 70, 70);
}

std::wstring greenbelt_improvement_label(const std::string& id) {
    const auto found = std::find_if(greenbelt_catalog.begin(), greenbelt_catalog.end(),
        [&id](const auto& item) { return item.id == id; });
    return found == greenbelt_catalog.end() ? widen(id) : widen(found->name);
}

std::wstring greenbelt_improvement_display_label(const std::string& id) {
    if (id == "road") return L"Road";
    if (id == "highway") return L"Highway";
    if (id == "bridge") return L"Bridge";
    if (id == "canal") return L"Canal";
    if (id == "aqueduct") return L"Aqueduct";
    if (id == "fort") return L"Fort";
    if (id == "watchtower") return L"Watchtower";
    if (id == "farm") return L"Farm";
    if (id == "fishery") return L"Fishery";
    if (id == "mine") return L"Mine";
    if (id == "quarry") return L"Quarry";
    if (id == "sawmill") return L"Sawmill";
    if (id == "lumber_camp") return L"Lumber";
    if (id == "vineyard") return L"Vineyard";
    return greenbelt_improvement_label(id);
}

void draw_greenbelt_improvement_marker(Gdiplus::Graphics& graphics,
    Gdiplus::Pen& pen, const std::string& id, float x, float y, float size) {
    const float half = size * 0.5F;
    if (id == "road" || id == "highway" || id == "bridge" || id == "canal" || id == "aqueduct") {
        graphics.DrawLine(&pen, x - half, y, x + half, y);
        if (id == "highway")
            graphics.DrawLine(&pen, x - half, y + 2.0F, x + half, y + 2.0F);
        if (id == "bridge" || id == "canal" || id == "aqueduct") {
            graphics.DrawLine(&pen, x - half * 0.55F, y - half, x - half * 0.55F, y + half);
            graphics.DrawLine(&pen, x + half * 0.55F, y - half, x + half * 0.55F, y + half);
        }
    } else if (id == "fort") {
        graphics.DrawRectangle(&pen, x - half, y - half, size, size);
    } else if (id == "watchtower") {
        Gdiplus::PointF tower[3] = {
            {x, y - half}, {x - half, y + half}, {x + half, y + half}};
        graphics.DrawPolygon(&pen, tower, 3);
    } else {
        graphics.DrawEllipse(&pen, x - half, y - half, size, size);
    }
}

void draw_greenbelt_settlement_label(Gdiplus::Graphics& graphics,
    const pkkm::GreenbeltCalibration& calibration, const pkkm::GreenbeltHex& hex,
    float left, float top, double image_scale) {
    if (hex.settlement_id.empty())
        return;
    const auto found = std::find_if(kingdom.settlements.begin(), kingdom.settlements.end(),
        [&hex](const auto& settlement) { return settlement.id == hex.settlement_id; });
    if (found == kingdom.settlements.end() || found->name.empty())
        return;
    const auto center = pkkm::greenbelt_hex_center(calibration, hex.q, hex.r);
    const float x = left + static_cast<float>(center.x * image_scale);
    const float y = top + static_cast<float>(center.y * image_scale)
        - static_cast<float>(calibration.hex_height * image_scale) * 0.28F;
    const float width = static_cast<float>(calibration.hex_width * image_scale) * 0.72F;
    const float height = std::max(10.0F, static_cast<float>(calibration.hex_height * image_scale) * 0.12F);
    const float font_size = std::max(5.0F, std::min(10.0F, height * 0.72F));
    Gdiplus::Font font(L"Segoe UI", font_size, Gdiplus::FontStyleBold);
    Gdiplus::StringFormat format;
    format.SetAlignment(Gdiplus::StringAlignmentCenter);
    format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    format.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    Gdiplus::SolidBrush shadow(Gdiplus::Color(220, 255, 255, 255));
    Gdiplus::SolidBrush text(Gdiplus::Color(255, 20, 45, 110));
    const Gdiplus::RectF bounds(x - width * 0.5F, y - height * 0.5F, width, height);
    graphics.DrawString(widen(found->name).c_str(), -1, &font,
        Gdiplus::RectF(bounds.X + 1.0F, bounds.Y + 1.0F, bounds.Width, bounds.Height),
        &format, &shadow);
    graphics.DrawString(widen(found->name).c_str(), -1, &font, bounds, &format, &text);
}

void draw_greenbelt_improvements(Gdiplus::Graphics& graphics,
    const pkkm::GreenbeltCalibration& calibration, const pkkm::GreenbeltHex& hex,
    float left, float top, double image_scale) {
    const auto center = pkkm::greenbelt_hex_center(calibration, hex.q, hex.r);
    const Gdiplus::PointF point(left + static_cast<float>(center.x * image_scale),
        top + static_cast<float>(center.y * image_scale));
    if (hex.improvements.empty())
        return;
    const auto vertices = pkkm::greenbelt_hex_vertices(calibration, hex.q, hex.r);
    Gdiplus::GraphicsPath clip_path;
    Gdiplus::PointF polygon[6]{};
    for (size_t index = 0; index < vertices.size(); ++index) {
        polygon[index] = Gdiplus::PointF(
            left + static_cast<float>(vertices[index].x * image_scale),
            top + static_cast<float>(vertices[index].y * image_scale));
    }
    clip_path.AddPolygon(polygon, 6);
    const auto saved_state = graphics.Save();
    graphics.SetClip(&clip_path, Gdiplus::CombineModeIntersect);

    const float cell_width = static_cast<float>(calibration.hex_width * image_scale);
    const float cell_height = static_cast<float>(calibration.hex_height * image_scale);
    const int columns = cell_width >= 105.0F ? 2 : 1;
    const int rows = static_cast<int>((hex.improvements.size() + columns - 1) / columns);
    const float font_size = std::max(5.0F, std::min(9.0F,
        std::min(cell_width / static_cast<float>(columns * 10),
            cell_height / static_cast<float>(std::max(1, rows) * 2.0F))));
    Gdiplus::Font font(L"Segoe UI", font_size, Gdiplus::FontStyleBold);
    Gdiplus::StringFormat centered;
    centered.SetAlignment(Gdiplus::StringAlignmentNear);
    centered.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    const float row_height = std::max(8.0F, font_size + 3.0F);
    const float label_width = std::max(18.0F, cell_width * 0.43F);
    const float total_height = row_height * static_cast<float>(rows);
    const float start_y = point.Y - total_height * 0.5F;
    for (size_t index = 0; index < hex.improvements.size(); ++index) {
        const std::string& id = hex.improvements[index];
        const Gdiplus::Color color = greenbelt_improvement_color(id);
        Gdiplus::SolidBrush brush(color);
        const int column = static_cast<int>(index % static_cast<size_t>(columns));
        const int row = static_cast<int>(index / static_cast<size_t>(columns));
        const float x = point.X + (column == 0 ? -label_width : 0.0F) + 2.0F;
        const float y = start_y + static_cast<float>(row) * row_height;
        Gdiplus::Pen symbol_pen(color, std::max(1.0F, font_size * 0.22F));
        draw_greenbelt_improvement_marker(graphics, symbol_pen, id,
            x + font_size * 0.55F, y + row_height * 0.5F, font_size * 0.8F);
        graphics.DrawString(greenbelt_improvement_display_label(id).c_str(), -1, &font,
            Gdiplus::RectF(x + font_size * 1.2F, y, label_width - font_size * 1.3F,
                row_height), &centered, &brush);
    }
    graphics.Restore(saved_state);
}

void paint_greenbelt_map(HWND window) {
    PAINTSTRUCT paint{};
    HDC device = BeginPaint(window, &paint);
    Gdiplus::Graphics graphics(device);
    const Gdiplus::RectF viewport(
        static_cast<float>(kGreenbeltViewportX),
        static_cast<float>(kGreenbeltViewportY - greenbelt_scroll_y),
        static_cast<float>(kGreenbeltViewportWidth),
        static_cast<float>(kGreenbeltViewportHeight));
    Gdiplus::SolidBrush background(Gdiplus::Color(245, 245, 245));
    graphics.FillRectangle(&background, viewport);
    const auto viewport_state = graphics.Save();
    graphics.SetClip(viewport, Gdiplus::CombineModeReplace);
    try {
        const std::filesystem::path image_path = greenbelt_image_path();
        Gdiplus::Image image(image_path.wstring().c_str());
        if (image.GetLastStatus() == Gdiplus::Ok && image.GetWidth() > 0 && image.GetHeight() > 0) {
            const double image_scale = std::min(
                static_cast<double>(viewport.Width) / image.GetWidth(),
                static_cast<double>(viewport.Height) / image.GetHeight());
            const float width = static_cast<float>(image.GetWidth() * image_scale);
            const float height = static_cast<float>(image.GetHeight() * image_scale);
            const float left = viewport.X + (viewport.Width - width) * 0.5F;
            const float top = viewport.Y + (viewport.Height - height) * 0.5F;
            graphics.DrawImage(&image, Gdiplus::RectF(left, top, width, height));
            const auto to_view = [&](const pkkm::GreenbeltPoint& point) {
                return Gdiplus::PointF(left + static_cast<float>(point.x * image_scale),
                    top + static_cast<float>(point.y * image_scale));
            };
            Gdiplus::Pen claimed_pen(Gdiplus::Color(150, 90, 100, 150), 1.0F);
            Gdiplus::Pen settlement_pen(Gdiplus::Color(220, 70, 180, 230), 2.0F);
            Gdiplus::Pen selected_pen(Gdiplus::Color(255, 220, 20), 3.0F);
            Gdiplus::Pen perimeter_pen(Gdiplus::Color(20, 90, 220), 4.0F);
            Gdiplus::Pen grid_pen(Gdiplus::Color(255, 255, 255, 150), 1.0F);
            if (greenbelt_draft.calibration.hex_width > 0.0
                && greenbelt_draft.calibration.hex_height > 0.0) {
                for (int r = -20; r <= 30; ++r) {
                    for (int q = -20; q <= 40; ++q) {
                        if (!pkkm::greenbelt_hex_inside_image(greenbelt_draft.calibration,
                                q, r, static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
                            continue;
                        const auto grid_vertices = pkkm::greenbelt_hex_vertices(
                            greenbelt_draft.calibration, q, r);
                        Gdiplus::PointF grid_polygon[6]{};
                        for (size_t vertex = 0; vertex < grid_vertices.size(); ++vertex)
                            grid_polygon[vertex] = to_view(grid_vertices[vertex]);
                        graphics.DrawPolygon(&grid_pen, grid_polygon, 6);
                    }
                }
                const auto anchor = to_view(pkkm::greenbelt_hex_center(
                    greenbelt_draft.calibration, 0, 0));
                Gdiplus::Font anchor_font(L"Segoe UI", 11.0F, Gdiplus::FontStyleBold);
                Gdiplus::SolidBrush anchor_brush(Gdiplus::Color(255, 255, 0));
                graphics.DrawString(L"(0, 0)", -1, &anchor_font,
                    Gdiplus::PointF(anchor.X + 5.0F, anchor.Y + 5.0F), &anchor_brush);
            }
            for (size_t index = 0; index < greenbelt_draft.hexes.size(); ++index) {
                const auto& hex = greenbelt_draft.hexes[index];
                if (!pkkm::greenbelt_hex_inside_image(greenbelt_draft.calibration, hex.q, hex.r,
                        static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
                    continue;
                const auto vertices = pkkm::greenbelt_hex_vertices(
                    greenbelt_draft.calibration, hex.q, hex.r);
                Gdiplus::PointF polygon[6]{};
                for (size_t vertex = 0; vertex < vertices.size(); ++vertex)
                    polygon[vertex] = to_view(vertices[vertex]);
                Gdiplus::Pen* hex_pen = nullptr;
                if (index == static_cast<size_t>(greenbelt_active_index))
                    hex_pen = &selected_pen;
                else if (!hex.settlement_id.empty())
                    hex_pen = &settlement_pen;
                else if (hex.claimed)
                    hex_pen = &claimed_pen;
                if (hex_pen) graphics.DrawPolygon(hex_pen, polygon, 6);
                draw_greenbelt_settlement_label(graphics, greenbelt_draft.calibration, hex,
                    left, top, image_scale);
                draw_greenbelt_improvements(graphics, greenbelt_draft.calibration, hex,
                    left, top, image_scale);
            }
            for (const auto& edge : pkkm::greenbelt_claimed_perimeter(greenbelt_draft.hexes)) {
                const auto vertices = pkkm::greenbelt_hex_vertices(
                    greenbelt_draft.calibration, edge.q, edge.r);
                const auto first = to_view(vertices[static_cast<size_t>(edge.side)]);
                const auto second = to_view(vertices[static_cast<size_t>((edge.side + 1) % 6)]);
                graphics.DrawLine(&perimeter_pen, first, second);
            }
        } else {
            Gdiplus::Font font(L"Segoe UI", 10.0F);
            Gdiplus::SolidBrush brush(Gdiplus::Color(40, 40, 40));
            graphics.DrawString(L"Greenbelt image could not be loaded.", -1, &font,
                Gdiplus::PointF(viewport.X + 8.0F, viewport.Y + 8.0F), &brush);
        }
    } catch (...) {
        Gdiplus::Font font(L"Segoe UI", 10.0F);
        Gdiplus::SolidBrush brush(Gdiplus::Color(40, 40, 40));
        graphics.DrawString(L"Greenbelt image path is invalid.", -1, &font,
            Gdiplus::PointF(viewport.X + 8.0F, viewport.Y + 8.0F), &brush);
    }
    graphics.Restore(viewport_state);
    EndPaint(window, &paint);
}

void create_greenbelt_controls(HWND window) {
    seed_greenbelt_calibration_if_empty();
    migrate_legacy_greenbelt_calibration_if_default();
    CreateWindowExW(0, L"STATIC",
        L"Greenbelt Map. Claims and improvements are recorded as manual state; Apply never spends BP or changes kingdom totals.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 18, 10, 1100, 28, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Map asset", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 45, 100, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", widen(greenbelt_draft.asset_path).c_str(),
        WS_CHILD | WS_VISIBLE | SS_LEFT, 125, 45, 650, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Hexes", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 78, 280, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Map Editor", WS_CHILD | WS_VISIBLE,
        360, 74, 125, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltOpenMap)), app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 20, 390, 700, 145, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltHexList)), app_instance, nullptr);
    manager_label(window, L"Q", 780, 82); manager_value(window, kGreenbeltQ, L"", 910, 82);
    manager_label(window, L"R", 780, 114); manager_value(window, kGreenbeltR, L"", 910, 114);
    refresh_greenbelt_hex_list(window);
}

void apply_greenbelt(HWND window) {
    save_greenbelt_form(window);
    pkkm::Kingdom candidate = kingdom;
    candidate.greenbelt_map = greenbelt_draft;
    pkkm::validate(candidate);
    kingdom.greenbelt_map = greenbelt_draft;
    dirty = true;
    greenbelt_draft = kingdom.greenbelt_map;
    refresh_greenbelt_hex_list(window);
    if (greenbelt_window && window != greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_hex_list(greenbelt_window);
    refresh(GetDlgItem(GetWindow(window, GW_OWNER), kDisplay));
}

void add_greenbelt_improvement(HWND window) {
    save_greenbelt_form(window);
    if (greenbelt_active_index < 0)
        throw std::invalid_argument("Select a Greenbelt hex first.");
    const int selected = static_cast<int>(SendMessageW(
        GetDlgItem(window, kGreenbeltImprovement), CB_GETCURSEL, 0, 0));
    const int catalog_count = static_cast<int>(greenbelt_catalog.size());
    const int custom_count = static_cast<int>(greenbelt_draft.custom_improvements.size());
    if (selected <= 0 || selected > catalog_count + custom_count)
        throw std::invalid_argument("Select an improvement first.");
    const std::string improvement_id = selected <= catalog_count
        ? greenbelt_catalog[static_cast<size_t>(selected - 1)].id
        : greenbelt_draft.custom_improvements[static_cast<size_t>(selected - catalog_count - 1)].id;
    if (selected <= catalog_count) {
        const auto& hex = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)];
        pkkm::GreenbeltImprovementPreviewFacts facts;
        facts.terrain = hex.terrain;
        facts.claimed = hex.claimed;
        facts.rule_profile = kingdom.rule_profile;
        const auto checked = [window](int id) {
            const HWND control = GetDlgItem(window, id);
            return control && SendMessageW(control, BM_GETCHECK, 0, 0) == BST_CHECKED;
        };
        facts.water_adjacent = checked(kGreenbeltFactWater);
        facts.river_adjacent = checked(kGreenbeltFactRiver);
        facts.canal_adjacent = checked(kGreenbeltFactCanal);
        facts.settlement_endpoint = checked(kGreenbeltFactEndpoint);
        facts.connected_road = checked(kGreenbeltFactRoad);
        facts.river_crossing = checked(kGreenbeltFactCrossing);
        facts.neighboring_farms = parse_integer(manager_text(window, kGreenbeltFactFarms));
        facts.kingdom_size = parse_integer(manager_text(window, kGreenbeltFactSize));
        facts.route_length = parse_integer(manager_text(window, kGreenbeltFactRoute));
        facts.requested_upgrade = improvement_id;
        pkkm::apply_greenbelt_improvement(greenbelt_draft, greenbelt_catalog,
            hex.q, hex.r, improvement_id, facts);
    } else {
        auto& improvements = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)].improvements;
        if (std::find(improvements.begin(), improvements.end(), improvement_id) == improvements.end())
            improvements.push_back(improvement_id);
    }
    refresh_greenbelt_hex_list(window);
    if (greenbelt_window && window != greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_hex_list(greenbelt_window);
}

void cancel_greenbelt(HWND window) {
    greenbelt_draft = kingdom.greenbelt_map;
    greenbelt_active_index = greenbelt_draft.hexes.empty() ? -1 : 0;
    greenbelt_special_active_index = greenbelt_draft.special_terrain.empty() ? -1 : 0;
    greenbelt_custom_active_index = greenbelt_draft.custom_improvements.empty() ? -1 : 0;
    refresh_greenbelt_hex_list(window);
    refresh_greenbelt_special_list(window);
    refresh_greenbelt_custom_list(window);
}

void handle_greenbelt_map_click(HWND window, LPARAM lparam, bool toggle) {
    const double view_x = static_cast<double>(static_cast<short>(LOWORD(lparam)));
    const double view_y = static_cast<double>(static_cast<short>(HIWORD(lparam)) + greenbelt_scroll_y);
    const double viewport_x = kGreenbeltViewportX;
    const double viewport_y = kGreenbeltViewportY;
    const double viewport_width = kGreenbeltViewportWidth;
    const double viewport_height = kGreenbeltViewportHeight;
    if (view_x < viewport_x || view_x > viewport_x + viewport_width
        || view_y < viewport_y || view_y > viewport_y + viewport_height)
        return;
    const auto calibration = greenbelt_draft.calibration;
    if (calibration.hex_width <= 0.0 || calibration.hex_height <= 0.0 || calibration.scale <= 0.0) {
        MessageBoxW(window,
            L"Set Origin X, Origin Y, Hex width, Hex height, and Scale before selecting the map.",
            L"Greenbelt Map Calibration", MB_OK | MB_ICONINFORMATION);
        return;
    }
    Gdiplus::Image image(greenbelt_image_path().wstring().c_str());
    if (image.GetLastStatus() != Gdiplus::Ok || image.GetWidth() == 0 || image.GetHeight() == 0)
        return;
    const double image_scale = std::min(
        viewport_width / static_cast<double>(image.GetWidth()),
        viewport_height / static_cast<double>(image.GetHeight()));
    const double image_width = image.GetWidth() * image_scale;
    const double image_height = image.GetHeight() * image_scale;
    const double left = viewport_x + (viewport_width - image_width) * 0.5;
    const double top = viewport_y + (viewport_height - image_height) * 0.5;
    if (view_x < left || view_x > left + image_width || view_y < top || view_y > top + image_height)
        return;
    const double image_x = (view_x - left) / image_scale;
    const double image_y = (view_y - top) / image_scale;
    const auto coordinate = pkkm::greenbelt_hex_at_point(calibration, image_x, image_y);
    if (!pkkm::greenbelt_hex_inside_image(calibration, coordinate.q, coordinate.r,
            static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
        return;
    if (toggle) toggle_greenbelt_hex_at(window, coordinate.q, coordinate.r, image_x, image_y);
    else select_greenbelt_hex_at(window, coordinate.q, coordinate.r);
}

void paint_greenbelt_popout(HWND window) {
    PAINTSTRUCT paint{};
    HDC device = BeginPaint(window, &paint);
    Gdiplus::Graphics graphics(device);
    RECT client{};
    GetClientRect(window, &client);
    const Gdiplus::RectF viewport(10.0F, 112.0F - static_cast<float>(greenbelt_popout_scroll_y),
        static_cast<float>(std::max(1L, client.right - 390L)),
        static_cast<float>(std::max(1L, client.bottom - 122L)));
    Gdiplus::SolidBrush background(Gdiplus::Color(245, 245, 245));
    graphics.FillRectangle(&background, viewport);
    const auto viewport_state = graphics.Save();
    graphics.SetClip(viewport, Gdiplus::CombineModeReplace);
    try {
        Gdiplus::Image image(greenbelt_image_path().wstring().c_str());
        if (image.GetLastStatus() != Gdiplus::Ok || image.GetWidth() == 0 || image.GetHeight() == 0) {
            EndPaint(window, &paint);
            return;
        }
        const double fit_scale = std::min(
            static_cast<double>(viewport.Width) / image.GetWidth(),
            static_cast<double>(viewport.Height) / image.GetHeight());
        const double image_scale = fit_scale * greenbelt_popout_zoom;
        const float width = static_cast<float>(image.GetWidth() * image_scale);
        const float height = static_cast<float>(image.GetHeight() * image_scale);
        const float left = viewport.X + (viewport.Width - width) * 0.5F
            + static_cast<float>(greenbelt_popout_pan_x);
        const float top = viewport.Y + (viewport.Height - height) * 0.5F
            + static_cast<float>(greenbelt_popout_pan_y);
        graphics.DrawImage(&image, Gdiplus::RectF(left, top, width, height));
        const auto to_view = [&](const pkkm::GreenbeltPoint& point) {
            return Gdiplus::PointF(left + static_cast<float>(point.x * image_scale),
                top + static_cast<float>(point.y * image_scale));
        };
        Gdiplus::Pen grid_pen(Gdiplus::Color(255, 255, 255, 150), 1.0F);
        Gdiplus::Pen claimed_pen(Gdiplus::Color(150, 90, 100, 150), 1.0F);
        Gdiplus::Pen settlement_pen(Gdiplus::Color(220, 70, 180, 230), 2.0F);
        Gdiplus::Pen selected_pen(Gdiplus::Color(255, 220, 20), 3.0F);
        Gdiplus::Pen perimeter_pen(Gdiplus::Color(20, 90, 220), 4.0F);
        if (greenbelt_draft.calibration.hex_width > 0.0
            && greenbelt_draft.calibration.hex_height > 0.0) {
            for (int r = -20; r <= 30; ++r) {
            for (int q = -20; q <= 40; ++q) {
                if (!pkkm::greenbelt_hex_inside_image(greenbelt_draft.calibration,
                        q, r, static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
                    continue;
                const auto vertices = pkkm::greenbelt_hex_vertices(
                        greenbelt_draft.calibration, q, r);
                    Gdiplus::PointF polygon[6]{};
                    for (size_t vertex = 0; vertex < vertices.size(); ++vertex)
                        polygon[vertex] = to_view(vertices[vertex]);
                    graphics.DrawPolygon(&grid_pen, polygon, 6);
                }
            }
            const auto anchor = to_view(pkkm::greenbelt_hex_center(
                greenbelt_draft.calibration, 0, 0));
            Gdiplus::Font font(L"Segoe UI", 12.0F, Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush brush(Gdiplus::Color(255, 255, 0));
            graphics.DrawString(L"(0, 0)", -1, &font,
                Gdiplus::PointF(anchor.X + 5.0F, anchor.Y + 5.0F), &brush);
        }
        for (size_t index = 0; index < greenbelt_draft.hexes.size(); ++index) {
            const auto& hex = greenbelt_draft.hexes[index];
            if (!pkkm::greenbelt_hex_inside_image(greenbelt_draft.calibration, hex.q, hex.r,
                    static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
                continue;
            const auto vertices = pkkm::greenbelt_hex_vertices(
                greenbelt_draft.calibration, hex.q, hex.r);
            Gdiplus::PointF polygon[6]{};
            for (size_t vertex = 0; vertex < vertices.size(); ++vertex)
                polygon[vertex] = to_view(vertices[vertex]);
            Gdiplus::Pen* hex_pen = nullptr;
            if (index == static_cast<size_t>(greenbelt_active_index))
                hex_pen = &selected_pen;
            else if (!hex.settlement_id.empty())
                hex_pen = &settlement_pen;
            else if (hex.claimed)
                hex_pen = &claimed_pen;
            if (hex_pen) graphics.DrawPolygon(hex_pen, polygon, 6);
            draw_greenbelt_settlement_label(graphics, greenbelt_draft.calibration, hex,
                left, top, image_scale);
            draw_greenbelt_improvements(graphics, greenbelt_draft.calibration, hex,
                left, top, image_scale);
        }
        for (const auto& edge : pkkm::greenbelt_claimed_perimeter(greenbelt_draft.hexes)) {
            const auto vertices = pkkm::greenbelt_hex_vertices(
                greenbelt_draft.calibration, edge.q, edge.r);
            const auto first = to_view(vertices[static_cast<size_t>(edge.side)]);
            const auto second = to_view(vertices[static_cast<size_t>((edge.side + 1) % 6)]);
            graphics.DrawLine(&perimeter_pen, first, second);
        }
    } catch (...) {
        Gdiplus::Font font(L"Segoe UI", 11.0F);
        Gdiplus::SolidBrush brush(Gdiplus::Color(40, 40, 40));
        graphics.DrawString(L"Greenbelt image could not be loaded.", -1, &font,
            Gdiplus::PointF(viewport.X + 8.0F, viewport.Y + 8.0F), &brush);
    }
    graphics.Restore(viewport_state);
    EndPaint(window, &paint);
}

void handle_greenbelt_popout_click(HWND window, LPARAM lparam, bool toggle) {
    RECT client{};
    GetClientRect(window, &client);
    const double view_x = static_cast<double>(static_cast<short>(LOWORD(lparam)));
    const double view_y = static_cast<double>(static_cast<short>(HIWORD(lparam)));
    const double viewport_x = 10.0;
    const double viewport_y = 112.0;
    const double content_view_y = view_y + greenbelt_popout_scroll_y;
    const double viewport_width = std::max(1L, client.right - 390L);
    const double viewport_height = std::max(1L, client.bottom - 122L);
    if (view_x < viewport_x || content_view_y < viewport_y
        || view_x > viewport_x + viewport_width || content_view_y > viewport_y + viewport_height)
        return;
    const auto calibration = greenbelt_draft.calibration;
    if (calibration.hex_width <= 0.0 || calibration.hex_height <= 0.0 || calibration.scale <= 0.0)
        return;
    Gdiplus::Image image(greenbelt_image_path().wstring().c_str());
    if (image.GetLastStatus() != Gdiplus::Ok || image.GetWidth() == 0 || image.GetHeight() == 0)
        return;
    const double fit_scale = std::min(viewport_width / image.GetWidth(), viewport_height / image.GetHeight());
    const double image_scale = fit_scale * greenbelt_popout_zoom;
    const double image_width = image.GetWidth() * image_scale;
    const double image_height = image.GetHeight() * image_scale;
    const double left = viewport_x + (viewport_width - image_width) * 0.5 + greenbelt_popout_pan_x;
    const double top = viewport_y + (viewport_height - image_height) * 0.5 + greenbelt_popout_pan_y;
    if (view_x < left || content_view_y < top
        || view_x > left + image_width || content_view_y > top + image_height)
        return;
    const double image_x = (view_x - left) / image_scale;
    const double image_y = (content_view_y - top) / image_scale;
    const auto coordinate = pkkm::greenbelt_hex_at_point(calibration, image_x, image_y);
    if (!pkkm::greenbelt_hex_inside_image(calibration, coordinate.q, coordinate.r,
            static_cast<int>(image.GetWidth()), static_cast<int>(image.GetHeight())))
        return;
    if (toggle) toggle_greenbelt_hex_at(greenbelt_popout_window, coordinate.q, coordinate.r, image_x, image_y);
    else select_greenbelt_hex_at(greenbelt_popout_window, coordinate.q, coordinate.r);
    InvalidateRect(window, nullptr, FALSE);
}

void open_greenbelt_popout(HWND owner) {
    if (greenbelt_popout_window && IsWindow(greenbelt_popout_window)) {
        SetForegroundWindow(greenbelt_popout_window);
        return;
    }
    if (greenbelt_window && IsWindow(greenbelt_window)
        && greenbelt_active_index >= 0
        && greenbelt_active_index < static_cast<int>(greenbelt_draft.hexes.size()))
        save_greenbelt_form(greenbelt_window);
    seed_greenbelt_calibration_if_empty();
    migrate_legacy_greenbelt_calibration_if_default();
    greenbelt_alignment_mode = false;
    greenbelt_popout_zoom = 1.0;
    greenbelt_popout_pan_x = 0.0;
    greenbelt_popout_pan_y = 0.0;
    greenbelt_popout_scroll_y = 0;
    constexpr int popout_width = 1250;
    constexpr int popout_height = 850;
    MONITORINFO monitor{sizeof(monitor)};
    const HMONITOR monitor_handle = MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST);
    GetMonitorInfoW(monitor_handle, &monitor);
    const RECT& work = monitor.rcWork;
    const int work_left = static_cast<int>(work.left);
    const int work_top = static_cast<int>(work.top);
    const int work_right = static_cast<int>(work.right);
    const int work_bottom = static_cast<int>(work.bottom);
    const int origin_x = std::clamp(kWindowOriginX, work_left,
        std::max(work_left, work_right - popout_width));
    const int origin_y = std::clamp(kWindowOriginY, work_top,
        std::max(work_top, work_bottom - popout_height));
    greenbelt_popout_window = CreateWindowExW(WS_EX_DLGMODALFRAME, L"PKKMGreenbeltMapPopout",
        L"Greenbelt Map - Large View", WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME
        | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_VSCROLL,
        origin_x, origin_y, popout_width, popout_height, owner, nullptr, app_instance, nullptr);
    if (!greenbelt_popout_window)
        throw std::runtime_error("Could not open the large Greenbelt Map view");
    ShowWindow(greenbelt_popout_window, SW_SHOW);
    UpdateWindow(greenbelt_popout_window);
}

bool initialize_greenbelt_draft(HWND dashboard) {
    if (std::any_of(kingdom.settlements.begin(), kingdom.settlements.end(),
        [](const auto& settlement) { return settlement.id.empty(); })) {
        MessageBoxW(dashboard,
            L"Apply Manage Settlements to assign stable IDs before opening the Greenbelt Map Editor.",
            L"Greenbelt Map", MB_OK | MB_ICONWARNING);
        return false;
    }

    auto candidate_draft = kingdom.greenbelt_map;
    if (candidate_draft.asset_path.empty()) {
        candidate_draft.asset_path = "Kingmaker-Greenbelt-Map.jpg";
        candidate_draft.image_width = 7865;
        candidate_draft.image_height = 2610;
    }
    auto candidate_catalog = pkkm::greenbelt_improvement_catalog();
    greenbelt_draft = std::move(candidate_draft);
    greenbelt_catalog = std::move(candidate_catalog);
    greenbelt_active_index = greenbelt_draft.hexes.empty() ? -1 : 0;
    greenbelt_special_active_index = greenbelt_draft.special_terrain.empty() ? -1 : 0;
    greenbelt_custom_active_index = greenbelt_draft.custom_improvements.empty() ? -1 : 0;
    greenbelt_scroll_y = 0;
    return true;
}

void open_greenbelt_from_turn_actions(HWND owner) {
    if (!turn_checklist_draft_matches_applied()) {
        MessageBoxW(owner, L"Apply the checklist state before opening the Greenbelt Map Editor.",
            L"Turn Actions", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const auto status = pkkm::turn_checklist_status(kingdom, kingdom.turn);
    if (status.next_step_id != "edicts.claim_hexes") {
        MessageBoxW(owner, L"Greenbelt claiming is available only during the current Claim Hexes step.",
            L"Turn Actions", MB_OK | MB_ICONINFORMATION);
        return;
    }
    HWND dashboard = GetAncestor(owner, GA_ROOTOWNER);
    if (!dashboard || !IsWindow(dashboard) || !GetDlgItem(dashboard, kDisplay)) {
        MessageBoxW(owner, L"The Greenbelt Map Editor requires the main dashboard owner.",
            L"Turn Actions", MB_OK | MB_ICONWARNING);
        return;
    }
    if (greenbelt_popout_window && IsWindow(greenbelt_popout_window)) {
        open_greenbelt_popout(dashboard);
        return;
    }
    if (!initialize_greenbelt_draft(dashboard)) return;
    open_greenbelt_popout(dashboard);
}

void update_greenbelt_alignment_status(HWND window) {
    const auto& calibration = greenbelt_draft.calibration;
    set_manager_text(window, kGreenbeltOriginX, std::to_wstring(calibration.origin_x));
    set_manager_text(window, kGreenbeltOriginY, std::to_wstring(calibration.origin_y));
    set_manager_text(window, kGreenbeltHexWidth, std::to_wstring(calibration.hex_width));
    set_manager_text(window, kGreenbeltHexHeight, std::to_wstring(calibration.hex_height));
    set_manager_text(window, kGreenbeltScale, std::to_wstring(calibration.scale));
    const std::wstring text = L"Alignment: origin (" + std::to_wstring(calibration.origin_x)
        + L", " + std::to_wstring(calibration.origin_y) + L") | size ("
        + std::to_wstring(calibration.hex_width) + L" x "
        + std::to_wstring(calibration.hex_height) + L") | scale "
        + std::to_wstring(calibration.scale)
        + L" | Partial cells: out of bounds";
    set_manager_text(window, kGreenbeltAlignmentStatus, text);
}

void apply_greenbelt_manual_calibration(HWND window) {
    auto& calibration = greenbelt_draft.calibration;
    const double origin_x = parse_decimal(manager_text(window, kGreenbeltOriginX));
    const double origin_y = parse_decimal(manager_text(window, kGreenbeltOriginY));
    const double hex_width = parse_decimal(manager_text(window, kGreenbeltHexWidth));
    const double hex_height = parse_decimal(manager_text(window, kGreenbeltHexHeight));
    const double scale = parse_decimal(manager_text(window, kGreenbeltScale));
    if (hex_width <= 0.0 || hex_height <= 0.0 || scale <= 0.0)
        throw std::invalid_argument("Hex width, hex height, and scale must be greater than zero.");
    calibration.origin_x = origin_x;
    calibration.origin_y = origin_y;
    calibration.hex_width = hex_width;
    calibration.hex_height = hex_height;
    calibration.scale = scale;
    update_greenbelt_alignment_status(window);
    InvalidateRect(window, nullptr, FALSE);
    if (greenbelt_window && IsWindow(greenbelt_window))
        InvalidateRect(greenbelt_window, nullptr, FALSE);
}

void set_greenbelt_alignment_controls_visible(HWND window, bool visible) {
    const int ids[] = {
        kGreenbeltPanLeft, kGreenbeltPanRight, kGreenbeltPanUp, kGreenbeltPanDown,
        kGreenbeltGrowWidth, kGreenbeltShrinkWidth, kGreenbeltGrowHeight,
        kGreenbeltShrinkHeight, kGreenbeltResetPan, kGreenbeltAlignmentStatus,
        kGreenbeltOriginX, kGreenbeltOriginY, kGreenbeltHexWidth, kGreenbeltHexHeight,
        kGreenbeltScale, kGreenbeltApplyCalibration,
        kGreenbeltCalibrationOriginXLabel, kGreenbeltCalibrationOriginYLabel,
        kGreenbeltCalibrationWidthLabel, kGreenbeltCalibrationHeightLabel,
        kGreenbeltCalibrationScaleLabel
    };
    for (const int id : ids)
        ShowWindow(GetDlgItem(window, id), visible ? SW_SHOW : SW_HIDE);
}

void adjust_greenbelt_alignment(HWND window, int dx, int dy, double dw, double dh) {
    if (!greenbelt_alignment_mode) return;
    auto& calibration = greenbelt_draft.calibration;
    calibration.origin_x += dx;
    calibration.origin_y += dy;
    calibration.hex_width = std::max(1.0, calibration.hex_width + dw);
    calibration.hex_height = std::max(1.0, calibration.hex_height + dh);
    update_greenbelt_alignment_status(window);
    InvalidateRect(window, nullptr, FALSE);
    if (greenbelt_window && IsWindow(greenbelt_window))
        InvalidateRect(greenbelt_window, nullptr, FALSE);
}

std::string greenbelt_custom_id_for_name(const std::string& name) {
    std::string slug;
    bool separator = false;
    for (const unsigned char character : name) {
        if (std::isalnum(character)) {
            slug.push_back(static_cast<char>(std::tolower(character)));
            separator = false;
        } else if (!slug.empty() && !separator) {
            slug.push_back('-');
            separator = true;
        }
    }
    while (!slug.empty() && slug.back() == '-') slug.pop_back();
    if (slug.empty()) slug = "improvement";
    std::string base = "custom." + slug;
    std::string candidate = base;
    int suffix = 2;
    const auto exists = [&candidate] {
        return std::any_of(greenbelt_draft.custom_improvements.begin(),
            greenbelt_draft.custom_improvements.end(),
            [&candidate](const auto& item) { return item.id == candidate; });
    };
    while (exists()) candidate = base + "." + std::to_string(suffix++);
    return candidate;
}

void populate_greenbelt_custom_popup_combo(HWND window, int control_id, bool effects) {
    const HWND combo = GetDlgItem(window, control_id);
    std::vector<std::string> values;
    for (const auto& item : greenbelt_catalog) {
        const std::string& value = effects ? item.effect : item.cost_description;
        if (!value.empty() && std::find(values.begin(), values.end(), value) == values.end())
            values.push_back(value);
    }
    if (effects) {
        const std::vector<std::string> signed_examples{
            "Consumption -1", "Consumption +1", "Economy -1", "Economy +1",
            "Loyalty -1", "Loyalty +1", "Stability -1", "Stability +1"};
        for (const auto& value : signed_examples)
            if (std::find(values.begin(), values.end(), value) == values.end()) values.push_back(value);
    }
    for (const auto& value : values)
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(widen(value).c_str()));
}

std::vector<std::string> greenbelt_custom_popup_values(HWND window, int list_id) {
    std::vector<std::string> values;
    const HWND list = GetDlgItem(window, list_id);
    const int count = static_cast<int>(SendMessageW(list, LB_GETCOUNT, 0, 0));
    for (int index = 0; index < count; ++index) {
        const int length = static_cast<int>(SendMessageW(list, LB_GETTEXTLEN, index, 0));
        std::wstring text(static_cast<size_t>(length) + 1, L'\0');
        SendMessageW(list, LB_GETTEXT, index, reinterpret_cast<LPARAM>(text.data()));
        text.resize(static_cast<size_t>(length));
        values.push_back(narrow(text));
    }
    return values;
}

std::wstring greenbelt_custom_popup_selected_value(HWND window, int list_id) {
    const HWND list = GetDlgItem(window, list_id);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected < 0) return {};
    const int length = static_cast<int>(SendMessageW(list, LB_GETTEXTLEN, selected, 0));
    std::wstring text(static_cast<size_t>(length) + 1, L'\0');
    SendMessageW(list, LB_GETTEXT, selected, reinterpret_cast<LPARAM>(text.data()));
    text.resize(static_cast<size_t>(length));
    return text;
}

void load_greenbelt_custom_popup_item(HWND window, int index) {
    if (index < 0 || index >= static_cast<int>(greenbelt_draft.custom_improvements.size())) return;
    const auto& item = greenbelt_draft.custom_improvements[static_cast<size_t>(index)];
    set_manager_text(window, kGreenbeltCustomPopupId, widen(item.id));
    set_manager_text(window, kGreenbeltCustomPopupName, widen(item.name));
    SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupEffectList), LB_RESETCONTENT, 0, 0);
    SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupCostList), LB_RESETCONTENT, 0, 0);
    auto effects = item.effects.empty() && !item.effect_preview.empty()
        ? std::vector<std::string>{item.effect_preview} : item.effects;
    if (effects.empty()) {
        for (const auto& effect : item.stat_effects)
            effects.push_back(effect.stat + (effect.delta >= 0 ? " +" : " ") + std::to_string(effect.delta));
    }
    const auto costs = item.costs.empty() && !item.cost_description.empty()
        ? std::vector<std::string>{item.cost_description} : item.costs;
    set_manager_text(window, kGreenbeltCustomPopupBpCost, std::to_wstring(item.bp_cost));
    for (const auto& value : effects)
        SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupEffectList), LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(widen(value).c_str()));
    for (const auto& value : costs)
        SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupCostList), LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(widen(value).c_str()));
    SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupManual), BM_SETCHECK,
        item.manual_only ? BST_CHECKED : BST_UNCHECKED, 0);
    SetWindowTextW(window, L"Edit Custom Improvement");
    SetWindowTextW(GetDlgItem(window, kGreenbeltCustomPopupAdd), L"Save/Close");
}

void update_greenbelt_custom_popup_id(HWND window) {
    const std::string name = narrow(manager_text(window, kGreenbeltCustomPopupName));
    set_manager_text(window, kGreenbeltCustomPopupId,
        widen(name.empty() ? "custom.improvement" : greenbelt_custom_id_for_name(name)));
}

void add_greenbelt_custom_popup_value(HWND window, int combo_id, int list_id) {
    const std::wstring value = manager_text(window, combo_id);
    if (value.empty()) return;
    const HWND list = GetDlgItem(window, list_id);
    const int added = static_cast<int>(SendMessageW(list, LB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(value.c_str())));
    if (added >= 0) SendMessageW(list, LB_SETCURSEL, added, 0);
}

void update_greenbelt_custom_popup_value(HWND window, int combo_id, int list_id) {
    const std::wstring value = manager_text(window, combo_id);
    if (value.empty()) return;
    const HWND list = GetDlgItem(window, list_id);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected < 0) return;
    SendMessageW(list, LB_DELETESTRING, selected, 0);
    SendMessageW(list, LB_INSERTSTRING, selected, reinterpret_cast<LPARAM>(value.c_str()));
    SendMessageW(list, LB_SETCURSEL, selected, 0);
}

void remove_greenbelt_custom_popup_value(HWND window, int list_id) {
    const HWND list = GetDlgItem(window, list_id);
    const int selected = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    if (selected >= 0) SendMessageW(list, LB_DELETESTRING, selected, 0);
}

bool parse_custom_stat_effect_text(const std::string& value, pkkm::CustomStatEffect& result) {
    const auto separator = value.rfind(' ');
    if (separator == std::string::npos || separator == 0 || separator + 1 >= value.size()) return false;
    const std::string stat = value.substr(0, separator);
    const auto number = value.substr(separator + 1);
    static const std::vector<std::string> supported_stats{
        "Economy", "Loyalty", "Stability", "Defense", "Unrest", "Consumption"};
    if (std::find(supported_stats.begin(), supported_stats.end(), stat) == supported_stats.end()) return false;
    try {
        std::size_t consumed = 0;
        const int delta = std::stoi(number, &consumed);
        if (consumed != number.size() || delta == 0) return false;
        result = {stat, delta};
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

void commit_greenbelt_custom_popup(HWND window, bool add_to_selected_hex) {
    const bool editing = greenbelt_custom_popup_edit_index >= 0
        && greenbelt_custom_popup_edit_index < static_cast<int>(greenbelt_draft.custom_improvements.size());
    if ((!editing || add_to_selected_hex)
        && (greenbelt_active_index < 0
            || greenbelt_active_index >= static_cast<int>(greenbelt_draft.hexes.size())))
        throw std::invalid_argument("Select a Greenbelt hex first.");
    pkkm::GreenbeltCustomImprovement item;
    item.name = narrow(manager_text(window, kGreenbeltCustomPopupName));
    item.id = editing
        ? greenbelt_draft.custom_improvements[static_cast<size_t>(greenbelt_custom_popup_edit_index)].id
        : greenbelt_custom_id_for_name(item.name);
    item.effects = greenbelt_custom_popup_values(window, kGreenbeltCustomPopupEffectList);
    for (const auto& effect : item.effects) {
        pkkm::CustomStatEffect structured;
        if (parse_custom_stat_effect_text(effect, structured)) item.stat_effects.push_back(structured);
    }
    item.costs = greenbelt_custom_popup_values(window, kGreenbeltCustomPopupCostList);
    item.bp_cost = parse_integer(manager_text(window, kGreenbeltCustomPopupBpCost));
    if (item.effects.size() > 5)
        throw std::invalid_argument("Custom improvements support at most five effect entries.");
    if (item.bp_cost < 0)
        throw std::invalid_argument("BP cost cannot be negative.");
    item.effect_preview = item.effects.empty() ? std::string{} : item.effects.front();
    item.cost_description = item.costs.empty() ? std::string{} : item.costs.front();
    item.manual_only = SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupManual), BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (item.name.empty()) throw std::invalid_argument("Custom improvements need a name.");
    if (editing) {
        greenbelt_draft.custom_improvements[static_cast<size_t>(greenbelt_custom_popup_edit_index)] = item;
    } else {
        const auto existing = std::find_if(greenbelt_draft.custom_improvements.begin(),
            greenbelt_draft.custom_improvements.end(),
            [&item](const auto& candidate) { return candidate.id == item.id; });
        if (existing == greenbelt_draft.custom_improvements.end()) {
            greenbelt_draft.custom_improvements.push_back(item);
        } else {
            *existing = item;
        }
    }
    if (greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_custom_list(greenbelt_window);
    if (!editing || add_to_selected_hex) {
        auto& improvements = greenbelt_draft.hexes[static_cast<size_t>(greenbelt_active_index)].improvements;
        if (std::find(improvements.begin(), improvements.end(), item.id) == improvements.end())
            improvements.push_back(item.id);
    }
    if (greenbelt_window && IsWindow(greenbelt_window))
        refresh_greenbelt_hex_list(greenbelt_window);
    if (greenbelt_popout_window && IsWindow(greenbelt_popout_window)) {
        const HWND improvement_combo = GetDlgItem(greenbelt_popout_window, kGreenbeltImprovement);
        SendMessageW(improvement_combo, CB_RESETCONTENT, 0, 0);
        SendMessageW(improvement_combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(L"(choose an improvement)"));
        for (const auto& catalog_item : greenbelt_catalog) {
            const std::wstring label = widen(catalog_item.name)
                + (catalog_item.third_party ? L" [3pp/source-specific]" : L"");
            SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(label.c_str()));
        }
        for (const auto& custom_item : greenbelt_draft.custom_improvements) {
            const std::wstring label = widen(custom_item.name) + L" [custom/manual]";
            SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(label.c_str()));
        }
        SendMessageW(improvement_combo, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(L"Custom Improvement..."));
        SendMessageW(improvement_combo, CB_SETCURSEL, 0, 0);
        refresh_greenbelt_hex_list(greenbelt_popout_window);
        refresh_greenbelt_preview(greenbelt_popout_window);
        InvalidateRect(greenbelt_popout_window, nullptr, FALSE);
    }
    DestroyWindow(window);
}

void open_greenbelt_custom_popup(HWND owner, int edit_index = -1) {
    if (greenbelt_custom_popup_window && IsWindow(greenbelt_custom_popup_window)) {
        SetForegroundWindow(greenbelt_custom_popup_window);
        return;
    }
    WNDCLASSW popup_class{};
    if (!GetClassInfoW(app_instance, L"PKKMGreenbeltCustomImprovement", &popup_class)) {
        popup_class.lpfnWndProc = greenbelt_custom_popup_proc;
        popup_class.hInstance = app_instance;
        popup_class.lpszClassName = L"PKKMGreenbeltCustomImprovement";
        popup_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
        popup_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        if (!RegisterClassW(&popup_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("Could not register the custom improvement dialog class");
    }
    greenbelt_custom_popup_edit_index = edit_index;
    greenbelt_custom_popup_window = CreateWindowExW(WS_EX_DLGMODALFRAME,
        L"PKKMGreenbeltCustomImprovement", L"Custom Improvement",
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        kWindowOriginX, kWindowOriginY, 640, 500, owner, nullptr, app_instance, nullptr);
    if (!greenbelt_custom_popup_window) {
        const DWORD error = GetLastError();
        throw std::runtime_error("Could not open the custom improvement dialog (Win32 error "
            + std::to_string(error) + ").");
    }
    ShowWindow(greenbelt_custom_popup_window, SW_SHOW);
    UpdateWindow(greenbelt_custom_popup_window);
}

LRESULT CALLBACK greenbelt_custom_popup_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 640, 500);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            manager_label(window, L"ID (automatic)", 20, 20, 110);
            manager_edit(window, kGreenbeltCustomPopupId, L"custom.improvement", 140, 20, 430);
            SendMessageW(GetDlgItem(window, kGreenbeltCustomPopupId), EM_SETREADONLY, TRUE, 0);
            manager_label(window, L"Name", 20, 54, 110); manager_edit(window, kGreenbeltCustomPopupName, L"", 140, 54, 430);
            manager_label(window, L"Effects (max 5)", 20, 88, 110);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL,
                140, 88, 360, 180, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupEffectCombo)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Add", WS_CHILD | WS_VISIBLE,
                510, 88, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupEffectAdd)), app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
                140, 118, 360, 100, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupEffectList)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Update", WS_CHILD | WS_VISIBLE,
                510, 118, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupEffectUpdate)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Remove", WS_CHILD | WS_VISIBLE,
                510, 148, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupEffectRemove)), app_instance, nullptr);
            manager_label(window, L"Costs", 20, 236, 110);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL,
                140, 236, 360, 180, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCostCombo)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Add", WS_CHILD | WS_VISIBLE,
                510, 236, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCostAdd)), app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
                140, 266, 360, 100, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCostList)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Update", WS_CHILD | WS_VISIBLE,
                510, 266, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCostUpdate)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Remove", WS_CHILD | WS_VISIBLE,
                510, 296, 90, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCostRemove)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Manual only", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                140, 380, 120, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupManual)), app_instance, nullptr);
            CheckDlgButton(window, kGreenbeltCustomPopupManual, BST_CHECKED);
            manager_label(window, L"BP cost", 280, 380, 60);
            manager_edit(window, kGreenbeltCustomPopupBpCost, L"0", 345, 378, 75);
            CreateWindowExW(0, L"BUTTON", L"Add/Close", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                390, 420, 105, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupAdd)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Save + Add to Hex", WS_CHILD | WS_VISIBLE,
                270, 420, 115, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupSaveAdd)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
                505, 420, 90, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCustomPopupCancel)), app_instance, nullptr);
            populate_greenbelt_custom_popup_combo(window, kGreenbeltCustomPopupEffectCombo, true);
            populate_greenbelt_custom_popup_combo(window, kGreenbeltCustomPopupCostCombo, false);
            load_greenbelt_custom_popup_item(window, greenbelt_custom_popup_edit_index);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == kGreenbeltCustomPopupName && HIWORD(wparam) == EN_CHANGE) {
                if (greenbelt_custom_popup_edit_index < 0)
                    update_greenbelt_custom_popup_id(window);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupEffectList && HIWORD(wparam) == LBN_SELCHANGE) {
                set_manager_text(window, kGreenbeltCustomPopupEffectCombo,
                    greenbelt_custom_popup_selected_value(window, kGreenbeltCustomPopupEffectList));
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupCostList && HIWORD(wparam) == LBN_SELCHANGE) {
                set_manager_text(window, kGreenbeltCustomPopupCostCombo,
                    greenbelt_custom_popup_selected_value(window, kGreenbeltCustomPopupCostList));
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupEffectAdd) {
                add_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupEffectCombo, kGreenbeltCustomPopupEffectList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupEffectUpdate) {
                update_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupEffectCombo, kGreenbeltCustomPopupEffectList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupEffectRemove) {
                remove_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupEffectList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupCostAdd) {
                add_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupCostCombo, kGreenbeltCustomPopupCostList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupCostUpdate) {
                update_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupCostCombo, kGreenbeltCustomPopupCostList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupCostRemove) {
                remove_greenbelt_custom_popup_value(window, kGreenbeltCustomPopupCostList);
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupAdd) {
                try {
                    commit_greenbelt_custom_popup(window, false);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Custom Improvement", MB_OK | MB_ICONWARNING);
                }
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupSaveAdd) {
                try {
                    commit_greenbelt_custom_popup(window, true);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Custom Improvement", MB_OK | MB_ICONWARNING);
                }
                return 0;
            }
            if (LOWORD(wparam) == kGreenbeltCustomPopupCancel) {
                DestroyWindow(window);
                return 0;
            }
            break;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            greenbelt_custom_popup_window = nullptr;
            greenbelt_custom_popup_edit_index = -1;
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

void update_greenbelt_popout_scrollbar(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS};
    info.nMin = 0;
    info.nMax = 1040;
    info.nPage = static_cast<UINT>(std::max(0L, client.bottom - client.top));
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    greenbelt_popout_scroll_y = std::clamp(greenbelt_popout_scroll_y, 0, max_position);
    info.nPos = greenbelt_popout_scroll_y;
    SetScrollInfo(window, SB_VERT, &info, TRUE);
}

void layout_greenbelt_popout_tools(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right - client.left;
    const int delta_x = width - greenbelt_popout_layout_width;
    if (delta_x == 0) return;
    for (HWND child = GetWindow(window, GW_CHILD); child != nullptr;
         child = GetWindow(child, GW_HWNDNEXT)) {
        RECT screen_rect{};
        GetWindowRect(child, &screen_rect);
        POINT points[2] = {{screen_rect.left, screen_rect.top},
                           {screen_rect.right, screen_rect.bottom}};
        MapWindowPoints(nullptr, window, points, 2);
        if (points[0].x < 840) continue;
        SetWindowPos(child, nullptr, points[0].x + delta_x, points[0].y,
            points[1].x - points[0].x, points[1].y - points[0].y,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    greenbelt_popout_layout_width = width;
}

void scroll_greenbelt_popout_to(HWND window, int requested_position) {
    SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE};
    GetScrollInfo(window, SB_VERT, &info);
    const int max_position = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
    const int position = std::clamp(requested_position, 0, max_position);
    const int delta = position - greenbelt_popout_scroll_y;
    if (delta == 0) return;
    greenbelt_popout_scroll_y = position;
    SetScrollPos(window, SB_VERT, position, TRUE);
    ScrollWindowEx(window, 0, -delta, nullptr, nullptr, nullptr, nullptr,
        SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
}

LRESULT CALLBACK greenbelt_popout_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 1220, 700);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            CreateWindowExW(0, L"BUTTON", L"Zoom In", WS_CHILD | WS_VISIBLE,
                10, 10, 90, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltZoomIn)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Zoom Out", WS_CHILD | WS_VISIBLE,
                110, 10, 90, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltZoomOut)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Fit", WS_CHILD | WS_VISIBLE,
                210, 10, 70, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltZoomFit)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Alignment Mode", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                300, 10, 125, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltAlignMode)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Left", WS_CHILD | WS_VISIBLE,
                10, 44, 55, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPanLeft)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Right", WS_CHILD | WS_VISIBLE,
                70, 44, 55, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPanRight)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Up", WS_CHILD | WS_VISIBLE,
                130, 44, 45, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPanUp)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Down", WS_CHILD | WS_VISIBLE,
                180, 44, 55, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPanDown)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Grow W", WS_CHILD | WS_VISIBLE,
                245, 44, 65, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltGrowWidth)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Shrink W", WS_CHILD | WS_VISIBLE,
                315, 44, 70, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltShrinkWidth)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Grow H", WS_CHILD | WS_VISIBLE,
                390, 44, 65, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltGrowHeight)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Shrink H", WS_CHILD | WS_VISIBLE,
                460, 44, 70, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltShrinkHeight)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Reset Pan", WS_CHILD | WS_VISIBLE,
                535, 44, 80, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltResetPan)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Click a map hex to select or create it. Drag the map while zoomed to pan.",
                WS_CHILD | WS_VISIBLE | SS_LEFT, 435, 14, 450, 22, window, nullptr, app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"X", WS_CHILD | WS_VISIBLE | SS_LEFT,
                10, 78, 18, 20, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCalibrationOriginXLabel)), app_instance, nullptr);
            manager_edit(window, kGreenbeltOriginX, L"0", 30, 76, 82);
            CreateWindowExW(0, L"STATIC", L"Y", WS_CHILD | WS_VISIBLE | SS_LEFT,
                120, 78, 18, 20, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCalibrationOriginYLabel)), app_instance, nullptr);
            manager_edit(window, kGreenbeltOriginY, L"0", 140, 76, 82);
            CreateWindowExW(0, L"STATIC", L"W", WS_CHILD | WS_VISIBLE | SS_LEFT,
                230, 78, 18, 20, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCalibrationWidthLabel)), app_instance, nullptr);
            manager_edit(window, kGreenbeltHexWidth, L"0", 250, 76, 82);
            CreateWindowExW(0, L"STATIC", L"H", WS_CHILD | WS_VISIBLE | SS_LEFT,
                340, 78, 18, 20, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCalibrationHeightLabel)), app_instance, nullptr);
            manager_edit(window, kGreenbeltHexHeight, L"0", 360, 76, 82);
            CreateWindowExW(0, L"STATIC", L"Scale", WS_CHILD | WS_VISIBLE | SS_LEFT,
                450, 78, 42, 20, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltCalibrationScaleLabel)), app_instance, nullptr);
            manager_edit(window, kGreenbeltScale, L"1", 495, 76, 82);
            CreateWindowExW(0, L"BUTTON", L"Apply Calibration", WS_CHILD | WS_VISIBLE,
                585, 76, 125, 26, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltApplyCalibration)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                930, 10, 90, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltApply)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
                1030, 10, 90, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPopoutClose)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
                10, 110, 830, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltAlignmentStatus)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Selected hex", WS_CHILD | WS_VISIBLE | SS_LEFT,
                860, 112, 330, 22, window, nullptr, app_instance, nullptr);
            manager_label(window, L"Q", 860, 140, 100); manager_value(window, kGreenbeltQ, L"", 970, 140, 220);
            manager_label(window, L"R", 860, 168, 100); manager_value(window, kGreenbeltR, L"", 970, 168, 220);
            manager_label(window, L"Terrain", 860, 196, 100); manager_edit(window, kGreenbeltTerrain, L"unresolved", 970, 196, 220);
            CreateWindowExW(0, L"STATIC",
                L"Auto-detection is advisory and editable.", WS_CHILD | WS_VISIBLE | SS_LEFT,
                860, 228, 330, 32, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltAutodetected)), app_instance, nullptr);
            manager_label(window, L"Terrain notes", 860, 260, 100);
            manager_edit(window, kGreenbeltTerrainNotes, L"", 970, 260, 220);
            CreateWindowExW(0, L"BUTTON", L"Claimed", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                860, 292, 120, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltClaimed)), app_instance, nullptr);
            manager_label(window, L"Claim turn", 860, 322, 100); manager_edit(window, kGreenbeltClaimTurn, L"0", 970, 322, 220);
            manager_label(window, L"Settlement", 860, 354, 100);
            CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                970, 354, 220, 160, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltSettlement)), app_instance, nullptr);
            manager_label(window, L"Improvement", 860, 386, 100);
            CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                970, 386, 220, 180, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltImprovement)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Add Improvement", WS_CHILD | WS_VISIBLE,
                970, 418, 140, 26, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltAddImprovement)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Rule preview", WS_CHILD | WS_VISIBLE | SS_LEFT,
                860, 462, 180, 22, window, nullptr, app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Refresh Preview", WS_CHILD | WS_VISIBLE,
                1035, 458, 155, 28, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltRefreshPreview)), app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"Select an improvement.",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
                860, 488, 330, 120, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltPreview)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Claimed / mapped hexes", WS_CHILD | WS_VISIBLE | SS_LEFT,
                860, 620, 330, 22, window, nullptr, app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 860, 646, 330, 46, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltHexList)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Supplemental preview facts (caller supplied; non-mutating)",
                WS_CHILD | WS_VISIBLE | SS_LEFT, 860, 700, 330, 22, window, nullptr, app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Water adjacent", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                860, 728, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactWater)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"River adjacent", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                1015, 728, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactRiver)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Canal adjacent", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                860, 756, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactCanal)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Settlement endpoint", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                1015, 756, 170, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactEndpoint)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Connected Road", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                860, 784, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactRoad)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"River crossing", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
                1015, 784, 150, 24, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kGreenbeltFactCrossing)), app_instance, nullptr);
            manager_label(window, L"Farms", 860, 814, 45);
            manager_edit(window, kGreenbeltFactFarms, L"0", 905, 812, 55);
            manager_label(window, L"Size", 975, 814, 35);
            manager_edit(window, kGreenbeltFactSize, L"0", 1010, 812, 55);
            manager_label(window, L"Route", 1080, 814, 45);
            manager_edit(window, kGreenbeltFactRoute, L"0", 1125, 812, 65);
            const HWND settlement_combo = GetDlgItem(window, kGreenbeltSettlement);
            const int none_index = static_cast<int>(SendMessageW(settlement_combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(L"(none)")));
            SendMessageW(settlement_combo, CB_SETITEMDATA, none_index, 0);
            greenbelt_settlement_ids.clear();
            greenbelt_settlement_ids.reserve(kingdom.settlements.size());
            for (const auto& settlement : kingdom.settlements) {
                if (settlement.id.empty()) continue;
                greenbelt_settlement_ids.push_back(settlement.id);
                const auto label = widen(settlement.name) + L" [" + widen(settlement.id) + L"]";
                const int item_index = static_cast<int>(SendMessageW(settlement_combo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(label.c_str())));
                SendMessageW(settlement_combo, CB_SETITEMDATA, item_index,
                    static_cast<LPARAM>(greenbelt_settlement_ids.size()));
            }
            SendMessageW(settlement_combo, CB_SETCURSEL, none_index, 0);
            const HWND improvement_combo = GetDlgItem(window, kGreenbeltImprovement);
            SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(L"(choose an improvement)"));
            for (const auto& item : greenbelt_catalog) {
                std::wstring label = widen(item.name) + (item.third_party ? L" [3pp/source-specific]" : L"");
                SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(label.c_str()));
            }
            for (const auto& item : greenbelt_draft.custom_improvements) {
                const std::wstring label = widen(item.name) + L" [custom/manual]";
                SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(label.c_str()));
            }
            SendMessageW(improvement_combo, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(L"Custom Improvement..."));
            SendMessageW(improvement_combo, CB_SETCURSEL, 0, 0);
            update_greenbelt_alignment_status(window);
            load_greenbelt_form(window);
            set_greenbelt_alignment_controls_visible(window, false);
            RECT client{};
            GetClientRect(window, &client);
            greenbelt_popout_layout_width = client.right - client.left;
            update_greenbelt_popout_scrollbar(window);
            return 0;
        }
        case WM_PAINT:
            paint_greenbelt_popout(window);
            return 0;
        case WM_SIZE:
            layout_greenbelt_popout_tools(window);
            update_greenbelt_popout_scrollbar(window);
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        case WM_VSCROLL: {
            SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS};
            GetScrollInfo(window, SB_VERT, &info);
            int position = info.nPos;
            switch (LOWORD(wparam)) {
                case SB_LINEUP: position -= 40; break;
                case SB_LINEDOWN: position += 40; break;
                case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
                case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
                case SB_THUMBTRACK: position = info.nTrackPos; break;
                case SB_TOP: position = info.nMin; break;
                case SB_BOTTOM: position = info.nMax; break;
                default: break;
            }
            scroll_greenbelt_popout_to(window, position);
            return 0;
        }
        case WM_LBUTTONDOWN:
            greenbelt_popout_dragging = true;
            greenbelt_popout_drag_start = {static_cast<LONG>(static_cast<short>(LOWORD(lparam))),
                static_cast<LONG>(static_cast<short>(HIWORD(lparam)))};
            greenbelt_popout_drag_origin_x = greenbelt_popout_pan_x;
            greenbelt_popout_drag_origin_y = greenbelt_popout_pan_y;
            SetCapture(window);
            return 0;
        case WM_MOUSEMOVE:
            if (greenbelt_popout_dragging && (wparam & MK_LBUTTON)) {
                const LONG x = static_cast<LONG>(static_cast<short>(LOWORD(lparam)));
                const LONG y = static_cast<LONG>(static_cast<short>(HIWORD(lparam)));
                greenbelt_popout_pan_x = greenbelt_popout_drag_origin_x
                    + static_cast<double>(x - greenbelt_popout_drag_start.x);
                greenbelt_popout_pan_y = greenbelt_popout_drag_origin_y
                    + static_cast<double>(y - greenbelt_popout_drag_start.y);
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONUP:
            if (greenbelt_popout_dragging) {
                const LONG x = static_cast<LONG>(static_cast<short>(LOWORD(lparam)));
                const LONG y = static_cast<LONG>(static_cast<short>(HIWORD(lparam)));
                const bool click = std::abs(x - greenbelt_popout_drag_start.x) <= 3
                    && std::abs(y - greenbelt_popout_drag_start.y) <= 3;
                greenbelt_popout_dragging = false;
                ReleaseCapture();
                if (click) {
                    try {
                        handle_greenbelt_popout_click(window, lparam, false);
                    } catch (const std::exception& error) {
                        MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                    }
                }
            }
            return 0;
        case WM_LBUTTONDBLCLK:
            try {
                handle_greenbelt_popout_click(window, lparam, true);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
            }
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == kGreenbeltZoomIn) {
                greenbelt_popout_zoom = std::min(4.0, greenbelt_popout_zoom * 1.25);
                InvalidateRect(window, nullptr, FALSE);
            } else if (LOWORD(wparam) == kGreenbeltZoomOut) {
                greenbelt_popout_zoom = std::max(0.35, greenbelt_popout_zoom / 1.25);
                InvalidateRect(window, nullptr, FALSE);
            } else if (LOWORD(wparam) == kGreenbeltZoomFit) {
                greenbelt_popout_zoom = 1.0;
                greenbelt_popout_pan_x = 0.0;
                greenbelt_popout_pan_y = 0.0;
                InvalidateRect(window, nullptr, FALSE);
            } else if (LOWORD(wparam) == kGreenbeltAlignMode) {
                greenbelt_alignment_mode = IsDlgButtonChecked(window, kGreenbeltAlignMode) == BST_CHECKED;
                set_greenbelt_alignment_controls_visible(window, greenbelt_alignment_mode);
                if (greenbelt_alignment_mode)
                    update_greenbelt_alignment_status(window);
            } else if (LOWORD(wparam) == kGreenbeltPanLeft) {
                adjust_greenbelt_alignment(window, -1, 0, 0.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltPanRight) {
                adjust_greenbelt_alignment(window, 1, 0, 0.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltPanUp) {
                adjust_greenbelt_alignment(window, 0, -1, 0.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltPanDown) {
                adjust_greenbelt_alignment(window, 0, 1, 0.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltGrowWidth) {
                adjust_greenbelt_alignment(window, 0, 0, 1.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltShrinkWidth) {
                adjust_greenbelt_alignment(window, 0, 0, -1.0, 0.0);
            } else if (LOWORD(wparam) == kGreenbeltGrowHeight) {
                adjust_greenbelt_alignment(window, 0, 0, 0.0, 1.0);
            } else if (LOWORD(wparam) == kGreenbeltShrinkHeight) {
                adjust_greenbelt_alignment(window, 0, 0, 0.0, -1.0);
            } else if (LOWORD(wparam) == kGreenbeltResetPan) {
                greenbelt_popout_pan_x = 0.0;
                greenbelt_popout_pan_y = 0.0;
                InvalidateRect(window, nullptr, FALSE);
            } else if (LOWORD(wparam) == kGreenbeltApplyCalibration) {
                try {
                    apply_greenbelt_manual_calibration(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Alignment", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltApply) {
                try {
                    apply_greenbelt(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltHexList && HIWORD(wparam) == LBN_SELCHANGE) {
                try {
                    save_greenbelt_form(window);
                    greenbelt_active_index = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kGreenbeltHexList), LB_GETCURSEL, 0, 0));
                    load_greenbelt_form(window);
                    InvalidateRect(window, nullptr, FALSE);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltAddImprovement) {
                try {
                    add_greenbelt_improvement(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltRefreshPreview) {
                try {
                    save_greenbelt_form(window);
                    refresh_greenbelt_preview(window);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltImprovement && HIWORD(wparam) == CBN_SELCHANGE) {
                try {
                    const int selected = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kGreenbeltImprovement), CB_GETCURSEL, 0, 0));
                    const int custom_start = static_cast<int>(greenbelt_catalog.size()) + 1;
                    const int custom_end = custom_start
                        + static_cast<int>(greenbelt_draft.custom_improvements.size());
                    if (selected >= custom_start && selected < custom_end) {
                        save_greenbelt_form(window);
                        SendMessageW(GetDlgItem(window, kGreenbeltImprovement), CB_SETCURSEL, 0, 0);
                        open_greenbelt_custom_popup(window, selected - custom_start);
                    } else if (selected == custom_end) {
                        save_greenbelt_form(window);
                        SendMessageW(GetDlgItem(window, kGreenbeltImprovement), CB_SETCURSEL, 0, 0);
                        open_greenbelt_custom_popup(window);
                    } else {
                        save_greenbelt_form(window);
                        refresh_greenbelt_preview(window);
                    }
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltSettlement && HIWORD(wparam) == CBN_SELCHANGE) {
                try {
                    save_greenbelt_form(window);
                    refresh_greenbelt_preview(window);
                    InvalidateRect(window, nullptr, FALSE);
                } catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
                }
            } else if (LOWORD(wparam) == kGreenbeltPopoutClose) {
                DestroyWindow(window);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            if (greenbelt_custom_popup_window && IsWindow(greenbelt_custom_popup_window))
                DestroyWindow(greenbelt_custom_popup_window);
            greenbelt_popout_window = nullptr;
            greenbelt_settlement_ids.clear();
            greenbelt_popout_layout_width = 1250;
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK greenbelt_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 1400, 850);
        return 0;
    }
    switch (message) {
        case WM_PAINT:
            paint_greenbelt_map(window);
            return 0;
        case WM_CREATE:
            create_greenbelt_controls(window);
            update_greenbelt_scrollbar(window);
            return 0;
        case WM_SIZE:
            update_greenbelt_scrollbar(window);
            return 0;
        case WM_VSCROLL: {
            SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS | SIF_TRACKPOS};
            GetScrollInfo(window, SB_VERT, &info);
            int position = info.nPos;
            switch (LOWORD(wparam)) {
                case SB_LINEUP: position -= 40; break;
                case SB_LINEDOWN: position += 40; break;
                case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
                case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
                case SB_THUMBTRACK: position = info.nTrackPos; break;
                case SB_TOP: position = info.nMin; break;
                case SB_BOTTOM: position = info.nMax; break;
                default: return 0;
            }
            scroll_greenbelt_to(window, position);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            const int wheel_delta = GET_WHEEL_DELTA_WPARAM(wparam);
            scroll_greenbelt_to(window, greenbelt_scroll_y
                - (wheel_delta / WHEEL_DELTA) * 80);
            return 0;
        }
        case WM_LBUTTONDOWN:
            try {
                handle_greenbelt_map_click(window, lparam, false);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
            }
            return 0;
        case WM_LBUTTONDBLCLK:
            try {
                handle_greenbelt_map_click(window, lparam, true);
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
            }
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            try {
                if (id == kGreenbeltHexList && HIWORD(wparam) == LBN_SELCHANGE) {
                    save_greenbelt_form(window);
                    greenbelt_active_index = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kGreenbeltHexList), LB_GETCURSEL, 0, 0));
                    load_greenbelt_form(window);
                } else if (id == kGreenbeltOpenMap) {
                    open_greenbelt_popout(window);
                } else if (id == kGreenbeltSpecialList && HIWORD(wparam) == LBN_SELCHANGE) {
                    greenbelt_special_active_index = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kGreenbeltSpecialList), LB_GETCURSEL, 0, 0));
                    load_greenbelt_special_form(window);
                } else if (id == kGreenbeltSpecialSave) {
                    save_greenbelt_special_form(window);
                } else if (id == kGreenbeltSpecialRemove) {
                    remove_greenbelt_special(window);
                } else if (id == kGreenbeltCustomList && HIWORD(wparam) == LBN_SELCHANGE) {
                    greenbelt_custom_active_index = static_cast<int>(SendMessageW(
                        GetDlgItem(window, kGreenbeltCustomList), LB_GETCURSEL, 0, 0));
                    load_greenbelt_custom_form(window);
                } else if (id == kGreenbeltCustomSave) {
                    save_greenbelt_custom_form(window);
                } else if (id == kGreenbeltCustomRemove) {
                    remove_greenbelt_custom(window);
                } else if (id == kGreenbeltAddImprovement) {
                    add_greenbelt_improvement(window);
                } else if (id == kGreenbeltImprovement && HIWORD(wparam) == CBN_SELCHANGE) {
                    save_greenbelt_form(window);
                    refresh_greenbelt_preview(window);
                } else if (id == kGreenbeltSettlement && HIWORD(wparam) == CBN_SELCHANGE) {
                    save_greenbelt_form(window);
                    refresh_greenbelt_preview(window);
                    InvalidateRect(window, nullptr, FALSE);
                } else if (id == kGreenbeltApply) {
                    apply_greenbelt(window);
                } else if (id == kGreenbeltCancel) {
                    cancel_greenbelt(window);
                } else if (id == kGreenbeltClose) {
                    DestroyWindow(window);
                }
            } catch (const std::exception& error) {
                MessageBoxW(window, widen(error.what()).c_str(), L"Greenbelt Map", MB_OK | MB_ICONWARNING);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            if (greenbelt_popout_window && IsWindow(greenbelt_popout_window))
                DestroyWindow(greenbelt_popout_window);
            greenbelt_window = nullptr;
            greenbelt_scroll_y = 0;
            greenbelt_draft = {};
            greenbelt_catalog.clear();
            greenbelt_active_index = -1;
            greenbelt_special_active_index = -1;
            greenbelt_custom_active_index = -1;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

bool calendar_note_is_empty(const pkkm::CalendarNote& note) {
    return note.holiday.empty() && note.kingdom_upgrades.empty()
        && note.events.empty() && note.other.empty();
}

const pkkm::CalendarNote* find_calendar_note(const std::vector<pkkm::CalendarNote>& notes,
                                             const std::string& entry_id) {
    const auto found = std::find_if(notes.begin(), notes.end(), [&entry_id](const auto& note) {
        return note.entry_id == entry_id;
    });
    return found == notes.end() ? nullptr : &*found;
}

void load_calendar_entry(HWND window, int index) {
    const auto& entries = pkkm::calendar_template_entries();
    if (index < 0 || index >= static_cast<int>(entries.size())) return;
    const auto& entry = entries[static_cast<size_t>(index)];
    std::wstring title = L"Source row " + std::to_wstring(entry.source_row) + L" - ";
    if (!entry.year_marker.empty()) title += L"[" + widen(entry.year_marker) + L"] ";
    title += widen(entry.month);
    SetWindowTextW(GetDlgItem(window, kCalendarEntryTitle), title.c_str());
    const auto* note = find_calendar_note(calendar_note_draft, entry.id);
    set_manager_text(window, kCalendarHoliday, note ? widen(note->holiday) : L"");
    set_manager_text(window, kCalendarUpgrades, note ? widen(note->kingdom_upgrades) : L"");
    set_manager_text(window, kCalendarEvents, note ? widen(note->events) : L"");
    set_manager_text(window, kCalendarOther, note ? widen(note->other) : L"");
}

void store_calendar_form(HWND window) {
    const auto& entries = pkkm::calendar_template_entries();
    if (calendar_active_index < 0 || calendar_active_index >= static_cast<int>(entries.size())) return;
    const auto& entry = entries[static_cast<size_t>(calendar_active_index)];
    pkkm::CalendarNote note{entry.id, narrow(manager_text(window, kCalendarHoliday)),
        narrow(manager_text(window, kCalendarUpgrades)), narrow(manager_text(window, kCalendarEvents)),
        narrow(manager_text(window, kCalendarOther))};
    auto found = std::find_if(calendar_note_draft.begin(), calendar_note_draft.end(), [&entry](const auto& item) {
        return item.entry_id == entry.id;
    });
    if (calendar_note_is_empty(note)) {
        if (found != calendar_note_draft.end()) calendar_note_draft.erase(found);
    } else if (found == calendar_note_draft.end()) {
        calendar_note_draft.push_back(std::move(note));
    } else {
        *found = std::move(note);
    }
}

void create_calendar_controls(HWND window) {
    CreateWindowExW(0, L"STATIC",
        L"Partial source template: preserve listed order and literal year markers. Notes do not infer dates or advance turns.",
        WS_CHILD | WS_VISIBLE | SS_LEFT, 18, 10, 995, 28, window, nullptr, app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"Source month entries", WS_CHILD | WS_VISIBLE | SS_LEFT,
        20, 44, 290, 22, window, nullptr, app_instance, nullptr);
    CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY, 20, 68, 300, 570, window,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCalendarEntryList)), app_instance, nullptr);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
        350, 44, 650, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCalendarEntryTitle)), app_instance, nullptr);
    const auto add_note = [window](const wchar_t* label, int id, int y) {
        CreateWindowExW(0, L"STATIC", label, WS_CHILD | WS_VISIBLE | SS_LEFT,
            350, y, 650, 20, window, nullptr, app_instance, nullptr);
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            350, y + 22, 650, 96, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), app_instance, nullptr);
    };
    add_note(L"Holiday", kCalendarHoliday, 82);
    add_note(L"Kingdom Upgrades", kCalendarUpgrades, 207);
    add_note(L"Events", kCalendarEvents, 332);
    add_note(L"Other", kCalendarOther, 457);
    CreateWindowExW(0, L"BUTTON", L"Apply", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        712, 635, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCalendarApply)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE,
        810, 635, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCalendarCancel)), app_instance, nullptr);
    CreateWindowExW(0, L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
        908, 635, 88, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kCalendarClose)), app_instance, nullptr);
    const HWND list = GetDlgItem(window, kCalendarEntryList);
    const auto& entries = pkkm::calendar_template_entries();
    for (const auto& entry : entries) {
        std::wstring label = L"Row " + std::to_wstring(entry.source_row) + L" - ";
        if (!entry.year_marker.empty()) label += L"[" + widen(entry.year_marker) + L"] ";
        label += widen(entry.month);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
    if (!entries.empty()) {
        calendar_active_index = 0;
        SendMessageW(list, LB_SETCURSEL, 0, 0);
        load_calendar_entry(window, calendar_active_index);
    }
}

void apply_calendar_notes(HWND window) {
    store_calendar_form(window);
    std::vector<pkkm::CalendarNote> updated;
    for (const auto& entry : pkkm::calendar_template_entries()) {
        if (const auto* note = find_calendar_note(calendar_note_draft, entry.id))
            if (!calendar_note_is_empty(*note)) updated.push_back(*note);
    }
    const auto equal_note = [](const auto& left, const auto& right) {
        return left.entry_id == right.entry_id && left.holiday == right.holiday
            && left.kingdom_upgrades == right.kingdom_upgrades && left.events == right.events
            && left.other == right.other;
    };
    const bool unchanged = updated.size() == kingdom.calendar_notes.size()
        && std::equal(updated.begin(), updated.end(), kingdom.calendar_notes.begin(), equal_note);
    if (!unchanged) {
        pkkm::Kingdom candidate = kingdom;
        candidate.calendar_notes = updated;
        pkkm::validate(candidate);
        kingdom.calendar_notes = std::move(updated);
        dirty = true;
        calendar_note_draft = kingdom.calendar_notes;
        const HWND owner = GetWindow(window, GW_OWNER);
        if (owner) refresh(GetDlgItem(owner, kDisplay));
    }
}

void cancel_calendar_notes(HWND window) {
    calendar_note_draft = kingdom.calendar_notes;
    if (calendar_active_index >= 0) load_calendar_entry(window, calendar_active_index);
}

LRESULT CALLBACK calendar_tracker_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 760, 560);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            create_calendar_controls(window);
            return 0;
        case WM_COMMAND: {
            const int id = LOWORD(wparam);
            if (id == kCalendarEntryList && HIWORD(wparam) == LBN_SELCHANGE) {
                const int selected = static_cast<int>(SendMessageW(
                    GetDlgItem(window, kCalendarEntryList), LB_GETCURSEL, 0, 0));
                if (selected >= 0 && selected != calendar_active_index) {
                    store_calendar_form(window);
                    calendar_active_index = selected;
                    load_calendar_entry(window, selected);
                }
            } else if (id == kCalendarApply) {
                try { apply_calendar_notes(window); }
                catch (const std::exception& error) {
                    MessageBoxW(window, widen(error.what()).c_str(), L"Calendar notes", MB_OK | MB_ICONWARNING);
                }
            } else if (id == kCalendarCancel) {
                cancel_calendar_notes(window);
            } else if (id == kCalendarClose) {
                DestroyWindow(window);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            calendar_window = nullptr;
            calendar_note_draft.clear();
            calendar_active_index = -1;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK turn_checklist_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 1010, 520);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            create_turn_checklist_controls(window);
            capture_turn_checklist_layout(window);
            layout_turn_checklist_controls(window);
            refresh_turn_transition_preview(window);
            refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
            SetWindowTextW(window, (L"Turn Checklist - Turn " + std::to_wstring(kingdom.turn)).c_str());
            return 0;
        case WM_SIZE:
            layout_turn_checklist_controls(window);
            return 0;
        case WM_COMMAND:
            try {
            if (LOWORD(wparam) >= kChecklistControlBase
                && LOWORD(wparam) < kChecklistControlBase + static_cast<int>(checklist_controls.size())
                && HIWORD(wparam) == BN_CLICKED) {
                checklist_review_index = -1;
                const auto index = static_cast<std::size_t>(LOWORD(wparam) - kChecklistControlBase);
                if (index < checklist_step_ids.size()
                    && SendMessageW(checklist_controls[index], BM_GETCHECK, 0, 0) == BST_CHECKED) {
                    checklist_skipped_step_ids.erase(
                        std::remove(checklist_skipped_step_ids.begin(), checklist_skipped_step_ids.end(), checklist_step_ids[index]),
                        checklist_skipped_step_ids.end());
                }
                refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
            } else if (LOWORD(wparam) == kChecklistCompleteCurrent)
                complete_current_turn_checklist_step(window);
            else if (LOWORD(wparam) == kChecklistSkipCurrent)
                skip_current_turn_checklist_step(window);
            else if (LOWORD(wparam) == kChecklistBack)
                return_to_previous_turn_checklist_step(window);
            else if (LOWORD(wparam) == kChecklistOpenActions)
                open_turn_actions_from_checklist(window);
            else if (LOWORD(wparam) == kChecklistTurnRules)
                open_turn_rules_window(window);
            else if (LOWORD(wparam) == kChecklistApplyProgress)
                apply_turn_checklist(window, false);
            else if (LOWORD(wparam) == kChecklistEventLastTurn && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kChecklistEventLastTurn))
                refresh_turn_transition_preview(window);
            else if (LOWORD(wparam) == kChecklistApply) advance_to_next_turn_from_checklist(window);
            else if (LOWORD(wparam) == kChecklistCancel) {
                checklist_review_index = -1;
                refresh_turn_checklist_controls();
                const auto record = std::find_if(kingdom.turn_progress.begin(), kingdom.turn_progress.end(),
                    [](const auto& progress) { return progress.turn == kingdom.turn; });
                checklist_skipped_step_ids = record == kingdom.turn_progress.end()
                    ? std::vector<std::string>{} : record->skipped_step_ids;
                CheckDlgButton(window, kChecklistEventLastTurn, BST_UNCHECKED);
                refresh_turn_transition_preview(window);
                refresh_turn_checklist_guidance(window);
                refresh_turn_checklist_phase_summary(window);
            }
            else if (LOWORD(wparam) == kChecklistClose) DestroyWindow(window);
            } catch (const std::exception& error) {
                // A failed repaint must not replace the command failure or
                // allow an exception to escape the Win32 window procedure.
                try {
                    refresh_turn_checklist_guidance(window);
                    refresh_turn_checklist_phase_summary(window);
                } catch (...) {}
                MessageBoxW(window, widen(error.what()).c_str(), L"Turn checklist", MB_OK | MB_ICONWARNING);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            checklist_window = nullptr;
            checklist_review_index = -1;
            checklist_controls.clear();
            checklist_step_ids.clear();
            checklist_skipped_step_ids.clear();
            checklist_layout_rects.clear();
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK editor_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 760, 520);
        return 0;
    }
    switch (message) {
        case WM_CREATE:
            create_editor_controls(window);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == kEditorApply) apply_editor(window);
            else if (LOWORD(wparam) == kEditorCancel) cancel_editor();
            else if (LOWORD(wparam) == kEditorClose) DestroyWindow(window);
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            editor_window = nullptr;
            const HWND owner = GetWindow(window, GW_OWNER);
            if (owner && IsWindow(owner)) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK main_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO) {
        set_minimum_track_size(lparam, 700, 500);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            HMENU menu = CreateMenu();
            HMENU file = CreatePopupMenu();
            AppendMenuW(file, MF_STRING, kNew, L"New");
            AppendMenuW(file, MF_STRING, kOpen, L"Open...");
            AppendMenuW(file, MF_STRING, kSave, L"Save");
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"File");
            HMENU manager = CreatePopupMenu();
            AppendMenuW(manager, MF_STRING, kEditInputs, L"Edit Inputs...");
            AppendMenuW(manager, MF_STRING, kManageSettlements, L"Manage Settlements...");
            AppendMenuW(manager, MF_STRING, kTurnChecklist, L"Turn Checklist...");

            AppendMenuW(manager, MF_STRING, kCalendarTracker, L"Calendar Notes...");
            AppendMenuW(manager, MF_STRING, kGreenbeltMap, L"Greenbelt Map Editor...");
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(manager), L"Kingdom Manager");
            SetMenu(window, menu);
            CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
                24, 24, 720, 520, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kDisplay)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Advance Turn...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                24, 555, 150, 30, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAdvanceTurn)), app_instance, nullptr);
            refresh(GetDlgItem(window, kDisplay));
            return 0;
        }
        case WM_COMMAND:
            command(window, LOWORD(wparam));
            return 0;
        case WM_CLOSE:
            if (dashboard_confirmation_active) return 0;
            DestroyWindow(window);
            return 0;
        case WM_DESTROY: {
            if (manual_stock_window && IsWindow(manual_stock_window)) DestroyWindow(manual_stock_window);
            if (editor_window && IsWindow(editor_window)) DestroyWindow(editor_window);
            if (settlement_window && IsWindow(settlement_window)) DestroyWindow(settlement_window);
            if (checklist_window && IsWindow(checklist_window)) DestroyWindow(checklist_window);
            if (action_window && IsWindow(action_window)) DestroyWindow(action_window);
            if (turn_rules_window && IsWindow(turn_rules_window)) DestroyWindow(turn_rules_window);
            if (calendar_window && IsWindow(calendar_window)) DestroyWindow(calendar_window);
            if (greenbelt_window && IsWindow(greenbelt_window)) DestroyWindow(greenbelt_window);
            if (army_window && IsWindow(army_window)) DestroyWindow(army_window);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

LRESULT CALLBACK manual_stock_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_GETMINMAXINFO && manual_stock_scroll_enabled) {
        const bool wondrous_reference = manual_stock_target_snapshot.audit
            && manual_stock_target_snapshot.audit->category == "Wondrous items";
        set_minimum_track_size(lparam,
            wondrous_reference ? manual_stock_reference_window_width(window) : 680, 420);
        return 0;
    }
    switch (message) {
        case WM_CREATE: {
            const bool eyes_reference = manual_stock_target_snapshot.audit
                && manual_stock_target_snapshot.audit->category == "Wondrous items";
            const bool weapon_reference = manual_stock_target_snapshot.state == "manual_resolution"
                && manual_stock_target_snapshot.audit
                && manual_stock_target_snapshot.audit->category == "Weapons"
                && manual_stock_target_snapshot.audit->source_profile == "d20pfsrd-all-captured"
                && manual_stock_target_snapshot.source_table == "Weapons"
                && (manual_stock_target_snapshot.tier == "minor" || manual_stock_target_snapshot.tier == "medium"
                    || manual_stock_target_snapshot.tier == "major")
                && (manual_stock_target_snapshot.audit->variant == "lesser"
                    || manual_stock_target_snapshot.audit->variant == "greater");
            const bool armor_reference = manual_stock_target_snapshot.state == "manual_resolution"
                && manual_stock_target_snapshot.audit
                && manual_stock_target_snapshot.audit->category == "Armor and shields"
                && manual_stock_target_snapshot.audit->source_profile == "d20pfsrd-all-captured"
                && manual_stock_target_snapshot.source_table == "Armor and shields"
                && (manual_stock_target_snapshot.tier == "minor" || manual_stock_target_snapshot.tier == "medium"
                    || manual_stock_target_snapshot.tier == "major")
                && (manual_stock_target_snapshot.audit->variant == "lesser"
                    || manual_stock_target_snapshot.audit->variant == "greater");
            const bool type_reference = eyes_reference
                && manual_stock_target_snapshot.state == "manual_resolution";
            const int resolution_top = type_reference ? 6120
                : (armor_reference ? 365 : (eyes_reference ? 268 : (weapon_reference ? 470 : 169)));
            const wchar_t* guidance = type_reference
                ? L"Pending Wondrous references are read-only; resolve stock manually below."
                : (armor_reference
                    ? L"Lesser-minor armor and greater-minor, medium, or major specific d100. Shield routing may be unresolved; the saved parent d100 remains fixed. Preview is read-only."
                    : (weapon_reference
                    ? L"Specific-weapon tables: all tiers; other branches remain manual. Preview is read-only."
                    : (eyes_reference
                    ? L"Pending eyes reference. Select a table and d100; no stock routing occurs."
                    : L"Preview spell level or rod; stock stays pending.")));
            CreateWindowExW(0, L"STATIC", guidance,
                WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 16,
                armor_reference ? 640 : ((eyes_reference || weapon_reference) ? 680 : 470),
                armor_reference ? 34 : 24,
                window, nullptr, app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"Roll", WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 52, 45, 22, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSpellRollLabel)), app_instance, nullptr);
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                70, 49, 70, 24, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSpellRoll)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Preview d100", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                155, 47, 125, 28, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSpellRun)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Stage Roll", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_DISABLED,
                290, 47, 110, 28, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockStageRoll)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"No preview requested.", WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 88, 470, 22, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSpellPreview)), app_instance, nullptr);
            CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 116, 470, 44, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSpellStatus)), app_instance, nullptr);
            if (weapon_reference) {
                manager_label(window, L"Specific-weapon nested d100 (optional)", 20, 176, 270);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    300, 172, 90, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWeaponRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview weapon", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    410, 170, 150, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWeaponPreview)), app_instance, nullptr);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"Enter a nested d100, or leave blank for the parent branch.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                    20, 208, 640, 240, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWeaponStatus)), app_instance, nullptr);
            }
            if (armor_reference) {
                CreateWindowExW(0, L"STATIC", L"Armor parent reference - all tiers (read-only)",
                    WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 54, 640, 22, window,
                    nullptr, app_instance, nullptr);
                manager_label(window, L"Choice", 20, 87, 70);
                const HWND choice = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    95, 82, 135, 120, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockArmorChoice)), app_instance, nullptr);
                SendMessageW(choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Armor"));
                SendMessageW(choice, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Shield"));
                SendMessageW(choice, CB_SETCURSEL, 0, 0);
                manager_label(window, L"Specific d100 (optional)", 245, 87, 155);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                    WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    405, 82, 80, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockArmorRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Armor", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    500, 80, 145, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockArmorPreview)), app_instance, nullptr);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"No preview requested.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | WS_TABSTOP,
                    20, 118, 640, 230, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockArmorStatus)), app_instance, nullptr);
                for (int id : {kManualStockSpellRoll, kManualStockSpellRun, kManualStockStageRoll,
                        kManualStockSpellPreview, kManualStockSpellStatus, kManualStockSpellRollLabel})
                    ShowWindow(GetDlgItem(window, id), SW_HIDE);
            }
            if (type_reference) {
                manager_value(window, kManualStockWondrousRollLabel, L"Type d100", 20, 51, 100);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1",
                    WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    125, 48, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWondrousRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Wondrous Type",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    205, 46, 220, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWondrousPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Enter a roll from 1 to 100.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 84, 620, 220, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWondrousStatus)), app_instance, nullptr);
                manager_label(window, L"Belt table", 20, 315, 100);
                const HWND belt_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 312, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBeltTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(belt_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                SendMessageW(belt_tier, CB_SETCURSEL, 0, 0);
                manager_label(window, L"d100", 350, 315, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 312, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBeltRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Belt table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 310, 155, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBeltPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Select a Belt table and d100.", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 348, 620, 360, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBeltStatus)), app_instance, nullptr);
                manager_label(window, L"Body table", 20, 719, 100);
                const HWND body_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 716, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBodyTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(body_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                SendMessageW(body_tier, CB_SETCURSEL, 0, 0);
                manager_label(window, L"d100", 350, 719, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 716, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBodyRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Body table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 714, 180, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBodyPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Select a Body table and d100.", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 752, 620, 360, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockBodyStatus)), app_instance, nullptr);
                manager_label(window, L"Chest table", 20, 1123, 100);
                const HWND chest_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 1120, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockChestTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(chest_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 1123, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 1120, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockChestRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Chest table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 1118, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockChestPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Select a Chest table and d100.", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 1156, 620, 520, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockChestStatus)), app_instance, nullptr);
                manager_label(window, L"Head table", 20, 1691, 100);
                const HWND head_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 1688, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHeadTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(head_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 1691, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 1688, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHeadRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Head table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 1686, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHeadPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Head table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 1724, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHeadStatus)), app_instance, nullptr);
                manager_label(window, L"Feet table", 20, 2291, 100);
                const HWND feet_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 2288, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockFeetTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(feet_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 2291, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 2288, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockFeetRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Feet table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 2286, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockFeetPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Feet table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, 2324, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockFeetStatus)), app_instance, nullptr);
                manager_label(window, L"Neck table", 20, 2899, 100);
                const HWND neck_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 2896, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockNeckTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(neck_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 2899, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 2896, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockNeckRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Neck table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 2894, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockNeckPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Neck table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 20, 2932, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockNeckStatus)), app_instance, nullptr);
                manager_label(window, L"Shoulders table", 20, 3499, 100);
                const HWND shoulders_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 3496, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockShouldersTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(shoulders_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 3499, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 3496, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockShouldersRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Shoulders table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 3494, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockShouldersPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Shoulders table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 20, 3532, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockShouldersStatus)), app_instance, nullptr);
                manager_label(window, L"Hand table", 20, 4099, 100);
                const HWND hand_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 4096, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHandTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(hand_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 4099, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 4096, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHandRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Hand table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 4094, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHandPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Hand table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 20, 4132, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockHandStatus)), app_instance, nullptr);
                manager_label(window, L"Wrists table", 20, 4699, 100);
                const HWND wrists_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 4696, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWristsTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(wrists_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 4699, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 4696, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWristsRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Wrists table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 4694, 190, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWristsPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Wrists table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 20, 4732, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockWristsStatus)), app_instance, nullptr);
                manager_label(window, L"Slotless table", 20, 5299, 100);
                const HWND slotless_tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, 5296, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSlotlessTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(slotless_tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                manager_label(window, L"d100", 350, 5299, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, 5296, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSlotlessRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview Slotless table", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, 5294, 208, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSlotlessPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Choose a Slotless table and enter a d100 result.",
                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 20, 5332, 620, 560, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockSlotlessStatus)), app_instance, nullptr);
            }
            if (eyes_reference) {
                const int eyes_row_top = type_reference ? 5904 : 48;
                const int eyes_status_top = type_reference ? 5940 : 84;
                manager_label(window, L"Eyes table", 20, eyes_row_top + 3, 100);
                const HWND tier = CreateWindowExW(0, L"COMBOBOX", L"",
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                    125, eyes_row_top, 210, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockEyesTier)), app_instance, nullptr);
                for (const wchar_t* label : {L"Lesser Minor", L"Greater Minor", L"Lesser Medium",
                        L"Greater Medium", L"Lesser Major", L"Greater Major"})
                    SendMessageW(tier, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                SendMessageW(tier, CB_SETCURSEL, 0, 0);
                manager_label(window, L"d100", 350, eyes_row_top + 3, 45);
                CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | WS_TABSTOP,
                    395, eyes_row_top, 65, 24, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockEyesRoll)), app_instance, nullptr);
                CreateWindowExW(0, L"BUTTON", L"Preview reference", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                    470, eyes_row_top - 2, 155, 28, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockEyesPreview)), app_instance, nullptr);
                CreateWindowExW(0, L"EDIT", L"Select a tier and roll.", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
                    20, eyes_status_top, 620, 170, window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockEyesStatus)), app_instance, nullptr);
                for (int id : {kManualStockSpellRoll, kManualStockSpellRun, kManualStockStageRoll,
                        kManualStockSpellPreview, kManualStockSpellStatus, kManualStockSpellRollLabel})
                    ShowWindow(GetDlgItem(window, id), SW_HIDE);
                SetWindowPos(window, nullptr, 0, 0, manual_stock_reference_window_width(window), type_reference ? 720 : 475,
                    SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
            manager_label(window, L"Item name", 20, resolution_top, 100);
            manager_edit(window, kManualStockName, L"", 130, resolution_top, 340);
            manager_label(window, L"Price gp (opt.)", 20, resolution_top + 32, 120);
            manager_edit(window, kManualStockPrice, L"", 145, resolution_top + 32, 140);
            manager_label(window, L"Provenance", 20, resolution_top + 64, 100);
            manager_edit(window, kManualStockProvenance, L"", 130, resolution_top + 64, 340);
            for (int id : {kManualStockName, kManualStockPrice, kManualStockProvenance}) {
                const HWND input = GetDlgItem(window, id);
                SetWindowLongPtrW(input, GWL_STYLE, GetWindowLongPtrW(input, GWL_STYLE) | WS_TABSTOP);
            }
            CreateWindowExW(0, L"BUTTON", L"Stage Resolution", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                225, resolution_top + 100, 150, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockCommit)), app_instance, nullptr);
            CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                385, resolution_top + 100, 85, 28, window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kManualStockCancel)), app_instance, nullptr);
            if (type_reference || armor_reference) {
                const HWND status = GetDlgItem(window, kManualStockSpellStatus);
                SetWindowPos(status, nullptr, 20, resolution_top + 140, 620, 60,
                    SWP_NOZORDER | SWP_NOACTIVATE);
                SetWindowTextW(status, L"");
                ShowWindow(status, SW_SHOWNA);
            }
            if (type_reference || armor_reference) update_manual_stock_scrollbar(window);
            manual_stock_previewed_rod.reset();
            if (manual_stock_target_snapshot.audit && manual_stock_target_snapshot.audit->metamagic_rod) {
                const auto& recorded = *manual_stock_target_snapshot.audit->metamagic_rod;
                set_manager_text(window, kManualStockSpellRoll, std::to_wstring(recorded.roll));
                set_manager_text(window, kManualStockSpellPreview,
                    L"Recorded: " + widen(recorded.outcome) + L" | pending");
                set_manager_text(window, kManualStockSpellStatus,
                    widen(recorded.capture.verification_status + " | " + recorded.capture.source_code +
                        std::string(1, char(13)) + char(10) + recorded.capture.source_url));
                EnableWindow(GetDlgItem(window, kManualStockSpellRoll), FALSE);
                EnableWindow(GetDlgItem(window, kManualStockSpellRun), FALSE);
            }
            SetTimer(window, 1, 500, nullptr);
            return 0;
        }
        case WM_SIZE:
            if (manual_stock_scroll_enabled) {
                update_manual_stock_scrollbar(window);
                return 0;
            }
            break;
        case WM_VSCROLL:
            if (manual_stock_scroll_enabled) {
                SCROLLINFO info{sizeof(info), SIF_ALL};
                GetScrollInfo(window, SB_VERT, &info);
                int position = manual_stock_scroll_y;
                switch (LOWORD(wparam)) {
                    case SB_LINEUP: position -= 24; break;
                    case SB_LINEDOWN: position += 24; break;
                    case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
                    case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK: position = info.nTrackPos; break;
                    case SB_TOP: position = 0; break;
                    case SB_BOTTOM: position = info.nMax; break;
                    default: return 0;
                }
                scroll_manual_stock_to(window, position);
                return 0;
            }
            break;
        case WM_MOUSEWHEEL:
            if (manual_stock_scroll_enabled) {
                const int notches = GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA;
                scroll_manual_stock_to(window, manual_stock_scroll_y - notches * 48);
                return 0;
            }
            break;
        case WM_TIMER:
            if (!validate_manual_stock_preview_context()) {
                manual_stock_previewed_rod.reset();
                EnableWindow(GetDlgItem(window, kManualStockStageRoll), FALSE);
                set_manager_text(window, kManualStockSpellPreview, L"Preview invalidated.");
                set_manager_text(window, kManualStockSpellStatus,
                    L"Settlement, stock selection, profile, or unsaved form changed. Reopen the preview.");
                if (GetDlgItem(window, kManualStockEyesStatus))
                    set_manager_text(window, kManualStockEyesStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockWondrousStatus))
                    set_manager_text(window, kManualStockWondrousStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockBeltStatus))
                    set_manager_text(window, kManualStockBeltStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockBodyStatus))
                    set_manager_text(window, kManualStockBodyStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockChestStatus))
                    set_manager_text(window, kManualStockChestStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockHeadStatus))
                    set_manager_text(window, kManualStockHeadStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockFeetStatus))
                    set_manager_text(window, kManualStockFeetStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockNeckStatus))
                    set_manager_text(window, kManualStockNeckStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockShouldersStatus))
                    set_manager_text(window, kManualStockShouldersStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockHandStatus))
                    set_manager_text(window, kManualStockHandStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockWristsStatus))
                    set_manager_text(window, kManualStockWristsStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockSlotlessStatus))
                    set_manager_text(window, kManualStockSlotlessStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockWeaponStatus))
                    set_manager_text(window, kManualStockWeaponStatus,
                        L"Preview invalidated. Settlement, stock selection, or unsaved form changed.");
                if (GetDlgItem(window, kManualStockArmorStatus)) {
                    set_manager_text(window, kManualStockArmorStatus,
                        L"Preview unavailable: Settlement, stock selection, or unsaved form changed. Reopen the preview.");
                    EnableWindow(GetDlgItem(window, kManualStockArmorPreview), FALSE);
                }
                KillTimer(window, 1);
                manual_stock_preview_context_ready = false;
            }
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == kManualStockSpellRoll && HIWORD(wparam) == EN_CHANGE &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockSpellRoll)) {
                manual_stock_previewed_rod.reset();
                if (GetDlgItem(window, kManualStockStageRoll))
                    EnableWindow(GetDlgItem(window, kManualStockStageRoll), FALSE);
                if (GetDlgItem(window, kManualStockSpellPreview))
                    set_manager_text(window, kManualStockSpellPreview, L"Roll changed; preview again.");
                if (GetDlgItem(window, kManualStockSpellStatus))
                    set_manager_text(window, kManualStockSpellStatus, L"");
            } else if (LOWORD(wparam) == kManualStockSpellRun && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockSpellRun))
                preview_manual_stock_spell(window);
            else if ((LOWORD(wparam) == kManualStockEyesTier && HIWORD(wparam) == CBN_SELCHANGE &&
                    reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockEyesTier)) ||
                (LOWORD(wparam) == kManualStockEyesRoll && HIWORD(wparam) == EN_CHANGE &&
                    reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockEyesRoll)))
                set_manager_text(window, kManualStockEyesStatus, L"Inputs changed; preview again.");
            else if (LOWORD(wparam) == kManualStockEyesPreview && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockEyesPreview))
                preview_manual_stock_eyes(window);
            else if (GetDlgItem(window, kManualStockWondrousRoll)
                && LOWORD(wparam) == kManualStockWondrousRoll && HIWORD(wparam) == EN_CHANGE
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWondrousRoll))
                set_manager_text(window, kManualStockWondrousStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockWondrousPreview)
                && LOWORD(wparam) == kManualStockWondrousPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWondrousPreview))
                preview_manual_stock_wondrous(window);
            else if ((LOWORD(wparam) == kManualStockBeltTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBeltTier))
                || (LOWORD(wparam) == kManualStockBeltRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBeltRoll)))
                set_manager_text(window, kManualStockBeltStatus, L"Inputs changed; preview again.");
            else if (LOWORD(wparam) == kManualStockBeltPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBeltPreview))
                preview_manual_stock_belt(window);
            else if ((LOWORD(wparam) == kManualStockBodyTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBodyTier))
                || (LOWORD(wparam) == kManualStockBodyRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBodyRoll)))
                set_manager_text(window, kManualStockBodyStatus, L"Inputs changed; preview again.");
            else if (LOWORD(wparam) == kManualStockBodyPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockBodyPreview))
                preview_manual_stock_body(window);
            else if ((LOWORD(wparam) == kManualStockChestTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockChestTier))
                || (LOWORD(wparam) == kManualStockChestRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockChestRoll)))
                set_manager_text(window, kManualStockChestStatus, L"Inputs changed; preview again.");
            else if (LOWORD(wparam) == kManualStockChestPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockChestPreview))
                preview_manual_stock_chest(window);
            else if ((GetDlgItem(window, kManualStockHeadTier)
                    && LOWORD(wparam) == kManualStockHeadTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHeadTier))
                || (GetDlgItem(window, kManualStockHeadRoll)
                    && LOWORD(wparam) == kManualStockHeadRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHeadRoll)))
                set_manager_text(window, kManualStockHeadStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockHeadPreview)
                && LOWORD(wparam) == kManualStockHeadPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHeadPreview))
                preview_manual_stock_head(window);
            else if ((GetDlgItem(window, kManualStockFeetTier)
                    && LOWORD(wparam) == kManualStockFeetTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockFeetTier))
                || (GetDlgItem(window, kManualStockFeetRoll)
                    && LOWORD(wparam) == kManualStockFeetRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockFeetRoll)))
                set_manager_text(window, kManualStockFeetStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockFeetPreview)
                && LOWORD(wparam) == kManualStockFeetPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockFeetPreview))
                preview_manual_stock_feet(window);
            else if ((GetDlgItem(window, kManualStockNeckTier)
                    && LOWORD(wparam) == kManualStockNeckTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockNeckTier))
                || (GetDlgItem(window, kManualStockNeckRoll)
                    && LOWORD(wparam) == kManualStockNeckRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockNeckRoll)))
                set_manager_text(window, kManualStockNeckStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockNeckPreview)
                && LOWORD(wparam) == kManualStockNeckPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockNeckPreview))
                preview_manual_stock_neck(window);
            else if ((GetDlgItem(window, kManualStockShouldersTier)
                    && LOWORD(wparam) == kManualStockShouldersTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockShouldersTier))
                || (GetDlgItem(window, kManualStockShouldersRoll)
                    && LOWORD(wparam) == kManualStockShouldersRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockShouldersRoll)))
                set_manager_text(window, kManualStockShouldersStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockShouldersPreview)
                && LOWORD(wparam) == kManualStockShouldersPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockShouldersPreview))
                preview_manual_stock_shoulders(window);
            else if ((GetDlgItem(window, kManualStockHandTier)
                    && LOWORD(wparam) == kManualStockHandTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHandTier))
                || (GetDlgItem(window, kManualStockHandRoll)
                    && LOWORD(wparam) == kManualStockHandRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHandRoll)))
                set_manager_text(window, kManualStockHandStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockHandPreview)
                && LOWORD(wparam) == kManualStockHandPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockHandPreview))
                preview_manual_stock_hand(window);
            else if ((GetDlgItem(window, kManualStockWristsTier)
                    && LOWORD(wparam) == kManualStockWristsTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWristsTier))
                || (GetDlgItem(window, kManualStockWristsRoll)
                    && LOWORD(wparam) == kManualStockWristsRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWristsRoll)))
                set_manager_text(window, kManualStockWristsStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockWristsPreview)
                && LOWORD(wparam) == kManualStockWristsPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWristsPreview))
                preview_manual_stock_wrists(window);
            else if ((GetDlgItem(window, kManualStockSlotlessTier)
                    && LOWORD(wparam) == kManualStockSlotlessTier && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockSlotlessTier))
                || (GetDlgItem(window, kManualStockSlotlessRoll)
                    && LOWORD(wparam) == kManualStockSlotlessRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockSlotlessRoll)))
                set_manager_text(window, kManualStockSlotlessStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockSlotlessPreview)
                && LOWORD(wparam) == kManualStockSlotlessPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockSlotlessPreview))
                preview_manual_stock_slotless(window);
            else if (GetDlgItem(window, kManualStockWeaponRoll)
                && LOWORD(wparam) == kManualStockWeaponRoll && HIWORD(wparam) == EN_CHANGE
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWeaponRoll))
                set_manager_text(window, kManualStockWeaponStatus, L"Inputs changed; preview again.");
            else if (GetDlgItem(window, kManualStockWeaponPreview)
                && LOWORD(wparam) == kManualStockWeaponPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockWeaponPreview))
                preview_manual_stock_weapon(window);
            else if ((GetDlgItem(window, kManualStockArmorChoice)
                    && LOWORD(wparam) == kManualStockArmorChoice && HIWORD(wparam) == CBN_SELCHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockArmorChoice))
                || (GetDlgItem(window, kManualStockArmorRoll)
                    && LOWORD(wparam) == kManualStockArmorRoll && HIWORD(wparam) == EN_CHANGE
                    && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockArmorRoll)))
                invalidate_manual_stock_preview(window);
            else if (GetDlgItem(window, kManualStockArmorPreview)
                && LOWORD(wparam) == kManualStockArmorPreview && HIWORD(wparam) == BN_CLICKED
                && reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockArmorPreview))
                preview_manual_stock_armor(window);
            else if (LOWORD(wparam) == kManualStockStageRoll && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockStageRoll)) {
                try {
                    if (!validate_manual_stock_preview_context()) {
                        manual_stock_previewed_rod.reset();
                        EnableWindow(GetDlgItem(window, kManualStockStageRoll), FALSE);
                        throw std::invalid_argument("Settlement or stock changed; reopen the window.");
                    }
                    if (!manual_stock_previewed_rod || parse_integer(manager_text(window, kManualStockSpellRoll)) != manual_stock_previewed_rod->roll)
                        throw std::invalid_argument("Preview the current rod roll first.");
                    if (!manager_text(window, kManualStockName).empty() || !manager_text(window, kManualStockPrice).empty()
                        || !manager_text(window, kManualStockProvenance).empty())
                        throw std::invalid_argument("Clear or separately stage the typed item fields first.");
                    auto candidate = kingdom;
                    candidate.settlements = settlement_draft;
                    pkkm::record_metamagic_rod_roll(candidate, manual_stock_settlement_id,
                        manual_stock_target_snapshot.tier, manual_stock_target_snapshot.slot_index,
                        pkkm::load_magic_item_tables(), pkkm::load_metamagic_rod_tables(),
                        manual_stock_previewed_rod->roll, manual_stock_document_snapshot);
                    const auto& result = candidate.settlements[static_cast<std::size_t>(manual_stock_settlement_index)]
                        .random_magic_item_stock[static_cast<std::size_t>(manual_stock_stock_index)].audit->metamagic_rod;
                    if (!result || !(*result == *manual_stock_previewed_rod)) {
                        manual_stock_previewed_rod.reset();
                        EnableWindow(GetDlgItem(window, kManualStockStageRoll), FALSE);
                        set_manager_text(window, kManualStockSpellPreview, L"Preview invalidated.");
                        throw std::invalid_argument("Captured tables changed since preview; preview again.");
                    }
                    settlement_draft[static_cast<std::size_t>(manual_stock_settlement_index)] =
                        std::move(candidate.settlements[static_cast<std::size_t>(manual_stock_settlement_index)]);
                } catch (const std::exception& error) {
                    set_manager_text(window, kManualStockSpellStatus, L"Roll not staged: " + widen(error.what()));
                    return 0;
                }
                const HWND owner = settlement_window;
                DestroyWindow(window);
                if (owner && IsWindow(owner)) {
                    refresh_magic_stock_list(owner);
                    SetWindowTextW(owner, L"Manage Settlements - Roll staged; Apply, then Save");
                }
            }
            else if (LOWORD(wparam) == IDCANCEL && HIWORD(wparam) == 0 && lparam == 0)
                DestroyWindow(window);
            else if (LOWORD(wparam) == kManualStockCancel && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockCancel)) DestroyWindow(window);
            else if (LOWORD(wparam) == kManualStockCommit && HIWORD(wparam) == BN_CLICKED &&
                reinterpret_cast<HWND>(lparam) == GetDlgItem(window, kManualStockCommit)) {
                try {
                    if (!validate_manual_stock_preview_context())
                        throw std::invalid_argument("Settlement or stock changed. Reopen the resolution window.");
                    const auto name = narrow(manager_text(window, kManualStockName));
                    const auto provenance = narrow(manager_text(window, kManualStockProvenance));
                    const auto price_text = manager_text(window, kManualStockPrice);
                    std::optional<int> price;
                    if (!price_text.empty()) price = parse_integer(price_text);
                    auto candidate = kingdom;
                    pkkm::resolve_manual_magic_item_stock(candidate, manual_stock_settlement_id,
                        manual_stock_target_snapshot.tier, manual_stock_target_snapshot.slot_index,
                        name, price, provenance);
                    settlement_draft[static_cast<std::size_t>(manual_stock_settlement_index)] =
                        std::move(candidate.settlements[static_cast<std::size_t>(manual_stock_settlement_index)]);
                } catch (const std::exception& error) {
                    set_manager_text(window, kManualStockSpellStatus, L"Not staged: " + widen(error.what()));
                    if (manual_stock_scroll_enabled)
                        scroll_manual_stock_to(window, manual_stock_content_height);
                    return 0;
                }
                const HWND owner = settlement_window;
                DestroyWindow(window);
                if (owner && IsWindow(owner)) refresh_magic_stock_list(owner);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            KillTimer(window, 1);
            if (manual_stock_window == window) manual_stock_window = nullptr;
            manual_stock_owner_snapshot = nullptr;
            manual_stock_preview_context_ready = false;
            manual_stock_previewed_rod.reset();
            manual_stock_settlement_index = -1;
            manual_stock_stock_index = -1;
            manual_stock_settlement_id.clear();
            manual_stock_document_snapshot.clear();
            manual_stock_document_path.clear();
            manual_stock_scroll_y = 0;
            manual_stock_scroll_enabled = false;
            manual_stock_content_height = kManualStockWondrousContentHeight;
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR command_line, int) {
    // Keep Win32 coordinates, UI Automation bounds, and screenshots in the
    // same coordinate space on scaled displays.
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    app_instance = instance;
    Gdiplus::GdiplusStartupInput gdiplus_input;
    if (Gdiplus::GdiplusStartup(&gdiplus_token, &gdiplus_input, nullptr) != Gdiplus::Ok)
        return 1;
    try {
        building_catalog = pkkm::load_building_catalog(bundled_catalog_path());
    } catch (const std::exception& error) {
        MessageBoxW(nullptr, widen(error.what()).c_str(), L"PKKM catalog error", MB_OK | MB_ICONERROR);
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }
    std::wstring startup_path = command_line ? command_line : L"";
    if (startup_path.size() >= 2 && startup_path.front() == L'"'
        && startup_path.back() == L'"') {
        startup_path = startup_path.substr(1, startup_path.size() - 2);
    }
    if (!startup_path.empty()) {
        try {
            current_path = startup_path;
            kingdom = pkkm::load(narrow(current_path));
            dirty = false;
        } catch (const std::exception& error) {
            MessageBoxW(nullptr, widen(error.what()).c_str(), L"PKKM startup load error",
                MB_OK | MB_ICONERROR);
            Gdiplus::GdiplusShutdown(gdiplus_token);
            return 1;
        }
    }
    WNDCLASSW main_class{};
    main_class.lpfnWndProc = main_proc;
    main_class.hInstance = instance;
    main_class.lpszClassName = L"PKKMWindow";
    main_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    main_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&main_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW editor_class{};
    editor_class.lpfnWndProc = editor_proc;
    editor_class.hInstance = instance;
    editor_class.lpszClassName = L"PKKMEditor";
    editor_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    editor_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&editor_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW settlement_class{};
    settlement_class.lpfnWndProc = settlement_manager_proc;
    settlement_class.hInstance = instance;
    settlement_class.lpszClassName = L"PKKMSettlements";
    settlement_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    settlement_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&settlement_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW manual_stock_class{};
    manual_stock_class.lpfnWndProc = manual_stock_proc;
    manual_stock_class.hInstance = instance;
    manual_stock_class.lpszClassName = L"PKKMManualStockPreview";
    manual_stock_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    manual_stock_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&manual_stock_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW army_class{};
    army_class.lpfnWndProc = army_worksheet_proc;
    army_class.hInstance = instance;
    army_class.lpszClassName = L"PKKMArmyWorksheet";
    army_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    army_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&army_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW construction_class{};
    construction_class.lpfnWndProc = construction_proc;
    construction_class.hInstance = instance;
    construction_class.lpszClassName = L"PKKMConstruction";
    construction_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    construction_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&construction_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW checklist_class{};
    checklist_class.lpfnWndProc = turn_checklist_proc;
    checklist_class.hInstance = instance;
    checklist_class.lpszClassName = L"PKKMTurnChecklist";
    checklist_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    checklist_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&checklist_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW action_class{};
    action_class.lpfnWndProc = turn_actions_proc;
    action_class.hInstance = instance;
    action_class.lpszClassName = L"PKKMTurnActions";
    action_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    action_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&action_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW calendar_class{};
    calendar_class.lpfnWndProc = calendar_tracker_proc;
    calendar_class.hInstance = instance;
    calendar_class.lpszClassName = L"PKKMCalendarTracker";
    calendar_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    calendar_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&calendar_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW greenbelt_class{};
    greenbelt_class.style = CS_DBLCLKS;
    greenbelt_class.lpfnWndProc = greenbelt_proc;
    greenbelt_class.hInstance = instance;
    greenbelt_class.lpszClassName = L"PKKMGreenbeltMap";
    greenbelt_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    greenbelt_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&greenbelt_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW greenbelt_popout_class{};
    greenbelt_popout_class.style = CS_DBLCLKS;
    greenbelt_popout_class.lpfnWndProc = greenbelt_popout_proc;
    greenbelt_popout_class.hInstance = instance;
    greenbelt_popout_class.lpszClassName = L"PKKMGreenbeltMapPopout";
    greenbelt_popout_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    greenbelt_popout_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&greenbelt_popout_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    WNDCLASSW greenbelt_custom_popup_class{};
    greenbelt_custom_popup_class.lpfnWndProc = greenbelt_custom_popup_proc;
    greenbelt_custom_popup_class.hInstance = instance;
    greenbelt_custom_popup_class.lpszClassName = L"PKKMGreenbeltCustomImprovement";
    greenbelt_custom_popup_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    greenbelt_custom_popup_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&greenbelt_custom_popup_class)) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }

    HWND window = CreateWindowW(main_class.lpszClassName, L"PKKM - Kingdom Manager",
        WS_OVERLAPPEDWINDOW, kWindowOriginX, kWindowOriginY, 800, 620,
        nullptr, nullptr, instance, nullptr);
    if (!window) {
        Gdiplus::GdiplusShutdown(gdiplus_token);
        return 1;
    }
    ShowWindow(window, SW_SHOW);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (manual_stock_window && IsWindow(manual_stock_window) &&
            (message.hwnd == manual_stock_window || IsChild(manual_stock_window, message.hwnd)) &&
            IsDialogMessageW(manual_stock_window, &message)) {
            manual_stock_ensure_focus_visible(manual_stock_window);
            continue;
        }
        if (manual_city_picker && IsWindow(manual_city_picker) &&
            (message.hwnd == manual_city_picker || IsChild(manual_city_picker, message.hwnd)) &&
            IsDialogMessageW(manual_city_picker, &message)) continue;
        if (action_window && IsWindow(action_window)
            && (message.hwnd == action_window || IsChild(action_window, message.hwnd))
            && (turn_actions_handle_tab(action_window, message)
                || turn_actions_handle_button_enter(action_window, message))) continue;
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    const int result = static_cast<int>(message.wParam);
    Gdiplus::GdiplusShutdown(gdiplus_token);
    return result;
}
