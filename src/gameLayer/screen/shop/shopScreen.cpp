#include <algorithm>
#include <string>
#include <raylib.h>
#include "shopScreen.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int itemCount = shopSkillCount + shopRelicCount;
const int columnCount = 3;
const float columnPitch = 242.0f;
const Vector2 serviceSize{230.0f, 108.0f};
const Vector2 itemSize{230.0f, 255.0f};
const float itemTop = 249.0f;
const float itemPitch = 273.0f;
const Vector2 pictureSpot{84.0f, 96.0f};
const float itemPictureScale = 4.0f;
const float itemRelicScale = 5.0f;
const Vector2 priceSpot{177.0f, 76.0f};
const float priceDown = 40.0f;
const float itemNameDown = 182.0f;
const float itemOwnerDown = 216.0f;
const float itemRoom = 196.0f;
const float itemNameText = 32.0f;
const float itemOwnerText = 27.0f;
const Vector2 serviceIcon{42.0f, 54.0f};
const float serviceIconScale = 3.0f;
const float serviceTextX = 146.0f;
const float serviceNameDown = 37.0f;
const float servicePriceDown = 73.0f;
const float serviceRoom = 140.0f;
const float serviceText = 29.0f;
const float coinScale = 2.0f;
const float coinGap = 40.0f;
const Vector2 goldSpot{1436.0f, 60.0f};
const float titleSize = 44.0f;
const float thanksLength = 2.5f;
const double lineTime = 4.0;
const int careService = 0;
const int fuseService = 1;
const int rerollService = 2;
const Rectangle carePanel{1170.0f, 123.0f, 714.0f, 480.0f};
const Rectangle healAllTile{1170.0f, 636.0f, 714.0f, 141.0f};
const float careSide = 45.0f;
const float careFirst = 60.0f;
const float careLine = 46.0f;
const float careText = 38.0f;
const float careParagraph = 24.0f;
const char *const shopkeeperLines[]{
    "Welcome, traveler!",
    "Take your time!",
    "Touch it, buy it. House rule!",
    "No refunds, sorry!",
};

static Rectangle GetServiceTile(int index)
{
    return {hallSide.x + index * columnPitch, hallSide.y, serviceSize.x, serviceSize.y};
}

static Rectangle GetItemRect(int index)
{
    return {hallSide.x + (index % columnCount) * columnPitch, itemTop + (index / columnCount) * itemPitch, itemSize.x, itemSize.y};
}

static bool IsRelicItem(int index)
{
    return index >= shopSkillCount;
}

static bool IsStocked(const ShopStock &shop, int index)
{
    int count = static_cast<int>(IsRelicItem(index) ? shop.relics.size() : shop.skills.size());
    return (IsRelicItem(index) ? index - shopSkillCount : index) < count;
}

static bool IsSold(const ShopStock &shop, int index)
{
    return IsRelicItem(index) ? shop.relicSold[index - shopSkillCount] : shop.skillSold[index];
}

static int GetPrice(const ShopStock &shop, int index)
{
    return IsRelicItem(index) ? relicPrice : GetOfferPrice(shop.skills[index]);
}

static bool CanBuy(const RunState &run, int index)
{
    return IsRelicItem(index) ? CanBuyRelic(run, index - shopSkillCount) : CanBuySkill(run, index);
}

static bool CanFuseNow(const RunState &run)
{
    return run.gold >= fusePrice && !GetFuseChoices(run).empty();
}

static ScreenAction UpdateCare(ShopScreenState &state, const RunState &run, int &chosenItem)
{
    if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_ENTER) || IsClicked(hallButton))
    {
        state.healing = false;
        return ScreenAction::None;
    }
    if (CanHealAll(run) && IsClicked(healAllTile))
    {
        return ScreenAction::EveryoneHealed;
    }
    int hero = GetClickedSlot(run);
    if (hero == -1)
    {
        return ScreenAction::None;
    }
    chosenItem = hero;
    if (CanReviveHero(run, hero))
    {
        return ScreenAction::HeroRevived;
    }
    return CanHealHero(run, hero) ? ScreenAction::HeroHealed : ScreenAction::None;
}

