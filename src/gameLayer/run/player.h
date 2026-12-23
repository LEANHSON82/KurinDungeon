#pragma once
#include <vector>
#include "cards/card.h"
#include "characters/character.h"

const int restHeal = 30;
const int hardRestHeal = 22;
const int rewardChoiceCount = 3;
const int maxTeamSize = 5;

struct HeroState
{
    CharacterId character = CharacterId::Knight;
    int maxHp = 0;
    int hp = 0;
    std::vector<DeckCard> skills;
    DeckCard guard;
};

struct PlayerState
{
    std::vector<HeroState> heroes;
};

HeroState MakeHero(CharacterId id);
int GetTeamHp(const PlayerState &player);
int GetTeamMaxHp(const PlayerState &player);
int GetHurtHero(const PlayerState &player);
int GetHealthyHero(const PlayerState &player);
int CountTeamSkills(const PlayerState &player);
bool KnowsSkill(const HeroState &hero, CardId id);
void HealHero(HeroState &hero, int amount);
void HurtTeam(PlayerState &player, int amount);
void ChangeTeamMaxHp(PlayerState &player, int amount);
void ReviveTeam(PlayerState &player);
CharacterId GetSpeaker(const PlayerState &player);
