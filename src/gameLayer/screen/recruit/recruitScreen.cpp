#include <vector>
#include <raylib.h>
#include "recruitScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float recruitWidth = 590.0f;
const float recruitHeight = 740.0f;
const float recruitGap = 40.0f;
const float recruitTop = 170.0f;
const float recruitStoneY = 400.0f;
const float recruitNameY = 480.0f;
const float recruitHpY = 530.0f;
const float recruitPassiveY = 580.0f;
const float recruitPassiveTextY = 622.0f;
const float recruitPassiveText = 32.0f;
const float recruitPassiveLine = 36.0f;
const float recruitSkillY = 770.0f;
const float recruitSkillPitch = 136.0f;
const float recruitSkillScale = 4.0f;
const float recruitSkillName = 28.0f;
const float recruitSkillNameY = 846.0f;
const float recruitHintY = 960.0f;
const float recruitTextSide = 20.0f;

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

static void DrawSkills(const Assets &assets, const CharacterDefinition &character, float middle)
{
    std::vector<CardId> skills = character.skills;
    skills.push_back(character.guard);
    int count = static_cast<int>(skills.size());
    for (int i = 0; i < count; i++)
    {
        float x = middle + (i - (count - 1) / 2.0f) * recruitSkillPitch;
        DrawSkillPicture(assets, {skills[i], false}, {x, recruitSkillY}, recruitSkillScale, WHITE);
        DrawTextFit(assets.font, GetCard(skills[i]).name.c_str(), {x, recruitSkillNameY}, recruitSkillName, recruitSkillPitch - recruitTextSide / 2.0f, peachColor);
    }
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
        DrawTextFit(assets.font, TextFormat("%s - %s", TextFormat(Tr("%d HP"), character.maxHp), Tr(character.role.c_str())), {middle, recruitHpY}, smallText, width, textColor);
        DrawTextFit(assets.font, character.passiveName.c_str(), {middle, recruitPassiveY}, smallText, width, tealColor);
        DrawTextLines(assets.font, character.passiveText.c_str(), {middle, recruitPassiveTextY}, recruitPassiveText, width, recruitPassiveLine, textColor);
        DrawSkills(assets, character, middle);
    }
    DrawTextOutlined(assets.font, "Pick one hero: they join with stronger skills", {screenWidth / 2.0f, recruitHintY}, smallText, peachColor);
}
