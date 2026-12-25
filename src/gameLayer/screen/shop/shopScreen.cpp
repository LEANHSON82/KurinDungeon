#include <algorithm>
#include <string>
#include <vector>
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
#include "screen/emblemView.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

enum class Shelf
{
    Upgrades,
    Specials,
    Relics,
};

struct ShopItem
{
    Shelf shelf = Shelf::Upgrades;
    int index = -1;
};

const int shelfCount = 3;
const int shelfRoom = 3;
const float shelfPitch = 219.0f;
const float shelfTitleDown = 14.0f;
const float shelfTitleText = 38.0f;
const float shelfLineDown = 17.0f;
const float shelfLineGap = 18.0f;
const float shelfLineHeight = 3.0f;
const float itemDown = 42.0f;
const float itemPitch = 242.0f;
const Vector2 itemSize{230.0f, 168.0f};
const Vector2 pictureSpot{66.0f, 66.0f};
const float skillScale = 4.0f;
const float relicScale = 5.0f;
const float sideX = 172.0f;
const float priceDown = 44.0f;
const float ownerDown = 94.0f;
const float ownerText = 28.0f;
const float ownerRoom = 100.0f;
const float styleScale = 2.0f;
const float itemNameDown = 147.0f;
const float itemNameText = 30.0f;
const float itemNameRoom = 206.0f;
const float coinScale = 2.0f;
const float coinGap = 40.0f;
const Vector2 goldSpot{1436.0f, 60.0f};
const float serviceLeft = 78.0f;
const float serviceTop = 690.0f;
const float servicePitch = 256.0f;
const float serviceWidth = 246.0f;
const float changeY = 494.0f;
const float summaryText = 44.0f;
const float careTitleDown = 40.0f;
const float careText = 38.0f;
const float careTop = 72.0f;
const float healPitch = 150.0f;
const float healHeight = 138.0f;
const float healText = 60.0f;
const float healTextX = 180.0f;
const float healPriceX = 540.0f;
const int reviveColumns = 2;
const Vector2 revivePitch{363.0f, 116.0f};
const Vector2 reviveSize{351.0f, 106.0f};
const float reviveFace = 78.0f;
const float reviveFaceIn = 14.0f;
const float reviveTextX = 222.0f;
const float reviveNameDown = 34.0f;
const float revivePriceDown = 72.0f;
const float reviveNameRoom = 220.0f;
const float thanksLength = 2.5f;
const double lineTime = 4.0;
const char *const shelfTitles[shelfCount]{"Upgrades", "Special skills", "Relics"};
const char *const shopkeeperLines[]{
    "Welcome, traveler!",
    "Take your time!",
    "Touch it, buy it. House rule!",
    "No refunds, sorry!",
};

static Rectangle GetHealButton()
{
    return {serviceLeft, serviceTop, serviceWidth, buttonHeight};
}

static Rectangle GetReviveButton()
{
    return {serviceLeft + servicePitch, serviceTop, serviceWidth, buttonHeight};
}

static Rectangle GetFuseButton()
{
    return {serviceLeft + servicePitch * 2.0f, serviceTop, serviceWidth, buttonHeight};
}

static Rectangle GetRerollButton()
{
    return {serviceLeft + servicePitch * 3.0f, serviceTop, serviceWidth, buttonHeight};
}

static Rectangle GetItemRect(Shelf shelf, int place)
{
    return {hallSide.x + place * itemPitch, hallSide.y + static_cast<int>(shelf) * shelfPitch + itemDown, itemSize.x, itemSize.y};
}

static Rectangle GetHealTile(int tier)
{
    return {hallSide.x, hallSide.y + careTop + tier * healPitch, hallSide.width, healHeight};
}

static Rectangle GetReviveTile(int place)
{
    return {hallSide.x + (place % reviveColumns) * revivePitch.x, hallSide.y + careTop + (place / reviveColumns) * revivePitch.y, reviveSize.x, reviveSize.y};
}

static std::vector<int> GetShelfItems(const ShopStock &shop, Shelf shelf)
{
    std::vector<int> items;
    if (shelf == Shelf::Relics)
    {
        for (int i = 0; i < static_cast<int>(shop.relics.size()); i++)
        {
            items.push_back(i);
        }
        return items;
    }
    for (int i = 0; i < static_cast<int>(shop.skills.size()); i++)
    {
        if (shop.skills[i].upgrade == (shelf == Shelf::Upgrades))
        {
            items.push_back(i);
        }
    }
    return items;
}

