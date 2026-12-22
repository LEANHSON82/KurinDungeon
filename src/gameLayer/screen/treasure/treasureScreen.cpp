#include <raylib.h>
#include "treasureScreen.h"
#include "gameConfig.h"
#include "characters/heroLines.h"
#include "screen/relicView.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 giftCenter{960.0f, 360.0f};

ScreenAction UpdateTreasureScreen()
{
    if (IsKeyPressed(KEY_ENTER) || IsClicked(GetShortAnswerButton(0, 1)))
    {
        return ScreenAction::TreasureTaken;
    }
    return ScreenAction::None;
}

static Talk GetTreasureTalk(CharacterId hero, bool reacting)
{
    if (reacting)
    {
        return {GetHeroLine(hero, HeroMoment::TakeTreasure), Mood::Happy, "Bring it back some day!", Mood::Happy};
    }
    return {GetHeroLine(hero, HeroMoment::FindTreasure), Mood::Normal, "Fine, take it... I only guarded it 300 years.", Mood::Sad};
}

void DrawTreasureScreen(const RunState &run, bool reacting, const Assets &assets)
{
    DrawStageScene(assets.cave);
    DrawProp(assets.chestProp);
    DrawStageBar(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, "Treasure", {screenWidth / 2.0f, headerY});
    DrawTalk(assets, run.player, NpcId::Chest, GetTreasureTalk(GetSpeaker(run.player), reacting));

    if (run.hasRewardRelic)
    {
        DrawRelicGift(assets, run.rewardRelic, giftCenter);
    }
    else
    {
        DrawGoldAmount(assets, TextFormat("+%d", noRelicGold), giftCenter);
    }
    if (!reacting)
    {
        DrawButton(assets, GetShortAnswerButton(0, 1), run.hasRewardRelic ? "Take relic" : "Take gold", true);
    }
}
