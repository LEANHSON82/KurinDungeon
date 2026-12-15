#pragma once
#include <cstdint>
#include <random>
#include <vector>
#include "card.h"

const int maxHandSize = 10;

class Deck
{
public:
    void Init(const std::vector<DeckCard> &cards, std::uint32_t seed);
    void DrawCards(int count);
    void AddToHand(DeckCard card);
    DeckCard TakeFromHand(int handIndex);
    void PutAway(DeckCard card, bool exhaust);
    void RemovePlayedCard(int handIndex, bool exhaust);
    void DiscardHand();
    bool IsValidHandIndex(int handIndex) const;

    int GetReshuffles() const { return reshuffles; }
    const std::vector<DeckCard> &GetDrawPile() const { return drawPile; }
    const std::vector<DeckCard> &GetHand() const { return hand; }
    const std::vector<DeckCard> &GetDiscardPile() const { return discardPile; }
    const std::vector<DeckCard> &GetExhaustPile() const { return exhaustPile; }

private:
    void Shuffle();

    std::vector<DeckCard> drawPile;
    std::vector<DeckCard> hand;
    std::vector<DeckCard> discardPile;
    std::vector<DeckCard> exhaustPile;
    int reshuffles = 0;

    std::mt19937 rng;
};