static std::vector<int> GetFallenHeroes(const RunState &run)
{
    std::vector<int> fallen;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        if (GetRosterHero(run, i).hp <= 0)
        {
            fallen.push_back(i);
        }
    }
    return fallen;
}

static bool IsSold(const ShopStock &shop, const ShopItem &item)
{
    return item.shelf == Shelf::Relics ? shop.relicSold[item.index] : shop.skillSold[item.index];
}

static int GetPrice(const ShopStock &shop, const ShopItem &item)
{
    return item.shelf == Shelf::Relics ? relicPrice : GetOfferPrice(shop.skills[item.index]);
}

static bool CanBuy(const RunState &run, const ShopItem &item)
{
    return item.shelf == Shelf::Relics ? CanBuyRelic(run, item.index) : CanBuySkill(run, item.index);
}

static ShopItem GetHoveredItem(const ShopStock &shop)
{
    for (int i = 0; i < shelfCount; i++)
    {
        Shelf shelf = static_cast<Shelf>(i);
        std::vector<int> items = GetShelfItems(shop, shelf);
        for (int place = 0; place < static_cast<int>(items.size()); place++)
        {
            if (IsHovered(GetItemRect(shelf, place)))
            {
                return {shelf, items[place]};
            }
        }
    }
    return {};
}

static bool CanFuseNow(const RunState &run)
{
    return run.gold >= fusePrice && !GetFuseChoices(run).empty();
}

static ScreenAction UpdateHeal(const RunState &run, int &chosenItem)
{
    for (int i = 0; i < healTierCount; i++)
    {
        if (CanBuyHeal(run, i) && IsClicked(GetHealTile(i)))
        {
            chosenItem = i;
            return ScreenAction::TeamHealed;
        }
    }
    return ScreenAction::None;
}

static ScreenAction UpdateRevive(const RunState &run, int &chosenItem)
{
    std::vector<int> fallen = GetFallenHeroes(run);
    int hero = GetClickedSlot(run);
    for (int i = 0; i < static_cast<int>(fallen.size()); i++)
    {
        if (IsClicked(GetReviveTile(i)))
        {
            hero = fallen[i];
        }
    }
    if (!CanReviveHero(run, hero))
    {
        return ScreenAction::None;
    }
    chosenItem = hero;
    return ScreenAction::HeroRevived;
}

static ScreenAction UpdateCare(ShopScreenState &state, const RunState &run, int &chosenItem)
{
    bool done = state.page == ShopPage::Heal ? !IsAnyoneHurt(run) : !IsAnyoneFallen(run);
    if (done || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_ENTER) || IsClicked(hallButton))
    {
        state.page = ShopPage::Goods;
        return ScreenAction::None;
    }
    return state.page == ShopPage::Heal ? UpdateHeal(run, chosenItem) : UpdateRevive(run, chosenItem);
}

static ScreenAction UpdateGoods(ShopScreenState &state, const RunState &run, int &chosenItem)
{
    if (IsAnyoneHurt(run) && IsClicked(GetHealButton()))
    {
        state.page = ShopPage::Heal;
        return ScreenAction::None;
    }
    if (IsAnyoneFallen(run) && IsClicked(GetReviveButton()))
    {
        state.page = ShopPage::Revive;
        return ScreenAction::None;
    }
    if (IsKeyPressed(KEY_ENTER) || IsClicked(hallButton))
    {
        return ScreenAction::ShopLeft;
    }
    if (CanFuseNow(run) && (IsKeyPressed(KEY_F) || IsClicked(GetFuseButton())))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::RelicsFused;
    }
    if (CanRerollShop(run) && (IsKeyPressed(KEY_N) || IsClicked(GetRerollButton())))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::ShopRerolled;
    }
    ShopItem item = GetHoveredItem(run.shop);
    if (item.index == -1 || !CanBuy(run, item) || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return ScreenAction::None;
    }
    chosenItem = item.index;
    state.thanksTime = thanksLength;
    return item.shelf == Shelf::Relics ? ScreenAction::RelicBought : ScreenAction::SkillBought;
}

ScreenAction UpdateShopScreen(ShopScreenState &state, const RunState &run, int &chosenItem, float deltaTime)
{
    state.thanksTime = std::max(0.0f, state.thanksTime - deltaTime);
    if (state.page == ShopPage::Goods)
    {
        return UpdateGoods(state, run, chosenItem);
    }
    return UpdateCare(state, run, chosenItem);
}

