#include <raylib.h>
#include "language/language.h"
#include "restScreen.h"
#include "gameConfig.h"
#include "characters/heroLines.h"
#include "run/runRules.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 healthCenter{960.0f, 220.0f};
const float healthWidth = 480.0f;
const float healthHeight = 48.0f;
const int choiceCount = 2;

ScreenAction UpdateRestScreen()
{
    if (IsKeyPressed(KEY_ONE) || IsClicked(GetShortAnswerButton(0, choiceCount)))
    {
        return ScreenAction::RestTaken;
    }
    if (IsKeyPressed(KEY_TWO) || IsClicked(GetShortAnswerButton(1, choiceCount)))
    {
        return ScreenAction::UpgradeChosen;
    }
    return ScreenAction::None;
}

static Talk GetRestTalk(CharacterId hero, bool reacting)
{
    if (reacting)
    {
        return {GetHeroLine(hero, HeroMoment::Healed), Mood::Happy, "Sleep well!", Mood::Happy};
    }
    if (IsHovered(GetShortAnswerButton(0, choiceCount)))
    {
        return {"I could sleep for days...", Mood::Tired, "I will keep watch.", Mood::Happy};
    }
    if (IsHovered(GetShortAnswerButton(1, choiceCount)))
    {
        return {"Time to train!", Mood::Happy, "Good luck!", Mood::Happy};
    }
    return {GetHeroLine(hero, HeroMoment::SitByFire), Mood::Normal, "Come, sit by the fire!", Mood::Normal};
}

void DrawRestScreen(const RunState &run, const HealthBar &bar, bool reacting, const Assets &assets)
{
    const PlayerState &player = run.player;
    DrawStageScene(assets.lagoon);
    DrawProp(assets.campfireProp, assets.lagoon.propDrop);
    DrawStageBar(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, "Rest", {screenWidth / 2.0f, headerY});
    DrawHealthBar(assets, bar, healthCenter, healthWidth, healthHeight, GetTeamMaxHp(player));
    DrawTalk(assets, player, NpcId::Traveler, GetRestTalk(GetSpeaker(player), reacting));

    if (reacting)
    {
        return;
    }
    DrawButton(assets, GetShortAnswerButton(0, choiceCount), TextFormat(Tr("Each hero heals %d%% HP"), GetRestHeal(run)), true);
    DrawButton(assets, GetShortAnswerButton(1, choiceCount), "Upgrade a skill", false);
}
