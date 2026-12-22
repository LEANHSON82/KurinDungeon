#include "player.h"
#include <algorithm>
#include "characters/characterDatabase.h"

int GetTeamHp(const PlayerState &player)
{
    int total = 0;
    for (const HeroState &hero : player.heroes)
    {
        total += hero.hp;
    }
    return total;
}

int GetTeamMaxHp(const PlayerState &player)
{
    int total = 0;
    for (const HeroState &hero : player.heroes)
    {
        total += hero.maxHp;
    }
    return total;
}

int GetHurtHero(const PlayerState &player)
{
    int best = -1;
    for (int i = 0; i < static_cast<int>(player.heroes.size()); i++)
    {
        const HeroState &hero = player.heroes[i];
        if (hero.hp > 0 && (best == -1 || hero.hp * player.heroes[best].maxHp < player.heroes[best].hp * hero.maxHp))
        {
            best = i;
        }
    }
    return best;
}

int GetHealthyHero(const PlayerState &player)
{
    int best = -1;
    for (int i = 0; i < static_cast<int>(player.heroes.size()); i++)
    {
        if (player.heroes[i].hp > 0 && (best == -1 || player.heroes[i].hp > player.heroes[best].hp))
        {
            best = i;
        }
    }
    return best;
}

int FindHero(const PlayerState &player, CardOwner owner)
{
    for (int i = 0; i < static_cast<int>(player.heroes.size()); i++)
    {
        if (GetCharacter(player.heroes[i].character).cardOwner == owner)
        {
            return i;
        }
    }
    return -1;
}

void HealHero(HeroState &hero, int amount)
{
    hero.hp = std::min(hero.hp + std::max(0, amount), hero.maxHp);
}

void HurtTeam(PlayerState &player, int amount)
{
    int hero = GetHealthyHero(player);
    if (hero != -1)
    {
        player.heroes[hero].hp = std::max(1, player.heroes[hero].hp - amount);
    }
}

void ChangeTeamMaxHp(PlayerState &player, int amount)
{
    for (HeroState &hero : player.heroes)
    {
        hero.maxHp = std::max(1, hero.maxHp + amount);
        hero.hp = std::max(1, std::min(hero.hp + std::max(0, amount), hero.maxHp));
    }
}

void ReviveTeam(PlayerState &player)
{
    for (HeroState &hero : player.heroes)
    {
        hero.hp = std::max(1, hero.hp);
    }
}

CharacterId GetSpeaker(const PlayerState &player)
{
    int hero = GetHealthyHero(player);
    return player.heroes[hero == -1 ? 0 : hero].character;
}
