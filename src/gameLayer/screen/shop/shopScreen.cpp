#include <algorithm>
#include <raylib.h>
#include "shopScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "relics/relicDatabase.h"
#include "language/language.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/rosterView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float itemPitch = 204.0f;
const int itemCount = shopSkillCount + shopRelicCount;
const float itemY = 338.0f;
const float ownerRise = 18.0f;
const float ownerText = 34.0f;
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
const float fuseTipLeft = 600.0f;
const float thanksLength = 2.5f;
const double lineTime = 4.0;
const int careButton = 0;
const int rerollButton = 1;
const int fuseButton = 2;
const int leaveButton = 3;
const float shopButtonWidth = 560.0f;
const float shopButtonLeft = 388.0f;
const float shopButtonTop = 838.0f;
const float shopButtonGapX = 24.0f;
const float shopButtonGapY = 20.0f;
const float careTitleY = 74.0f;
const float careTop = 938.0f;
const float careWidth = 660.0f;
const float careBackWidth = 360.0f;
const float careGap = 40.0f;
const float careHintY = 872.0f;
const float careSide = 28.0f;
const float careLine = 44.0f;
const float carePriceY = 80.0f;
const float careGoldY = 560.0f;
const char *const shopkeeperLines[]{
    "Welcome, traveler!",
    "Take your time!",
    "Touch it, buy it. House rule!",
    "No refunds, sorry!",
};

static Rectangle GetShopButton(int index)
{
    return {shopButtonLeft + (index % 2) * (shopButtonWidth + shopButtonGapX), shopButtonTop + (index / 2) * (buttonHeight + shopButtonGapY), shopButtonWidth, buttonHeight};
}

static Rectangle GetHealAllButton()
{
    return {(screenWidth - careWidth - careGap - careBackWidth) / 2.0f, careTop, careWidth, buttonHeight};
}

static Rectangle GetCareBackButton()
{
    Rectangle healAll = GetHealAllButton();
    return {healAll.x + careWidth + careGap, careTop, careBackWidth, buttonHeight};
}

static Rectangle GetItemRect(int index)
{
    float left = (screenWidth - (itemCount - 1) * itemPitch - cardWidth) / 2.0f;
    return {left + index * itemPitch, itemY, cardWidth, cardHeight};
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
    if (IsKeyPressed(KEY_BACKSPACE) || IsClicked(GetCareBackButton()))
    {
        state.healing = false;
        return ScreenAction::None;
    }
    if (CanHealAll(run) && IsClicked(GetHealAllButton()))
    {
        return ScreenAction::EveryoneHealed;
    }
    CharacterId id = CharacterId::Knight;
    if (!GetClickedHero(id))
    {
        return ScreenAction::None;
    }
    chosenItem = FindRosterHero(run, id);
    if (CanReviveHero(run, chosenItem))
    {
        return ScreenAction::HeroRevived;
    }
    return CanHealHero(run, chosenItem) ? ScreenAction::HeroHealed : ScreenAction::None;
}

ScreenAction UpdateShopScreen(ShopScreenState &state, const RunState &run, int &chosenItem, float deltaTime)
{
    state.thanksTime = std::max(0.0f, state.thanksTime - deltaTime);
    if (state.healing)
    {
        return UpdateCare(state, run, chosenItem);
    }
    if (IsClicked(GetShopButton(careButton)))
    {
        state.healing = true;
        return ScreenAction::None;
    }
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetShopButton(leaveButton)))
    {
        return ScreenAction::ShopLeft;
    }
    if (CanFuseNow(run) && (IsKeyPressed(KEY_F) || IsClicked(GetShopButton(fuseButton))))
    {
        state.thanksTime = 0.0f;
        return ScreenAction::RelicsFused;
    }
    if (CanRerollShop(run) && (IsKeyPressed(KEY_N) || IsClicked(GetShopButton(rerollButton))))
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

