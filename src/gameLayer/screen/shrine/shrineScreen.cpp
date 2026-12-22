#include <raylib.h>
#include "shrineScreen.h"
#include "gameConfig.h"
#include "characters/heroLines.h"
#include "language/language.h"
#include "run/runRules.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 giftCenter{960.0f, 490.0f};
const int choiceCount = 3;

static bool IsChoiceOpen(const RunState &run, int index)
{
    if (index == 0)
    {
        return CanOfferBlood(run);
    }
    if (index == 1)
    {
        return CanRemoveDeckCard(run);
    }
    return true;
}

ScreenAction UpdateShrineScreen(const RunState &run)
{
    const ScreenAction actions[] = {ScreenAction::BloodOffered, ScreenAction::CardOfferChosen, ScreenAction::ShrineLeft};
    for (int i = 0; i < choiceCount; i++)
    {
        if (IsChoiceOpen(run, i) && (IsKeyPressed(KEY_ONE + i) || IsClicked(GetAnswerButton(i, choiceCount))))
        {
            return actions[i];
        }
    }
    return ScreenAction::None;
}

static Talk GetShrineTalk(const RunState &run, bool reacting)
{
    if (reacting)
    {
        return {"Ouch! There, take it!", Mood::Hit, "The gods are pleased!", Mood::Happy};
    }
    if (IsChoiceOpen(run, 0) && IsHovered(GetAnswerButton(0, choiceCount)))
    {
        return {"This is going to hurt...", Mood::Panic, "Be brave!", Mood::Happy};
    }
    if (IsChoiceOpen(run, 1) && IsHovered(GetAnswerButton(1, choiceCount)))
    {
        return {"I can let one go.", Mood::Normal, "They like cards too.", Mood::Happy};
    }
    if (IsHovered(GetAnswerButton(2, choiceCount)))
    {
        return {"Maybe not today.", Mood::Normal, "They will be sad...", Mood::Sad};
    }
    return {GetHeroLine(GetSpeaker(run.player), HeroMoment::EnterShrine), Mood::Normal, "What will you offer?", Mood::Normal};
}

void DrawShrineScreen(const RunState &run, bool reacting, const Assets &assets)
{
    DrawStageScene(assets.duskField);
    DrawGiftStone(assets);
    DrawStageBar(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, "Shrine", {screenWidth / 2.0f, headerY});
    DrawRunStatus(assets, run);
    DrawStageText(assets, "The old gods take an offering and give a gift.");
    DrawTalk(assets, run.player, NpcId::Maiden, GetShrineTalk(run, reacting));

    if (run.hasRewardRelic)
    {
        DrawRelicGift(assets, run.rewardRelic, giftCenter);
    }
    else
    {
        DrawGoldAmount(assets, TextFormat("+%d", noRelicGold), giftCenter);
    }

    if (reacting)
    {
        return;
    }

    const char *labels[] = {
        TextFormat(Tr("1. Offer blood: lose %d HP, get the gift"), shrineHpCost),
        Tr("2. Offer a card: lose it, get the gift"),
        Tr("3. Walk away"),
    };
    for (int i = 0; i < choiceCount; i++)
    {
        Rectangle button = GetAnswerButton(i, choiceCount);
        if (IsChoiceOpen(run, i))
        {
            DrawButton(assets, button, labels[i], i == 0);
        }
        else
        {
            DrawLockedButton(assets, button, TextFormat("%s (%s)", labels[i], Tr(i == 0 ? "not enough HP" : "no card to give")));
        }
    }
}
