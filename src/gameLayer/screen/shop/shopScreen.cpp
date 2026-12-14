#include <algorithm>
#include <raylib.h>
#include "shopScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int itemsPerRow = 3;
const float itemWidth = 610.0f;
const float itemGap = 15.0f;
const float firstItemX = 30.0f;
const float firstItemY = 230.0f;
const float goldY = 188.0f;
const float priceInset = 90.0f;
const float priceY = 54.0f;
const float thanksLength = 2.5f;
const double lineTime = 4.0;
const char *const shopkeeperLines[]{
    "Welcome, traveler!",
    "Take your time!",
    "Everything is top quality!",
    "No refunds, sorry!",
};

static Rectangle GetItemRect(int index)
{
    int column = index % itemsPerRow;
    int row = index / itemsPerRow;
    return {firstItemX + column * (itemWidth + itemGap), firstItemY + row * (rowHeight + itemGap), itemWidth, rowHeight};
}

static int GetItemCount(const ShopStock &shop)
{
    return static_cast<int>(shop.cards.size()) + (shop.hasRelic ? 1 : 0);
}

static bool IsRelicItem(const ShopStock &shop, int index)
{
    return index == static_cast<int>(shop.cards.size());
}

static bool IsSold(const ShopStock &shop, int index)
{
    if (IsRelicItem(shop, index))
    {
        return shop.relicSold;
    }
    return shop.cardSold[index];
}

static int GetPrice(const ShopStock &shop, int index)
{
    if (IsRelicItem(shop, index))
    {
        return relicPrice;
    }
    return GetCardPrice(shop.cards[index]);
}

ScreenAction UpdateShopScreen(ShopScreenState &state, const ShopStock &shop, int gold, int &chosenItem, float deltaTime)
{
    state.thanksTime = std::max(0.0f, state.thanksTime - deltaTime);
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetAnswerButton(0, 1)))
    {
        return ScreenAction::ShopLeft;
    }

    for (int i = 0; i < GetItemCount(shop); i++)
    {
        bool canBuy = !IsSold(shop, i) && gold >= GetPrice(shop, i);
        if (canBuy && IsClicked(GetItemRect(i)))
        {
            chosenItem = i;
            state.thanksTime = thanksLength;
            return ScreenAction::ItemBought;
        }
    }
    return ScreenAction::None;
}

static void DrawPrice(const ShopStock &shop, int index, int gold, Rectangle rect, const Assets &assets)
{
    Vector2 center{rect.x + rect.width - priceInset, rect.y + priceY};
    if (IsSold(shop, index))
    {
        DrawTextOutlined(assets.font, "Sold", {center.x, center.y}, bigText, peachColor);
        return;
    }
    int price = GetPrice(shop, index);
    DrawGoldAmount(assets, TextFormat("%d", price), center);
    if (gold < price)
    {
        DrawBox(assets.rowBox, rect, Fade(BLACK, 0.45f));
    }
}

static const char *GetShopkeeperLine()
{
    const int lineCount = sizeof(shopkeeperLines) / sizeof(shopkeeperLines[0]);
    return shopkeeperLines[static_cast<int>(GetTime() / lineTime) % lineCount];
}

static int GetHoveredItem(const ShopStock &shop)
{
    for (int i = 0; i < GetItemCount(shop); i++)
    {
        if (IsHovered(GetItemRect(i)))
        {
            return i;
        }
    }
    return -1;
}

static Talk GetShopTalk(const ShopScreenState &state, const ShopStock &shop, int gold)
{
    int item = GetHoveredItem(shop);
    if (state.thanksTime > 0.0f)
    {
        return {"I will take it!", Mood::Happy, "Thank you so much!", Mood::Happy};
    }
    if (IsHovered(GetAnswerButton(0, 1)))
    {
        return {"Goodbye!", Mood::Happy, "Come back soon!", Mood::Happy};
    }
    if (item == -1)
    {
        return {"What do you have today?", Mood::Normal, GetShopkeeperLine(), Mood::Normal};
    }
    if (IsSold(shop, item))
    {
        return {"I already bought that one.", Mood::Normal, "It suits you!", Mood::Happy};
    }
    if (gold < GetPrice(shop, item))
    {
        return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
    }
    if (IsRelicItem(shop, item))
    {
        return {"That looks powerful...", Mood::Normal, "A very rare find!", Mood::Happy};
    }
    return {"This one looks useful.", Mood::Normal, "You have a good eye!", Mood::Happy};
}

void DrawShopScreen(const ShopScreenState &state, const RunState &run, const Assets &assets)
{
    const ShopStock &shop = run.shop;
    DrawStageScene(assets.desert);
    DrawStageBar(assets);
    DrawRibbon(assets, "Shop", {screenWidth / 2.0f, headerY});
    DrawGoldAmount(assets, TextFormat("%d", run.gold), {screenWidth / 2.0f, goldY});
    DrawTalk(assets, run.player, NpcId::Shopkeeper, GetShopTalk(state, shop, run.gold));

    for (int i = 0; i < GetItemCount(shop); i++)
    {
        Rectangle rect = GetItemRect(i);
        bool canBuy = !IsSold(shop, i) && run.gold >= GetPrice(shop, i);
        if (canBuy && UpdateHover(assets, rect) > 0.0f)
        {
            DrawSelection(assets, rect);
        }
        if (IsRelicItem(shop, i))
        {
            DrawRelicRow(assets, shop.relic, rect);
        }
        else
        {
            DrawCardRow(assets, {shop.cards[i], false}, rect);
        }
        if (IsSold(shop, i))
        {
            DrawBox(assets.rowBox, rect, Fade(BLACK, 0.6f));
        }
        DrawPrice(shop, i, run.gold, rect, assets);
    }

    DrawButton(assets, GetAnswerButton(0, 1), "Leave", true);
}
