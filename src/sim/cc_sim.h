#ifndef CROWNLESS_SIM_H
#define CROWNLESS_SIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "sim/cc_custody.h"
#include "sim/cc_scriven_types.h"
#include "sim/cc_wants_types.h"
#include "sim/cc_buildings.h"

#define CC_MAX_KINGDOMS 3
#define CC_MAX_SETTLEMENTS 6
#define CC_MAX_ROUTES 8
#define CC_MAX_ROAD_SITES 24
#define CC_MAX_FACTIONS 9
#define CC_MAX_SHIPMENTS 24
#define CC_MAX_COURIERS 12
#define CC_MAX_WAR_PARTIES 8
#define CC_MAX_DISPATCHES 16
#define CC_MAX_BANDITS 3
#define CC_MAX_MONSTERS 3
#define CC_MAX_DUNGEONS 3
#define CC_MAX_DUNGEON_ROOMS 24
#define CC_MAX_DUNGEON_LINKS 36
#define CC_MAX_UNDERROAD_NODES 16
#define CC_MAX_UNDERROAD_ROADS 32
#define CC_UNDERROAD_LAYERS 4
#define CC_MAX_MAPS 13
#define CC_MAX_TREASURES 24
#define CC_MAX_SITUATIONS 12
#define CC_MAX_FRONTS 12
#define CC_MAX_FRONT_SITUATIONS 4
#define CC_MAX_QUEST_OUTCOMES 24
#define CC_MAX_QUEST_EVIDENCE 8
#define CC_MAX_PENDING_ECHOES 3
#define CC_MAX_CHARACTERS 128
#define CC_MAX_CHARACTER_RECORDS 256
#define CC_CENSUS_PERSON_CAP 32768
#define CC_CENSUS_DISTRICTS_PER_TOWN 6
#define CC_CENSUS_DISTRICT_CAP (CC_MAX_SETTLEMENTS * CC_CENSUS_DISTRICTS_PER_TOWN)
/* The character cap was 24 through schema 79. Saves written then carry that
   many gossip carrier slots and hash exactly those, so the carrier capacity
   must come from the schema rather than the current cap. */
#define CC_LEGACY_CHARACTER_CAP 24
#define CC_MAX_HISTORIC_CHARACTERS 32
#define CC_MAX_SCRIBES 4
#define CC_MAX_GOSSIP 32
#define CC_LEGACY_GOSSIP_CARRIERS (1 + CC_MAX_KINGDOMS + CC_MAX_SHIPMENTS + CC_MAX_COURIERS)
#define CC_MAX_GOSSIP_CARRIERS (CC_LEGACY_GOSSIP_CARRIERS + CC_MAX_CHARACTER_RECORDS)
#define CC_CHARACTER_MEMORY_CAPACITY 4
#define CC_CHARACTER_KNOWLEDGE_CAPACITY 8
#define CC_MAX_RELATIONSHIPS 48
#define CC_MAX_EVENTS 256
#define CC_CARRIAGE_HORSE_COUNT 2
#define CC_MAX_STABLE_HORSES 6
#define CC_NAME_CAPACITY 32
#define CC_MAP_NAME_CAPACITY 48
#define CC_EVENT_TEXT_CAPACITY 144
#define CC_CARGO_CAPACITY 12
#define CC_ROYAL_TRADE_SUPPORT_FLOOR 35
#define CC_ROYAL_CARRIAGE_CARGO_SLOTS CC_CARGO_CAPACITY
#define CC_MAP_CAPACITY 3
#define CC_MAP_COLLECTION_COUNT 13
#define CC_PARTY_WIPE_DAYS (20 * 365)
#define CC_SIM_MAX_DAY INT32_C(2147000000)
#define CC_SIM_MAX_UNITS INT32_C(1000000)
#define CC_SIM_MAX_MONEY INT64_C(1000000000000)
#define CC_SIM_MAX_ROUTE_DAYS INT32_C(365)
#define CC_GLOAMGATE_ALDERWATCH_MAP_NAME "Gloamgate to Alderwatch"
#define CC_CROWNLESS_ATLAS_MAP_NAME "The Crownless Atlas"
#define CC_DRAGON_HOARD_MAP_NAME "The Hoard Vault of Varkesh"

/* Save and journal compatibility contract: every schema/generator version
   listed in the legacy tables in cc_sim.c remains loadable. Bump these only
   with matching migration branches and persistence_tests coverage. */
/* Schemas 75-92 shipped ahead of this branch; the first archive
   convoy leg is schema 93. */
#define CC_SIM_SCHEMA_VERSION 126
/* The Return: the company's last view of each town (cc_return.h). */
#define CC_RETURN_SCHEMA_VERSION 122U
/* The Return, milestone 4: news met on the road (cc_road_news.h). */
#define CC_ROAD_NEWS_SCHEMA_VERSION 123U
/* Outlaw trophies hold no gold or gems, so a roll of 12 no longer adds
   metal to the world (docs/design/treasure-and-loot.md). */
#define CC_TROPHY_MATERIALS_SCHEMA_VERSION 125U
#define CC_ROAD_SITE_CAPACITY 24
#define CC_GENERATOR_VERSION 25
#define CC_WORLD_TICKS_PER_SECOND 60
#define CC_WORLD_MINUTE_SUBTICKS 60
#define CC_WORLD_DAY_SUBTICKS (24 * 60 * CC_WORLD_MINUTE_SUBTICKS)
#define CC_WORLD_WATCH_SUBTICKS (8 * 60 * CC_WORLD_MINUTE_SUBTICKS)
#define CC_IDLE_GAME_MINUTES_PER_SECOND 0
#define CC_TRAVEL_GAME_MINUTES_PER_SECOND 30

typedef uint64_t CcId;
typedef int64_t CcMoney;

typedef enum CcEntityKind {
    CC_ENTITY_NONE = 0,
    CC_ENTITY_KINGDOM = 1,
    CC_ENTITY_SETTLEMENT = 2,
    CC_ENTITY_ROUTE = 3,
    CC_ENTITY_FACTION = 4,
    CC_ENTITY_SHIPMENT = 5,
    CC_ENTITY_BANDIT_GROUP = 6,
    CC_ENTITY_MONSTER_POPULATION = 7,
    CC_ENTITY_DUNGEON = 8,
    CC_ENTITY_EVENT = 9,
    CC_ENTITY_PLAYER_COMPANY = 10,
    CC_ENTITY_SITUATION = 11,
    CC_ENTITY_MAP = 12,
    CC_ENTITY_GOBLIN_CULT = 13,
    CC_ENTITY_DRAGON = 14,
    CC_ENTITY_HOARD_RAIDERS = 15,
    CC_ENTITY_TREASURE = 16,
    CC_ENTITY_COURIER = 17,
    CC_ENTITY_HORSE = 18,
    CC_ENTITY_CHARACTER = 19,
    CC_ENTITY_FRONT = 20,
    CC_ENTITY_QUEST_OUTCOME = 21,
    CC_ENTITY_ROAD_SITE = 22,
    CC_ENTITY_ROYAL_CARRIAGE = 23,
    CC_ENTITY_MINE_SOURCE = 24,
    CC_ENTITY_MINE_CACHE = 25,
    CC_ENTITY_DISTRICT = 26,
    CC_ENTITY_PERSONAL_WANT = 27,
    CC_ENTITY_BELONGING = 28
} CcEntityKind;

/* Every living resident has one row. Rich CcCharacter detail uses this same ID. */
typedef struct CcCensusResident {
    CcId id;
    int32_t birth_day;
    int32_t district_slot;
    int32_t dwelling_slot;
    int32_t left_day;
    int32_t rich_identity;
    int32_t sheltered;
} CcCensusResident;

typedef struct CcCensusDistrict {
    CcId id;
    CcId settlement_id;
    char name[CC_NAME_CAPACITY];
    int32_t dwelling_count;
} CcCensusDistrict;

typedef struct CcCensus {
    int32_t district_count;
    CcCensusDistrict districts[CC_CENSUS_DISTRICT_CAP];
    int32_t resident_count;
    CcCensusResident residents[CC_CENSUS_PERSON_CAP];
} CcCensus;

typedef enum CcGood {
    CC_GOOD_BREAD = 0,

    CC_GOOD_FOOD = CC_GOOD_BREAD,
    CC_GOOD_IRON = 1,

    CC_GOOD_MATERIAL = CC_GOOD_IRON,
    CC_GOOD_TOOLS = 2,
    CC_GOOD_WEAPONS = 3,
    CC_GOOD_GOLD = 4,
    CC_GOOD_GEMS = 5,
    CC_GOOD_WOOD = 6,
    CC_GOOD_WHEAT = 7,
    CC_GOOD_MEAT = 8,
    CC_GOOD_WOOL = 9,
    CC_GOOD_STONE = 10,
    CC_GOOD_PAPER = 11,
    CC_GOOD_ROTTEN_MEAT = 12,
    CC_GOOD_ROTTEN_GRAIN = 13,
    CC_GOOD_RAW_STONE = 14,
    CC_GOOD_COUNT
} CcGood;

#define CC_LEGACY_GOOD_COUNT 6

typedef struct CcGoodDefinition {
    const char *name;
    int32_t base_price;
    int32_t freight_units_per_slot;
    int32_t player_units_per_slot;
    int32_t minimum_trade_units;
    int32_t raid_capacity;
} CcGoodDefinition;

#define CC_NUTRITION_PER_RATION 2

typedef enum CcNutritionPurpose {
    CC_NUTRITION_CIVILIAN,
    CC_NUTRITION_TRAVEL,
    CC_NUTRITION_ANIMAL,
    CC_NUTRITION_SCAVENGER
} CcNutritionPurpose;

typedef enum CcSettlementFunction {
    CC_SETTLEMENT_FARMING,
    CC_SETTLEMENT_MINING,
    CC_SETTLEMENT_MARKET,
    CC_SETTLEMENT_FORTRESS,
    CC_SETTLEMENT_CAPITAL,
    CC_SETTLEMENT_DUNGEON_TOWN
} CcSettlementFunction;

typedef enum CcSettlementSize {
    CC_SETTLEMENT_HAMLET,
    CC_SETTLEMENT_VILLAGE,
    CC_SETTLEMENT_TOWN,
    CC_SETTLEMENT_CITY,
    CC_SETTLEMENT_CAPITAL_SIZE
} CcSettlementSize;

typedef enum CcServiceKind {
    CC_SERVICE_NONE = -1,
    CC_SERVICE_MARKET,
    CC_SERVICE_INN,
    CC_SERVICE_GRANARY,
    CC_SERVICE_SMITHY,
    CC_SERVICE_HEALER,
    CC_SERVICE_STABLE,
    CC_SERVICE_SHRINE,
    CC_SERVICE_BARRACKS,
    CC_SERVICE_CARTOGRAPHER,
    CC_SERVICE_GUILDHALL,
    CC_SERVICE_MINE,
    CC_SERVICE_FARM,
    CC_SERVICE_BLACK_MARKET,
    CC_SERVICE_DUNGEON_WARD,
    CC_SERVICE_BAKERY,
    CC_SERVICE_MILL,
    CC_SERVICE_COUNT
} CcServiceKind;

typedef enum CcFactionKind {
    CC_FACTION_CROWN,
    CC_FACTION_GUILD,
    CC_FACTION_COMMONS
} CcFactionKind;

typedef enum CcKingdomCalling {
    CC_KINGDOM_CALLING_ROAD,
    CC_KINGDOM_CALLING_IRON,
    CC_KINGDOM_CALLING_DEEP,
    CC_KINGDOM_CALLING_COUNT
} CcKingdomCalling;

typedef enum CcDungeonState {
    CC_DUNGEON_SEALED,
    CC_DUNGEON_DISTURBED,
    CC_DUNGEON_EXPLORED,
    CC_DUNGEON_PUBLIC_ROUTE,
    CC_DUNGEON_SMUGGLER_ROUTE,
    CC_DUNGEON_RESEALED
} CcDungeonState;