ScreenAction UpdateShopScreen(ShopScreenState &state, const RunState &run, int &chosenItem, float deltaTime)
{
    state.thanksTime = std::max(0.0f, state.thanksTime - deltaTime);
    if (state.healing)
    {
        return UpdateCare(state, run, chosenItem);
    }
    if (IsClicked(GetServiceTile(careService)))
    {
        state.healing = true;
        return ScreenAction::None;
    }
    if (IsKeyPressed(KEY_ENTER) || IsClicked(hallButton))
    {
        return ScreenAction::ShopLeft;
    }
    if (CanFuseNow(run) && (IsKeyPressed(KEY_F) || IsClicked(GetServiceTile(fuseService))))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::RelicsFused;
    }
    if (CanRerollShop(run) && (IsKeyPressed(KEY_N) || IsClicked(GetServiceTile(rerollService))))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::ShopRerolled;
    }

    for (int i = 0; i < itemCount; i++)
    {
        if (CanBuy(run, i) && IsClicked(GetItemRect(i)))
        {
            chosenItem = IsRelicItem(i) ? i - shopSkillCount : i;
            state.thanksTime = thanksLength;
            return IsRelicItem(i) ? ScreenAction::RelicBought : ScreenAction::SkillBought;
        }
    }
    return ScreenAction::None;
}

static void DrawPrice(const Assets &assets, int price, Vector2 center, Color color)
{
    const char *text = TextFormat("%d", price);
    float width = MeasureTextEx(assets.font, text, itemNameText, 0.0f).x;
    float left = center.x - (coinGap + width) / 2.0f;
    DrawIcon(assets.goldIcon, {left + coinGap / 2.0f, center.y}, coinScale, WHITE);
    DrawTextCenter(assets.font, text, {left + coinGap + width / 2.0f, center.y}, itemNameText, color);
}

