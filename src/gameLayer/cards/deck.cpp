#include "deck.h"
#include <algorithm>

void Deck::Init(const std::vector<DeckCard> &cards, std::uint32_t seed)
{
    rng.seed(seed);
    drawPile = cards;
    hand.clear();
    discardPile.clear();
    exhaustPile.clear();
    Shuffle();
}

void Deck::DrawCards(int count)
{
    for (int i = 0; i < count; i++)
    {
        if (static_cast<int>(hand.size()) >= maxHandSize)
        {
            return;
        }

        if (drawPile.empty())
        {
            if (discardPile.empty())
            {
                return;
            }

            drawPile.swap(discardPile);
            Shuffle();
            reshuffles++;
        }

        hand.push_back(drawPile.back());
        drawPile.pop_back();
    }
}

void Deck::AddToHand(DeckCard card)
{
    if (static_cast<int>(hand.size()) >= maxHandSize)
    {
        discardPile.push_back(card);
        return;
    }
    hand.push_back(card);
}

DeckCard Deck::TakeFromHand(int handIndex)
{
    DeckCard card = hand[handIndex];
    hand.erase(hand.begin() + handIndex);
    return card;
}

void Deck::PutAway(DeckCard card, bool exhaust)
{
    if (exhaust)
    {
        exhaustPile.push_back(card);
    }
    else
    {
        discardPile.push_back(card);
    }
}

void Deck::RemovePlayedCard(int handIndex, bool exhaust)
{
    if (IsValidHandIndex(handIndex))
    {
        PutAway(TakeFromHand(handIndex), exhaust);
    }
}

void Deck::DiscardHand()
{
    discardPile.insert(discardPile.end(), hand.begin(), hand.end());
    hand.clear();
}

bool Deck::IsValidHandIndex(int handIndex) const
{
    return handIndex >= 0 && handIndex < static_cast<int>(hand.size());
}

void Deck::Shuffle()
{
    std::shuffle(drawPile.begin(), drawPile.end(), rng);
}
