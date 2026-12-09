#include <raylib.h>
#include "shrineScreen.h"
#include "gameConfig.h"
#include "language/language.h"
#include "run/runRules.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 1300.0f;
const float boardHeight = 820.0f;
const float boardY = 130.0f;
const float textY = 220.0f;
const float giftY = 270.0f;
const float giftWidth = 860.0f;
const float giftHeight = 150.0f;
const float firstChoiceY = 480.0f;
const float choiceWidth = 1000.0f;
const float choiceGap = 100.0f;
const float lockedShade = 0.55f;

static Rectangle GetBoard()
{
    return CenteredRect(boardY, boardWidth, boardHeight);
}

static Rectangle GetChoiceButton(int index)
{
    return CenteredRect(boardY + firstChoiceY + index * choiceGap, choiceWidth, buttonHeight);
}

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
    for (int i = 0; i < 3; i++)
    {
        if (IsChoiceOpen(run, i) && (IsKeyPressed(KEY_ONE + i) || IsClicked(GetChoiceButton(i))))
        {
            return actions[i];
        }
    }
    return ScreenAction::None;
}

void DrawShrineScreen(const RunState &run, const Assets &assets)
{
    Rectangle board = GetBoard();
    float centerX = screenWidth / 2.0f;

    DrawSceneBackdrop(assets, assets.duskField, 130);
    DrawBoard(assets, board, "Shrine");
    DrawTextCenter(assets.font, "The old gods take an offering and give a gift.", {centerX, board.y + textY}, smallText, textColor);

    Rectangle gift = CenteredRect(board.y + giftY, giftWidth, giftHeight);
    if (run.hasRewardRelic)
    {
        DrawRelicRow(assets, run.rewardRelic, gift);
    }
    else
    {
        DrawGoldAmount(assets, TextFormat("+%d", noRelicGold), {centerX, gift.y + gift.height / 2.0f});
    }

    const char *labels[] = {
        TextFormat(Tr("1. Offer blood: lose %d HP"), shrineHpCost),
        Tr("2. Offer a card: remove it from your deck"),
        Tr("3. Walk away"),
    };
    for (int i = 0; i < 3; i++)
    {
        Rectangle button = GetChoiceButton(i);
        DrawButton(assets, button, labels[i], i == 0);
        if (!IsChoiceOpen(run, i))
        {
            DrawRectangleRec(button, Fade(shadeColor, lockedShade));
        }
    }
}
