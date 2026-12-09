#include <raylib.h>
#include "language/language.h"
#include "restScreen.h"
#include "gameConfig.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Vector2 heroFeet{780.0f, 620.0f};
const Vector2 fireCenter{1180.0f, 540.0f};
const float fireScale = 12.0f;
const float healthY = 740.0f;
const float heartScale = 5.0f;

const float choiceY = 840.0f;
const float choiceWidth = 400.0f;
const float choiceGap = 440.0f;

static Rectangle GetChoiceButton(int index)
{
    float center = screenWidth / 2.0f + (index - 0.5f) * choiceGap;
    return {center - choiceWidth / 2.0f, choiceY, choiceWidth, buttonHeight};
}

ScreenAction UpdateRestScreen()
{
    if (IsKeyPressed(KEY_ONE) || IsClicked(GetChoiceButton(0)))
    {
        return ScreenAction::RestTaken;
    }
    if (IsKeyPressed(KEY_TWO) || IsClicked(GetChoiceButton(1)))
    {
        return ScreenAction::UpgradeChosen;
    }
    return ScreenAction::None;
}

void DrawRestScreen(const PlayerState &player, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.lagoon, 90, "Rest");

    const SpriteSheet &idle = GetHeroSprites(assets, player.character).idle;
    DrawPortrait(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), heroFeet, false);
    DrawIcon(assets.restRoom, fireCenter, fireScale, WHITE);

    DrawIcon(assets.heartIcon, {screenWidth / 2.0f - 110.0f, healthY}, heartScale, WHITE);
    DrawTextOutlined(assets.font, TextFormat("%d / %d", player.hp, player.maxHp), {screenWidth / 2.0f + 40.0f, healthY}, bigText, textColor);

    DrawButton(assets, GetChoiceButton(0), TextFormat(Tr("Heal %d HP"), restHeal), true);
    DrawButton(assets, GetChoiceButton(1), "Upgrade a card", false);
}
