#include <raylib.h>
#include "treasureScreen.h"
#include "gameConfig.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const float rowWidth = 860.0f;
const float rowY = 200.0f;
const float rowHeight = 150.0f;

ScreenAction UpdateTreasureScreen()
{
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetAnswerButton(0, 1)))
    {
        return ScreenAction::TreasureTaken;
    }
    return ScreenAction::None;
}

static Talk GetTreasureTalk(bool reacting)
{
    if (reacting)
    {
        return {"This is mine now!", Mood::Happy, "Use it well!", Mood::Happy};
    }
    return {"Wow, a treasure!", Mood::Normal, "Take it, it is yours!", Mood::Normal};
}

void DrawTreasureScreen(const RunState &run, bool reacting, const Assets &assets)
{
    DrawStageScene(assets.cave);
    DrawProp(assets.chestProp);
    DrawStageBar(assets);
    DrawRibbon(assets, "Treasure", {screenWidth / 2.0f, headerY});
    DrawTalk(assets, run.player, NpcId::Chest, GetTreasureTalk(reacting));

    if (run.hasRewardRelic)
    {
        DrawRelicRow(assets, run.rewardRelic, CenteredRect(rowY, rowWidth, rowHeight));
    }
    else
    {
        DrawGoldAmount(assets, TextFormat("+%d", noRelicGold), {screenWidth / 2.0f, rowY + rowHeight / 2.0f});
    }
    if (!reacting)
    {
        DrawButton(assets, GetAnswerButton(0, 1), run.hasRewardRelic ? "Take relic" : "Take gold", true);
    }
}
