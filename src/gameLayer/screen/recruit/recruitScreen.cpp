#include <string>
#include <raylib.h>
#include "recruitScreen.h"
#include "gameConfig.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float recruitWidth = 590.0f;
const float recruitHeight = 520.0f;
const float recruitGap = 60.0f;
const float recruitTop = 260.0f;
const float recruitStoneY = 560.0f;
const float recruitNameY = 640.0f;
const float recruitHpY = 690.0f;
const float recruitRelicY = 735.0f;
const float recruitRelicTextY = 775.0f;
const float recruitHintY = 860.0f;
const float recruitTextSide = 40.0f;

static Rectangle GetRecruitPanel(int index, int count)
{
    float total = count * recruitWidth + (count - 1) * recruitGap;
    float left = (screenWidth - total) / 2.0f;
    return {left + index * (recruitWidth + recruitGap), recruitTop, recruitWidth, recruitHeight};
}

ScreenAction UpdateRecruitScreen(const RunState &run, int &chosen)
{
    int count = static_cast<int>(run.joinChoices.size());
    for (int i = 0; i < count; i++)
    {
        if (IsClicked(GetRecruitPanel(i, count)) || IsKeyPressed(KEY_ONE + i))
        {
            chosen = i;
            return ScreenAction::HeroRecruited;
        }
    }
    return ScreenAction::None;
}

void DrawRecruitScreen(const RunState &run, const Assets &assets)
{
    DrawSceneBackdrop(assets, assets.forest, 0, "A new friend wants to join");
    DrawPlants(assets.tallPlants);
    int count = static_cast<int>(run.joinChoices.size());
    float time = static_cast<float>(GetTime());
    for (int i = 0; i < count; i++)
    {
        CharacterId id = run.joinChoices[i];
        const CharacterDefinition &character = GetCharacter(id);
        const Relic &relic = GetRelic(character.starterRelic);
        Rectangle panel = GetRecruitPanel(i, count);
        bool hovered = IsHovered(panel);
        float middle = panel.x + panel.width / 2.0f;
        Vector2 stone{middle, recruitStoneY};
        if (hovered)
        {
            DrawIcon(assets.giftGlow, stone, uiScale, WHITE);
        }
        DrawIcon(hovered ? assets.openStone : assets.roomStone, stone, uiScale, WHITE);
        const SpriteSheet &idle = GetHeroSprites(assets, id).idle;
        DrawSprite(idle, GetLoopFrame(idle, hovered ? time : 0.0f), stone, false, WHITE);
        float width = panel.width - recruitTextSide * 2.0f;
        DrawTextOutlined(assets.titleFont, Tr(character.name.c_str()), {middle, recruitNameY}, headingText, hovered ? goldColor : peachColor);
        DrawTextOutlined(assets.font, TextFormat(Tr("%d HP"), character.maxHp), {middle, recruitHpY}, smallText, textColor);
        DrawTextFit(assets.font, Tr(relic.name.c_str()), {middle, recruitRelicY}, smallText, width, goldColor);
        DrawTextFit(assets.font, DescribeRelic(relic).c_str(), {middle, recruitRelicTextY}, smallText, width, textColor);
    }
    DrawTextOutlined(assets.font, "Pick one hero: they bring their own cards and relic", {screenWidth / 2.0f, recruitHintY}, smallText, peachColor);
}
