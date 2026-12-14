#include <raylib.h>
#include "shopScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float rowWidth = 640.0f;
const float rowGap = 40.0f;
const float firstRowY = 280.0f;
const float leftColumnX = 70.0f;
const float rightColumnX = 740.0f;
const Vector2 shopkeeperFeet{1660.0f, 700.0f};
const int rowsPerColumn = 3;
const float goldY = 228.0f;
const float priceInset = 90.0f;
const float priceY = 54.0f;

static Rectangle GetItemRect(int index)
{
    int column = index / rowsPerColumn;
    int row = index % rowsPerColumn;
    float x = column == 0 ? leftColumnX : rightColumnX;
    return {x, firstRowY + row * (rowHeight + rowGap), rowWidth, rowHeight};
}

static Rectangle GetLeaveButton()
{
    return CenteredRect(900.0f, 360.0f, buttonHeight);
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

ScreenAction UpdateShopScreen(const ShopStock &shop, int gold, int &chosenItem)
{
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetLeaveButton()))
    {
        return ScreenAction::ShopLeft;
    }

    for (int i = 0; i < GetItemCount(shop); i++)
    {
        bool canBuy = !IsSold(shop, i) && gold >= GetPrice(shop, i);
        if (canBuy && IsClicked(GetItemRect(i)))
        {
            chosenItem = i;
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
        DrawRectangleRec(rect, Fade(shadeColor, 0.45f));
    }
}

void DrawShopScreen(const ShopStock &shop, int gold, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.desert, 90, "Shop");
    DrawPortrait(assets.shopkeeper, GetLoopFrame(assets.shopkeeper, static_cast<float>(GetTime())), shopkeeperFeet, true);
    DrawGoldAmount(assets, TextFormat("%d", gold), {screenWidth / 2.0f, goldY});

    for (int i = 0; i < GetItemCount(shop); i++)
    {
        Rectangle rect = GetItemRect(i);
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
            DrawRectangleRec(rect, Fade(shadeColor, 0.6f));
        }
        DrawPrice(shop, i, gold, rect, assets);
    }

    DrawButton(assets, GetLeaveButton(), "Leave", true);
}