typedef enum CcEventKind {
    CC_EVENT_HARVEST_FAILED = 0,
    CC_EVENT_ROUTE_CLOSED = 1,
    CC_EVENT_SHORTAGE = 2,
    CC_EVENT_SHIPMENT_DEPARTED = 3,
    CC_EVENT_SHIPMENT_ARRIVED = 4,
    CC_EVENT_BANDIT_PRESSURE = 5,
    CC_EVENT_MONSTER_PRESSURE = 6,
    CC_EVENT_PLAYER_TRADE = 7,
    CC_EVENT_PLAYER_TRAVEL = 8,
    CC_EVENT_ROUTE_REPAIRED = 9,
    CC_EVENT_DUNGEON_CHANGED = 10,
    CC_EVENT_RELIEF = 11,
    CC_EVENT_SHIPMENT_LOST = 12,
    CC_EVENT_KINGDOM_ACTION = 13,
    CC_EVENT_ROUTE_DECAY = 14,
    CC_EVENT_FACTION_SHIFT = 15,
    CC_EVENT_SITUATION_CREATED = 16,
    CC_EVENT_SITUATION_RESOLVED = 17,
    CC_EVENT_SITUATION_FAILED = 18,
    CC_EVENT_PLAYER_AMBUSH = 19,
    CC_EVENT_MAP_BOUGHT = 20,
    CC_EVENT_MAP_SOLD = 21,
    CC_EVENT_CHARTER_ACCEPTED = 22,
    CC_EVENT_CHARTER_ABANDONED = 23,
    CC_EVENT_JOURNEY_ENCOUNTER = 24,
    CC_EVENT_ENCOUNTER_COMBAT = 25,
    CC_EVENT_ENCOUNTER_NEGOTIATED = 26,
    CC_EVENT_DELAYED_ECHO = 27,
    CC_EVENT_JOURNEY_DEPARTED = 28,
    CC_EVENT_SERVICE_OPENED = 29,
    CC_EVENT_BANDIT_RAID_DEPARTED = 30,
    CC_EVENT_SETTLEMENT_RAIDED = 31,
    CC_EVENT_BANDIT_RAID_RETURNED = 32,
    CC_EVENT_GOBLIN_TRIBUTE_DEPARTED = 33,
    CC_EVENT_GOBLIN_TRIBUTE_TAKEN = 34,
    CC_EVENT_GOBLIN_TRIBUTE_DELIVERED = 35,
    CC_EVENT_DRAGON_HOARD_STOLEN = 36,
    CC_EVENT_DRAGON_OMEN = 37,
    CC_EVENT_DRAGON_TREASURE_RETURNED = 38,
    CC_EVENT_DRAGON_RETALIATION = 39,
    CC_EVENT_INEQUALITY_PRESSURE = 40,
    CC_EVENT_HOARD_HEIST_DEPARTED = 41,
    CC_EVENT_HOARD_HEIST_RETURNED = 42,
    CC_EVENT_WAR_PRESSURE = 43,
    CC_EVENT_WAR_CHEST_FUNDED = 44,
    CC_EVENT_WAR_SUPPLY_BOUGHT = 45,
    CC_EVENT_WAR_SUPPLY_SHORTAGE = 46,
    CC_EVENT_RESOURCE_EXTRACTED = 47,
    CC_EVENT_SMITH_PRODUCTION = 48,
    CC_EVENT_TREASURE_CRAFTED = 49,
    CC_EVENT_GOBLIN_RAID_DEPARTED = 50,
    CC_EVENT_GOBLIN_RAIDED = 51,
    CC_EVENT_GOBLIN_RAID_RETURNED = 52,
    CC_EVENT_WAR_MATERIEL_LOST = 53,
    CC_EVENT_IRON_LEDGER_LOAN = 54,
    CC_EVENT_IRON_LEDGER_REPAID = 55,
    CC_EVENT_GOBLIN_HOARD_DEFENDED = 56,
    CC_EVENT_COURIER_DEPARTED = 57,
    CC_EVENT_COURIER_ARRIVED = 58,
    CC_EVENT_COURIER_LOST = 59,
    CC_EVENT_COURIER_DISTORTED = 60,
    CC_EVENT_WAR_DECLARED = 61,
    CC_EVENT_PEACE_DECLARED = 62,
    CC_EVENT_ALLIANCE_DECLARED = 63,
    CC_EVENT_DRAGON_MUSTERED = 64,
    CC_EVENT_DRAGON_BATTLE = 65,
    CC_EVENT_DRAGON_SLAIN = 66,
    CC_EVENT_DRAGON_HOARD_RECOVERED = 67,
    CC_EVENT_DRAGON_HUNT = 68,
    CC_EVENT_DRAGON_CROWNED = 69,
    CC_EVENT_DRAGON_UNCROWNED = 70,
    CC_EVENT_DRAGON_BROOD = 71,
    CC_EVENT_DRAGON_WHELP_DISPERSED = 72,
    CC_EVENT_DRAGON_AFTERSHOCK = 73,
    CC_EVENT_DRAGON_SUCCESSOR = 74,
    CC_EVENT_GOBLIN_CULT_RALLIED = 75,
    CC_EVENT_GOBLIN_DRAGON_SEED = 76,
    CC_EVENT_ENCOUNTER_WITHDRAWN = 77,
    CC_EVENT_COW_CALVING = 78,
    CC_EVENT_COW_SLAUGHTERED = 79,
    CC_EVENT_HORSE_BRED = 80,
    CC_EVENT_FOAL_BORN = 81,
    CC_EVENT_HORSE_TEAM_CHANGED = 82,
    CC_EVENT_GOBLIN_RAID_PREPARED = 83,
    CC_EVENT_GOBLIN_TARGET_WARNED = 84,
    CC_EVENT_GOBLIN_EXPEDITION_INTERCEPTED = 85,
    CC_EVENT_GOBLIN_TRADE = 86,
    CC_EVENT_GOBLIN_DRAGON_SEED_RUMORED = 87,
    CC_EVENT_GOBLIN_DRAGON_SEED_PREPARED = 88,
    CC_EVENT_CHARACTER_INTERACTION = 89,
    CC_EVENT_JOURNEY_WARNING = 90,
    CC_EVENT_AMBUSH_EVADED = 91,
    CC_EVENT_ENCOUNTER_LOOT = 92,
    CC_EVENT_GOBLIN_TUNNEL_TRAVERSED = 93,
    CC_EVENT_DUNGEON_EXPEDITION_BEGAN = 94,
    CC_EVENT_DUNGEON_ROOM_ENTERED = 95,
    CC_EVENT_DUNGEON_ENCOUNTER = 96,
    CC_EVENT_DUNGEON_SHORTCUT_OPENED = 97,
    CC_EVENT_DUNGEON_LOOT = 98,
    CC_EVENT_DUNGEON_THRESHOLD_REACHED = 99,
    CC_EVENT_DUNGEON_EXPEDITION_ENDED = 100,
    CC_EVENT_RELATIONSHIP_HISTORY = 101,
    CC_EVENT_RUMOR_SHARED = 102,
    CC_EVENT_FACT_REVEALED = 103,
    CC_EVENT_RELATIONSHIP_CHANGED = 104,
    CC_EVENT_FRONT_CREATED = 105,
    CC_EVENT_FRONT_RESOLVED = 106,
    CC_EVENT_FRONT_FAILED = 107,
    CC_EVENT_QUEST_PROGRESS = 108,
    CC_EVENT_LORE_RECORDED = 109,
    CC_EVENT_LORE_LOST = 110,
    CC_EVENT_JOURNEY_BREAK = 111,
    CC_EVENT_JOURNEY_CAMP = 112,
    CC_EVENT_ROAD_HOUSE_LODGING = 113,
    CC_EVENT_CHARACTER_BORN = 114,
    CC_EVENT_CHARACTER_DIED = 115,
    CC_EVENT_WOODLOT_HARVEST = 116,
    CC_EVENT_BAKERY_PRODUCTION = 117,
    CC_EVENT_QUARRY_OUTPUT = 118,
    CC_EVENT_MASONRY_REPAIR = 119,
    CC_EVENT_SHEEP_BRED = 120,
    CC_EVENT_SHEEP_SHEARED = 121,
    CC_EVENT_SHEEP_SLAUGHTERED = 122,
    CC_EVENT_PAPER_MILLED = 123,
    CC_EVENT_KING_ANOINTED = 124,
    CC_EVENT_PRETENDER_CRISIS = 125,
    CC_EVENT_MONASTIC_SUCCESSION = 126,
    CC_EVENT_ROYAL_SUCCESSION = 127,
    CC_EVENT_DRAGON_PATRON_NAMED = 128,
    CC_EVENT_DRAGON_TERRITORY_LOST = 129,
    CC_EVENT_ROYAL_CARRIAGE_BLOCKED = 130,
    CC_EVENT_ROYAL_CARRIAGE_REROUTED = 131,
    CC_EVENT_PARTY_WIPED = 132,
    CC_EVENT_NOTICE_POSTED = 133,
    CC_EVENT_ROAD_SITE_PRODUCTION = 134,
    CC_EVENT_PROPHECY_DELIVERED = 135,
    /* Schema 100: crown carriage road repair. */
    CC_EVENT_ROYAL_CARRIAGE_REPAIR_DISPATCHED = 136,
    CC_EVENT_ROYAL_ROAD_SKIRMISH = 137,
    /* Schema 102: a fallen person's purse is lifted (#406). */
    CC_EVENT_BODY_LOOTED = 138,
    CC_EVENT_WANT_CREATED = 139,
    CC_EVENT_WANT_FULFILLED = 140,
    CC_EVENT_WANT_CLOSED = 141,
    CC_EVENT_BELONGING_MOVED = 142,
    CC_EVENT_BELONGING_REPAIRED = 143,
    CC_EVENT_KIND_COUNT
} CcEventKind;

typedef struct CcArchiveConvoyOrder {
    CcId origin_id, destination_id, sponsor_id, funding_kingdom_id;
    CcId carriage_id, first_route_id, first_hop_id, book_ids[4];
    CcMoney purse;
    int32_t wheat, book_count, reserved_day, status;
    int32_t departure_day, arrival_day;
    CcId home_id;
} CcArchiveConvoyOrder;

typedef struct CcArchives {
    int32_t scribes;
    int32_t lore_stored;
    int32_t lore_lost_total;
    int32_t last_recorded_day;
    int32_t lore_ceiling;
    int32_t kit_tool_wear;
    CcId abbot_character_id;
    int32_t stewardship_rank;
    /* Day the last scribe was lost, or 0 while the archive is staffed. */
    int32_t dead_since_day;
    CcId seat_id;
    int64_t seat_failed_since_day;
} CcArchives;

typedef struct CcGossipVersion {
    CcId source_character_id;
    int32_t retellings;
    int32_t court_bias;
    int32_t alarm;
    int32_t confidence;
} CcGossipVersion;

/* Towns and travelers keep their own telling; scribes preserve the one they heard. */
typedef struct CcGossip {
    CcId event_id;
    CcId origin_id;
    CcId heard_event_id;
    int32_t day;
    int32_t heard_day;
    CcEventKind kind;
    uint32_t settlement_mask;
    bool recorded;
    char text[CC_EVENT_TEXT_CAPACITY];
    char heard_from[CC_NAME_CAPACITY];
    CcGossipVersion local[CC_MAX_SETTLEMENTS];
    CcGossipVersion heard;
} CcGossip;

typedef struct CcGossipCarrier {
    CcId id;
    uint32_t stories;
    uint32_t told_player;
    CcGossipVersion versions[CC_MAX_GOSSIP];
} CcGossipCarrier;

typedef enum CcMaterialChainBlocker {
    CC_MATERIAL_CHAIN_READY = 0,
    CC_MATERIAL_CHAIN_NO_SCRIBES,
    CC_MATERIAL_CHAIN_GRAIN,
    CC_MATERIAL_CHAIN_PAPER,
    CC_MATERIAL_CHAIN_TOOLS,
    CC_MATERIAL_CHAIN_BINDING
} CcMaterialChainBlocker;

/* Caller-owned totals for weekly town stock consumption and storage loss.
 * Zero-initialize for each campaign. Units are goods bundles; multiply by
 * CcGoodNutritionValue for civilian nutrition. Samples are differences between
 * successive totals. The ledger is separate from saves and authoritative state. */
typedef struct CcTownNutritionAccounting {
    CcId settlement_id;
    uint64_t civilian_units[CC_GOOD_COUNT];
    uint64_t aged_units[CC_GOOD_COUNT];
    uint64_t overflow_units[CC_GOOD_COUNT];
} CcTownNutritionAccounting;

typedef struct CcNutritionAccounting {
    CcTownNutritionAccounting towns[CC_MAX_SETTLEMENTS];
} CcNutritionAccounting;

/* A read-only plan for the next smithy batch. Tools take materials first.
   Quantities are gross output before the existing tool-wear rule. */
typedef enum {
    CC_SMITHY_READY = 0,
    CC_SMITHY_SERVICE_UNAVAILABLE,
    CC_SMITHY_ZERO_CAPACITY,
    CC_SMITHY_RESERVE_MET,
    CC_SMITHY_IRON_REQUIRED,
    CC_SMITHY_WOOD_REQUIRED,
    CC_SMITHY_ABANDONED,
    CC_SMITHY_REPAIRS_REQUIRED,
    CC_SMITHY_STATUS_COUNT
} CcSmithyStatus;

typedef struct {
    int32_t tools_made;
    int32_t weapons_made;
    int32_t iron_used;
    int32_t wood_used;
    CcSmithyStatus tools_status;
    CcSmithyStatus weapons_status;
} CcSmithyPlan;

/* Caller-owned cumulative production capture; reset for each run. */
typedef struct {
    CcId settlement_id;
    uint64_t tools_made;
    uint64_t weapons_made;
    uint64_t iron_used;
    uint64_t wood_used;
    uint64_t tools_worn;
    uint64_t tools_status[CC_SMITHY_STATUS_COUNT];
    uint64_t weapons_status[CC_SMITHY_STATUS_COUNT];
} CcTownSmithyAccounting;

typedef struct {
    CcTownSmithyAccounting towns[CC_MAX_SETTLEMENTS];
} CcSmithyAccounting;

/* Read-only hunger measurements. Values are -1 when no settlement is inhabited. */
typedef struct CcHungerSnapshot {
    int32_t inhabited_settlements;
    int32_t abandoned_settlements;
    int64_t population;
    int32_t average;
    int32_t maximum;
    int32_t population_weighted;
} CcHungerSnapshot;

/* Inhabited-town welfare. Means are -1 when the population is empty. */
typedef struct CcWelfareSnapshot {
    int32_t inhabited_settlements;
    int32_t abandoned_settlements;
    int64_t population;
    double hunger;
    double prosperity;
    double security;
    double population_weighted_hunger;
    double population_weighted_prosperity;
    double population_weighted_security;
} CcWelfareSnapshot;

typedef struct CcArchiveSeatCandidate {
    CcId settlement_id, patron_id;
    int32_t paper, spare_wheat, tools, usable_connections, security, score;
    bool inhabited, mill, viable;
} CcArchiveSeatCandidate;

typedef struct CcArchiveSeatPlan {
    CcId current_id, selected_id;
    int32_t score;
    bool keep_current;
} CcArchiveSeatPlan;

typedef enum CcArchiveRecoveryGate {
    CC_ARCHIVE_RECOVERY_DUE = 0,
    CC_ARCHIVE_RECOVERY_UNAVAILABLE,
    CC_ARCHIVE_RECOVERY_STAFFED,
    CC_ARCHIVE_RECOVERY_LEDGER_FUNDED,
    CC_ARCHIVE_RECOVERY_SILENCE_UNDATED,
    CC_ARCHIVE_RECOVERY_WAITING,
    CC_ARCHIVE_RECOVERY_CALENDAR
} CcArchiveRecoveryGate;

typedef struct CcArchiveRecoveryWindow {
    CcArchiveRecoveryGate gate;
    int64_t first_eligible_day;
} CcArchiveRecoveryWindow;

typedef enum CcArchiveFundingBlocker {
    CC_ARCHIVE_FUNDING_READY = 0,
    CC_ARCHIVE_FUNDING_UNAVAILABLE,
    CC_ARCHIVE_FUNDING_NO_SEAT,
    CC_ARCHIVE_FUNDING_LEDGER_FUNDED,
    CC_ARCHIVE_FUNDING_TOP_UP_LIMIT,
    CC_ARCHIVE_FUNDING_CONNECTED_DONORS
} CcArchiveFundingBlocker;

typedef struct CcArchiveFundingPlan {
    CcArchiveFundingBlocker blocker;
    CcId seat_id;
    int32_t donor_count;
    CcId donor_ids[2];
    CcMoney shares[2];
    CcMoney total;
} CcArchiveFundingPlan;

typedef enum CcArchiveSupplyGate {
    CC_ARCHIVE_SUPPLY_READY = 0,
    CC_ARCHIVE_SUPPLY_UNAVAILABLE,
    CC_ARCHIVE_SUPPLY_SEAT,
    CC_ARCHIVE_SUPPLY_STOCKED,
    CC_ARCHIVE_SUPPLY_INCOMING,
    CC_ARCHIVE_SUPPLY_CARRIAGE,
    CC_ARCHIVE_SUPPLY_SOURCE,
    CC_ARCHIVE_SUPPLY_ROUTE,
    CC_ARCHIVE_SUPPLY_FUNDS
} CcArchiveSupplyGate;

typedef struct CcArchiveSupplyPlan {
    CcArchiveSupplyGate gate;
    CcId seat_id, carriage_id, source_id, first_route_id, first_hop_id;
    CcGood good;
    int32_t quantity, path_capacity, path_cost, reposition_cost;
    CcMoney goods_cost, first_leg_toll, total_charge;
    int64_t first_dispatch_day;
} CcArchiveSupplyPlan;

typedef struct CcArchiveWorkPlan {
    CcId seat_id;
    int32_t eligible_scribes;
    int32_t wheat_required;
    bool recording_ready;
} CcArchiveWorkPlan;

typedef struct CcMaterialChainSnapshot {
    CcId scriptorium_id;
    CcMaterialChainBlocker blocker;
    int32_t scribes;
    int32_t wheat;
    int32_t paper;
    int32_t tools;
    int32_t iron;
    int32_t gold;
    int32_t gems;
    int32_t incoming_tools;
    int32_t incoming_iron;
} CcMaterialChainSnapshot;