static void DrawPrice(const Assets &assets, int price, Vector2 center, float size, Color color)
{
    const char *text = TextFormat("%d", price);
    float width = MeasureTextEx(assets.font, text, size, 0.0f).x;
    float left = center.x - (coinGap + width) / 2.0f;
    DrawIcon(assets.goldIcon, {left + coinGap / 2.0f, center.y}, coinScale, WHITE);
    DrawTextCenter(assets.font, text, {left + coinGap + width / 2.0f, center.y}, size, color);
}

static void DrawSkillItem(const Assets &assets, const RunState &run, const SkillOffer &offer, Rectangle rect, bool open)
{
    DeckCard card = GetOfferCard(run, offer);
    const std::string &owner = GetCharacter(GetRosterHero(run, offer.hero).character).name;
    DrawSkillPicture(assets, card, {rect.x + pictureSpot.x, rect.y + pictureSpot.y}, skillScale, open ? WHITE : unplayableTint);
    DrawTextFit(assets.font, owner.c_str(), {rect.x + sideX, rect.y + ownerDown}, ownerText, ownerRoom, open ? peachColor : unplayableTint);
    DrawTextFit(assets.font, GetCardName(GetCard(card)).c_str(), {rect.x + rect.width / 2.0f, rect.y + itemNameDown}, itemNameText, itemNameRoom, open ? textColor : unplayableTint);
}

static void DrawRelicItem(const Assets &assets, RelicId id, Rectangle rect, bool open)
{
    const Relic &relic = GetRelic(id);
    Color tint = open ? WHITE : unplayableTint;
    DrawIcon(assets.relicArt[static_cast<int>(id)], {rect.x + pictureSpot.x, rect.y + pictureSpot.y}, relicScale, tint);
    if (relic.keyword != Keyword::None)
    {
        DrawIcon(GetKeywordIcon(assets, relic.keyword), {rect.x + sideX, rect.y + ownerDown}, styleScale, tint);
    }
    DrawTextFit(assets.font, relic.name.c_str(), {rect.x + rect.width / 2.0f, rect.y + itemNameDown}, itemNameText, itemNameRoom, open ? textColor : unplayableTint);
}

static void DrawItem(const Assets &assets, const RunState &run, const ShopItem &item, Rectangle rect)
{
    if (IsSold(run.shop, item))
    {
        DrawHallTile(assets, rect, false, unplayableTint);
        DrawTextCenter(assets.font, "Sold", {rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f}, smallText, unplayableTint);
        return;
    }
    bool open = CanBuy(run, item);
    if (open)
    {
        UpdateHover(assets, rect);
    }
    DrawHallTile(assets, rect, open && IsHovered(rect), WHITE);
    if (item.shelf == Shelf::Relics)
    {
        DrawRelicItem(assets, run.shop.relics[item.index], rect, open);
    }
    else
    {
        DrawSkillItem(assets, run, run.shop.skills[item.index], rect, open);
    }
    DrawPrice(assets, GetPrice(run.shop, item), {rect.x + sideX, rect.y + priceDown}, itemNameText, open ? goldColor : unplayableTint);
}

static void DrawShelfTitle(const Assets &assets, const char *title, float top)
{
    float width = MeasureTextEx(assets.font, Tr(title), shelfTitleText, 0.0f).x;
    float lineLeft = hallSide.x + width + shelfLineGap;
    DrawTextLeft(assets.font, title, {hallSide.x, top + shelfTitleDown - shelfTitleText / 2.0f}, shelfTitleText, goldColor);
    DrawRectangleRec({lineLeft, top + shelfLineDown, hallSide.x + hallSide.width - lineLeft, shelfLineHeight}, edgeColor);
}

static void DrawShelf(const Assets &assets, const RunState &run, Shelf shelf)
{
    std::vector<int> items = GetShelfItems(run.shop, shelf);
    DrawShelfTitle(assets, shelfTitles[static_cast<int>(shelf)], hallSide.y + static_cast<int>(shelf) * shelfPitch);
    for (int place = 0; place < shelfRoom; place++)
    {
        Rectangle rect = GetItemRect(shelf, place);
        if (place < static_cast<int>(items.size()))
        {
            DrawItem(assets, run, {shelf, items[place]}, rect);
        }
        else
        {
            DrawHallTile(assets, rect, false, unplayableTint);
        }
    }
}

static void DrawServiceButton(const Assets &assets, Rectangle rect, const char *label, bool open)
{
    if (open)
    {
        DrawButton(assets, rect, label, false);
        return;
    }
    DrawLockedButton(assets, rect, label);
}

