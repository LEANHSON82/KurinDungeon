#include <algorithm>
#include "testHelpers.h"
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

int FindCard(const Battle &battle, CardId card)
{
    const std::vector<DeckCard> &hand = battle.GetDeck().GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); i++)
    {
        if (hand[i].id == card)
        {
            return i;
        }
    }
    return -1;
}

bool PlayFree(Battle &battle, CardId card, int target)
{
    int index = FindCard(battle, card);
    for (int slot = battle.GetHeroCount() - 1; slot >= 0 && index != -1; slot--)
    {
        if (battle.CanUseHero(GetCard(card), slot) && !battle.Meets(slot, target, 0))
        {
            return battle.PlayCard(index, target, 0, slot);
        }
    }
    return false;
}