typedef enum CcCommandKind {
    CC_COMMAND_NONE = 0,
    CC_COMMAND_TRADE = 1,
    CC_COMMAND_TRAVEL = 2,
    CC_COMMAND_REPAIR_ROUTE = 3,
    CC_COMMAND_CHANGE_DUNGEON = 4,
    CC_COMMAND_BUY_MAP = 5,
    CC_COMMAND_SELL_MAP = 6,
    CC_COMMAND_ACCEPT_SITUATION = 7,
    CC_COMMAND_ABANDON_SITUATION = 8,
    CC_COMMAND_RESOLVE_ENCOUNTER_COMBAT = 9,
    CC_COMMAND_RESOLVE_ENCOUNTER_NEGOTIATE = 10,
    CC_COMMAND_REFUSE_SITUATION = 11,
    CC_COMMAND_STEAL_DRAGON_HOARD = 12,
    CC_COMMAND_RETURN_DRAGON_TREASURE = 13,
    CC_COMMAND_BUY_TREASURE = 14,
    CC_COMMAND_SELL_TREASURE = 15,
    CC_COMMAND_ARCHIVE_MAP = 16,
    CC_COMMAND_RETRIEVE_MAP = 17,
    CC_COMMAND_STEAL_DRAGON_NAMED_TREASURE = 18,
    CC_COMMAND_RETURN_DRAGON_NAMED_TREASURE = 19,
    CC_COMMAND_RESOLVE_ENCOUNTER_PROVISIONS = 20,
    CC_COMMAND_WITHDRAW_ENCOUNTER = 21,
    CC_COMMAND_BREED_HORSES = 22,
    CC_COMMAND_ASSIGN_HORSE = 23,
    CC_COMMAND_INTERCEPT_DRAGON_TRIBUTE = 24,
    CC_COMMAND_GOBLIN_TRADE = 25,
    CC_COMMAND_GOBLIN_WARN = 26,
    CC_COMMAND_GOBLIN_INTERCEPT = 27,
    CC_COMMAND_CHARACTER_RESPONSE = 28,
    CC_COMMAND_SET_JOURNEY_PACE = 29,
    CC_COMMAND_TRAVERSE_GOBLIN_TUNNEL = 30,
    CC_COMMAND_BEGIN_DUNGEON_EXPEDITION = 31,
    CC_COMMAND_MOVE_DUNGEON = 32,
    CC_COMMAND_SEARCH_DUNGEON = 33,
    CC_COMMAND_OPEN_DUNGEON_SHORTCUT = 34,
    CC_COMMAND_RESOLVE_DUNGEON_ENCOUNTER = 35,
    CC_COMMAND_RETREAT_DUNGEON = 36,
    CC_COMMAND_TAKE_JOURNEY_BREAK = 37,
    CC_COMMAND_PRESS_ON = 38,
    CC_COMMAND_MAKE_CAMP = 39,
    CC_COMMAND_LODGE_ROAD_HOUSE = 40,
    CC_COMMAND_CAMP_ROAD_SITE = 41,
    CC_COMMAND_PASS_ROAD_SITE = 42,
    CC_COMMAND_MEET_PONY = 43,
    CC_COMMAND_HELP_PONY = 44,
    CC_COMMAND_SWAP_PONY = 45,
    CC_COMMAND_LEAVE_PONY = 46,
    CC_COMMAND_PARTY_WIPE = 47,
    CC_COMMAND_EXCHANGE_GOSSIP = 48,
    CC_COMMAND_HEARD_STORY = 49,
    CC_COMMAND_VISIT_MINE = 50,
    CC_COMMAND_MINE_STEP = 51,
    CC_COMMAND_MINE_USE = 52,
    CC_COMMAND_MINE_PACK = 53,
    CC_COMMAND_CLEAR_ROAD_SITE = 54,
    CC_COMMAND_TRANSFER_ROAD_SITE = 55,
    CC_COMMAND_REPAIR_ROAD_SITE = 56,
    CC_COMMAND_SUPPORT_BAKERY = 57,
    CC_COMMAND_FUND_GRAIN_SUPPLY = 58,
    CC_COMMAND_DELIVER_PROPHECY = 59,
    CC_COMMAND_RESERVE_ARCHIVE_RECRUITMENT = 60,
    CC_COMMAND_CANCEL_ARCHIVE_RECRUITMENT = 61,
    CC_COMMAND_PICKUP_DISPATCH = 62,
    CC_COMMAND_DELIVER_DISPATCH = 63,
    /* Schema 102: claim a fallen person's purse where it lies (#288/#406). */
    CC_COMMAND_TAKE_BODY_PURSE = 64,
    /* Schema 103: inspect, take from, and cache the finite mine load (#484). */
    CC_COMMAND_MINE_INSPECT = 65,
    CC_COMMAND_MINE_TAKE = 66,
    CC_COMMAND_MINE_CACHE = 67,
    /* Schema 104: resolve the staged Silverwick hauler encounter (#763). */
    CC_COMMAND_MINE_BARGAIN = 68,
    CC_COMMAND_MINE_CONTEST = 69,
    CC_COMMAND_MINE_BREAK_CONTACT = 70,
    CC_COMMAND_MINE_RESOLVE_CONTEST = 71,
    CC_COMMAND_CHOOSE_ROAD_LEG = 72,
    /* Schema 106: learn and report the durable Silverwick mine record. */
    CC_COMMAND_MINE_LEARN_LEAD = 73,
    CC_COMMAND_MINE_REPORT_RETURN = 74,
    /* Schema 107: internal participant food agreement lifecycle. */
    CC_COMMAND_FOOD_RELIEF_PROPOSE = 75,
    CC_COMMAND_FOOD_RELIEF_ACCEPT = 76,
    CC_COMMAND_FOOD_RELIEF_EXECUTE = 77,
    /* Dated, explicitly acquired court notes use the existing event journal. */
    CC_COMMAND_OBSERVE_OVEN_COURT = 78,
    /* Schema 109: relief crates move through the player's hands before the
       carriage receives them. */
    CC_COMMAND_PICKUP_RELIEF_CRATE = 79,
    CC_COMMAND_STOW_RELIEF_CRATE = 80,
    CC_COMMAND_CARE_HORSES = 81,
    CC_COMMAND_SCRIVEN = 82,
    CC_COMMAND_TRADE_SUPPLY = 83,
    CC_COMMAND_PERSONAL_WANT = 84,
    CC_COMMAND_SET_ROAD_LINE = 85,
    CC_COMMAND_COUNT
} CcCommandKind;

typedef enum CcHorseSex {
    CC_HORSE_MARE,
    CC_HORSE_STALLION
} CcHorseSex;

typedef enum CcCollectibleMapSlot {
    CC_MAP_THORNFORD_FORDINGS,
    CC_MAP_GLOAMGATE_ALDERWATCH,
    CC_MAP_SILVERWICK_MINE_ROADS,
    CC_MAP_ROSESPIRE_PILGRIM_WAY,
    CC_MAP_TRIBUTE_ROADS,
    CC_MAP_BROKEN_MARCH,
    CC_MAP_GLOAMGATE_NIGHT_ROAD,
    CC_MAP_ALDERWATCH_MUSTER,
    CC_MAP_TREATY_BRIDGE_SURVEY,
    CC_MAP_LOWER_SILVERWORKS,
    CC_MAP_ASH_POOR_SKIN,
    CC_MAP_CROWNLESS_ATLAS,

    CC_MAP_DRAGON_HOARD
} CcCollectibleMapSlot;

typedef struct CcKingdom {
    CcId id;
    char name[CC_NAME_CAPACITY];
    uint8_t color_r;
    uint8_t color_g;
    uint8_t color_b;
    CcMoney treasury;
    CcMoney iron_ledger_debt;
    int32_t legitimacy;
    int32_t sanction;
    int32_t unsanctioned_weeks;
    int32_t pretender_crises;
    bool anointed;
    CcId ruler_character_id;
    CcId monastery_patron_id;
    CcId anointed_by_character_id;
} CcKingdom;

typedef enum CcDiplomaticState {
    CC_DIPLOMACY_PEACE,
    CC_DIPLOMACY_WAR,
    CC_DIPLOMACY_ALLIANCE
} CcDiplomaticState;

typedef struct CcSettlement {
    CcId id;
    CcId kingdom_id;
    char name[CC_NAME_CAPACITY];
    CcSettlementFunction function;
    int32_t map_x;
    int32_t map_y;
    int32_t population;
    int32_t security;
    int32_t prosperity;
    int32_t hunger;
    int32_t fire_damage;
    int32_t last_fire_day;
    CcSettlementSize size;
    uint32_t service_mask;
    CcServiceKind service_project;
    int32_t service_project_days;
    int32_t stock[CC_GOOD_COUNT];
    int32_t reserve_target[CC_GOOD_COUNT];
    int32_t production[CC_GOOD_COUNT];
    int32_t consumption[CC_GOOD_COUNT];
    int32_t price[CC_GOOD_COUNT];
    CcMoney market_coins;
    CcMoney war_chest;
    int32_t field_yield;
    int32_t iron_deposit;
    bool gold_seam;
    bool gem_seam;
    int32_t gold_progress;
    int32_t gem_progress;
    int32_t farm_tool_wear;
    int32_t mine_tool_wear;
    int32_t smith_tool_wear;
    int32_t paper_tool_wear;
    int32_t treasure_gold_committed;
    int32_t treasure_gems_committed;
    int32_t treasure_work;
    int32_t cow_adults;
    int32_t cow_calves;
    int32_t cow_condition;
    int32_t cow_hunger;
    int32_t sheep_adults;
    int32_t sheep_lambs;
    int32_t sheep_condition;
    int32_t sheep_hunger;
    int32_t pony_adults;
    int32_t pony_foals;
    int32_t pony_condition;
    int32_t pony_hunger;
    uint32_t blueprint_id;
    uint32_t blueprint_version;
    int32_t building_count;
    int32_t building_fire_level; /* Last town fire total applied to the saved houses. */
    CcBuildingState buildings[CC_SETTLEMENT_BUILDING_CAPACITY];
} CcSettlement;

typedef enum CcTownCondition {
    CC_TOWN_BURNT = UINT32_C(1) << 0,
    CC_TOWN_REBUILDING = UINT32_C(1) << 1,
    CC_TOWN_LAWLESS = UINT32_C(1) << 2,
    CC_TOWN_PEACEFUL = UINT32_C(1) << 3,
    CC_TOWN_THRIVING = UINT32_C(1) << 4,
    CC_TOWN_HUNGRY = UINT32_C(1) << 5,
    CC_TOWN_ABANDONED = UINT32_C(1) << 6
} CcTownCondition;

typedef struct CcFoodEconomy {
    int32_t stock;
    int32_t incoming;
    int32_t weekly_production;
    int32_t weekly_consumption;
    int32_t reserve_target;
    int32_t storage_capacity;
    int32_t unit_price;
    int32_t hunger;
} CcFoodEconomy;

typedef struct CcHorse {
    CcId id;
    char name[CC_NAME_CAPACITY];
    int32_t age_days;
    int32_t health;
    int32_t fatigue;
    int32_t hunger;
    CcHorseSex sex;
    CcId sire_id;
    CcId dam_id;
    CcId stable_settlement_id;
    CcId pregnant_by_id;
    int32_t pregnancy_days_remaining;
    int32_t breeding_cooldown_days;
    int32_t training;
    int32_t strength;
    int32_t temperament;
    int32_t hardiness;
} CcHorse;

typedef struct CcRoute {
    CcId id;
    CcId from_id;
    CcId to_id;
    int32_t travel_days;
    int32_t capacity;
    int32_t security;
    int32_t condition;
    bool closed;
    bool smuggler_route;
} CcRoute;

typedef enum CcRoadSiteKind {
    CC_ROAD_SITE_FARM = 0,
    CC_ROAD_SITE_PASTURE,
    CC_ROAD_SITE_WOODLOT,
    CC_ROAD_SITE_QUARRY,
    CC_ROAD_SITE_MINE,
    CC_ROAD_SITE_MILL,
    CC_ROAD_SITE_BAKERY,
    CC_ROAD_SITE_SMITHY,
    CC_ROAD_SITE_ROAD_HOUSE,
    CC_ROAD_SITE_ROAD_CREW,
    CC_ROAD_SITE_KIND_COUNT
} CcRoadSiteKind;

typedef enum CcRoadSiteBlocker {
    CC_ROAD_SITE_BLOCKER_TREE = 0,
    CC_ROAD_SITE_BLOCKER_ROCKS,
    CC_ROAD_SITE_BLOCKER_NONE,
    CC_ROAD_SITE_BLOCKER_COUNT
} CcRoadSiteBlocker;

typedef struct CcRoadSite {
    CcId id;
    CcId route_id;
    CcId home_settlement_id;
    char name[CC_NAME_CAPACITY];
    CcRoadSiteKind kind;
    CcGood input_good;
    CcGood output_good;
    int32_t progress_milli;
    int32_t side;
    int32_t spur_length;
    int32_t condition;
    CcRoadSiteBlocker blocker;
    bool accessible;
    int32_t stock[CC_GOOD_COUNT];
} CcRoadSite;

typedef enum CcPlayerKnowledgeSource {
    CC_PLAYER_KNOWLEDGE_NONE = 0,
    CC_PLAYER_KNOWLEDGE_CHART,
    CC_PLAYER_KNOWLEDGE_RUMOR,
    CC_PLAYER_KNOWLEDGE_EVENT,
    CC_PLAYER_KNOWLEDGE_WITNESS,
    CC_PLAYER_KNOWLEDGE_TRAVEL,
    CC_PLAYER_KNOWLEDGE_LEGACY
} CcPlayerKnowledgeSource;

typedef enum CcRoadBookSiteKind {
    CC_ROAD_BOOK_SITE_UNDERROAD = 0,
    CC_ROAD_BOOK_SITE_GOBLIN_TRAIL,
    CC_ROAD_BOOK_SITE_DRAGON_ROOST,
    CC_ROAD_BOOK_SITE_COUNT
} CcRoadBookSiteKind;

typedef struct CcMap {
    CcId id;
    CcId route_id;
    CcId maker_settlement_id;
    CcId owner_id;
    char name[CC_MAP_NAME_CAPACITY];
    int32_t surveyed_day;
    int32_t accuracy;
    int32_t recorded_condition;
    int32_t recorded_danger;
    CcId recorded_from_kingdom_id;
    CcId recorded_to_kingdom_id;
    int32_t ask_price;
    bool recorded_closed;
    bool recorded_smuggler_route;
    bool contraband;
} CcMap;

typedef struct CcRouteKnowledge {
    CcId route_id;
    int32_t from_reveal_milli;
    int32_t to_reveal_milli;
    int32_t learned_day;
    int32_t recorded_condition;
    int32_t recorded_danger;
    CcPlayerKnowledgeSource source;
    bool recorded_closed;
    bool recorded_smuggler_route;
} CcRouteKnowledge;

typedef struct CcSettlementKnowledge {
    CcId settlement_id;
    CcId kingdom_id;
    int32_t learned_day;
    CcPlayerKnowledgeSource source;
} CcSettlementKnowledge;

typedef struct CcFaction {
    CcId id;
    CcId kingdom_id;
    char name[CC_NAME_CAPACITY];
    CcFactionKind kind;
    int32_t power;
    int32_t support;
} CcFaction;

/* Read-only route geometry. Dispatch applies access, capacity and custody rules. */
typedef struct {
    CcId route_id;
    CcId origin_id;
    CcId destination_id;
    int32_t origin_milli;
    int32_t destination_milli;
    int32_t travel_days;
} CcFreightLeg;



typedef enum CcShipmentStatus {
    CC_SHIPMENT_UNUSED,
    CC_SHIPMENT_TRAVELLING,
    CC_SHIPMENT_ARRIVED,
    CC_SHIPMENT_LOST,
    CC_SHIPMENT_BLOCKED
} CcShipmentStatus;

typedef struct CcShipment {
    CcId id;
    CcId origin_id;
    CcId destination_id;
    CcId final_destination_id;
    CcId route_id;
    CcGood good;
    int32_t quantity;
    int32_t departure_day;
    int32_t arrival_day;
    CcShipmentStatus status;
} CcShipment;

typedef enum CcRoyalCarriageMode {
    CC_ROYAL_CARRIAGE_IDLE = 0,
    CC_ROYAL_CARRIAGE_REPOSITIONING,
    CC_ROYAL_CARRIAGE_DELIVERING,
    CC_ROYAL_CARRIAGE_BLOCKED,
    CC_ROYAL_CARRIAGE_WAITING_CAPACITY,
    CC_ROYAL_CARRIAGE_SITE_TRAVELLING,
    CC_ROYAL_CARRIAGE_SITE_WAITING,
    CC_ROYAL_CARRIAGE_SITE_UNLOADING,
    CC_ROYAL_CARRIAGE_ARCHIVE_RESERVED,
    CC_ROYAL_CARRIAGE_ARCHIVE_TRAVELLING,
    CC_ROYAL_CARRIAGE_ARCHIVE_WAITING,
    /* Schema 100: crown carriage road repair (docs/crown-carriage-roads.md).
       Modes are appended so saved values keep their meaning. */
    CC_ROYAL_CARRIAGE_REPAIR_TRAVELLING,
    CC_ROYAL_CARRIAGE_REPAIR_WORKING
} CcRoyalCarriageMode;

typedef struct CcRoyalCarriage {
    CcId id;
    CcId kingdom_id;
    CcId location_id;
    CcId route_id;
    CcId destination_id;
    CcId target_id;
    CcId active_shipment_id;
    CcRoyalCarriageMode mode;
    int32_t departure_day;
    int32_t arrival_day;
    int32_t blocked_since_day;
    int32_t next_dispatch_day;
    int32_t condition;
    int32_t trips_completed;
    int32_t cargo_losses;
    bool archive_contract;
} CcRoyalCarriage;

typedef enum CcCourierKind {
    CC_COURIER_WAR_DECLARATION,
    CC_COURIER_PEACE_OFFER,
    CC_COURIER_DRAGON_ALLIANCE,
    CC_COURIER_DRAGON_MUSTER
} CcCourierKind;

typedef enum CcCourierStatus {
    CC_COURIER_WAITING,
    CC_COURIER_TRAVELLING,
    CC_COURIER_WITH_PLAYER,
    CC_COURIER_DELIVERED,
    CC_COURIER_LOST,
    CC_COURIER_DISTORTED
} CcCourierStatus;