static void DrawServices(const Assets &assets, const RunState &run)
{
    DrawServiceButton(assets, GetHealButton(), "Heal", IsAnyoneHurt(run));
    DrawServiceButton(assets, GetReviveButton(), "Revive", IsAnyoneFallen(run));
    DrawServiceButton(assets, GetFuseButton(), TextFormat(Tr("Fuse: %d"), fusePrice), CanFuseNow(run));
    DrawServiceButton(assets, GetRerollButton(), TextFormat(Tr("New skills: %d"), GetRerollPrice(run)), CanRerollShop(run));
}

static const char *GetShopkeeperLine()
{
    const int lineCount = sizeof(shopkeeperLines) / sizeof(shopkeeperLines[0]);
    return shopkeeperLines[static_cast<int>(GetTime() / lineTime) % lineCount];
}

static Talk GetShopTalk(const ShopScreenState &state, const RunState &run)
{
    if (state.page == ShopPage::Heal)
    {
        return {"We are held together with string.", "Soup, or the good soup?", Mood::Happy};
    }
    if (state.page == ShopPage::Revive)
    {
        return {"Can you wake our friend?", "I have a bell for that. A loud one.", Mood::Happy};
    }
    if (state.thanksTime > 0.0f)
    {
        return {"This one! It was calling my name!", "Good eye! No refunds!", Mood::Happy};
    }
    if (IsHovered(hallButton))
    {
        return {"We should go. Before I buy more.", "Stay alive! Dead people never buy anything!", Mood::Happy};
    }
    if (IsHovered(GetRerollButton()))
    {
        return {"What is under the counter?", "Ooh, you know where to look!", Mood::Happy};
    }
    if (IsHovered(GetFuseButton()) && GetFuseChoices(run).empty())
    {
        return {"What if we just... hit them together?", "That IS how it works! Two of the same style!", Mood::Normal};
    }
    return {GetHeroLine(GetSpeaker(run.player), HeroMoment::EnterShop), GetShopkeeperLine(), Mood::Normal};
}

static void DrawShopTalk(const Assets &assets, const RunState &run, const Talk &talk)
{
    float y = DrawHallTalk(assets, GetNpcName(NpcId::Shopkeeper), talk.npcLine.c_str(), hallTitleY, goldColor);
    DrawHallTalk(assets, GetCharacter(GetSpeaker(run.player)).name.c_str(), talk.heroLine.c_str(), y, textColor);
}

static void DrawSummary(const Assets &assets, const std::string &title, const std::string &line)
{
    DrawTextLeftFit(assets.font, title.c_str(), {hallTextLeft, hallTitleY}, summaryText, hallTextWidth, goldColor);
    DrawTextLinesLeft(assets.font, line.c_str(), {hallTextLeft, hallTitleY + hallLine}, hallText, hallTextWidth, hallLine, textColor);
}

static void DrawItemSummary(const Assets &assets, const RunState &run, const ShopItem &item)
{
    if (item.shelf == Shelf::Relics)
    {
        const Relic &relic = GetRelic(run.shop.relics[item.index]);
        DrawSummary(assets, Tr(relic.name.c_str()), DescribeRelic(relic));
        return;
    }
    const SkillOffer &offer = run.shop.skills[item.index];
    if (offer.upgrade)
    {
        DrawHallChange(assets, run, offer, changeY);
        return;
    }
    const Card &card = GetCard(GetOfferCard(run, offer));
    DrawSummary(assets, GetCardTitle(card), DescribeEffects(card));
}

static void DrawFuseSummary(const Assets &assets, const RunState &run)
{
    Keyword keyword = GetFuseChoices(run)[0];
    std::vector<RelicId> parts = GetFuseParts(run, keyword);
    const Relic &made = GetRelic(GetFusedRelic(keyword));
    std::string sum = std::string(Tr(GetRelic(parts[0]).name.c_str())) + " + " + Tr(GetRelic(parts[1]).name.c_str());
    DrawSummary(assets, sum + " = " + Tr(made.name.c_str()), DescribeRelic(made));
}

