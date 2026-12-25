#include "teamView.h"
#include <string>
#include <vector>
#include "language/language.h"
#include "run/roster.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"

const float idleShift = 0.17f;
const float countIconScale = 3.0f;
const float countIconSize = 48.0f;
const float countGap = 15.0f;
const float reserveGap = 21.0f;

static void DrawHeroAt(const Assets &assets, const HeroState &hero, int place, Vector2 feet)
{
    const CharacterSprites &sprites = GetHeroSprites(assets, hero.character);
    bool living = hero.hp > 0;
    SpriteSheet sheet = living ? sprites.idle : sprites.death;
    int frame = living ? GetLoopFrame(sheet, static_cast<float>(GetTime()) + place * idleShift) : sheet.frameCount - 1;
    DrawSprite(sheet, frame, feet, false, WHITE);
}

void DrawTeamLine(const Assets &assets, const std::vector<HeroState> &heroes, Vector2 middleFeet, float gap)
{
    int count = static_cast<int>(heroes.size());
    float left = middleFeet.x - (count - 1) * gap / 2.0f;
    for (int i = 0; i < count; i++)
    {
        const HeroState &hero = heroes[i];
        DrawHeroAt(assets, hero, i, {left + i * gap, middleFeet.y});
    }
}

void DrawTeamCount(const Assets &assets, const RunState &run, Vector2 leftCenter)
{
    int fighters = 0;
    for (const HeroState &hero : run.player.heroes)
    {
        fighters += hero.hp > 0 ? 1 : 0;
    }
    int reserves = CountLivingHeroes(run) - fighters;
    std::string count = TextFormat("%d/%d", fighters, maxTeamSize);
    DrawIcon(assets.mapHero, {leftCenter.x + countIconSize / 2.0f, leftCenter.y}, countIconScale, WHITE);
    float x = leftCenter.x + countIconSize + countGap;
    float width = MeasureTextEx(assets.font, count.c_str(), bigText, 0.0f).x;
    DrawTextOutlined(assets.font, count.c_str(), {x + width / 2.0f, leftCenter.y}, bigText, fighters < maxTeamSize ? warnColor : textColor);
    x += width + reserveGap;
    std::string spare = TextFormat(Tr("+%d reserves"), reserves);
    width = MeasureTextEx(assets.font, spare.c_str(), smallText, 0.0f).x;
    DrawTextOutlined(assets.font, spare.c_str(), {x + width / 2.0f, leftCenter.y}, smallText, peachColor);
}