static void DrawItem(const RunState &run, int index, const Assets &assets)
{
    const ShopStock &shop = run.shop;
    Rectangle rect = GetItemRect(index);
    Vector2 middle{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    if (!IsStocked(shop, index) || IsSold(shop, index))
    {
        DrawHallTile(assets, rect, false, unplayableTint);
        DrawTextCenter(assets.font, "Sold", middle, smallText, unplayableTint);
        return;
    }

    bool canBuy = CanBuy(run, index);
    Color tint = canBuy ? WHITE : unplayableTint;
    if (canBuy)
    {
        UpdateHover(assets, rect);
    }
    DrawHallTile(assets, rect, canBuy && IsHovered(rect), WHITE);
    Vector2 picture{rect.x + pictureSpot.x, rect.y + pictureSpot.y};
    std::string name;
    std::string owner;
    if (IsRelicItem(index))
    {
        const Relic &relic = GetRelic(shop.relics[index - shopSkillCount]);
        DrawIcon(assets.relicArt[static_cast<int>(relic.id)], picture, itemRelicScale, tint);
        name = Tr(relic.name.c_str());
        owner = Tr("Relic");
    }
    else
    {
        const SkillOffer &offer = shop.skills[index];
        DeckCard card{offer.card, offer.upgrade};
        DrawSkillPicture(assets, card, picture, itemPictureScale, tint);
        name = GetCardName(GetCard(card));
        owner = GetCharacter(GetRosterHero(run, offer.hero).character).name;
    }
    Vector2 price{rect.x + priceSpot.x, rect.y + priceSpot.y};
    DrawIcon(assets.goldIcon, price, coinScale, WHITE);
    DrawTextCenter(assets.font, TextFormat("%d", GetPrice(shop, index)), {price.x, price.y + priceDown}, itemNameText, canBuy ? goldColor : unplayableTint);
    DrawTextFit(assets.font, name.c_str(), {middle.x, rect.y + itemNameDown}, itemNameText, itemRoom, canBuy ? textColor : unplayableTint);
    DrawTextFit(assets.font, owner.c_str(), {middle.x, rect.y + itemOwnerDown}, itemOwnerText, itemRoom, canBuy ? goldColor : unplayableTint);
}

static void DrawService(const Assets &assets, int index, Texture2D icon, const char *name, int price, bool open)
{
    Rectangle rect = GetServiceTile(index);
    if (open)
    {
        UpdateHover(assets, rect);
    }
    DrawHallTile(assets, rect, open && IsHovered(rect), WHITE);
    DrawIcon(icon, {rect.x + serviceIcon.x, rect.y + serviceIcon.y}, serviceIconScale, open ? WHITE : unplayableTint);
    float middle = rect.x + serviceTextX;
    if (price == 0)
    {
        DrawTextFit(assets.font, name, {middle, rect.y + rect.height / 2.0f}, serviceText, serviceRoom, textColor);
        return;
    }
    DrawTextFit(assets.font, name, {middle, rect.y + serviceNameDown}, serviceText, serviceRoom, open ? textColor : unplayableTint);
    DrawPrice(assets, price, {middle, rect.y + servicePriceDown}, open ? goldColor : unplayableTint);
}

static const char *GetShopkeeperLine()
{
    const int lineCount = sizeof(shopkeeperLines) / sizeof(shopkeeperLines[0]);
    return shopkeeperLines[static_cast<int>(GetTime() / lineTime) % lineCount];
}

static int GetHoveredItem(const ShopStock &shop)
{
    for (int i = 0; i < itemCount; i++)
    {
        if (IsStocked(shop, i) && IsHovered(GetItemRect(i)))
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
        return {"I will take it!", "Thank you so much!", Mood::Happy};
    }
    if (IsHovered(GetServiceTile(careService)))
    {
        return {"My friends are hurt.", "I can even wake the fallen!", Mood::Happy};
    }
    if (IsHovered(hallButton))
    {
        return {"Goodbye!", "Come back soon!", Mood::Happy};
    }
    if (IsHovered(GetServiceTile(rerollService)))
    {
        if (!CanRerollShop(run))
        {
            return {"I cannot afford it...", "No discounts, sorry!", Mood::Sad};
        }
        return {"Show me something else.", "Fresh stock, coming up!", Mood::Happy};
    }
    if (IsHovered(GetServiceTile(fuseService)))
    {
        if (GetFuseChoices(run).empty())
        {
            return {"Can you mix my relics?", "Bring me two with the same keyword!", Mood::Normal};
        }
        if (gold < fusePrice)
        {
            return {"I cannot afford it...", "No discounts, sorry!", Mood::Sad};
        }
        return {"Two into one? Do it!", "It counts as two in a set!", Mood::Happy};
    }
    if (item == -1)
    {
        return {GetHeroLine(GetSpeaker(run.player), HeroMoment::EnterShop), GetShopkeeperLine(), Mood::Normal};
    }
    if (IsSold(shop, item))
    {
        return {"I already bought that one.", "It suits you!", Mood::Happy};
    }
    if (gold < GetPrice(shop, item))
    {
        return {"I cannot afford it...", "No discounts, sorry!", Mood::Sad};
    }
    if (IsRelicItem(item))
    {
        return {"That looks powerful...", "A very rare find!", Mood::Happy};
    }
    return {"This one looks useful.", "You have a good eye!", Mood::Happy};
}

static void DrawShopTalk(const Assets &assets, const RunState &run, const Talk &talk)
{
    float y = DrawHallTalk(assets, GetNpcName(NpcId::Shopkeeper), talk.npcLine.c_str(), hallTitleY, goldColor);
    DrawHallTalk(assets, GetCharacter(GetSpeaker(run.player)).name.c_str(), talk.heroLine.c_str(), y, textColor);
}

static void DrawCare(const RunState &run, const Assets &assets)
{
    std::vector<HeroNote> notes;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        HeroNote note;
        note.open = CanHealHero(run, i) || CanReviveHero(run, i);
        note.color = note.open ? goldColor : unplayableTint;
        bool healthy = hero.hp == hero.maxHp;
        note.text = healthy ? Tr("Healthy") : TextFormat(Tr("%d gold"), hero.hp <= 0 ? revivePrice : healHeroPrice);
        notes.push_back(note);
    }
    float middle = carePanel.x + carePanel.width / 2.0f;
    float width = carePanel.width - careSide * 2.0f;
    float left = carePanel.x + careSide;
    DrawHallPanel(assets, carePanel);
    float y = carePanel.y + careFirst;
    y = DrawTextLinesLeft(assets.font, TextFormat(Tr("Click a hurt hero: heal %d%% HP for %d gold."), healHeroPercent, healHeroPrice), {left, y}, careText, width, careLine, textColor);
    y = DrawTextLinesLeft(assets.font, TextFormat(Tr("Click a fallen hero: wake them with %d%% HP for %d gold."), reviveHpPercent, revivePrice), {left, y + careParagraph}, careText, width, careLine, textColor);
    DrawTextLinesLeft(assets.font, "Heroes who fall stay down until the next tower.", {left, y + careParagraph}, careText, width, careLine, peachColor);
    bool canHeal = CanHealAll(run);
    if (canHeal)
    {
        UpdateHover(assets, healAllTile);
    }
    DrawHallTile(assets, healAllTile, canHeal && IsHovered(healAllTile), WHITE);
    DrawTextFit(assets.font, TextFormat(Tr("Heal everyone %d%%: %d gold"), healAllPercent, healAllPrice), {middle, healAllTile.y + healAllTile.height / 2.0f}, titleSize, width, canHeal ? goldColor : unplayableTint);
    DrawHallHeroes(assets, run, notes, -1);
    DrawHallButton(assets, "Back", true);
}