static void DrawGoods(const Assets &assets, const ShopScreenState &state, const RunState &run)
{
    for (int i = 0; i < shelfCount; i++)
    {
        DrawShelf(assets, run, static_cast<Shelf>(i));
    }
    DrawServices(assets, run);
    ShopItem item = GetHoveredItem(run.shop);
    bool shown = item.index != -1 && !IsSold(run.shop, item);
    if (shown)
    {
        DrawItemSummary(assets, run, item);
    }
    else if (IsHovered(GetFuseButton()) && !GetFuseChoices(run).empty())
    {
        DrawFuseSummary(assets, run);
    }
    else
    {
        DrawShopTalk(assets, run, GetShopTalk(state, run));
    }
    bool skill = shown && item.shelf != Shelf::Relics;
    DrawHallHeroes(assets, run, {}, skill ? run.shop.skills[item.index].hero : -1);
    DrawHallButton(assets, "Leave", true);
}

static void DrawCareTitle(const Assets &assets, const char *title)
{
    DrawTextFit(assets.font, title, {hallSide.x + hallSide.width / 2.0f, hallSide.y + careTitleDown}, careText, hallSide.width, peachColor);
}

static void DrawHeal(const Assets &assets, const RunState &run)
{
    DrawCareTitle(assets, "Heals everyone still standing");
    for (int i = 0; i < healTierCount; i++)
    {
        Rectangle tile = GetHealTile(i);
        bool open = CanBuyHeal(run, i);
        float middle = tile.y + tile.height / 2.0f;
        if (open)
        {
            UpdateHover(assets, tile);
        }
        DrawHallTile(assets, tile, open && IsHovered(tile), WHITE);
        DrawTextCenter(assets.font, TextFormat("+%d%% HP", healTiers[i].percent), {tile.x + healTextX, middle}, healText, open ? textColor : unplayableTint);
        DrawPrice(assets, healTiers[i].price, {tile.x + healPriceX, middle}, healText, open ? goldColor : unplayableTint);
    }
}

static void DrawRevive(const Assets &assets, const RunState &run)
{
    std::vector<int> fallen = GetFallenHeroes(run);
    DrawCareTitle(assets, TextFormat(Tr("Choose who comes back with %d%% HP"), reviveHpPercent));
    for (int i = 0; i < static_cast<int>(fallen.size()); i++)
    {
        Rectangle tile = GetReviveTile(i);
        CharacterId id = GetRosterHero(run, fallen[i]).character;
        bool open = CanReviveHero(run, fallen[i]);
        if (open)
        {
            UpdateHover(assets, tile);
        }
        DrawHallTile(assets, tile, open && IsHovered(tile), WHITE);
        DrawFramedEmblem(assets, id, {tile.x + reviveFaceIn, tile.y + reviveFaceIn, reviveFace, reviveFace}, open ? WHITE : unplayableTint, edgeColor);
        DrawTextFit(assets.font, GetCharacter(id).name.c_str(), {tile.x + reviveTextX, tile.y + reviveNameDown}, careText, reviveNameRoom, open ? textColor : unplayableTint);
        DrawPrice(assets, revivePrice, {tile.x + reviveTextX, tile.y + revivePriceDown}, careText, open ? goldColor : unplayableTint);
    }
}

static void DrawCare(const Assets &assets, const ShopScreenState &state, const RunState &run)
{
    bool healing = state.page == ShopPage::Heal;
    std::vector<HeroNote> notes;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        HeroNote note;
        note.open = healing ? hero.hp > 0 && hero.hp < hero.maxHp : hero.hp <= 0;
        note.color = note.open ? goldColor : unplayableTint;
        note.text = TextFormat("%d/%d", hero.hp, hero.maxHp);
        notes.push_back(note);
    }
    if (healing)
    {
        DrawHeal(assets, run);
    }
    else
    {
        DrawRevive(assets, run);
    }
    DrawShopTalk(assets, run, GetShopTalk(state, run));
    DrawHallHeroes(assets, run, notes, -1);
    DrawHallButton(assets, "Back", true);
}

static const char *GetPageTitle(ShopPage page)
{
    switch (page)
    {
    case ShopPage::Heal:
        return "Heal";
    case ShopPage::Revive:
        return "Revive";
    case ShopPage::Goods:
        break;
    }
    return "Goods";
}

void DrawShopScreen(const ShopScreenState &state, const RunState &run, const Assets &assets)
{
    DrawHall(assets, GetPageTitle(state.page));
    DrawHallScene(assets, assets.desert, assets.stallProp, "Shop");
    DrawGoldAmount(assets, TextFormat("%d", run.gold), goldSpot);
    if (state.page == ShopPage::Goods)
    {
        DrawGoods(assets, state, run);
        return;
    }
    DrawCare(assets, state, run);
}
