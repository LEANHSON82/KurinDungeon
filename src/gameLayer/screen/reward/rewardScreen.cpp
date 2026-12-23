#include <raylib.h>
#include "rewardScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "relics/relicDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float titleY = 110.0f;
const float ownerY = 206.0f;
const float kindY = 256.0f;
const float moonY = 330.0f;
const float choicePitch = 440.0f;
const float choiceY = 306.0f;
const float choiceLift = 30.0f;
const float effectsY = 762.0f;
const float effectsWidth = 420.0f;
const float effectsLineHeight = 34.0f;
const float lootY = 956.0f;
const float goldX = 500.0f;
const float relicX = 700.0f;
const float relicIconScale = 4.0f;
const float relicGap = 24.0f;

static Rectangle GetChoiceRect(int index, int count)
{
    float left = (screenWidth - (count - 1) * choicePitch - bigCardWidth) / 2.0f;
    return {left + index * choicePitch, choiceY, bigCardWidth, bigCardHeight};
}

static Rectangle GetSkipButton()
{
    return {1380.0f, lootY - buttonHeight / 2.0f, 360.0f, buttonHeight};
}

ScreenAction UpdateRewardScreen(const std::vector<SkillOffer> &choices, int &chosenIndex)
{
    int count = static_cast<int>(choices.size());
    for (int i = 0; i < count; i++)
    {
        if (IsKeyPressed(KEY_ONE + i) || IsClicked(GetChoiceRect(i, count)))
        {
            chosenIndex = i;
            return ScreenAction::OfferChosen;
        }
    }
    if (IsClicked(GetSkipButton()))
    {
        return ScreenAction::RewardSkipped;
    }

    return ScreenAction::None;
}

static void DrawLoot(int gold, bool hasRelic, RelicId id, const Assets &assets)
{
    if (gold == 0)
    {
        return;
    }
    DrawGoldAmount(assets, TextFormat("+%d", gold), {hasRelic ? goldX : screenWidth / 2.0f, lootY});
    if (!hasRelic)
    {
        return;
    }
    const Relic &relic = GetRelic(id);
    Texture2D art = assets.relicArt[static_cast<int>(id)];
    float textX = relicX + art.width * relicIconScale / 2.0f + relicGap;
    DrawIcon(art, {relicX, lootY}, relicIconScale, WHITE);
    DrawTextLeft(assets.font, GetRelicTitle(relic).c_str(), {textX, lootY - bigText}, bigText, goldColor);
    DrawTextLeftFit(assets.font, DescribeRelic(relic).c_str(), {textX, lootY + 6.0f}, smallText, GetSkipButton().x - relicGap - textX, peachColor);
}

static void DrawOffer(const RunState &run, const SkillOffer &offer, Rectangle rect, const Assets &assets)
{
    DeckCard old = GetReplacedSkill(run, offer);
    DeckCard card{offer.card, offer.upgrade || old.upgraded};
    std::string label = offer.upgrade ? Tr("Upgrade") : TextFormat(Tr("Replaces %s"), Tr(GetCard(old).name.c_str()));
    bool hovered = IsHovered(rect);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    const char *hero = Tr(GetCharacter(GetRosterHero(run, offer.hero).character).name.c_str());
    DrawTextOutlined(assets.font, hero, {center.x, ownerY}, bigText, goldColor);
    DrawTextOutlined(assets.font, label.c_str(), {center.x, kindY}, smallText, offer.upgrade ? tealColor : peachColor);
    DrawEffectLines(assets.font, DescribeEffects(GetCard(card)), {center.x, effectsY}, smallText, effectsWidth, effectsLineHeight, hovered ? goldColor : textColor);
    rect.y -= UpdateHover(assets, rect) * choiceLift;
    center.y = rect.y + rect.height / 2.0f;
    if (hovered)
    {
        DrawSelection(assets, rect);
    }
    DrawBigCard(assets, card, center);
}

void DrawRewardScreen(const RunState &run, const Scene &scene, const Assets &assets)
{
    DrawSceneBackdrop(assets, scene, 150);
    DrawIcon(assets.bigMoon, {screenWidth / 2.0f, moonY}, uiScale, WHITE);
    DrawScreenShade(120);
    DrawPlants(assets.screenPlants);
    DrawFireflies(assets);
    DrawHeading(assets.titleFont, "Choose a skill", {screenWidth / 2.0f, titleY}, titleText, goldColor);
    DrawLoot(run.rewardGold, run.hasRewardRelic, run.rewardRelic, assets);

    int count = static_cast<int>(run.rewardChoices.size());
    for (int i = 0; i < count; i++)
    {
        DrawOffer(run, run.rewardChoices[i], GetChoiceRect(i, count), assets);
    }
    if (count == 0)
    {
        DrawTextOutlined(assets.font, "Your heroes have nothing left to learn", {screenWidth / 2.0f, choiceY + bigCardHeight / 2.0f}, bigText, textColor);
    }
    DrawButton(assets, GetSkipButton(), count == 0 ? "Continue" : "Skip", false);
}