typedef struct CcCourier {
    CcId id;
    CcCourierKind kind;
    CcCourierStatus status;
    CcId issuer_kingdom_id;
    CcId recipient_kingdom_id;
    CcId origin_settlement_id;
    CcId destination_settlement_id;
    CcId current_settlement_id;
    CcId route_id;
    CcId cause_event_id;
    CcId situation_id;
    int32_t departure_day;
    int32_t arrival_day;
    int32_t reliability;
} CcCourier;

/* Bounded armed companies. Soldiers are a group under a named commander, not
   individuals; the commander is a real character with a home, an occupation
   and a place in the cast. Orders travel as dispatches (#646), so a
   checkpoint stands until a withdrawal order physically reaches it. */
typedef enum CcWarOrderKind {
    CC_WAR_ORDER_HOLD = 0,
    CC_WAR_ORDER_MARCH,
    CC_WAR_ORDER_CONTROL_ROUTE,
    CC_WAR_ORDER_WITHDRAW,
    CC_WAR_ORDER_CEASE
} CcWarOrderKind;

typedef struct CcWarParty {
    CcId id;
    CcId kingdom_id;
    CcId commander_character_id;
    CcId home_settlement_id;
    CcId current_settlement_id;
    CcId travel_route_id;
    CcId travel_destination_id;
    int32_t travel_arrival_day;
    int32_t members;
    CcWarOrderKind order;
    CcId order_route_id;
    CcId order_target_id;
    bool permits_player;
    int32_t battles_fought;
    int32_t casualties;
} CcWarParty;

/* A sealed letter. Reports carry dated, sourced claims about a road;
   orders instruct one named party. Neither does anything until delivered. */
typedef enum CcDispatchKind {
    CC_DISPATCH_ROAD_REPORT = 0,
    CC_DISPATCH_WITHDRAW_ORDER,
    CC_DISPATCH_CROSSING_PERMIT
} CcDispatchKind;

typedef struct CcDispatch {
    CcId id;
    CcDispatchKind kind;
    CcId route_id;
    CcId war_party_id;
    CcId origin_settlement_id;
    CcId recipient_settlement_id;
    int32_t issued_day;
    bool in_player_cargo;
    bool delivered;
} CcDispatch;

typedef enum CcBanditCampSize {
    CC_BANDIT_HIDEOUT,
    CC_BANDIT_CAMP,
    CC_BANDIT_WAR_CAMP,
    CC_BANDIT_OUTLAW_TOWN
} CcBanditCampSize;

typedef enum CcBanditRaidPhase {
    CC_BANDIT_RAID_IDLE,
    CC_BANDIT_RAID_SCOUTING,
    CC_BANDIT_RAID_MUSTERING,
    CC_BANDIT_RAID_OUTBOUND,
    CC_BANDIT_RAID_RETURNING
} CcBanditRaidPhase;

typedef struct CcBanditGroup {
    CcId id;
    CcId route_id;
    CcId camp_settlement_id;
    char name[CC_NAME_CAPACITY];
    int32_t members;
    int32_t supplies;
    int32_t influence;
    CcMoney coins;
    CcBanditCampSize camp_size;
    uint32_t service_mask;
    CcBanditRaidPhase raid_phase;
    CcId raid_target_id;
    CcGood raid_good;
    int32_t raid_quantity;
    int32_t raid_days_remaining;
    int32_t raids_completed;
} CcBanditGroup;

typedef enum CcGoblinTributePhase {
    CC_GOBLIN_TRIBUTE_IDLE,

    CC_GOBLIN_TRIBUTE_OUTBOUND,
    CC_GOBLIN_TRIBUTE_RETURNING,
    CC_GOBLIN_TRIBUTE_TO_DRAGON,

    CC_GOBLIN_TRIBUTE_PREPARING
} CcGoblinTributePhase;

typedef enum CcGoblinRaidMotive {
    CC_GOBLIN_RAID_NONE,
    CC_GOBLIN_RAID_HUNGER,
    CC_GOBLIN_RAID_EQUIPMENT,
    CC_GOBLIN_RAID_DRAGON_TRIBUTE
} CcGoblinRaidMotive;

typedef enum CcGoblinDragonSeedPhase {
    CC_GOBLIN_DRAGON_SEED_NONE,
    CC_GOBLIN_DRAGON_SEED_RUMORED,
    CC_GOBLIN_DRAGON_SEED_PREPARING
} CcGoblinDragonSeedPhase;

typedef struct CcGoblinSociety {
    CcId id;
    char name[CC_NAME_CAPACITY];
    int32_t members;

    int32_t cohesion;
    CcId lair_settlement_id;
    CcGoblinTributePhase tribute_phase;
    CcGoblinRaidMotive raid_motive;
    CcId tribute_target_id;
    CcId last_tribute_origin_id;
    CcId tribute_event_id;
    CcMoney carried_tribute;
    CcMoney lair_coins;
    int32_t carried_goods[CC_GOOD_COUNT];
    int32_t lair_stock[CC_GOOD_COUNT];
    CcId carried_treasure_id;
    int32_t tribute_days_remaining;
    int32_t tribute_cooldown_days;
    int32_t tributes_delivered;
    int32_t hoard_defenses;
    bool target_warned;
    int32_t expeditions_intercepted;
} CcGoblinSociety;


#define CC_GOBLIN_FACTION_COUNT 3
#define CC_CULT_SPECIES_COUNT 2
#define CC_CULT_RANK_COUNT 4
/* Colour order is independent of the dragon's inherited appearance. */
typedef enum CcGoblinColor {
    CC_GOBLIN_RED, CC_GOBLIN_PURPLE, CC_GOBLIN_BLUE
} CcGoblinColor;
typedef enum CcCultSpecies { CC_CULT_HUMAN, CC_CULT_GOBLIN } CcCultSpecies;
typedef enum CcCultRank {
    CC_CULT_INITIATE, CC_CULT_BEARER, CC_CULT_KEEPER, CC_CULT_VOICE
} CcCultRank;

typedef struct CcGoblinFaction {
    int32_t members;
    CcId dungeon_id;
    int32_t lair_room;
    int32_t porter_room;
    int32_t target_room;
    CcMoney coins;
    int32_t gold;
    int32_t gems;
    CcMoney carried_coins;
    int32_t carried_gold;
    int32_t carried_gems;
    CcMoney tribute;
    int32_t deliveries;
    int32_t hunted;
    CcId journey_event_id;
} CcGoblinFaction;

typedef struct CcDragonCult {
    int32_t devotion;
    CcMoney offering_coins;
    int32_t offering_stock[CC_GOOD_COUNT];
    CcGoblinDragonSeedPhase dragon_seed_phase;
    int32_t dragon_seed_days_remaining;
    /* Cohorts are subsets of the world population. Service promotes one
       member at a time through the same ranks for either species. */
    int32_t ranks[CC_CULT_SPECIES_COUNT][CC_CULT_RANK_COUNT];
    CcMoney service[CC_CULT_SPECIES_COUNT];
} CcDragonCult;

typedef struct CcGoblinPolitics {
    CcGoblinFaction factions[CC_GOBLIN_FACTION_COUNT];
    CcId dragon_id;
    int32_t contest_started_day;
    int32_t crown_faction; /* -1 while tribute is being counted. */
    int32_t raid_faction;
    int32_t next_hunt_faction;
} CcGoblinPolitics;

typedef enum CcDragonLifeStage {
    CC_DRAGON_STAGE_EGG,
    CC_DRAGON_STAGE_WHELP,
    CC_DRAGON_STAGE_WANDERER,
    CC_DRAGON_STAGE_CROWNED,
    CC_DRAGON_STAGE_DEEP_WYRM,
    CC_DRAGON_STAGE_UNCROWNED,
    CC_DRAGON_STAGE_AFTERDRAGON
} CcDragonLifeStage;

typedef enum CcDragonActivity {
    CC_DRAGON_ACTIVITY_DORMANT,
    CC_DRAGON_ACTIVITY_HUNTING,
    CC_DRAGON_ACTIVITY_RETALIATING,
    CC_DRAGON_ACTIVITY_BROODING,
    CC_DRAGON_ACTIVITY_AFTERMATH
} CcDragonActivity;

typedef enum CcDragonHairColor {
    CC_DRAGON_HAIR_PURPLE,
    CC_DRAGON_HAIR_RED,
    CC_DRAGON_HAIR_BLUE,
    CC_DRAGON_HAIR_COLOR_COUNT
} CcDragonHairColor;

typedef struct CcDragon {
    CcId id;
    char name[CC_NAME_CAPACITY];
    CcId lair_settlement_id;
    CcMoney hoard;
    int32_t hoard_goods[CC_GOOD_COUNT];
    CcId stolen_treasure_id;
    /* The first heart of this dragon; retained after loss or destruction. */
    CcId wyrmheart_id;
    CcMoney stolen_outstanding;
    CcId theft_actor_id;
    CcId retaliation_target_id;
    CcId hoard_event_id;
    CcId omen_event_id;
    int32_t omen_days_remaining;
    int32_t retaliations;
    bool slain;
    int32_t slain_day;
    /* Cumulative dragons slain in this world; successor hatchings keep
       counting. Unlike the end-state slain flag this never resets. */
    int32_t dragons_slain;
    CcDragonLifeStage life_stage;
    CcDragonActivity activity;
    int32_t age_days;
    int32_t body_condition;
    int32_t crown_strength;
    int32_t memory_integrity;
    int32_t territory_stability;
    int32_t territoryless_days;
    int32_t regional_influence;
    int32_t crown_continuity_days;
    int32_t hunt_cooldown_days;
    int32_t hunts;
    int32_t egg_count;
    int32_t brood_days_remaining;
    int32_t brood_cooldown_days;
    int32_t broods_laid;
    int32_t whelps_dispersed;
    int32_t afterdeath_days;
    CcId lifecycle_event_id;
    /* The dragon and its goblin court share this colour. */
    CcDragonHairColor hair_color;
} CcDragon;

typedef enum CcDragonCampaignPhase {
    CC_DRAGON_CAMPAIGN_IDLE,
    CC_DRAGON_CAMPAIGN_OUTBOUND,
    CC_DRAGON_CAMPAIGN_RETURNING
} CcDragonCampaignPhase;

typedef struct CcDragonCampaign {
    CcDragonCampaignPhase phase;
    uint32_t pledged_kingdom_mask;
    uint32_t alliance_kingdom_mask;
    CcId origin_settlement_id;
    CcId cause_event_id;
    CcId patron_character_id;
    CcId hero_character_id;
    int32_t days_remaining;
    int32_t cooldown_days;
    int32_t supplies[CC_GOOD_COUNT];
    CcMoney recovered_coins;
    int32_t attempts;
    int32_t victories;
    int32_t defeats;
} CcDragonCampaign;

typedef struct CcTreasure {
    CcId id;
    char name[CC_MAP_NAME_CAPACITY];
    CcId maker_settlement_id;
    CcId owner_id;
    CcId location_id;
    int32_t gold_content;
    int32_t gem_content;
    int32_t craft_work;
    int32_t appraised_value;
    int32_t created_day;
    bool destroyed;
} CcTreasure;

typedef enum CcHoardRaiderPhase {
    CC_HOARD_RAIDERS_IDLE,
    CC_HOARD_RAIDERS_OUTBOUND,
    CC_HOARD_RAIDERS_RETURNING
} CcHoardRaiderPhase;

typedef enum CcHoardRaidMotive {
    CC_HOARD_RAID_NO_MOTIVE,
    CC_HOARD_RAID_SOCIAL_RELIEF,
    CC_HOARD_RAID_WAR_FINANCE
} CcHoardRaidMotive;

typedef struct CcHoardRaiders {
    CcId id;
    char name[CC_NAME_CAPACITY];
    CcHoardRaiderPhase phase;
    CcHoardRaidMotive motive;
    CcId origin_settlement_id;
    CcId cause_event_id;
    CcMoney carried_treasure;
    int32_t days_remaining;
    int32_t cooldown_days;
    int32_t raids_completed;
    int32_t war_raids_completed;
    bool social_raid_latched;
    bool war_raid_latched;
} CcHoardRaiders;

typedef struct CcMonsterPopulation {
    CcId id;
    CcId dungeon_id;
    char name[CC_NAME_CAPACITY];
    int32_t population;
    int32_t pressure;
    int32_t hunting_pressure;
} CcMonsterPopulation;

typedef enum CcDungeonRoomKind {
    CC_DUNGEON_ROOM_MINE_MOUTH,
    CC_DUNGEON_ROOM_RAIL,
    CC_DUNGEON_ROOM_FLOODWAY,
    CC_DUNGEON_ROOM_WORKSHOP,
    CC_DUNGEON_ROOM_BRIDGE,
    CC_DUNGEON_ROOM_SHAFT,
    CC_DUNGEON_ROOM_ARCHIVE,
    CC_DUNGEON_ROOM_MARKET,
    CC_DUNGEON_ROOM_BARRACKS,
    CC_DUNGEON_ROOM_SHRINE,
    CC_DUNGEON_ROOM_VAULT,
    CC_DUNGEON_ROOM_THRESHOLD
} CcDungeonRoomKind;

typedef enum CcDungeonRoomFlag {
    CC_DUNGEON_ROOM_SAFE = 1U << 0U,
    CC_DUNGEON_ROOM_HAZARD = 1U << 1U,
    CC_DUNGEON_ROOM_STONEBACK = 1U << 2U,
    CC_DUNGEON_ROOM_GOBLIN = 1U << 3U,
    CC_DUNGEON_ROOM_DRAGON_SIGN = 1U << 4U,
    CC_DUNGEON_ROOM_OBJECTIVE = 1U << 5U,
    CC_DUNGEON_ROOM_SMUGGLER = 1U << 6U
} CcDungeonRoomFlag;

typedef enum CcDungeonRoomStateFlag {
    CC_DUNGEON_ROOM_DISCOVERED = 1U << 0U,
    CC_DUNGEON_ROOM_SEARCHED = 1U << 1U,
    CC_DUNGEON_ROOM_CLEARED = 1U << 2U,
    CC_DUNGEON_ROOM_OBJECTIVE_REACHED = 1U << 3U
} CcDungeonRoomStateFlag;

typedef enum CcDungeonLinkKind {
    CC_DUNGEON_LINK_PASSAGE,
    CC_DUNGEON_LINK_SECRET,
    CC_DUNGEON_LINK_SHORTCUT,
    CC_DUNGEON_LINK_DROP
} CcDungeonLinkKind;

typedef enum CcDungeonLinkFlag {
    CC_DUNGEON_LINK_DISCOVERED = 1U << 0U,
    CC_DUNGEON_LINK_OPEN = 1U << 1U
} CcDungeonLinkFlag;

typedef struct CcDungeonRoom {
    char name[CC_MAP_NAME_CAPACITY];
    CcDungeonRoomKind kind;
    int32_t depth;
    int32_t map_x;
    int32_t map_y;
    uint32_t flags;
    uint32_t state_flags;
    CcGood loot_good;
    int32_t loot_quantity;
} CcDungeonRoom;

typedef struct CcDungeonLink {
    int32_t from_room;
    int32_t to_room;
    CcDungeonLinkKind kind;
    uint32_t flags;
} CcDungeonLink;

typedef struct CcDungeon {
    CcId id;
    CcId settlement_id;
    char name[CC_NAME_CAPACITY];
    CcDungeonState state;
    int32_t depth;
    int32_t regional_pressure;
    uint32_t layout_seed;
    uint32_t encounter_random_state;
    int32_t room_count;
    int32_t link_count;
    CcDungeonRoom rooms[CC_MAX_DUNGEON_ROOMS];
    CcDungeonLink links[CC_MAX_DUNGEON_LINKS];
} CcDungeon;

typedef enum CcDungeonEncounterKind {
    CC_DUNGEON_ENCOUNTER_NONE,
    CC_DUNGEON_ENCOUNTER_STONEBACKS,
    CC_DUNGEON_ENCOUNTER_TITHE_KEEPERS,
    CC_DUNGEON_ENCOUNTER_GOBLIN_DESERTERS,
    CC_DUNGEON_ENCOUNTER_MONSTERS,
    CC_DUNGEON_ENCOUNTER_SMUGGLERS
} CcDungeonEncounterKind;