static void DrawItem(const RunState &run, int index, const Assets &assets)
{
    const ShopStock &shop = run.shop;
    if (!IsStocked(shop, index))
    {
        return;
    }
    Rectangle rect = GetItemRect(index);
    float centerX = rect.x + rect.width / 2.0f;
    if (IsSold(shop, index))
    {
        DrawTextOutlined(assets.font, "Sold", {centerX, priceY}, smallText, peachColor);
        return;
    }

    bool canBuy = CanBuy(run, index);
    Color tint = canBuy ? WHITE : unplayableTint;
    rect.y -= UpdateHover(assets, rect) * itemLift;
    if (IsRelicItem(index))
    {
        Vector2 center{centerX, rect.y + rect.height - relicRise};
        DrawIcon(assets.giftGlow, center, uiScale, tint);
        DrawIcon(assets.relicArt[static_cast<int>(shop.relics[index - shopSkillCount])], center, relicScale, tint);
    }
    else
    {
        const SkillOffer &offer = shop.skills[index];
        DeckCard card{offer.card, offer.upgrade || GetReplacedSkill(run, offer).upgraded};
        if (canBuy && IsHovered(GetItemRect(index)))
        {
            DrawSelection(assets, rect);
        }
        DrawCardFace(assets, card, rect, tint, canBuy ? textColor : peachColor);
        DrawCardInfo(assets, card, rect, tint);
        const char *owner = GetCharacter(GetRosterHero(run, offer.hero).character).name.c_str();
        DrawTextOutlined(assets.font, owner, {centerX, rect.y - ownerRise}, ownerText, canBuy ? goldColor : peachColor);
    }
    DrawGoldAmount(assets, TextFormat("%d", GetPrice(shop, index)), {centerX, priceY});
}

static void DrawItemInfo(const RunState &run, int index, const Assets &assets)
{
    if (index == -1 || IsSold(run.shop, index))
    {
        return;
    }
    Rectangle rect = GetItemRect(index);
    if (IsRelicItem(index))
    {
        DrawRelicTooltip(assets, run.shop.relics[index - shopSkillCount], run.relics, {rect.x - relicTipLeft, relicTipTop});
        return;
    }
    const SkillOffer &offer = run.shop.skills[index];
    DeckCard old = GetReplacedSkill(run, offer);
    DeckCard card{offer.card, offer.upgrade || old.upgraded};
    std::string effects = DescribeEffects(GetCard(card));
    if (!offer.upgrade)
    {
        effects += TextFormat(Tr(", Replaces %s"), Tr(GetCard(old).name.c_str()));
    }
    DrawCardTooltip(assets, card, {rect.x + rect.width / 2.0f, tipBottom}, effects);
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
        return {"I will take it!", Mood::Happy, "Thank you so much!", Mood::Happy};
    }
    if (IsHovered(GetShopButton(careButton)))
    {
        return {"My friends are hurt.", Mood::Sad, "I can even wake the fallen!", Mood::Happy};
    }
    if (IsHovered(GetShopButton(leaveButton)))
    {
        return {"Goodbye!", Mood::Happy, "Come back soon!", Mood::Happy};
    }
    if (IsHovered(GetShopButton(rerollButton)))
    {
        if (!CanRerollShop(run))
        {
            return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
        }
        return {"Show me something else.", Mood::Normal, "Fresh stock, coming up!", Mood::Happy};
    }
    if (IsHovered(GetShopButton(fuseButton)))
    {
        if (GetFuseChoices(run).empty())
        {
            return {"Can you mix my relics?", Mood::Normal, "Bring me two with the same keyword!", Mood::Normal};
        }
        if (gold < fusePrice)
        {
            return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
        }
        return {"Two into one? Do it!", Mood::Happy, "It counts as two in a set!", Mood::Happy};
    }
    if (item == -1)
    {
        return {GetHeroLine(GetSpeaker(run.player), HeroMoment::EnterShop), Mood::Normal, GetShopkeeperLine(), Mood::Normal};
    }
    if (IsSold(shop, item))
    {
        return {"I already bought that one.", Mood::Normal, "It suits you!", Mood::Happy};
    }
    if (gold < GetPrice(shop, item))
    {
        return {"I cannot afford it...", Mood::Sad, "No discounts, sorry!", Mood::Sad};
    }
    if (IsRelicItem(item))
    {
        return {"That looks powerful...", Mood::Normal, "A very rare find!", Mood::Happy};
    }
    return {"This one looks useful.", Mood::Normal, "You have a good eye!", Mood::Happy};
}

