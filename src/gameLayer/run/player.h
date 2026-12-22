#pragma once
#include <vector>
#include "cards/card.h"
#include "characters/character.h"

const int restHeal = 30;
const int hardRestHeal = 22;
const int rewardChoiceCount = 3;

struct HeroState
{
    CharacterId character = CharacterId::Knight;
    int maxHp = 0;
    int hp = 0;
};

struct PlayerState
{
    std::vector<HeroState> heroes;
    std::vector<DeckCard> masterDeck;
};

int GetTeamHp(const PlayerState &player);
int GetTeamMaxHp(const PlayerState &player);
int GetHurtHero(const PlayerState &player);
int GetHealthyHero(const PlayerState &player);
int FindHero(const PlayerState &player, CardOwner owner);
void HealHero(HeroState &hero, int amount);
void HurtTeam(PlayerState &player, int amount);
void ChangeTeamMaxHp(PlayerState &player, int amount);
void ReviveTeam(PlayerState &player);
CharacterId GetSpeaker(const PlayerState &player);
