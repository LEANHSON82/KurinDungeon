#pragma once
#include <cstdint>
#include "runState.h"

void StartNewRun(RunState &run, std::uint32_t seed, bool hard = false, CharacterId starter = CharacterId::Knight);
void OfferRecruits(RunState &run);
bool RecruitHero(RunState &run, int choiceIndex);
void RollRoomContents(RunState &run);
void GiveBattleRewards(RunState &run);
void AddRewardCard(RunState &run, int choiceIndex);
int GetRestHeal(const RunState &run);
void RestAtFire(RunState &run);
void BuyItem(RunState &run, int item);
bool CanChooseEvent(const RunState &run, int choiceIndex);
const char *GetEventBlock(const RunState &run, int choiceIndex);
bool ApplyEventChoice(RunState &run, int choiceIndex);
void OpenTreasure(RunState &run);
bool CanUpgradeDeckCard(const RunState &run, int deckIndex);
bool UpgradeDeckCard(RunState &run, int deckIndex);
bool CanRemoveDeckCard(const RunState &run);
bool CanOfferBlood(const RunState &run);
void OfferBlood(RunState &run);
bool CanBuyRemoval(const RunState &run);
int GetRerollPrice(const RunState &run);
bool CanRerollShop(const RunState &run);
void RerollShop(RunState &run);
bool BuyRemoval(RunState &run, int deckIndex);
bool OfferCard(RunState &run, int deckIndex);
bool IsLastTower(const RunState &run);
void EnterNextTower(RunState &run);
DungeonMap GenerateTowerMap(std::uint32_t seed, int tower);
