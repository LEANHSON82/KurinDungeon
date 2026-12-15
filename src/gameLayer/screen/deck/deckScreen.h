#pragma once
#include <vector>
#include "assets/assets.h"
#include "cards/card.h"
#include "screen/screenAction.h"

bool IsDeckRequested();
ScreenAction UpdateDeckScreen(const std::vector<DeckCard> &deck, int &page);

void DrawDeckButton(const Assets &assets, int cardsOwned);
enum class CardPickMode
{
    Upgrade,
    Remove,
};

ScreenAction UpdateCardPickScreen(const std::vector<DeckCard> &deck, CardPickMode mode, int &page, int &chosenIndex);
void DrawCardPickScreen(const std::vector<DeckCard> &deck, CardPickMode mode, int page, const char *title, const Assets &assets);
void DrawDeckScreen(const std::vector<DeckCard> &deck, const char *title, int page, const Assets &assets);
