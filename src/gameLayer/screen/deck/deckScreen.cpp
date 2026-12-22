#include <algorithm>
#include <raylib.h>
#include "deckScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

struct DeckEntry
{
    DeckCard card;
    int count = 0;
};

const Rectangle deckButton{1814.0f, 8.0f, 100.0f, 100.0f};
const float titleY = 80.0f;
const int tileColumns = 8;
const int tileRows = 2;
const int tilesPerPage = tileColumns * tileRows;
const float tilePitchX = 192.0f;
const float tilePitchY = 282.0f;
const float gridTop = 224.0f;
const float countInset = 12.0f;
const float buttonsY = 940.0f;
const float tooltipGap = 8.0f;
const unsigned char deckShade = 246;

static Rectangle GetTileRect(int index, int cardsShown)
{
    int widestRow = std::min(cardsShown, tileColumns);
    int column = index % tileColumns;
    int row = index / tileColumns;
    float left = (screenWidth - (widestRow - 1) * tilePitchX - cardWidth) / 2.0f + column * tilePitchX;
    return {left, gridTop + row * tilePitchY, cardWidth, cardHeight};
}

static std::vector<DeckEntry> CountCards(const std::vector<DeckCard> &deck)
{
    std::vector<DeckEntry> entries;
    for (int i = 0; i < cardCount; i++)
    {
        for (bool upgraded : {false, true})
        {
            DeckCard card{static_cast<CardId>(i), upgraded};
            int count = static_cast<int>(std::count(deck.begin(), deck.end(), card));
            if (count > 0)
            {
                entries.push_back({card, count});
            }
        }
    }
    return entries;
}

static int GetCardsShown(int entryCount, int page)
{
    return std::clamp(entryCount - page * tilesPerPage, 1, tilesPerPage);
}

static int GetPageCount(int entryCount)
{
    return std::max(1, (entryCount + tilesPerPage - 1) / tilesPerPage);
}

bool IsDeckRequested()
{
    return IsKeyPressed(KEY_D) || IsClicked(deckButton);
}

ScreenAction UpdateDeckScreen(const std::vector<DeckCard> &deck, int &page)
{
    int entryCount = static_cast<int>(CountCards(deck).size());
    if (UpdatePageButtons(buttonsY, page, GetPageCount(entryCount)) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D))
    {
        return ScreenAction::BackPressed;
    }
    return ScreenAction::None;
}

void DrawDeckButton(const Assets &assets, int cardsOwned)
{
    DrawCornerIcon(assets, deckButton, assets.deckIcon, TextFormat("%d", cardsOwned));
}

static void DrawTile(const Assets &assets, const DeckEntry &entry, Rectangle tile, bool locked)
{
    DrawCardFace(assets, entry.card, tile, locked ? unplayableTint : WHITE, textColor);
    DrawCardInfo(assets, entry.card, tile, locked ? unplayableTint : WHITE);
    if (entry.count > 1)
    {
        DrawTextOutlined(assets.font, TextFormat("x%d", entry.count), {tile.x + tile.width - countInset, tile.y + tile.height - countInset}, bigText, goldColor);
    }
}

static void DrawCardBoard(const Assets &assets, const char *title, const std::vector<DeckEntry> &entries, int page, const char *backLabel, bool upgrading)
{
    int entryCount = static_cast<int>(entries.size());
    int first = page * tilesPerPage;
    int cardsShown = GetCardsShown(entryCount, page);
    int hovered = -1;

    DrawScreenShade(deckShade);
    DrawPlants(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, title, {screenWidth / 2.0f, titleY});
    for (int i = first; i < entryCount && i < first + tilesPerPage; i++)
    {
        Rectangle tile = GetTileRect(i - first, cardsShown);
        bool locked = upgrading && entries[i].card.upgraded;
        if (!locked && IsHovered(tile))
        {
            hovered = i;
            DrawSelection(assets, tile);
        }
        DrawTile(assets, entries[i], tile, locked);
    }
    DrawPageButtons(assets, buttonsY, page, GetPageCount(entryCount), backLabel);

    if (hovered != -1)
    {
        Rectangle tile = GetTileRect(hovered - first, cardsShown);
        float bottom = std::max(tile.y - tooltipGap, cardTooltipHeight);
        DeckCard shown = entries[hovered].card;
        shown.upgraded = shown.upgraded || upgrading;
        DrawCardTooltip(assets, shown, {tile.x + tile.width / 2.0f, bottom}, DescribeEffects(GetCard(shown)));
    }
}

void DrawDeckScreen(const std::vector<DeckCard> &deck, const char *title, int page, const Assets &assets)
{
    DrawCardBoard(assets, TextFormat(Tr(title), static_cast<int>(deck.size())), CountCards(deck), page, "Close", false);
}

ScreenAction UpdateCardPickScreen(const std::vector<DeckCard> &deck, CardPickMode mode, int &page, int &chosenIndex)
{
    int deckSize = static_cast<int>(deck.size());
    if (UpdatePageButtons(buttonsY, page, GetPageCount(deckSize)))
    {
        return ScreenAction::BackPressed;
    }

    int first = page * tilesPerPage;
    for (int i = first; i < deckSize && i < first + tilesPerPage; i++)
    {
        bool locked = mode == CardPickMode::Upgrade && deck[i].upgraded;
        if (!locked && IsClicked(GetTileRect(i - first, GetCardsShown(deckSize, page))))
        {
            chosenIndex = i;
            return ScreenAction::CardPicked;
        }
    }
    return ScreenAction::None;
}

void DrawCardPickScreen(const std::vector<DeckCard> &deck, CardPickMode mode, int page, const char *title, const Assets &assets)
{
    std::vector<DeckEntry> entries;
    for (DeckCard card : deck)
    {
        entries.push_back({card, 1});
    }
    DrawCardBoard(assets, title, entries, page, "Back", mode == CardPickMode::Upgrade);
}
