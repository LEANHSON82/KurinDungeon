#pragma once
#include <cstdint>
#include "runState.h"

void StartNewRun(RunState &run, CharacterId character, std::uint32_t seed);
void RollRoomContents(RunState &run);
void GiveBattleRewards(RunState &run);
void AddRewardCard(RunState &run, int choiceIndex);
void RestAtFire(RunState &run);
void BuyItem(RunState &run, int item);
void ApplyEventChoice(RunState &run, int choiceIndex);
void OpenTreasure(RunState &run);
bool CanUpgradeDeckCard(const RunState &run, int deckIndex);
bool UpgradeDeckCard(RunState &run, int deckIndex);
bool CanRemoveDeckCard(const RunState &run);
bool CanOfferBlood(const RunState &run);
void OfferBlood(RunState &run);
bool OfferCard(RunState &run, int deckIndex);
bool IsLastTower(const RunState &run);
void EnterNextTower(RunState &run);
DungeonMap GenerateTowerMap(std::uint32_t seed, int tower);
