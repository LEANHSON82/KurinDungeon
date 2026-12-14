#include <raylib.h>
#include "language/language.h"
#include "restScreen.h"
#include "gameConfig.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/widget.h"

const Vector2 healthCenter{960.0f, 220.0f};
const float healthWidth = 480.0f;
const int choiceCount = 2;

ScreenAction UpdateRestScreen()
{
    if (IsKeyPressed(KEY_ONE) || IsClicked(GetAnswerButton(0, choiceCount)))
    {
        return ScreenAction::RestTaken;
    }
    if (IsKeyPressed(KEY_TWO) || IsClicked(GetAnswerButton(1, choiceCount)))
    {
        return ScreenAction::UpgradeChosen;
    }
    return ScreenAction::None;
}

static Talk GetRestTalk(bool reacting)
{
    if (reacting)
    {
        return {"Ahh... so warm!", Mood::Happy, "Sleep well!", Mood::Happy};
    }
    if (IsHovered(GetAnswerButton(0, choiceCount)))
    {
        return {"I could sleep for days...", Mood::Tired, "I will keep watch.", Mood::Happy};
    }
    if (IsHovered(GetAnswerButton(1, choiceCount)))
    {
        return {"Time to train!", Mood::Happy, "Good luck!", Mood::Happy};
    }
    return {"Phew... finally a break.", Mood::Normal, "Come, sit by the fire!", Mood::Normal};
}

void DrawRestScreen(const PlayerState &player, bool reacting, const Assets &assets)
{
    DrawStageScene(assets.lagoon);
    DrawProp(assets.campfireProp);
    DrawStageBar(assets);
    DrawRibbon(assets, "Rest", {screenWidth / 2.0f, headerY});
    DrawHealthBar(assets, healthCenter, healthWidth, player.hp, player.maxHp);
    DrawTalk(assets, player, NpcId::Traveler, GetRestTalk(reacting));

    if (reacting)
    {
        return;
    }
    DrawButton(assets, GetAnswerButton(0, choiceCount), TextFormat(Tr("Heal %d HP"), restHeal), true);
    DrawButton(assets, GetAnswerButton(1, choiceCount), "Upgrade a card", false);
}
