#include <algorithm>
#include "testHelpers.h"
#include "run/runRules.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemy.h"

PlayerState MakePlayer(int hp, const std::vector<CardId> &deck)
{
    PlayerState player;
    std::vector<CharacterId> classes;
    for (CardId card : deck)
    {
        CardOwner owner = GetCard(card).owner;
        CharacterId hero = owner == CardOwner::Archer ? CharacterId::Archer : owner == CardOwner::Wizard ? CharacterId::Wizard : CharacterId::Knight;
        if (owner != CardOwner::Neutral && std::find(classes.begin(), classes.end(), hero) == classes.end())
        {
            classes.push_back(hero);
        }
    }
    if (classes.empty())
    {
        classes.push_back(CharacterId::Knight);
    }
    for (int i = 0; i < Battle::speedSlots; i++)
    {
        player.heroes.push_back({classes[i % classes.size()], hp, hp});
    }
    player.masterDeck = MakeDeck(deck);
    return player;
}

PlayerState MakeTeam(int hp, const std::vector<CardId> &deck, const std::vector<CharacterId> &heroes)
{
    PlayerState player = MakePlayer(hp, deck);
    player.heroes.clear();
    for (CharacterId hero : heroes)
    {
        player.heroes.push_back({hero, hp, hp});
    }
    return player;
}

int GetTeamStrength(const Battle &battle)
{
    int total = 0;
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        total += battle.GetStatuses(GetHeroActor(i)).strength;
    }
    return total;
}

int GetHp(const PlayerState &player)
{
    return player.heroes[0].maxHp - GetTeamMaxHp(player) + GetTeamHp(player);
}

std::vector<CardId> Copies(CardId card, int count)
{
    return std::vector<CardId>(count, card);
}

int GetShownDamage(const Battle &battle)
{
    int damage = 0;
    const std::vector<Enemy> &enemies = battle.GetEnemies();
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        for (int slot = 0; slot < CountSkills(enemies[i]) && battle.IsEnemyAlive(i); slot++)
        {
            const Intent &skill = GetSkill(enemies[i], slot);
            if (HasAttackDice(skill.type))
            {
                damage += battle.ModifyDamage(i, GetHeroActor(battle.GetSkillHero(i, slot)), GetDieBase(skill)) * skill.hits;
            }
        }
    }
    return damage;
}

int CountEvents(const std::vector<BattleEvent> &events, BattleEventType type)
{
    int count = 0;
    for (const BattleEvent &event : events)
    {
        count += event.type == type ? 1 : 0;
    }
    return count;
}

int FindCard(Battle &battle, CardId card)
{
    for (int pass = 0; pass < 2; pass++)
    {
        for (int hero = 0; hero < battle.GetHeroCount(); hero++)
        {
            const std::vector<DeckCard> &hand = battle.GetDeck(hero).GetHand();
            for (int i = 0; i < static_cast<int>(hand.size()); i++)
            {
                if (hand[i].id == card && (pass == 1 || battle.IsHeroSlotFree(hero)))
                {
                    battle.SelectHero(hero);
                    return i;
                }
            }
        }
    }
    return -1;
}

bool PlayFree(Battle &battle, CardId card, int target)
{
    for (int hero = battle.GetHeroCount() - 1; hero >= 0; hero--)
    {
        const std::vector<DeckCard> &hand = battle.GetDeck(hero).GetHand();
        for (int i = 0; i < static_cast<int>(hand.size()); i++)
        {
            for (int slot = 0; slot < Battle::speedSlots && hand[i].id == card; slot++)
            {
                if (!battle.Meets(hero, target, slot))
                {
                    battle.SelectHero(hero);
                    return battle.PlayCard(i, target, slot, hero);
                }
            }
        }
    }
    return false;
}

bool CanPlayAny(Battle &battle, int target, int slot, int heroSlot)
{
    int chosen = battle.GetHandHero();
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        battle.SelectHero(hero);
        if ((heroSlot == -1 || heroSlot == hero) && battle.CanPlayCard(0, target, slot, heroSlot))
        {
            battle.SelectHero(chosen);
            return true;
        }
    }
    battle.SelectHero(chosen);
    return false;
}

bool PlayAny(Battle &battle, int target, int slot, int heroSlot)
{
    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        battle.SelectHero(hero);
        if ((heroSlot == -1 || heroSlot == hero) && battle.PlayCard(0, target, slot, heroSlot))
        {
            return true;
        }
    }
    return false;
}

bool PlayHeroCard(Battle &battle, int hero, CardId card, int target, int slot)
{
    const std::vector<DeckCard> &hand = battle.GetDeck(hero).GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); i++)
    {
        if (hand[i].id == card)
        {
            battle.SelectHero(hero);
            return battle.PlayCard(i, target, slot);
        }
    }
    return false;
}

void StartTeamRun(RunState &run, std::uint32_t seed, bool hard)
{
    StartNewRun(run, seed, hard);
    while (static_cast<int>(run.player.heroes.size()) < maxTeamSize)
    {
        OfferRecruits(run);
        RecruitHero(run, 0);
    }
}