typedef enum CcDungeonEncounterApproach {
    CC_DUNGEON_APPROACH_PARLEY = 1,
    CC_DUNGEON_APPROACH_EVADE = 2,
    CC_DUNGEON_APPROACH_FORCE = 3
} CcDungeonEncounterApproach;

typedef struct CcDungeonExpedition {
    bool active;
    CcId dungeon_id;
    int32_t current_room;
    int32_t turns_elapsed;
    int32_t days_elapsed;
    int32_t light_remaining;
    int32_t noise;
    int32_t strain;
    int32_t maximum_depth;
    CcDungeonEncounterKind encounter_kind;
    int32_t encounter_reaction;
    int32_t encounter_room;
} CcDungeonExpedition;

typedef enum CcUnderroadNodeKind {
    CC_UNDERROAD_NODE_ENTRANCE = 0,
    CC_UNDERROAD_NODE_LAIR,
    CC_UNDERROAD_NODE_HOARD,
    CC_UNDERROAD_NODE_JUNCTION
} CcUnderroadNodeKind;

typedef enum CcUnderroadRoadKind {
    CC_UNDERROAD_ROAD_HAUL = 0,
    CC_UNDERROAD_ROAD_SMUGGLER,
    CC_UNDERROAD_ROAD_NATURAL
} CcUnderroadRoadKind;

/* A generated node in the Underroad network: a settlement entrance, a clan
   lair, the dragon's hoard, or a carved junction. */
typedef struct CcUnderroadNode {
    CcUnderroadNodeKind kind;
    int32_t settlement_id; /* index into settlements; -1 when unanchored */
    int32_t faction_id;    /* clan index for a lair; -1 otherwise */
    int32_t map_x;
    int32_t map_y;
    int32_t depth;
    int32_t discovered;
    char name[CC_MAP_NAME_CAPACITY];
    uint32_t seed;
} CcUnderroadNode;

/* A goblin road between two nodes. Condition decays and clearance grows with
   goblin labour; both are carried so later phases can move them. */
typedef struct CcUnderroadRoad {
    int32_t from_node;
    int32_t to_node;
    CcUnderroadRoadKind kind;
    int32_t depth;
    int32_t length_cells;
    int32_t clearance;
    int32_t condition;
    int32_t security;
    int32_t toll_milli;
    int32_t dig_progress_milli;
    int32_t faction_id;
    int32_t traversed;
    uint32_t seed;
} CcUnderroadRoad;

/* The macro Underroad: the generated graph the goblins use and the player will
   travel. Generated once from the world seed; deterministic. */
typedef struct CcUnderroadNetwork {
    bool generated;
    uint32_t layout_seed;
    uint32_t revision;
    int32_t node_count;
    int32_t road_count;
    CcUnderroadNode nodes[CC_MAX_UNDERROAD_NODES];
    CcUnderroadRoad roads[CC_MAX_UNDERROAD_ROADS];
} CcUnderroadNetwork;

typedef enum CcSituationKind {
    CC_SITUATION_RELIEF_DELIVERY,
    CC_SITUATION_ROUTE_REPAIR,
    CC_SITUATION_MONSTER_EXPEDITION,
    CC_SITUATION_BLACK_MARKET_DELIVERY,
    CC_SITUATION_COURIER_DELIVERY
} CcSituationKind;

typedef enum CcSituationStatus {
    CC_SITUATION_ACTIVE,
    CC_SITUATION_RESOLVED,
    CC_SITUATION_FAILED
} CcSituationStatus;

typedef enum CcQuestObjectiveKind {
    CC_QUEST_OBJECTIVE_DELIVER_GOODS,
    CC_QUEST_OBJECTIVE_RESTORE_ROUTE,
    CC_QUEST_OBJECTIVE_SETTLE_DUNGEON,
    CC_QUEST_OBJECTIVE_ESCORT_COURIER
} CcQuestObjectiveKind;

typedef enum CcQuestEndReason {
    CC_QUEST_END_NONE,
    CC_QUEST_END_COMPLETED,
    CC_QUEST_END_EXPIRED,
    CC_QUEST_END_REFUSED,
    CC_QUEST_END_INVALIDATED,
    CC_QUEST_END_COURIER_LOST
} CcQuestEndReason;

typedef enum CcFrontKind {
    CC_FRONT_SUPPLY_CRISIS,
    CC_FRONT_MONSTER_PRESSURE,
    CC_FRONT_COURIER_DISPATCH
} CcFrontKind;

typedef enum CcFrontStatus {
    CC_FRONT_ACTIVE,
    CC_FRONT_RESOLVED,
    CC_FRONT_FAILED,
    CC_FRONT_INVALIDATED
} CcFrontStatus;

typedef enum CcFrontOutcome {
    CC_FRONT_OUTCOME_NONE,
    CC_FRONT_OUTCOME_RELIEF_DELIVERED,
    CC_FRONT_OUTCOME_ROUTE_RESTORED,
    CC_FRONT_OUTCOME_NIGHT_ROAD,
    CC_FRONT_OUTCOME_MONSTER_SETTLED,
    CC_FRONT_OUTCOME_DISPATCH_DELIVERED,
    CC_FRONT_OUTCOME_PRESSURE_WON
} CcFrontOutcome;

typedef enum CcFrontStage {
    CC_FRONT_STAGE_RUMBLING,
    CC_FRONT_STAGE_PRESSING,
    CC_FRONT_STAGE_BREAKING,
    CC_FRONT_STAGE_CLOSED
} CcFrontStage;

typedef struct CcQuestClock {
    int32_t value;
    int32_t limit;
    CcId created_by_event_id;
    CcId resolved_by_event_id;
} CcQuestClock;

typedef struct CcQuestObjective {
    CcQuestObjectiveKind kind;
    CcId target_id;
    CcGood good;
    int32_t required;
    CcQuestClock progress;
    CcQuestClock danger;
    CcId evidence_event_ids[CC_MAX_QUEST_EVIDENCE];
    int32_t evidence_count;
} CcQuestObjective;

typedef enum CcCharacterRole {
    CC_CHARACTER_OFFICIAL,
    CC_CHARACTER_LABORER,
    CC_CHARACTER_SCOUT,
    CC_CHARACTER_TRAVELLER,
    CC_CHARACTER_REFUGEE,
    CC_CHARACTER_COURIER
} CcCharacterRole;

typedef enum CcCharacterRoutine {
    CC_CHARACTER_ROUTINE_HOME,
    CC_CHARACTER_ROUTINE_WORK,
    CC_CHARACTER_ROUTINE_INN,
    CC_CHARACTER_ROUTINE_ROAD
} CcCharacterRoutine;

typedef enum CcCharacterOccupation {
    CC_OCCUPATION_NONE,
    CC_OCCUPATION_WOODCUTTER,
    CC_OCCUPATION_SHEPHERD,
    CC_OCCUPATION_MILLER,
    CC_OCCUPATION_SMITH,
    CC_OCCUPATION_QUARRYMAN,
    CC_OCCUPATION_FARMER,
    CC_OCCUPATION_BAKER,
    CC_OCCUPATION_INNKEEPER,
    CC_OCCUPATION_CARTWRIGHT,
    CC_OCCUPATION_SCRIBE,
    CC_OCCUPATION_COUNT
} CcCharacterOccupation;

typedef enum CcCharacterGoal {
    CC_CHARACTER_GOAL_KEEP_ORDER,
    CC_CHARACTER_GOAL_SECURE_LIVELIHOOD,
    CC_CHARACTER_GOAL_SURVIVE_CRISIS,
    CC_CHARACTER_GOAL_CARRY_NEWS
} CcCharacterGoal;

typedef enum CcCharacterActivity {
    CC_CHARACTER_ACTIVITY_WORKING,
    CC_CHARACTER_ACTIVITY_SEEKING_AID,
    CC_CHARACTER_ACTIVITY_PREPARING,
    CC_CHARACTER_ACTIVITY_RECOVERING,
    CC_CHARACTER_ACTIVITY_HIDING,
    CC_CHARACTER_ACTIVITY_TRAVELLING
} CcCharacterActivity;

typedef enum CcCharacterMemoryKind {
    CC_CHARACTER_MEMORY_NONE,
    CC_CHARACTER_MEMORY_MET_PLAYER,
    CC_CHARACTER_MEMORY_PLAYER_PROMISED,
    CC_CHARACTER_MEMORY_PLAYER_HELPED,
    CC_CHARACTER_MEMORY_PLAYER_WITHDREW,
    CC_CHARACTER_MEMORY_PROMISE_FULFILLED,
    CC_CHARACTER_MEMORY_PROMISE_FAILED,
    CC_CHARACTER_MEMORY_NPC_PROMISED
} CcCharacterMemoryKind;

typedef enum CcCharacterResponse {
    CC_CHARACTER_RESPONSE_LISTEN = 1,
    CC_CHARACTER_RESPONSE_PLEDGE_HELP = 2,
    CC_CHARACTER_RESPONSE_REPORT_EVIDENCE = 3,
    CC_CHARACTER_RESPONSE_KEEP_CONFIDENCE = 4
} CcCharacterResponse;

typedef enum CcKnowledgeKind {
    CC_KNOWLEDGE_NONE,
    CC_KNOWLEDGE_PROBLEM_RUMOR,
    CC_KNOWLEDGE_WITNESS_ACCOUNT,
    CC_KNOWLEDGE_IMMEDIATE_STAKE,
    CC_KNOWLEDGE_OFFER
} CcKnowledgeKind;

typedef enum CcKnowledgeCertainty {
    CC_KNOWLEDGE_DOUBTFUL = 1,
    CC_KNOWLEDGE_TOLD = 2,
    CC_KNOWLEDGE_WITNESSED = 3
} CcKnowledgeCertainty;

typedef enum CcRelationshipHistory {
    CC_RELATIONSHIP_HISTORY_NONE,
    CC_RELATIONSHIP_HISTORY_OLD_FRIENDS,
    CC_RELATIONSHIP_HISTORY_FORMER_PARTNERS,
    CC_RELATIONSHIP_HISTORY_PROFESSIONAL_RIVALS,
    CC_RELATIONSHIP_HISTORY_COWORKERS
} CcRelationshipHistory;

typedef enum CcSituationDiscoveryStage {
    CC_DISCOVERY_OFFER,
    CC_DISCOVERY_RUMOR,
    CC_DISCOVERY_WITNESS,
    CC_DISCOVERY_DECISION,
    CC_DISCOVERY_AUTHORITY
} CcSituationDiscoveryStage;

typedef enum CcSituationLeadPath {
    CC_LEAD_PATH_UNDECIDED,
    CC_LEAD_PATH_REPORT,
    CC_LEAD_PATH_CONFIDENCE
} CcSituationLeadPath;

typedef struct CcCharacterMemory {
    CcCharacterMemoryKind kind;
    CcId subject_id;
    CcId event_id;
    int32_t day;
} CcCharacterMemory;

/* Detailed engine history has a bounded lifetime. Held accounts keep their
   own source name; actor knowledge never comes from this store. */
typedef struct CcHistoricCharacter {
    CcId id;
    CcId ancestor_id;
    CcId home_settlement_id;
    char name[CC_NAME_CAPACITY];
    int32_t birth_day;
    int32_t death_day;
    int32_t generation;
    CcCharacterRole role;
    int32_t importance;
} CcHistoricCharacter;

typedef struct CcCharacterKnowledge {
    CcKnowledgeKind kind;
    CcId subject_id;
    CcId source_character_id;
    CcId event_id;
    CcKnowledgeCertainty certainty;
    bool private_knowledge;
    int32_t day;
    char source_name[CC_NAME_CAPACITY];
} CcCharacterKnowledge;

typedef struct CcCharacter {
    CcId id;
    char name[CC_NAME_CAPACITY];
    CcId ancestor_id;
    int32_t birth_day;
    int32_t death_day;
    int32_t generation;
    CcId home_settlement_id;
    CcId current_settlement_id;
    CcId faction_id;
    CcCharacterRole role;
    CcCharacterOccupation occupation;
    CcCharacterGoal goal;
    CcCharacterActivity activity;
    uint32_t appearance_seed;
    int32_t player_disposition;
    int32_t stress;
    int32_t courage;
    CcMoney travel_coins;
    CcId bandit_group_id;
    int32_t hungry_days;
    int32_t unsheltered_nights;
    /* A journey in progress. News rides with the traveller: arriving syncs the
       carrier's stories into the new town, which is what makes retelling happen. */
    CcId travel_destination_id;
    int32_t travel_arrival_day;
    bool detail_active;
    int32_t last_active_day;
    int32_t introduced_day;
    CcCharacterMemory memories[CC_CHARACTER_MEMORY_CAPACITY];
    int32_t memory_count;
    int32_t memory_write_index;
    CcCharacterKnowledge knowledge[CC_CHARACTER_KNOWLEDGE_CAPACITY];
    int32_t knowledge_count;
    int32_t knowledge_write_index;
} CcCharacter;

typedef struct CcRelationship {
    CcId from_character_id;
    CcId to_character_id;
    int32_t affinity;
    int32_t trust;
    int32_t obligation;
    CcRelationshipHistory history;
    CcId cause_event_id;
} CcRelationship;

typedef struct CcSituation {
    CcId id;
    CcSituationKind kind;
    CcSituationStatus status;
    CcId issuer_faction_id;
    CcId target_id;
    CcId cause_event_id;
    CcGood good;
    int32_t quantity;
    int32_t progress;
    CcMoney reward;
    int32_t created_day;
    int32_t deadline_day;
    CcId sponsor_character_id;
    CcId affected_character_id;
    CcId front_id;
    CcQuestEndReason end_reason;
    CcQuestObjective objective;
    CcId witness_character_id;
    CcSituationDiscoveryStage discovery_stage;
    CcSituationLeadPath lead_path;
    CcId lead_event_id;
    /* Schema 109: loading is separate from delivery progress. One crate can
       be in the player's hands between the granary stack and the carriage. */
    int32_t loading_progress;
    bool loading_crate_carried;
    char sponsor_name[CC_NAME_CAPACITY];
    char affected_name[CC_NAME_CAPACITY];
} CcSituation;

typedef struct CcFront {
    CcId id;
    CcFrontKind kind;
    CcFrontStatus status;
    CcFrontOutcome outcome;
    CcId anchor_id;
    CcId cause_event_id;
    CcId created_event_id;
    CcId resolved_event_id;
    int32_t created_day;
    int32_t resolved_day;
    CcQuestClock portent;
    CcId situation_ids[CC_MAX_FRONT_SITUATIONS];
    int32_t situation_count;
    char premise[CC_EVENT_TEXT_CAPACITY];
} CcFront;

typedef struct CcQuestOutcomeRecord {
    CcId id;
    CcId situation_id;
    CcId front_id;
    CcSituationKind situation_kind;
    CcFrontKind front_kind;
    CcSituationStatus situation_status;
    CcQuestEndReason end_reason;
    CcFrontOutcome front_outcome;
    CcId target_id;
    CcId sponsor_character_id;
    CcId affected_character_id;
    CcId cause_event_id;
    CcId resolved_event_id;
    int32_t resolved_day;
    int32_t progress_value;
    int32_t progress_limit;
    int32_t danger_value;
    int32_t danger_limit;
} CcQuestOutcomeRecord;

typedef enum CcJourneyOutcome {
    CC_JOURNEY_OUTCOME_NONE,
    CC_JOURNEY_OUTCOME_COMBAT,
    CC_JOURNEY_OUTCOME_NEGOTIATED
} CcJourneyOutcome;

typedef enum CcJourneyPhase {
    CC_JOURNEY_PHASE_NONE,
    CC_JOURNEY_PHASE_TRAVELLING,
    CC_JOURNEY_PHASE_BLOCKED,
    CC_JOURNEY_PHASE_RESTING,
    CC_JOURNEY_PHASE_ROAD_CHOICE
} CcJourneyPhase;

typedef enum CcJourneyStopKind {
    CC_JOURNEY_STOP_NONE = 0,
    CC_JOURNEY_STOP_MIDDAY,
    CC_JOURNEY_STOP_OVERNIGHT
} CcJourneyStopKind;