static void DrawShelf(const ShopScreenState &state, const RunState &run, const Assets &assets)
{
    std::vector<Keyword> choices = GetFuseChoices(run);
    DrawService(assets, careService, assets.heartIcon, "Heal and revive", 0, true);
    DrawService(assets, fuseService, assets.forgeRoom, "Fuse relics", fusePrice, CanFuseNow(run));
    DrawService(assets, rerollService, assets.relicArt[static_cast<int>(RelicId::Hourglass)], "New skills", GetRerollPrice(run), CanRerollShop(run));
    for (int i = 0; i < itemCount; i++)
    {
        DrawItem(run, i, assets);
    }

    int item = GetHoveredItem(run.shop);
    int owner = -1;
    if (item != -1 && !IsSold(run.shop, item))
    {
        if (IsRelicItem(item))
        {
            DrawHallRelic(assets, run.relics, run.shop.relics[item - shopSkillCount]);
        }
        else
        {
            owner = run.shop.skills[item].hero;
            DrawHallSkill(assets, run, run.shop.skills[item]);
        }
    }
    else if (!choices.empty() && IsHovered(GetServiceTile(fuseService)))
    {
        std::vector<RelicId> parts = GetFuseParts(run, choices[0]);
        std::string first = GetRelicTitle(GetRelic(parts[0]));
        std::string second = GetRelicTitle(GetRelic(parts[1]));
        float y = DrawHallRelic(assets, run.relics, GetFusedRelic(choices[0]));
        DrawTextLeftFit(assets.font, TextFormat(Tr("%s + %s turn into this relic"), first.c_str(), second.c_str()), {hallTextLeft, y}, hallText, hallTextWidth, goldColor);
    }
    else
    {
        DrawShopTalk(assets, run, GetShopTalk(state, run));
    }
    DrawHallHeroes(assets, run, {}, owner);
    DrawHallButton(assets, "Leave", true);
}

void DrawShopScreen(const ShopScreenState &state, const RunState &run, const Assets &assets)
{
    Talk talk = GetShopTalk(state, run);
    DrawHall(assets, state.healing ? "Heal and revive" : "Goods");
    DrawHallScene(assets, assets.desert, {}, assets.npcFaces[static_cast<int>(NpcId::Shopkeeper)], talk.npcMood, "Shop");
    DrawGoldAmount(assets, TextFormat("%d", run.gold), goldSpot);
    if (state.healing)
    {
        DrawShopTalk(assets, run, {"My friends are hurt.", "I can even wake the fallen!", Mood::Happy});
        DrawCare(run, assets);
        return;
    }
    DrawShelf(state, run, assets);
}
