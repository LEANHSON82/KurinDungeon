#include "testing.h"
#include "cards/cardDatabase.h"
#include "testHelpers.h"
#include "cards/deck.h"

TEST(DeckDrawsFromDrawPile)
{
    Deck deck;
    deck.Init(MakeDeck(Copies(CardId::Strike, 8)), 1);
    deck.DrawCards(5);
    CHECK_EQUAL(deck.GetHand().size(), 5u);
    CHECK_EQUAL(deck.GetDrawPile().size(), 3u);
}

TEST(DeckShufflesDiscardWhenDrawPileIsEmpty)
{
    Deck deck;
    deck.Init(MakeDeck(Copies(CardId::Strike, 6)), 1);
    deck.DrawCards(5);
    deck.DiscardHand();
    deck.DrawCards(5);
    CHECK_EQUAL(deck.GetHand().size(), 5u);
    CHECK_EQUAL(deck.GetDrawPile().size(), 1u);
    CHECK_EQUAL(deck.GetDiscardPile().size(), 0u);
}

TEST(DeckHandStopsAtTenCards)
{
    Deck deck;
    deck.Init(MakeDeck(Copies(CardId::Strike, 20)), 1);
    deck.DrawCards(15);
    CHECK_EQUAL(deck.GetHand().size(), static_cast<size_t>(maxHandSize));
}

TEST(DeckDrawStopsWhenNoCardsAreLeft)
{
    Deck deck;
    deck.Init(MakeDeck(Copies(CardId::Strike, 3)), 1);
    deck.DrawCards(5);
    CHECK_EQUAL(deck.GetHand().size(), 3u);
}

TEST(DeckPlayedCardGoesToDiscardOrExhaust)
{
    Deck deck;
    deck.Init(MakeDeck(Copies(CardId::Strike, 5)), 1);
    deck.DrawCards(5);
    deck.RemovePlayedCard(0, false);
    deck.RemovePlayedCard(0, true);
    CHECK_EQUAL(deck.GetHand().size(), 3u);
    CHECK_EQUAL(deck.GetDiscardPile().size(), 1u);
    CHECK_EQUAL(deck.GetExhaustPile().size(), 1u);
}

TEST(DeckSameSeedGivesSameOrder)
{
    std::vector<CardId> cards{CardId::Strike, CardId::Defend, CardId::Cleave, CardId::ArcaneBolt, CardId::Snipe, CardId::Brace};
    Deck first;
    Deck second;
    first.Init(MakeDeck(cards), 42);
    second.Init(MakeDeck(cards), 42);
    CHECK(first.GetDrawPile() == second.GetDrawPile());
}