static void DrawCarePanel(const RunState &run, const Assets &assets)
{
    float middle = rosterPanel.x + rosterPanel.width / 2.0f;
    float width = rosterPanel.width - careSide * 2.0f;
    DrawTooltipPanel(assets, rosterPanel);
    DrawTextLines(assets.font, TextFormat(Tr("Click a hurt hero: heal %d%% HP for %d gold."), healHeroPercent, healHeroPrice), {middle, rosterPanel.y + carePriceY}, smallText, width, careLine, textColor);
    DrawTextLines(assets.font, TextFormat(Tr("Click a fallen hero: wake them with %d%% HP for %d gold."), reviveHpPercent, revivePrice), {middle, rosterPanel.y + carePriceY + careLine * 5.0f}, smallText, width, careLine, textColor);
    DrawGoldAmount(assets, TextFormat("%d", run.gold), {middle, rosterPanel.y + careGoldY});
}

static void DrawCare(const RunState &run, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.desert, 140, "Heal and revive", careTitleY);
    DrawPlants(assets.screenPlants);
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        RosterCell cell;
        cell.open = CanHealHero(run, i) || CanReviveHero(run, i);
        cell.noteColor = cell.open ? goldColor : unplayableTint;
        cell.note = TextFormat(Tr("Heal: %d gold"), healHeroPrice);
        if (hero.hp <= 0)
        {
            cell.note = TextFormat(Tr("Revive: %d gold"), revivePrice);
        }
        else if (hero.hp == hero.maxHp)
        {
            cell.note = Tr("Healthy");
        }
        DrawRosterHero(assets, hero, cell);
    }
    DrawCarePanel(run, assets);
    DrawTextFit(assets.font, "Heroes who fall stay down until the next tower.", {screenWidth / 2.0f, careHintY}, smallText, screenWidth - careSide * 4.0f, peachColor);
    const char *label = TextFormat(Tr("Heal everyone %d%%: %d gold"), healAllPercent, healAllPrice);
    if (CanHealAll(run))
    {
        DrawButton(assets, GetHealAllButton(), label, true);
    }
    else
    {
        DrawLockedButton(assets, GetHealAllButton(), label);
    }
    DrawButton(assets, GetCareBackButton(), "Back", false);
}

void DrawShopScreen(const ShopScreenState &state, const RunState &run, const Assets &assets)
{
    if (state.healing)
    {
        DrawCare(run, assets);
        return;
    }
    const ShopStock &shop = run.shop;
    DrawStageScene(assets.desert);
    DrawStall(assets);
    DrawStageBar(assets.screenPlants);
    DrawBox(assets.shopShelf, shelfRect, WHITE);
    DrawRibbon(assets, "Shop", {screenWidth / 2.0f, shopTitleY});
    DrawGoldAmount(assets, TextFormat("%d", run.gold), goldCenter);
    for (int i = 0; i < itemCount; i++)
    {
        DrawItem(run, i, assets);
    }
    DrawItemInfo(run, GetHoveredItem(shop), assets);
    DrawTalk(assets, run.player, NpcId::Shopkeeper, GetShopTalk(state, run));
    DrawButton(assets, GetShopButton(careButton), "Heal and revive", false);
    const char *rerollLabel = TextFormat(Tr("New skills: %d gold"), GetRerollPrice(run));
    if (CanRerollShop(run))
    {
        DrawButton(assets, GetShopButton(rerollButton), rerollLabel, false);
    }
    else
    {
        DrawLockedButton(assets, GetShopButton(rerollButton), rerollLabel);
    }
    std::vector<Keyword> choices = GetFuseChoices(run);
    const char *keyword = Tr(choices.empty() ? "relics" : GetKeywordName(choices[0]));
    const char *fuseLabel = TextFormat(Tr("Fuse 2 %s: %d gold"), keyword, fusePrice);
    if (CanFuseNow(run))
    {
        DrawButton(assets, GetShopButton(fuseButton), fuseLabel, false);
    }
    else
    {
        DrawLockedButton(assets, GetShopButton(fuseButton), fuseLabel);
    }
    if (!choices.empty() && IsHovered(GetShopButton(fuseButton)))
    {
        DrawRelicTooltip(assets, GetFusedRelic(choices[0]), run.relics, {fuseTipLeft, relicTipTop});
    }
    DrawButton(assets, GetShopButton(leaveButton), "Leave", true);
}
