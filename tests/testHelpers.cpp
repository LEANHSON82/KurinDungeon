#include "testHelpers.h"
#include "cards/cardDatabase.h"
#include "combat/enemies/enemy.h"

PlayerState MakePlayer(int hp, const std::vector<CardId> &deck)
{
    PlayerState player;
    player.maxHp = hp;
    player.hp = hp;
    player.masterDeck = MakeDeck(deck);
    return player;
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
                damage += battle.ModifyDamage(i, playerActor, GetDieBase(skill)) * skill.hits;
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
    int slot = static_cast<int>(battle.GetHeroSpeeds().size()) - 1;
    int index = FindCard(battle, card);
    return index != -1 && !battle.Meets(slot, target, 0) && battle.PlayCard(index, target, 0, slot);
}
