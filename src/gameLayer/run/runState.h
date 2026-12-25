#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "cards/card.h"
#include "map/dungeonMap.h"
#include "map/theme.h"
#include "events/event.h"
#include "relics/relic.h"
#include "player.h"

const int startingGold = 99;
const int minCombatGold = 26;
const int maxCombatGold = 38;
const int minEliteGold = 45;
const int maxEliteGold = 60;
const int relicPrice = 140;
const int upgradePrice = 40;
const int fusePrice = 40;
const int shopUpgradeCount = 3;
const int shopSpecialCount = 3;
const int shopRelicCount = 3;
const int rerollPrice = 25;
const int rerollPriceStep = 15;
const int noRelicGold = 50;
const int arenaBonusGold = 40;
const int shrineHpCost = 14;
const int minMaxHpLeft = 20;
const std::uint32_t towerSeedStep = 7919;
const int revivePrice = 75;
const int reviveHpPercent = 50;

struct HealTier
{
    int price = 0;
    int percent = 0;
};

const int healTierCount = 3;
const HealTier healTiers[healTierCount]{{30, 10}, {60, 25}, {100, 50}};

enum class TeamPick
{
    None,
    Gap,
    Tower,
    Count,
};

struct SkillOffer
{
    int hero = 0;
    CardId card = CardId::Strike;
    bool upgrade = false;
    TechniqueId technique = TechniqueId::None;
};

struct ShopStock
{
    std::vector<SkillOffer> skills;
    std::vector<bool> skillSold;
    std::vector<RelicId> relics;
    std::vector<bool> relicSold;
    int rerolls = 0;
};

struct RunState
{
    PlayerState player;
    std::vector<HeroState> bench;
    TeamPick teamPick = TeamPick::None;
    int gold = startingGold;
    bool hard = false;
    std::vector<RelicId> relics;

    DungeonMap map;
    int tower = 0;
    ThemeId theme = ThemeId::OldForest;
    int currentRoom = 0;

    std::vector<SkillOffer> rewardChoices;
    int rewardGold = 0;
    bool hasRewardRelic = false;
    RelicId rewardRelic = RelicId::OakShield;
    ShopStock shop;
    EventId event = EventId::OldShrine;
    std::vector<EventId> seenEvents;
    std::vector<EnemyId> eventEnemies;
    std::vector<ThemeId> themeChoices;

    std::uint32_t seed = 0;
    std::mt19937 rng;
};
