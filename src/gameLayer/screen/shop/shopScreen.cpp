#include <algorithm>
#include <raylib.h>
#include "shopScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/heroLines.h"
#include "language/language.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float itemPitch = 230.0f;
const float itemY = 338.0f;
const float itemLift = 12.0f;
const float shopTitleY = 64.0f;
const Vector2 goldCenter{120.0f, 58.0f};
const Rectangle shelfRect{340.0f, 572.0f, 1240.0f, 84.0f};
const float priceY = 626.0f;
const Vector2 postCenter{330.0f, 602.0f};
const float relicScale = 6.0f;
const float relicRise = 54.0f;
const float tipBottom = 316.0f;
const float relicTipTop = 154.0f;
const float relicTipLeft = 106.0f;
const float thanksLength = 2.5f;
const double lineTime = 4.0;
const char *const shopkeeperLines[]{
    "Welcome, traveler!",
    "Take your time!",
    "Touch it, buy it. House rule!",
    "No refunds, sorry!",
};

static Rectangle GetItemRect(int index)
{
    float left = (screenWidth - shopCardCount * itemPitch - cardWidth) / 2.0f;
    return {left + index * itemPitch, itemY, cardWidth, cardHeight};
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

ScreenAction UpdateShopScreen(ShopScreenState &state, const RunState &run, int &chosenItem, float deltaTime)
{
    const ShopStock &shop = run.shop;
    state.thanksTime = std::max(0.0f, state.thanksTime - deltaTime);
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetShortAnswerButton(2, 3)))
    {
        return ScreenAction::ShopLeft;
    }
    if (CanBuyRemoval(run) && (IsKeyPressed(KEY_R) || IsClicked(GetShortAnswerButton(1, 3))))
    {
        return ScreenAction::RemovalChosen;
    }
    if (CanRerollShop(run) && (IsKeyPressed(KEY_N) || IsClicked(GetShortAnswerButton(0, 3))))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::ShopRerolled;
    }

    for (int i = 0; i < GetItemCount(shop); i++)
    {
        bool canBuy = !IsSold(shop, i) && run.gold >= GetPrice(shop, i);
        if (canBuy && IsClicked(GetItemRect(i)))
        {
            chosenItem = i;
            state.thanksTime = thanksLength;
            return ScreenAction::ItemBought;
        }
    }
    return ScreenAction::None;
}

static void DrawStall(const Assets &assets)
{
    Texture2D post = assets.shopPost;
    float width = static_cast<float>(post.width);
    float height = static_cast<float>(post.height);
    Rectangle left{postCenter.x - width * uiScale / 2.0f, postCenter.y - height * uiScale / 2.0f, width * uiScale, height * uiScale};
    Rectangle right = left;
    right.x = screenWidth - left.x - left.width;
    DrawPart(post, {0.0f, 0.0f, width, height}, left, WHITE);
    DrawPart(post, {0.0f, 0.0f, -width, height}, right, WHITE);
}

static void DrawItem(const ShopStock &shop, int index, int gold, const Assets &assets)
{
    Rectangle rect = GetItemRect(index);
    float centerX = rect.x + rect.width / 2.0f;
    if (IsSold(shop, index))
    {
        DrawTextOutlined(assets.font, "Sold", {centerX, priceY}, smallText, peachColor);
        return;
    }

    int price = GetPrice(shop, index);
    bool canBuy = gold >= price;
    Color tint = canBuy ? WHITE : unplayableTint;
    rect.y -= UpdateHover(assets, rect) * itemLift;
    if (IsRelicItem(shop, index))
    {
        Vector2 center{centerX, rect.y + rect.height - relicRise};
        DrawIcon(assets.giftGlow, center, uiScale, tint);
        DrawIcon(assets.relicArt[static_cast<int>(shop.relic)], center, relicScale, tint);
    }
    else
    {
        DeckCard card{shop.cards[index], false};
        if (canBuy && IsHovered(GetItemRect(index)))
        {
            DrawSelection(assets, rect);
        }
        DrawCardFace(assets, card, rect, tint, canBuy ? textColor : peachColor);
        DrawCostBadge(assets, {rect.x, rect.y}, GetCard(card));
    }
    DrawGoldAmount(assets, TextFormat("%d", price), {centerX, priceY});
}

static void DrawItemInfo(const ShopStock &shop, int index, const Assets &assets)
{
    if (index == -1 || IsSold(shop, index))
    {
        return;
    }
    Rectangle rect = GetItemRect(index);
    if (IsRelicItem(shop, index))
    {
        DrawRelicTooltip(assets, shop.relic, {rect.x - relicTipLeft, relicTipTop});
        return;
    }
    DeckCard card{shop.cards[index], false};
    DrawCardTooltip(assets, card, {rect.x + rect.width / 2.0f, tipBottom}, DescribeEffects(GetCard(card)));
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

static Talk GetShopTalk(const ShopScreenState &state, const RunState &run)
{
    const ShopStock &shop = run.shop;
    int gold = run.gold;
    int item = GetHoveredItem(shop);
    if (state.thanksTime > 0.0f)
    {
        return {"I will take it!", Mood::Happy, "Thank you so much!", Mood::Happy};
    }
    if (IsHovered(GetShortAnswerButton(2, 3)))
    {
        return {"Goodbye!", Mood::Happy, "Come back soon!", Mood::Happy};
    }
    if (IsHovered(GetShortAnswerButton(0, 3)))
    {
        if (!CanRerollShop(run))
        {
            return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
        }
        return {"Show me something else.", Mood::Normal, "Fresh stock, coming up!", Mood::Happy};
    }
    if (IsHovered(GetShortAnswerButton(1, 3)))
    {
        if (shop.cardRemoved)
        {
            return {"My bag feels lighter.", Mood::Happy, "One per visit, friend!", Mood::Normal};
        }
        if (gold < removePrice)
        {
            return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
        }
        return {"I carry too many cards.", Mood::Normal, "I can take one off your hands.", Mood::Happy};
    }
    if (item == -1)
    {
        return {GetHeroLine(run.player.character, HeroMoment::EnterShop), Mood::Normal, GetShopkeeperLine(), Mood::Normal};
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
    DrawStall(assets);
    DrawStageBar(assets.screenPlants);
    DrawBox(assets.shopShelf, shelfRect, WHITE);
    DrawRibbon(assets, "Shop", {screenWidth / 2.0f, shopTitleY});
    DrawGoldAmount(assets, TextFormat("%d", run.gold), goldCenter);
    for (int i = 0; i < GetItemCount(shop); i++)
    {
        DrawItem(shop, i, run.gold, assets);
    }
    DrawItemInfo(shop, GetHoveredItem(shop), assets);
    DrawTalk(assets, run.player, NpcId::Shopkeeper, GetShopTalk(state, run));
    const char *rerollLabel = TextFormat(Tr("New cards: %d gold"), GetRerollPrice(run));
    if (CanRerollShop(run))
    {
        DrawButton(assets, GetShortAnswerButton(0, 3), rerollLabel, false);
    }
    else
    {
        DrawLockedButton(assets, GetShortAnswerButton(0, 3), rerollLabel);
    }
    const char *removeLabel = TextFormat(Tr("Remove a card: %d gold"), removePrice);
    if (CanBuyRemoval(run))
    {
        DrawButton(assets, GetShortAnswerButton(1, 3), removeLabel, false);
    }
    else
    {
        DrawLockedButton(assets, GetShortAnswerButton(1, 3), removeLabel);
    }
    DrawButton(assets, GetShortAnswerButton(2, 3), "Leave", true);
}
