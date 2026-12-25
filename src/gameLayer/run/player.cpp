#include "player.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"

HeroState MakeHero(CharacterId id)
{
    const CharacterDefinition &definition = GetCharacter(id);
    HeroState hero;
    hero.character = id;
    hero.maxHp = definition.maxHp;
    hero.hp = definition.maxHp;
    for (CardId skill : definition.skills)
    {
        hero.skills.push_back({skill, false});
    }
    hero.guard = {definition.guard, false};
    return hero;
}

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

std::vector<DeckCard> GetBasicSkills(const HeroState &hero)
{
    std::vector<DeckCard> basics = hero.skills;
    basics.push_back(hero.guard);
    return basics;
}

std::vector<DeckCard> GetAllSkills(const HeroState &hero)
{
    std::vector<DeckCard> all = GetBasicSkills(hero);
    all.insert(all.end(), hero.specials.begin(), hero.specials.end());
    return all;
}

int CountTeamSkills(const PlayerState &player)
{
    int total = 0;
    for (const HeroState &hero : player.heroes)
    {
        total += static_cast<int>(GetAllSkills(hero).size());
    }
    return total;
}

DeckCard *FindSkill(HeroState &hero, CardId id)
{
    for (DeckCard &skill : hero.skills)
    {
        if (skill.id == id)
        {
            return &skill;
        }
    }
    for (DeckCard &skill : hero.specials)
    {
        if (skill.id == id)
        {
            return &skill;
        }
    }
    return hero.guard.id == id ? &hero.guard : nullptr;
}

bool KnowsSkill(const HeroState &hero, CardId id)
{
    for (const DeckCard &skill : GetAllSkills(hero))
    {
        if (skill.id == id)
        {
            return true;
        }
    }
    return false;
}

void LearnSpecial(HeroState &hero, CardId id)
{
    std::size_t place = 0;
    while (place < hero.specials.size() && GetCard(hero.specials[place].id).tier < GetCard(id).tier)
    {
        place++;
    }
    hero.specials.insert(hero.specials.begin() + static_cast<std::ptrdiff_t>(place), {id, false});
}

void ForgetSpecial(HeroState &hero, CardId id)
{
    for (std::size_t i = 0; i < hero.specials.size(); i++)
    {
        if (hero.specials[i].id == id)
        {
            hero.specials.erase(hero.specials.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

void HealHero(HeroState &hero, int amount)
{
    if (hero.hp > 0)
    {
        hero.hp = std::min(hero.hp + std::max(0, amount), hero.maxHp);
    }
}

void HurtHero(HeroState &hero, int amount)
{
    if (hero.hp > 0)
    {
        hero.hp = std::max(1, hero.hp - amount);
    }
}

void HurtTeam(PlayerState &player, int amount)
{
    int hero = GetHealthyHero(player);
    if (hero != -1)
    {
        HurtHero(player.heroes[hero], amount);
    }
}

void ChangeMaxHp(HeroState &hero, int amount)
{
    hero.maxHp = std::max(1, hero.maxHp + amount);
    if (hero.hp > 0)
    {
        hero.hp = std::max(1, std::min(hero.hp + std::max(0, amount), hero.maxHp));
    }
}

CharacterId GetSpeaker(const PlayerState &player)
{
    int hero = GetHealthyHero(player);
    return player.heroes[hero == -1 ? 0 : hero].character;
}

int CountStyle(const PlayerState &player, Keyword keyword)
{
    int count = 0;
    for (const HeroState &hero : player.heroes)
    {
        count += HasStyle(GetCharacter(hero.character), keyword) ? 1 : 0;
    }
    return count;
}
