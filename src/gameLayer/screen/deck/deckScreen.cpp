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

const Rectangle deckButton{1740.0f, 110.0f, 160.0f, buttonHeight};
const float boardWidth = 1700.0f;
const float boardHeight = 960.0f;
const float boardY = 60.0f;
const float gridTop = 190.0f;
const int tileColumns = 8;
const int tileRows = 3;
const int tilesPerPage = tileColumns * tileRows;
const float tileWidth = 180.0f;
const float tileHeight = 200.0f;
const float tileGapX = 20.0f;
const float tileGapY = 16.0f;
const float tileIconY = 80.0f;
const float tileNameY = 166.0f;
const float tileNameSize = 30.0f;
const float tileNameWidth = 156.0f;
const float tileIconScale = 6.0f;
const float badgeInset = 8.0f;
const float countInset = 34.0f;
const float buttonsY = 850.0f;
const float tooltipGap = 8.0f;
const unsigned char deckShade = 200;
const float lockedShade = 0.6f;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static Rectangle GetTileRect(int index)
{
    int column = index % tileColumns;
    int row = index / tileColumns;
    float gridWidth = tileColumns * tileWidth + (tileColumns - 1) * tileGapX;
    float left = (screenWidth - gridWidth) / 2.0f;
    return {left + column * (tileWidth + tileGapX), boardY + gridTop + row * (tileHeight + tileGapY), tileWidth, tileHeight};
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
    int pageCount = GetPageCount(static_cast<int>(CountCards(deck).size()));
    if (UpdatePageButtons(boardY + buttonsY, page, pageCount) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D))
    {
        return ScreenAction::BackPressed;
    }
    return ScreenAction::None;
}

void DrawDeckButton(const Assets &assets)
{
    DrawButton(assets, deckButton, "Deck", false);
}

static void DrawTile(const Assets &assets, const DeckEntry &entry, Rectangle tile)
{
    const Card &card = GetCard(entry.card);
    float centerX = tile.x + tile.width / 2.0f;
    DrawBox(assets.tooltipBox, tile, WHITE);
    DrawIcon(assets.cardArt[static_cast<int>(entry.card.id)], {centerX, tile.y + tileIconY}, tileIconScale, WHITE);
    DrawKindBar(assets, {centerX, tile.y + tileIconY}, card.kind, true);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {centerX, tile.y + tileNameY}, tileNameSize, tileNameWidth, textColor);
    DrawCostBadge(assets, {tile.x + badgeInset, tile.y + badgeInset}, card, true);
    if (entry.count > 1)
    {
        DrawTextOutlined(assets.font, TextFormat("x%d", entry.count), {tile.x + tile.width - countInset, tile.y + countInset}, smallText, goldColor);
    }
}

static void DrawCardBoard(const Assets &assets, const char *title, const std::vector<DeckEntry> &entries, int page, const char *backLabel, bool upgrading)
{
    int entryCount = static_cast<int>(entries.size());
    int first = page * tilesPerPage;
    int hovered = -1;

    DrawScreenShade(deckShade);
    DrawBoard(assets, GetBoard(), title);
    for (int i = first; i < entryCount && i < first + tilesPerPage; i++)
    {
        Rectangle tile = GetTileRect(i - first);
        DrawTile(assets, entries[i], tile);
        if (upgrading && entries[i].card.upgraded)
        {
            DrawRectangleRec(tile, Fade(shadeColor, lockedShade));
        }
        else if (IsHovered(tile))
        {
            hovered = i;
        }
    }
    DrawPageButtons(assets, boardY + buttonsY, page, GetPageCount(entryCount), backLabel);

    if (hovered != -1)
    {
        Rectangle tile = GetTileRect(hovered - first);
        float bottom = std::max(tile.y - tooltipGap, cardTooltipHeight);
        DeckCard shown = entries[hovered].card;
        shown.upgraded = shown.upgraded || upgrading;
        DrawCardTooltip(assets, shown, {tile.x + tile.width / 2.0f, bottom}, Statuses{}, Statuses{});
    }
}

void DrawDeckScreen(const std::vector<DeckCard> &deck, int page, const Assets &assets)
{
    const char *title = TextFormat(Tr("Your deck: %d cards"), static_cast<int>(deck.size()));
    DrawCardBoard(assets, title, CountCards(deck), page, "Close", false);
}

ScreenAction UpdateCardPickScreen(const std::vector<DeckCard> &deck, CardPickMode mode, int &page, int &chosenIndex)
{
    int deckSize = static_cast<int>(deck.size());
    if (UpdatePageButtons(boardY + buttonsY, page, GetPageCount(deckSize)))
    {
        return ScreenAction::BackPressed;
    }

    int first = page * tilesPerPage;
    for (int i = first; i < deckSize && i < first + tilesPerPage; i++)
    {
        bool locked = mode == CardPickMode::Upgrade && deck[i].upgraded;
        if (!locked && IsClicked(GetTileRect(i - first)))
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
