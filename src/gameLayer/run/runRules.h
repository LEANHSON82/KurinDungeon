#pragma once
#include <cstdint>
#include "runState.h"

const int anyTier = 0;

struct EventResult
{
    bool done = false;
    bool checked = false;
    bool won = true;
    CharacterId hero = CharacterId::Knight;
    int total = 0;
    int target = 0;
};

void StartNewRun(RunState &run, std::uint32_t seed, const std::vector<CharacterId> &team, RelicId relic, bool hard = false);
bool ChooseTheme(RunState &run, int choiceIndex);
bool IsLastTower(const RunState &run);
void EnterNextTower(RunState &run);
DungeonMap GenerateTowerMap(std::uint32_t seed, int tower, ThemeId theme);

std::vector<SkillOffer> RollSkillOffers(RunState &run, int count, int topTier, bool learnOnly = false);
DeckCard GetKnownCard(const RunState &run, const SkillOffer &offer);
DeckCard GetOfferCard(const RunState &run, const SkillOffer &offer);
bool CanTakeOffer(const RunState &run, const SkillOffer &offer);
bool TakeOffer(RunState &run, const SkillOffer &offer);
bool CanUpgradeSkill(const RunState &run, int hero, int skill);
bool UpgradeSkill(RunState &run, int hero, int skill);
bool CanUpgradeAnySkill(const RunState &run);

void RollRoomContents(RunState &run);
void GiveBattleRewards(RunState &run);
bool TakeReward(RunState &run, int choiceIndex);
int GetRestHeal(const RunState &run);
void RestAtFire(RunState &run);

int GetOfferPrice(const SkillOffer &offer);
bool CanBuySkill(const RunState &run, int item);
bool CanBuyRelic(const RunState &run, int item);
bool BuySkill(RunState &run, int item);
bool BuyRelic(RunState &run, int item);
int GetRerollPrice(const RunState &run);
bool CanRerollShop(const RunState &run);
void RerollShop(RunState &run);
bool IsAnyoneHurt(const RunState &run);
bool IsAnyoneFallen(const RunState &run);
bool CanBuyHeal(const RunState &run, int tier);
bool BuyHeal(RunState &run, int tier);
bool CanReviveHero(const RunState &run, int hero);
bool BuyRevive(RunState &run, int hero);
std::vector<Keyword> GetFuseChoices(const RunState &run);
std::vector<RelicId> GetFuseParts(const RunState &run, Keyword keyword);
bool FuseRelics(RunState &run, Keyword keyword);

bool CanChooseEvent(const RunState &run, int choiceIndex);
const char *GetEventBlock(const RunState &run, int choiceIndex);
bool IsFriendReady(const RunState &run, int choiceIndex);
const char *GetTryBlock(const RunState &run, int choiceIndex, int hero);
bool CanTryCheck(const RunState &run, int choiceIndex, int hero);
EventResult ApplyEventChoice(RunState &run, int choiceIndex, int hero = -1);
void OpenTreasure(RunState &run);
bool CanOfferBlood(const RunState &run);
void OfferBlood(RunState &run);