typedef enum CcJourneyPace {
    CC_JOURNEY_PACE_CAREFUL = 0,
    CC_JOURNEY_PACE_STEADY,
    CC_JOURNEY_PACE_PUSH
} CcJourneyPace;

typedef enum CcCarriageMode {
    CC_CARRIAGE_PARKED,
    CC_CARRIAGE_MOVING,
    CC_CARRIAGE_STOPPED
} CcCarriageMode;

typedef struct CcWorldClock {
    uint64_t tick;
    int32_t minute_subticks;
    int32_t game_minutes_per_second;
} CcWorldClock;

typedef struct CcJourneyEncounter {
    bool active;
    CcJourneyPhase phase;
    CcId situation_id;
    CcId origin_id;
    CcId destination_id;
    CcId route_id;
    int32_t danger;
    int32_t bargain_cost;
    int32_t departure_day;
    int32_t elapsed_subticks;
    int32_t total_subticks;
    int32_t encounter_subticks;
    int32_t fare_reserved; /* Historical departure charge; new journeys use zero. */
    CcJourneyPace pace;
    bool encounter_triggered;
    bool ambush_pending;
    bool ambush_warned;
    bool ambush_resolved;
    uint32_t road_site_stop_mask;
    CcId parent_event_id;
    bool road_position_active;
    bool road_waiting_choice;
    CcId road_journey_id;
    CcId road_goal_id;
    CcId road_segment_id;
    CcId road_anchor_id;
    CcId road_stop_anchor_id;
    CcId road_return_anchor_id;
    int32_t road_direction;
    int32_t road_line; /* -1 left, 0 centre, 1 right in travel direction. */
    int32_t road_coordinate_units;
    int32_t road_distance_travelled_units;
    int32_t road_distance_remaining_units;
    int32_t road_leg_length_units;
    int32_t road_leg_start_coordinate_units;
    int32_t road_leg_end_coordinate_units;
    int32_t road_leg_elapsed_subticks;
    int32_t road_leg_total_subticks;
    int32_t road_geometry_length_units;
    int32_t road_compatibility_milli;
    uint32_t road_revision;
    int32_t road_geometry_x_units[33];
    int32_t road_geometry_z_units[33];
} CcJourneyEncounter;

typedef struct CcTravelPreview {
    CcId route_id;
    CcId destination_id;
    CcMoney provision_cost; /* Zero for free departures from schema 41 onward. */
    int32_t travel_days;
    int32_t claimed_condition;
    int32_t claimed_danger;
    int32_t chart_accuracy;
    int32_t horse_feed_required;
    int32_t horse_readiness;
    int32_t travel_watches;
    int32_t overnight_stops;
    int32_t departure_wait_minutes;
    int32_t road_house_distance_miles;
    CcMoney road_house_cost;
    const char *road_house_name;
    bool rain_expected;
    bool opening_half_day;
    bool charted;
    bool destination_known;
    bool sponsored_guide;
} CcTravelPreview;

typedef enum CcHorseCareSource {
    CC_HORSE_CARE_NO_FEED,
    CC_HORSE_CARE_TRAY,
    CC_HORSE_CARE_CARGO,
    CC_HORSE_CARE_MARKET
} CcHorseCareSource;

typedef struct CcHorseCarePreview {
    bool available;
    CcHorseCareSource source;
    CcMoney cost;
    int32_t days;
    bool weekly_feed_due;
    const char *reason;
} CcHorseCarePreview;

typedef struct CcCarriageState {
    CcCarriageMode mode;
    CcId location_id;
    CcId route_id;
    CcId origin_id;
    CcId destination_id;
    int32_t progress_milli;
    int32_t speed_milli_per_second;
    int32_t condition;
} CcCarriageState;

typedef struct CcDelayedEcho {
    bool active;
    CcId situation_id;
    CcId settlement_id;
    CcId parent_event_id;
    CcJourneyOutcome outcome;
    int32_t due_day;
    char character_name[CC_NAME_CAPACITY];
} CcDelayedEcho;

typedef struct CcEvent {
    CcId id;
    int32_t day;
    CcEventKind kind;
    CcId subject_id;
    CcId location_id;
    CcId parent_id;
    CcId actor_id;
    CcId target_id;
    CcId beneficiary_id;
    CcId witness_id;
    int32_t magnitude;
    char text[CC_EVENT_TEXT_CAPACITY];
} CcEvent;

#define CC_MAX_FOOD_AGREEMENTS 32
typedef enum CcFoodAgreementStatus {
    CC_FOOD_AGREEMENT_PROPOSED,
    CC_FOOD_AGREEMENT_ACCEPTED,
    CC_FOOD_AGREEMENT_FULFILLED,
    CC_FOOD_AGREEMENT_FAILED
} CcFoodAgreementStatus;

typedef struct CcFoodAgreement {
    CcId id, payer_id, beneficiary_id, place_id, accepted_event_id, outcome_event_id;
    CcMoney total_cost;
    int32_t quantity, unit_price, created_day, accepted_day;
    CcFoodAgreementStatus status;
} CcFoodAgreement;

#define CC_FEED_TRAY_CAPACITY 10

typedef struct CcPlayerCompany {
    CcId id;
    CcId location_id;
    CcMoney coins;
    int32_t cargo[CC_GOOD_COUNT];
    int32_t treasure_cargo_slots;
    int32_t cargo_capacity;
    int32_t passenger_capacity;
    int32_t map_capacity;
    int32_t reputation;
    /* Schema 101: the carriage's feed tray, in wheat units. One crate of
       wheat (the trade unit) fills it; the team eats from it in town. */
    int32_t feed_tray_wheat;
    uint32_t map_catalogue_mask;
    uint32_t map_archive_mask;
    uint32_t road_book_site_discovery_mask;
    CcRouteKnowledge route_knowledge[CC_MAX_ROUTES];
    CcSettlementKnowledge settlement_knowledge[CC_MAX_SETTLEMENTS];
    CcId accepted_situation_id;
    /* Schema 120: a temporary allowance above cargo_capacity. Legacy mine
       saves could hold a full carriage and a separate carried pack; the
       migration grants exactly enough allowance to merge the pack without
       losing it, instead of permanently enlarging the carriage. It clears
       itself once cargo used falls back to cargo_capacity. */
    int32_t cargo_overflow_allowance;
} CcPlayerCompany;

typedef enum CcMinePhase {
    CC_MINE_NONE, CC_MINE_YARD, CC_MINE_LEVEL
} CcMinePhase;

typedef enum CcMineEncounterOutcome {
    CC_MINE_ENCOUNTER_OPEN,
    CC_MINE_ENCOUNTER_BARGAINED,
    CC_MINE_ENCOUNTER_CONTESTED,
    CC_MINE_ENCOUNTER_BROKEN_CONTACT
} CcMineEncounterOutcome;

typedef enum CcMineReturnKind {
    CC_MINE_RETURN_NONE,
    CC_MINE_RETURN_HAUL,
    CC_MINE_RETURN_INFORMATION
} CcMineReturnKind;

typedef struct CcMineVisit {
    CcMinePhase phase;
    CcId site_id;
    int32_t x, y;
    int32_t revision;
    int32_t return_speed;
    int32_t light;
    int32_t steps;
    uint32_t seen;
    bool bar_open;
    bool surveyed;
    int32_t pack[CC_GOOD_COUNT];
    /* Schema 103: one goblin-hauler load and player-owned cache in the
       six-room mine. Schema 104 adds its one persistent offer and outcomes. */
    CcId source_id;
    CcId source_owner_id;
    CcId cache_id;
    CcId cache_owner_id;
    CcId bread_source_entry_id;
    CcId iron_source_entry_id;
    CcId gold_source_entry_id;
    CcId gems_source_entry_id;
    int32_t source_x, source_y;
    int32_t cache_x, cache_y;
    bool source_released;
    bool bypass_route_seen;
    bool contest_active;
    uint8_t encounter_outcome;
    uint8_t player_injury;
    /* Schema 106: stable sources for the lead, survey, and one return. */
    int32_t return_revision;
    CcId lead_source_id;
    CcId lead_event_id;
    int32_t lead_day;
    bool lead_document;
    CcId survey_source_id;
    CcId survey_event_id;
    int32_t survey_read_day;
    int32_t survey_observed_day;
    CcId bypass_event_id;
    int32_t bypass_day;
    CcId haul_receipt_event_id;
    int32_t haul_receipt_quantity;
    int32_t haul_receipt_good;
    CcId report_recipient_id;
    CcId report_event_id;
    int32_t report_day;
    int32_t report_quantity;
    int32_t report_good;
    uint8_t report_kind;
    uint8_t reported_encounter_outcome;
} CcMineVisit;

typedef struct CcCommand {
    CcCommandKind kind;
    CcId actor_id;
    CcId target_id;
    CcId secondary_id;
    CcGood good;
    int32_t amount;
    CcDungeonState dungeon_state;
} CcCommand;

#define CC_PONY_COUNT 7

typedef struct CcPony {
    CcId route_id;
    CcId last_seen_route;
    int32_t bond;
    int32_t quests_completed;
    int32_t releases;
    int32_t last_met_day;
    int32_t quest_kind;
    int32_t quest_amount;
    int32_t health;
    int32_t fatigue;
    int32_t hunger;
    bool seen;
    bool ready;
} CcPony;

typedef struct CcPonyCompany {
    int32_t team[2];
    int32_t encounter;
    CcPony ponies[CC_PONY_COUNT];
} CcPonyCompany;

/* One committed recruitment reservation. Status 0 is empty; 1 waits, 2 travels, 3 arrived, 4 failed, 5 trained. */
typedef struct CcArchiveRecruitmentOrder {
    int32_t status;
    CcId person_id, trainer_id, seat_id, origin_id, first_route_id, first_hop_id;
    CcId donor_ids[2], patron_ids[2];
    CcMoney donor_shares[2], purse;
    int32_t wheat, paper, tools, travel_wheat, start_day, training_days, trainer_days;
    int64_t arrival_estimate, ready_estimate;
    CcId current_id, leg_route_id, leg_hop_id;
    int32_t leg_arrival_day, provisioned_days, arrived_day;
    int32_t labor_days, trainer_labor_days, last_work_day, wages_paid;
} CcArchiveRecruitmentOrder;

typedef struct CcArchiveStaff {
    CcId person_ids[CC_MAX_SCRIBES], seat_id;
    int32_t legacy_scribes;
    bool active;
} CcArchiveStaff;

typedef struct CcGrainSupply {
    CcId organiser_id, supplier_id, route_id, shipment_id;
    CcMoney purse, spent;
    int32_t ordered, delivered, lost, redirected;
    int32_t last_dispatch_day, last_arrival_day;
    bool enabled;
} CcGrainSupply;

typedef enum CcGrainSupplyStatus {
    CC_GRAIN_READY, CC_GRAIN_INACTIVE, CC_GRAIN_CONTACT, CC_GRAIN_BAKERY,
    CC_GRAIN_STOCKED, CC_GRAIN_TRANSIT, CC_GRAIN_BLOCKED, CC_GRAIN_CARRIAGE,
    CC_GRAIN_SUPPLIER, CC_GRAIN_ROUTE, CC_GRAIN_FUNDS
} CcGrainSupplyStatus;

typedef struct CcGrainDeliveryPlan {
    CcId organiser_id, supplier_id, route_id, carriage_id, next_hop_id;
    int32_t path_capacity;
    CcGrainSupplyStatus status;
    char reason[192];
} CcGrainDeliveryPlan;

typedef struct CcNotice {
    CcId situation_id, event_id, settlement_id, sponsor_id;
    int32_t day;
    char text[CC_EVENT_TEXT_CAPACITY];
} CcNotice;

typedef struct CcNoticeBoard {
    bool ready;
    CcNotice notices[CC_MAX_SITUATIONS];
} CcNoticeBoard;

/* The Return, milestone 4: one piece of news about a town that the company
   met on the road since it last left that town. A zero channel is an empty
   slot. The kind, detail and subject match a CcReturnChange. */
#define CC_RETURN_ROAD_NEWS 3
typedef struct CcRoadNews {
    int32_t channel;    /* CcRoadNewsChannel: told, read, or witnessed */
    int32_t kind;       /* CcReturnChangeKind */
    int32_t detail;
    int32_t confidence; /* 0..100; a notice or the company's own eyes is 100 */
    CcId subject_id;
    CcId event_id;      /* the evidence event, or 0 */
    CcId source_id;     /* the traveller who told it; 0 for read or witnessed */
    CcId route_id;      /* the road it was met on */
    int32_t story_slot; /* the gossip slot the traveller told, or -1 */
    int32_t day;
    uint64_t tick;      /* the world tick it was met, for the travel view */
} CcRoadNews;

/* The Return: how the company last saw a town, captured when it leaves.
   A zero settlement_id means the company has not left that town yet. */
#define CC_RETURN_FACES 4
typedef struct CcTownSeen {
    CcId settlement_id;
    CcId kingdom_id;
    CcId ruler_id;
    CcId face_ids[CC_RETURN_FACES];
    char ruler_name[CC_NAME_CAPACITY];
    char face_names[CC_RETURN_FACES][CC_NAME_CAPACITY];
    int32_t seen_day;
    uint32_t conditions;
    uint32_t service_mask;
    uint32_t threats;
    int32_t population;
    int32_t security;
    int32_t prosperity;
    int32_t hunger;
    int32_t fire_damage;
    int32_t stock[CC_GOOD_COUNT];
    int32_t price[CC_GOOD_COUNT];
    /* News about this town met on the road since then (schema 123). */
    CcRoadNews road_news[CC_RETURN_ROAD_NEWS];
} CcTownSeen;

typedef struct CcReturnMemory {
    CcTownSeen towns[CC_MAX_SETTLEMENTS];
} CcReturnMemory;

typedef struct CcSim {
    uint32_t schema_version;
    uint32_t generator_version;
    uint32_t world_seed;
    uint32_t random_state;
    int32_t current_day;
    uint64_t next_entity_serial;
    CcMoney iron_ledger_reserve;
    CcKingdom kingdoms[CC_MAX_KINGDOMS];
    CcSettlement settlements[CC_MAX_SETTLEMENTS];
    CcRoute routes[CC_MAX_ROUTES];
    CcRoadSite road_sites[CC_MAX_ROAD_SITES];
    CcMap maps[CC_MAX_MAPS];
    CcTreasure treasures[CC_MAX_TREASURES];
    CcCustodyState custody;
    CcFaction factions[CC_MAX_FACTIONS];
    CcShipment shipments[CC_MAX_SHIPMENTS];
    CcGrainSupply grain_supplies[CC_MAX_SETTLEMENTS];
    CcRoyalCarriage royal_carriages[CC_MAX_KINGDOMS];
    int32_t royal_trade_week;
    int32_t royal_route_slots_used[CC_MAX_ROUTES];
    CcCourier couriers[CC_MAX_COURIERS];
    CcWarParty war_parties[CC_MAX_WAR_PARTIES];
    int32_t war_party_count;
    CcDispatch dispatches[CC_MAX_DISPATCHES];
    int32_t dispatch_count;
    CcBanditGroup bandits[CC_MAX_BANDITS];
    CcGoblinSociety goblins;
    CcDragonCult dragon_cult;
    CcGoblinPolitics goblin_politics;
    CcDragon dragon;
    CcDragonCampaign dragon_campaign;
    CcHoardRaiders hoard_raiders;
    CcMonsterPopulation monsters[CC_MAX_MONSTERS];
    CcDungeon dungeons[CC_MAX_DUNGEONS];
    CcDungeonExpedition dungeon_expedition;
    CcUnderroadNetwork underroad;
    CcSituation situations[CC_MAX_SITUATIONS];
    CcFront fronts[CC_MAX_FRONTS];
    CcQuestOutcomeRecord quest_outcomes[CC_MAX_QUEST_OUTCOMES];
    CcCharacter characters[CC_MAX_CHARACTER_RECORDS];
    CcCensus census;
    CcRelationship relationships[CC_MAX_RELATIONSHIPS];
    int32_t relationship_count;
    CcEvent events[CC_MAX_EVENTS];
    CcFoodAgreement food_agreements[CC_MAX_FOOD_AGREEMENTS];
    int32_t food_agreement_count;
    CcPlayerCompany player;
    CcPonyCompany pony_company;
    CcHorse horse_team[CC_CARRIAGE_HORSE_COUNT];
    CcHorse stable_horses[CC_MAX_STABLE_HORSES];
    int32_t stable_horse_count;
    CcWorldClock clock;
    CcArchives archives;
    CcArchiveRecruitmentOrder archive_recruitment;
    int32_t archive_training_week;
    CcArchiveStaff archive_staff;
    CcArchiveConvoyOrder archive_convoy;
    CcNoticeBoard notice_board;
    CcScrivenState scriven;
    CcCrownCalendar crown_calendar;
    CcWantsState wants;
    CcReturnMemory return_memory;
    CcGossip gossip[CC_MAX_GOSSIP];
    CcGossipCarrier gossip_carriers[CC_MAX_GOSSIP_CARRIERS];
    CcId gossip_last_event_id;
    uint32_t posted_situation_mask;
    CcJourneyEncounter journey;
    CcCarriageState carriage;
    CcMineVisit mine;
    CcDelayedEcho delayed_echo;
    CcDelayedEcho pending_echoes[CC_MAX_PENDING_ECHOES];
    int32_t pending_echo_count;
    CcId resolved_journey_situation_id;
    CcJourneyOutcome resolved_journey_outcome;
    int32_t kingdom_count;
    int32_t settlement_count;
    int32_t route_count;
    int32_t road_site_count;
    int32_t map_count;
    int32_t treasure_count;
    int32_t faction_count;
    int32_t shipment_count;
    int32_t royal_carriage_count;
    int32_t bandit_count;
    int32_t monster_count;
    int32_t dungeon_count;
    int32_t situation_count;
    int32_t front_count;
    int32_t quest_outcome_count;
    int32_t character_count;
    int32_t character_births;
    int32_t character_deaths;
    int32_t event_count;
    int32_t event_write_index;
    int32_t courier_count;
    CcDiplomaticState diplomacy[CC_MAX_KINGDOMS][CC_MAX_KINGDOMS];
    int32_t diplomacy_changed_day[CC_MAX_KINGDOMS][CC_MAX_KINGDOMS];
    int32_t last_shortage_level[CC_MAX_SETTLEMENTS];
    int32_t last_bandit_level[CC_MAX_BANDITS];
    int32_t last_monster_level[CC_MAX_MONSTERS];
    int32_t historic_character_count;
    CcHistoricCharacter historic_characters[CC_MAX_HISTORIC_CHARACTERS];
} CcSim;

