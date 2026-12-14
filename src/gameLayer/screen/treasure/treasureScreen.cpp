#include <raylib.h>
#include "treasureScreen.h"
#include "gameConfig.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 chestCenter{960.0f, 510.0f};
const float chestScale = 12.0f;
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

void DrawTreasureScreen(const RunState &run, const Assets &assets)
{
    const Talk talk{"Wow, a treasure!", Mood::Happy, "Take it, it is yours!", Mood::Normal};
    DrawStageScene(assets.cave);
    DrawIcon(assets.treasureRoom, chestCenter, chestScale, WHITE);
    DrawStageBar(assets);
    DrawRibbon(assets, "Treasure", {screenWidth / 2.0f, headerY});
    DrawTalk(assets, run.player, NpcId::Chest, talk);

    if (run.hasRewardRelic)
    {
        DrawRelicRow(assets, run.rewardRelic, CenteredRect(rowY, rowWidth, rowHeight));
        DrawButton(assets, GetAnswerButton(0, 1), "Take relic", true);
        return;
    }
    DrawGoldAmount(assets, TextFormat("+%d", noRelicGold), {screenWidth / 2.0f, rowY + rowHeight / 2.0f});
    DrawButton(assets, GetAnswerButton(0, 1), "Take gold", true);
}
