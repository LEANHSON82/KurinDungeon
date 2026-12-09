#include "testHelpers.h"
#include "cards/cardDatabase.h"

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