/* Every field of CcSim is spelled out by hand in four other places: CcSimHash,
   the cc_save.c write path, the cc_save.c read path and its migration branch,
   and CcSimValidate. Nothing links them, and every way of forgetting one is
   silent -- an unhashed field makes the "the world did not change" assertions
   throughout the tests pass when they should fail, and lets a save round trip
   compare equal on a field that was never written.

   So pin the size. Adding or removing a field trips this instead, and the
   message names what to go and update. Recompute with a printf of sizeof and
   update the number in the same commit as the field.

   The value is identical on arm64, x86_64 and wasm32: CcSim holds only
   fixed-width integers, bools, enums, char arrays and nested structs of the
   same, so there is no pointer or size_t to make it vary by target. */
_Static_assert(sizeof(CcSim) == 1740176,
               "CcSim changed size: update CcSimHash, the cc_save.c read and "
               "write paths, and CcSimValidate, then update this size.");

const char *CcPonyName(int32_t pony);
const char *CcPonyPersonality(int32_t pony);
void CcPonyQuestText(const CcSim *sim, int32_t pony, char *text, size_t capacity);
CcGood CcPonyQuestGood(const CcPony *pony);
void CcPoniesInit(CcSim *sim);
bool CcPoniesValidate(const CcSim *sim);
int32_t CcPonyOnRoad(const CcSim *sim);
bool CcPoniesApply(CcSim *sim, const CcCommand *command, char *error, size_t capacity);

void CcSimInit(CcSim *sim, uint32_t seed);

void CcSimInitializeDragonCycle(CcSim *sim);
void CcSimInitializeDragonEcology(CcSim *sim);
void CcSimInitializeHoardRaiders(CcSim *sim);
void CcSimInitializeAnimalEconomy(CcSim *sim);
void CcSimInitializeWoodEconomy(CcSim *sim);
void CcSimInitializeStoneEconomy(CcSim *sim);
void CcSimInitializeRoadSites(CcSim *sim);
void CcSimUpgradeFlockEconomy(CcSim *sim);
void CcSimInitializePaperEconomy(CcSim *sim);
void CcSimInitializeMaterialChain(CcSim *sim);
void CcSimInitializeRoyalCarriages(CcSim *sim);
void CcSimInitializeHorseStableSystem(CcSim *sim);
void CcSimInitializeCharacters(CcSim *sim);
void CcSimUpgradeCharacterLifecycles(CcSim *sim);
void CcSimUpgradeHistoryOffices(CcSim *sim);
void CcSimUpgradeArchivePhysicalLore(CcSim *sim);
void CcSimUpgradeQuestArchitecture(CcSim *sim);
void CcSimInitializeUnderroad(CcSim *sim);
void CcSimInitializeUnderroadNetwork(CcSim *sim);
const CcUnderroadNetwork *CcSimUnderroadNetwork(const CcSim *sim);
void CcSimInitializeGoblinPolitics(CcSim *sim);
int32_t CcSimCultMembers(const CcSim *sim, CcCultSpecies species);
const char *CcGoblinColorName(int32_t color);
const char *CcCultRankName(int32_t rank);
void CcSimUpgradeGrainEconomy(CcSim *sim);
void CcSimAdvanceDays(CcSim *sim, int32_t days);
void CcSimAdvanceDaysWithNutritionAccounting(CcSim *sim, int32_t days,
                                             CcNutritionAccounting *accounting);
typedef void (*CcSimDayObserver)(const CcSim *sim, void *context);
void CcSimAdvanceDaysObserved(CcSim *sim, int32_t days,
                              CcNutritionAccounting *accounting,
                              CcSimDayObserver observer, void *context);
void CcSimAdvanceDaysWithAccounting(CcSim *sim, int32_t days,
                                     CcNutritionAccounting *nutrition,
                                     CcSmithyAccounting *smithy);
int32_t CcSimGossipCarrierCapacity(const CcSim *sim);
const CcGossipCarrier *CcSimGossipCarrier(const CcSim *sim, CcId id);
const CcGossip *CcSimPersonalGossip(const CcSim *sim, CcId id, int32_t offset,
                                  const CcGossipVersion **version);
const CcGossip *CcSimGossipStory(const CcSim *sim, int32_t slot);
int32_t CcSimNextUntoldStory(const CcSim *sim, CcId id,
                             const CcGossipVersion **version);
bool CcSimStoryTold(const CcSim *sim, CcId id, int32_t slot);
const CcNotice *CcSimSituationNotice(const CcSim *sim, CcId situation_id);
void CcSimRefreshCharacterGossip(CcSim *sim);
void CcGossipText(const CcSim *sim, const CcGossip *story,
                  const CcGossipVersion *version, char *text, size_t capacity);
bool CcSettlementIsAbandoned(const CcSettlement *settlement);
uint32_t CcSimTownConditions(const CcSim *sim, CcId settlement_id);
bool CcSettlementCanRepairFire(const CcSettlement *settlement);
int32_t CcSimClimateFactor(const CcSim *sim);
int32_t CcSimArchivePhysicalLore(const CcSim *sim);
int32_t CcDragonCampaignExperience(const CcSim *sim);
int32_t CcCharacterAgeYears(const CcSim *sim,
                            const CcCharacter *character);
void CcGenerateCharacterName(uint32_t world_seed, CcId settlement_id,
                             int32_t generation, uint32_t ordinal,
                             char output[CC_NAME_CAPACITY]);

/* Unrecognized settlement functions draw from the whole name pool. */
void CcGenerateSettlementCharacterName(uint32_t world_seed, CcId settlement_id,
                                       int32_t place_function, int32_t generation,
                                       uint32_t ordinal, char output[CC_NAME_CAPACITY]);

void CcSimAdvanceRuntimeTicks(CcSim *sim, int32_t ticks);
bool CcSimApply(CcSim *sim, const CcCommand *command,
                char *error, size_t error_capacity);
/* Version compatibility only; CcSimValidate also checks the saved state. */
bool CcSimSupportsVersions(uint32_t schema_version, uint32_t generator_version);
bool CcSimValidate(const CcSim *sim, char *error, size_t error_capacity);
/* Engine/debug lookup; actor-facing code reads held account snapshots. */
int32_t CcSimCharacterRecordCapacity(const CcSim *sim);
bool CcSimCharacterIsActive(const CcSim *sim, const CcCharacter *person);
int32_t CcSimActiveCharacterCount(const CcSim *sim);
void CcSimRefreshActiveCast(CcSim *sim);
bool CcSimActivateCharacter(CcSim *sim, CcId person_id);
void CcSimPeopleEnterSettlement(CcSim *sim);

const CcHistoricCharacter *CcSimHistoricCharacter(const CcSim *sim, CcId id);
void CcSimUpgradeKnowledgeSourceNames(CcSim *sim);
uint64_t CcSimHash(const CcSim *sim);
int32_t CcSimHorseTeamReadiness(const CcSim *sim);
const char *CcJourneyPaceName(CcJourneyPace pace);
int32_t CcJourneySmoothRoadLine(const CcSim *sim);
int32_t CcSimJourneyEtaMinutes(const CcSim *sim);
int32_t CcSimJourneyWithdrawalMinutes(const CcSim *sim);
/* What breaking the cordon costs. health_lost is 0 to 100, or
   CC_COMBAT_HEALTH_UNREPORTED for the fixed price of an unwatched fight. */
#define CC_COMBAT_HEALTH_UNREPORTED (-1)
typedef struct CcRoadCombatCost {
    int32_t carriage;
    int32_t crowns;
} CcRoadCombatCost;
CcRoadCombatCost CcSimRoadCombatCost(const CcSim *sim, int32_t health_lost);
CcJourneyStopKind CcSimJourneyStop(const CcSim *sim);
int32_t CcSimJourneyWatchNumber(const CcSim *sim);
/* True once the afternoon watch has begun and the company is on the road:
   camping is a decision about the hour, not about a scheduled stop. */
/* MAKE_CAMP amount: 0 is a plain camp, this one eats a loaf of bread. */
#define CC_CAMP_WITH_SUPPER 1
/* True when the company carries bread that no accepted delivery needs. */
bool CcSimCampSupperAvailable(const CcSim *sim);
bool CcSimJourneyCanCampOnRoad(const CcSim *sim);
int32_t CcSimJourneyWatchCount(const CcSim *sim);
const char *CcSimRoadHouseName(const CcSim *sim, CcId route_id);
int32_t CcSimRoadHouseDistanceMiles(const CcSim *sim, CcId route_id);
int32_t CcSimRoadHouseProgressMilli(const CcSim *sim, CcId route_id,
                                    int32_t journey_watch_count);
CcMoney CcSimRoadHouseCost(const CcSim *sim, CcId route_id);
bool CcSimJourneyRoadHouseAvailable(const CcSim *sim);
int32_t CcSimHorseTeamCount(const CcSim *sim);
int32_t CcSimTeamPony(const CcSim *sim, int32_t slot);
int32_t CcSimHorseCount(const CcSim *sim);
const CcHorse *CcSimHorseAt(const CcSim *sim, int32_t index);
const CcHorse *CcSimHorse(const CcSim *sim, CcId horse_id);
const char *CcHorseSexName(CcHorseSex sex);
const char *CcHorseLifeStageName(const CcHorse *horse);
bool CcHorseWorkingReady(const CcHorse *horse);
bool CcSimHorseCarePreview(const CcSim *sim, CcHorseCarePreview *preview);

CcId CcMakeId(CcEntityKind kind, uint64_t serial);
CcEntityKind CcIdKind(CcId id);
bool CcGoodIsValid(CcGood good);
/* Local haul quotes follow the buyer's finished stock and expected use. */
typedef struct CcSupplyOffer {
    int32_t source_unit_price;
    int32_t delivery_unit_price;
    int32_t remaining;
    int32_t source_available;
    bool ready;
} CcSupplyOffer;
CcSupplyOffer CcSimSupplyOffer(const CcSim *sim, CcGood good);
CcSupplyOffer CcSimSupplyOfferAt(const CcSim *sim, CcId town_id, CcGood good);
void CcSimInitializeSupplyEconomy(CcSim *sim);
int32_t CcSimTradeResalePrice(const CcSim *sim, const CcSettlement *town, CcGood good);

int32_t CcGoodCountForSchema(uint32_t schema_version);
const CcGoodDefinition *CcGoodDefinitionFor(CcGood good);
const char *CcGoodName(CcGood good);
int32_t CcGoodNutritionValue(CcGood good, CcNutritionPurpose purpose);
int32_t CcNutritionAvailable(const int32_t goods[CC_GOOD_COUNT],
                             CcNutritionPurpose purpose);
int32_t CcNutritionConsume(int32_t goods[CC_GOOD_COUNT],
                           CcNutritionPurpose purpose,
                           int32_t requested_nutrition);
const char *CcSettlementFunctionName(CcSettlementFunction function);
const char *CcSettlementSizeName(CcSettlementSize size);
const char *CcServiceName(CcServiceKind service);
const char *CcFactionKindName(CcFactionKind kind);
const char *CcRoyalCarriageModeName(CcRoyalCarriageMode mode);
const char *CcKingdomCallingName(CcKingdomCalling calling);
const char *CcBanditCampSizeName(CcBanditCampSize size);
const char *CcBanditRaidPhaseName(CcBanditRaidPhase phase);
const char *CcDungeonStateName(CcDungeonState state);
const char *CcEventKindName(CcEventKind kind);
const char *CcDragonLifeStageName(CcDragonLifeStage stage);
const char *CcDragonActivityName(CcDragonActivity activity);
const char *CcSituationKindName(CcSituationKind kind);
const char *CcQuestObjectiveKindName(CcQuestObjectiveKind kind);
const char *CcQuestEndReasonName(CcQuestEndReason reason);
const char *CcFrontKindName(CcFrontKind kind);
const char *CcFrontOutcomeName(CcFrontOutcome outcome);
const char *CcFrontStageName(CcFrontStage stage);

const CcSettlement *CcSimSettlement(const CcSim *sim, CcId id);
CcSettlement *CcSimSettlementMutable(CcSim *sim, CcId id);
bool CcSimFreightLeg(const CcSim *sim, CcId route_id,
    CcId origin_id, CcId destination_id, CcFreightLeg *leg);
int32_t CcSimFreightLegDays(const CcSim *sim, CcId route_id,
    CcId origin_id, CcId destination_id);
const CcRoute *CcSimRoute(const CcSim *sim, CcId id);
const CcRoadSite *CcSimRoadSite(const CcSim *sim, CcId id);
const CcRoadSite *CcSimRoadSiteAt(const CcSim *sim, int32_t index);
const CcRoadSite *CcSimRoadHouseSite(const CcSim *sim, CcId route_id);
const char *CcRoadSiteKindName(CcRoadSiteKind kind);
const CcRoadSite *CcSimJourneyRoadSiteStop(const CcSim *sim);
/* A mine's advance notice is not its entrance: reach the branch before holding. */
bool CcSimJourneyRequiresRoadChoice(const CcSim *sim);
const CcRoute *CcSimRouteBetween(const CcSim *sim, CcId a, CcId b);
const CcMap *CcSimMap(const CcSim *sim, CcId id);
const CcMap *CcSimMapForRoute(const CcSim *sim, CcId route_id, CcId owner_id);
const CcRouteKnowledge *CcSimPlayerRouteKnowledge(const CcSim *sim,
                                                  CcId route_id);
const CcSettlementKnowledge *CcSimPlayerSettlementKnowledge(
    const CcSim *sim, CcId settlement_id);
bool CcSimPlayerRouteReveal(const CcSim *sim, CcId route_id,
                            int32_t *from_reveal_milli,
                            int32_t *to_reveal_milli,
                            bool *charted);
bool CcSimPlayerKnowsSettlement(const CcSim *sim, CcId settlement_id);
bool CcSimPlayerKnowsRoadBookSite(const CcSim *sim,
                                  CcRoadBookSiteKind kind);
