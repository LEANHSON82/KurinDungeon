#pragma once
#include <cstdint>
#include "runState.h"

void StartNewRun(RunState &run, std::uint32_t seed, const std::vector<CharacterId> &team, RelicId relic, bool hard = false);
bool ChooseTheme(RunState &run, int choiceIndex);
void OfferRecruits(RunState &run);
bool RecruitHero(RunState &run, int choiceIndex);
bool IsInTeam(const RunState &run, CharacterId id);
bool IsLastTower(const RunState &run);
void EnterNextTower(RunState &run);
DungeonMap GenerateTowerMap(std::uint32_t seed, int tower, ThemeId theme);

std::vector<SkillOffer> RollSkillOffers(RunState &run, int count, bool learnOnly = false);
bool CanTakeOffer(const RunState &run, const SkillOffer &offer);
bool TakeOffer(RunState &run, const SkillOffer &offer);
DeckCard GetReplacedSkill(const RunState &run, const SkillOffer &offer);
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
std::vector<Keyword> GetFuseChoices(const RunState &run);
bool FuseRelics(RunState &run, Keyword keyword);

bool CanChooseEvent(const RunState &run, int choiceIndex);
const char *GetEventBlock(const RunState &run, int choiceIndex);
bool ApplyEventChoice(RunState &run, int choiceIndex);
void OpenTreasure(RunState &run);
bool CanOfferBlood(const RunState &run);
void OfferBlood(RunState &run);
