#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "cards/card.h"
#include "map/dungeonMap.h"
#include "events/event.h"
#include "relics/relic.h"
#include "player.h"

const int startingGold = 99;
const int minCombatGold = 8;
const int maxCombatGold = 15;
const int minEliteGold = 25;
const int maxEliteGold = 35;
const int relicPrice = 175;
const int removePrice = 75;
const int shopCardCount = 4;
const int rerollPrice = 25;
const int rerollPriceStep = 15;
const int noRelicGold = 50;
const int arenaBonusGold = 40;
const int shrineHpCost = 14;
const int minDeckSize = 8;
const int minMaxHpLeft = 20;
const std::uint32_t towerSeedStep = 7919;
const int maxTeamSize = 3;

struct ShopStock
{
    std::vector<CardId> cards;
    std::vector<bool> cardSold;
    bool hasRelic = false;
    RelicId relic = RelicId::OakShield;
    bool relicSold = false;
    bool cardRemoved = false;
    int rerolls = 0;
};

struct RunState
{
    PlayerState player;
    int gold = startingGold;
    bool hard = false;
    std::vector<RelicId> relics;

    DungeonMap map;
    int tower = 0;
    int currentRoom = 0;

    std::vector<CardId> rewardChoices;
    int rewardGold = 0;
    bool hasRewardRelic = false;
    RelicId rewardRelic = RelicId::OakShield;
    ShopStock shop;
    EventId event = EventId::OldShrine;
    std::vector<EventId> seenEvents;
    std::vector<EnemyId> eventEnemies;
    std::vector<CharacterId> joinChoices;

    std::uint32_t seed = 0;
    std::mt19937 rng;
};