void CcSimInitializePlayerRouteKnowledge(CcSim *sim);
void CcSimUpgradePlayerKnowledge(CcSim *sim);
bool CcSimTravelPreview(const CcSim *sim, CcId destination_id,
                        CcTravelPreview *preview, char *error,
                        size_t error_capacity);
const CcEvent *CcSimRecentEvent(const CcSim *sim, int32_t offset);
const CcEvent *CcSimEvent(const CcSim *sim, CcId id);
const CcSituation *CcSimSituation(const CcSim *sim, CcId id);
const CcFront *CcSimFront(const CcSim *sim, CcId id);
const CcFront *CcSimSituationFront(const CcSim *sim,
                                   const CcSituation *situation);
const CcQuestOutcomeRecord *CcSimQuestOutcome(const CcSim *sim,
                                              CcId situation_id);
const CcQuestOutcomeRecord *CcSimLatestQuestOutcomeForCharacter(
    const CcSim *sim, CcId character_id);
CcFrontStage CcSimFrontStage(const CcFront *front);
const CcCharacter *CcSimCharacter(const CcSim *sim, CcId id);
const CcCharacter *CcSimMineEvidenceContact(const CcSim *sim);
bool CcSimMineLeadSupported(const CcSim *sim);
CcMineReturnKind CcSimMineReturnEvidence(const CcSim *sim);
bool CcSimMineReturnHaul(const CcSim *sim, CcGood *good, int32_t *quantity);
const CcDungeon *CcSimDungeon(const CcSim *sim, CcId id);
const CcDungeonRoom *CcSimDungeonCurrentRoom(const CcSim *sim);
int32_t CcSimDungeonVisibleExitCount(const CcSim *sim);
int32_t CcSimDungeonVisibleExitAt(const CcSim *sim, int32_t ordinal);
int32_t CcSimDungeonOpenableShortcut(const CcSim *sim);
bool CcSimDungeonOutcomeAvailable(const CcDungeon *dungeon,
                                  CcDungeonState outcome);
const char *CcDungeonRoomKindName(CcDungeonRoomKind kind);
const char *CcDungeonEncounterName(CcDungeonEncounterKind kind);
const char *CcDungeonReactionName(int32_t reaction);
const CcCharacter *CcSimSituationSponsorCharacter(
    const CcSim *sim, const CcSituation *situation);
const CcCharacter *CcSimSituationAffectedCharacter(
    const CcSim *sim, const CcSituation *situation);
const CcCharacter *CcSimSituationWitnessCharacter(
    const CcSim *sim, const CcSituation *situation);
const CcCharacter *CcSimSituationConversationCharacter(
    const CcSim *sim, const CcSituation *situation, CcId settlement_id);
bool CcCharacterRemembers(const CcCharacter *character,
                          CcCharacterMemoryKind kind, CcId subject_id);
bool CcCharacterKnows(const CcCharacter *character,
                      CcKnowledgeKind kind, CcId subject_id);
const CcRelationship *CcSimRelationship(const CcSim *sim,
                                        CcId from_character_id,
                                        CcId to_character_id);
bool CcSimSituationCanAccept(const CcSim *sim,
                             const CcSituation *situation);
const char *CcRelationshipHistoryName(CcRelationshipHistory history);
const char *CcCharacterRoleName(CcCharacterRole role);
const char *CcCharacterActivityName(CcCharacterActivity activity);
const char *CcCharacterRoutineName(CcCharacterRoutine routine);
CcCharacterRoutine CcSimCharacterRoutine(const CcSim *sim,
                                         const CcCharacter *character);
const CcSituation *CcSimAcceptedSituation(const CcSim *sim);
int32_t CcSimReliefCratesToLoad(const CcSituation *situation);
bool CcSimReliefLoadingComplete(const CcSituation *situation);
CcId CcSimSituationOfferSettlementId(const CcSim *sim,
                                     const CcSituation *situation);
bool CcSimSituationTouchesSettlement(const CcSim *sim,
                                     const CcSituation *situation,
                                     CcId settlement_id);
const CcSituation *CcSimSituationForSettlement(const CcSim *sim, CcId settlement_id);
const CcBanditGroup *CcSimBanditGroupOnRoute(const CcSim *sim,
                                             CcId route_id);
bool CcSimBanditProvisionDemand(const CcSim *sim, CcId route_id,
                                CcGood *good, int32_t *quantity);
int32_t CcSimBanditReactionRoll(const CcSim *sim, CcId route_id);
const char *CcBanditReactionName(int32_t roll);
int32_t CcSimActiveSituationCount(const CcSim *sim);
int32_t CcSimActiveFrontCount(const CcSim *sim);
int32_t CcSimIncomingGood(const CcSim *sim, CcId settlement_id, CcGood good);
CcHungerSnapshot CcSimHungerSnapshot(const CcSim *sim);
CcWelfareSnapshot CcSimWelfareSnapshot(const CcSim *sim);


/* Engine diagnostics and execution share these roadside recovery gates. */
typedef enum CcRoadRecoveryBlock {
    CC_ROAD_RECOVERY_INVALID = 1U << 0,
    CC_ROAD_RECOVERY_OPEN = 1U << 1,
    CC_ROAD_RECOVERY_WAR = 1U << 2,
    CC_ROAD_RECOVERY_CALENDAR = 1U << 3,
    CC_ROAD_RECOVERY_ABANDONED = 1U << 4,
    CC_ROAD_RECOVERY_PEOPLE = 1U << 5,
    CC_ROAD_RECOVERY_FOOD = 1U << 6,
    CC_ROAD_RECOVERY_WOOD = 1U << 7,
    CC_ROAD_RECOVERY_STONE = 1U << 8,
    CC_ROAD_RECOVERY_TOOLS = 1U << 9
} CcRoadRecoveryBlock;

typedef struct CcRoadRecoveryPlan {
    uint32_t blocked;
    CcId route_id;
    CcId labor_base_id;
    CcId supplier_id;
    int32_t population;
    int32_t food_rations;
    int32_t wood;
    int32_t stone;
    int32_t tools;
    int32_t effort;
    int32_t people_used;
    int64_t next_work_day;
} CcRoadRecoveryPlan;

CcRoadRecoveryPlan CcSimRoadRecoveryPlan(const CcSim *sim, CcId route_id);

typedef enum CcCampaignLaunchBlock {
    CC_CAMPAIGN_INVALID = 1U << 0,
    CC_CAMPAIGN_ACTIVE = 1U << 1,
    CC_CAMPAIGN_COOLDOWN = 1U << 2,
    CC_CAMPAIGN_DRAGON_SLAIN = 1U << 3,
    CC_CAMPAIGN_PLEDGES = 1U << 4,
    CC_CAMPAIGN_DRAGON_AGE = 1U << 5,
    CC_CAMPAIGN_FOOD = 1U << 6,
    CC_CAMPAIGN_TOOLS = 1U << 7,
    CC_CAMPAIGN_WEAPONS = 1U << 8,
    CC_CAMPAIGN_PATRON = 1U << 9,
    CC_CAMPAIGN_HERO = 1U << 10,
    CC_CAMPAIGN_SEAT = 1U << 11
} CcCampaignLaunchBlock;
#define CC_CAMPAIGN_PREPARATION_BLOCKS (CC_CAMPAIGN_INVALID | CC_CAMPAIGN_ACTIVE | \
    CC_CAMPAIGN_COOLDOWN | CC_CAMPAIGN_DRAGON_SLAIN | CC_CAMPAIGN_PLEDGES | \
    CC_CAMPAIGN_DRAGON_AGE)

typedef struct CcCampaignLaunchPlan {
    uint32_t blocked;
    uint32_t pledged_mask;
    int32_t pledged_count;
    int32_t food_rations;
    int32_t tools;
    int32_t weapons;
    int32_t leader_slot;
    CcId origin_id;
    CcId patron_id;
    CcId hero_id;
} CcCampaignLaunchPlan;

/* A snapshot of held supplies; preparation can change these before departure. */
CcCampaignLaunchPlan CcSimCampaignLaunchPlan(const CcSim *sim);

typedef enum CcRitualBlock {
    CC_RITUAL_INVALID = 1U << 0,
    CC_RITUAL_MEMBERS = 1U << 1,
    CC_RITUAL_DEVOTION = 1U << 2,
    CC_RITUAL_COHESION = 1U << 3,
    CC_RITUAL_COINS = 1U << 4,
    CC_RITUAL_RELICS = 1U << 5,
    CC_RITUAL_FOOD = 1U << 6,
    CC_RITUAL_TOOLS = 1U << 7,
    CC_RITUAL_WEAPONS = 1U << 8
} CcRitualBlock;

typedef struct CcRitualOfferingPlan {
    uint32_t blocked;
    int32_t food_rations;
    int32_t relics;
    int32_t eggs;
} CcRitualOfferingPlan;

/* Held offerings for the clutch reveal; phase, calendar, and timer are separate. */
CcRitualOfferingPlan CcSimRitualOfferingPlan(const CcSim *sim);



CcMaterialChainSnapshot CcSimMaterialChainSnapshot(const CcSim *sim);
/* Evaluate the current staffing and held supplies without advancing archive work. */
/* Held-state booking quote. Costs cover goods and the first loaded leg.
   Dispatch must recheck the quote when the carriage reaches its supplier. */
CcArchiveSupplyPlan CcSimArchiveSupplyPlan(const CcSim *sim, CcId carriage_id);
const char *CcArchiveSupplyGateName(CcArchiveSupplyGate gate);
/* Placement advice from held local supplies. A healthy seat has priority. */
CcArchiveSeatCandidate CcSimArchiveSeatCandidate(const CcSim *sim, CcId settlement_id);
CcArchiveSeatPlan CcSimArchiveSeatPlan(const CcSim *sim, CcId current_seat_id);
CcArchiveWorkPlan CcSimArchiveWorkPlan(const CcSim *sim);
/* Treasury top-up under current funds and routes; recovery timing is separate. */
CcArchiveFundingPlan CcSimArchiveFundingPlan(const CcSim *sim);
const char *CcArchiveFundingBlockerName(CcArchiveFundingBlocker blocker);
CcArchiveRecoveryWindow CcSimArchiveRecoveryWindow(const CcSim *sim);
const char *CcArchiveRecoveryGateName(CcArchiveRecoveryGate gate);
const char *CcMaterialChainBlockerName(CcMaterialChainBlocker blocker);
bool CcSimFoodEconomyAtSettlement(const CcSim *sim, CcId settlement_id,
                                  CcFoodEconomy *economy);
int32_t CcSimRouteDanger(const CcSim *sim, CcId route_id);
int32_t CcSimDragonBattleStrength(const CcSim *sim);
int32_t CcSimInequalityAtSettlement(const CcSim *sim, CcId settlement_id);
int32_t CcSimWarBurdenAtSettlement(const CcSim *sim, CcId settlement_id);
int32_t CcSimWarSupplyCrisisAtSettlement(const CcSim *sim,
                                         CcId settlement_id);
CcMoney CcSimTrackedGold(const CcSim *sim);
int32_t CcSimTrackedGood(const CcSim *sim, CcGood good);
const CcTreasure *CcSimTreasure(const CcSim *sim, CcId id);
/* What a town market pays the player for a named treasure. */
int32_t CcSimTreasureSalePrice(const CcTreasure *treasure);
int32_t CcSimTreasureCountForOwner(const CcSim *sim, CcId owner_id);
/* One passage of an archive tome, written out from what the sim holds about the
   place that made it. The four forms the vaults bind are already four kinds of
   record, so each keeps what its name says: a Ledger keeps the market, an Annal
   the year's hardships, a Register the roll of the place, a Chronicle its
   standing. Nothing is stored and nothing is invented, so a passage quoted
   today reads the same when it is quoted again. Returns false past the last
   passage, or when the tome is destroyed or unknown. */
#define CC_TOME_PASSAGES 3
bool CcSimTomePassage(const CcSim *sim, CcId treasure_id, int index,
                      char *text, size_t capacity);
/* A tome the character is placed to have read: one held where they are, or
   failing that where they are from. Reading is a query rather than an event, so
   the world's state and its hash are untouched by anyone consulting a book. */
CcId CcSimReadableTome(const CcSim *sim, CcId character_id);
int32_t CcSettlementServiceCapacity(CcSettlementSize size);
int32_t CcSettlementServiceCount(const CcSettlement *settlement);
void CcSimSeedCommonPonyHerds(CcSim *sim);
void CcSimUnharnessSecondDraftAnimal(CcSim *sim);
int32_t CcSimCommonPonyCount(const CcSim *sim);
bool CcSettlementHasService(const CcSettlement *settlement,
                            CcServiceKind service);
CcSmithyPlan CcSimPlanSmithy(const CcSim *sim,
                            const CcSettlement *settlement);
const char *CcSmithyStatusName(CcSmithyStatus status);

bool CcSimStartServiceProject(CcSim *sim, CcId settlement_id,
                              CcServiceKind service,
                              char *error, size_t error_capacity);

typedef struct CcBakerySupportPlan {
    int32_t town_materials[CC_GOOD_COUNT];
    CcId contact_id;
    int32_t cargo[CC_GOOD_COUNT];
    CcMoney coins;
    int32_t building_days;
    bool ready;
    bool remembered;
    char reason[192];
} CcBakerySupportPlan;

CcGrainDeliveryPlan CcSimGrainDeliveryPlan(const CcSim *sim, CcId settlement_id);
const CcGrainSupply *CcSimGrainSupply(const CcSim *sim, CcId settlement_id);
CcBakerySupportPlan CcSimBakerySupportPlan(const CcSim *sim, CcId settlement_id);
bool CcSimKingdomsAtWar(const CcSim *sim, CcId first, CcId second);
bool CcSimKingdomsAllied(const CcSim *sim, CcId first, CcId second);
const CcRoyalCarriage *CcSimRoyalCarriage(const CcSim *sim,
                                          CcId kingdom_id);
bool CcSimRoyalCarriageCanUseRoute(const CcSim *sim,
                                   CcId carriage_kingdom_id,
                                   CcId route_id);
CcKingdomCalling CcSimKingdomCalling(const CcSim *sim, CcId kingdom_id);
int32_t CcSimKingdomPressure(const CcSim *sim, CcId kingdom_id);
const char *CcDiplomaticStateName(CcDiplomaticState state);
bool CcSimRouteCrossesKingdomBorder(const CcSim *sim, CcId route_id);
bool CcSimRouteCrossesWarBorder(const CcSim *sim, CcId route_id);
/* Bounded armed companies under named commanders (#646). */
const CcWarParty *CcSimWarParty(const CcSim *sim, CcId id);
const CcWarParty *CcSimRouteCheckpoint(const CcSim *sim, CcId route_id);
bool CcSimPlayerMayCrossCheckpoint(const CcSim *sim, CcId route_id);
void CcSimMusterWarPartyForDeclaration(CcSim *sim, int32_t issuer,
                                        int32_t recipient);
void CcSimAdvanceWarParties(CcSim *sim);
void CcSimRetireWarPartiesAtPeace(CcSim *sim, CcId first, CcId second);
const CcDispatch *CcSimDispatch(const CcSim *sim, CcId id);
CcEvent *CcSimPushEvent(CcSim *sim, CcEventKind kind, CcId subject,
                        CcId location, CcId parent, int32_t magnitude,
                        const char *text);
CcId CcSimCreateDispatch(CcSim *sim, CcDispatchKind kind, CcId route_id,
                         CcId war_party_id, CcId origin_settlement_id,
                         CcId recipient_settlement_id);
void CcSimDeliverDispatch(CcSim *sim, CcId dispatch_id);
int32_t CcBanditCampServiceCapacity(CcBanditCampSize size);
bool CcSimLaunchBanditRaid(CcSim *sim, CcId bandit_id,
                           char *error, size_t error_capacity);
int32_t CcPlayerCargoUsed(const CcPlayerCompany *player);
int32_t CcPlayerMapCount(const CcSim *sim);
int32_t CcPlayerMapCollectionCount(const CcSim *sim);
bool CcSimMapIsCatalogued(const CcSim *sim, const CcMap *map);
bool CcSimMapIsArchived(const CcSim *sim, const CcMap *map);
void CcSimUpgradeMapCollection(CcSim *sim);

#endif
