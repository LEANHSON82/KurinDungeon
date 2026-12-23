#include "emotionView.h"
#include "gameConfig.h"
#include "characters/characterDatabase.h"
#include "combat/emotion.h"
#include "language/language.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float pageWidth = 460.0f;
const float pageHeight = 300.0f;
const float pageGap = 40.0f;
const float pageTop = 380.0f;
const float pageTitleY = 290.0f;
const float pageNameY = 60.0f;
const float pageTextY = 130.0f;
const float pageSide = 30.0f;
const float pageLine = 46.0f;
const float pageKeyY = 260.0f;

static Rectangle GetPageRect(int index, int count)
{
    float total = count * pageWidth + (count - 1) * pageGap;
    float left = (screenWidth - total) / 2.0f;
    return {left + index * (pageWidth + pageGap), pageTop, pageWidth, pageHeight};
}

int GetEmotionUnderMouse(const Battle &battle)
{
    int count = static_cast<int>(battle.GetEmotionChoices().size());
    for (int i = 0; i < count; i++)
    {
        if (IsHovered(GetPageRect(i, count)))
        {
            return i;
        }
    }
    return -1;
}

void DrawEmotionChoice(const Battle &battle, const Assets &assets)
{
    if (!battle.IsChoosingEmotion())
    {
        return;
    }
    int hero = battle.GetEmotionHero();
    const char *name = Tr(GetCharacter(battle.GetPlayer().heroes[hero].character).name.c_str());
    DrawScreenShade(215);
    DrawTextOutlined(assets.font, TextFormat(Tr("%s reached Emotion %d: pick one page"), name, battle.GetEmotion(hero)), {screenWidth / 2.0f, pageTitleY}, bigText, goldColor);
    int count = static_cast<int>(battle.GetEmotionChoices().size());
    int hovered = GetEmotionUnderMouse(battle);
    for (int i = 0; i < count; i++)
    {
        const EmotionPage &page = GetEmotionPage(battle.GetEmotionChoices()[i]);
        Rectangle rect = GetPageRect(i, count);
        DrawTooltipPanel(assets, rect);
        if (i == hovered)
        {
            DrawSelection(assets, rect);
        }
        float middle = rect.x + rect.width / 2.0f;
        DrawTextFit(assets.font, Tr(page.name.c_str()), {middle, rect.y + pageNameY}, bigText, rect.width - pageSide * 2.0f, goldColor);
        std::string text = DescribeEmotionPage(page);
        DrawTextLines(assets.font, text.c_str(), {middle, rect.y + pageTextY}, smallText, rect.width - pageSide * 2.0f, pageLine, textColor);
        DrawTextOutlined(assets.font, TextFormat("%d", i + 1), {middle, rect.y + pageKeyY}, smallText, peachColor);
    }
}
