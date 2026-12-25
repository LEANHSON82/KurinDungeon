#include "teamView.h"
#include <string>
#include <vector>
#include "language/language.h"
#include "run/roster.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"

const float groupScale = 3.0f;
const float idleShift = 0.17f;
const Vector2 groupPlaces[maxTeamSize]{{0.0f, 0.0f}, {-42.0f, -6.0f}, {42.0f, -6.0f}, {-21.0f, -30.0f}, {21.0f, -30.0f}};
const int groupOrder[maxTeamSize]{3, 4, 1, 2, 0};
const float countIconScale = 3.0f;
const float countIconSize = 72.0f;
const float countGap = 15.0f;
const float reserveGap = 21.0f;

static void DrawHeroAt(const Assets &assets, const HeroState &hero, int place, float scale, Vector2 feet)
{
    const CharacterSprites &sprites = GetHeroSprites(assets, hero.character);
    bool living = hero.hp > 0;
    SpriteSheet sheet = living ? sprites.idle : sprites.death;
    sheet.scale = scale;
    int frame = living ? GetLoopFrame(sheet, static_cast<float>(GetTime()) + place * idleShift) : sheet.frameCount - 1;
    DrawSprite(sheet, frame, feet, false, WHITE);
}

void DrawTeamGroup(const Assets &assets, const RunState &run, Vector2 feet)
{
    std::vector<HeroState> living;
    for (const HeroState &hero : run.player.heroes)
    {
        if (hero.hp > 0)
        {
            living.push_back(hero);
        }
    }
    for (int place : groupOrder)
    {
        if (place < static_cast<int>(living.size()))
        {
            DrawHeroAt(assets, living[place], place, groupScale, {feet.x + groupPlaces[place].x, feet.y + groupPlaces[place].y});
        }
    }
}

void DrawTeamLine(const Assets &assets, const RunState &run, Vector2 middleFeet, float gap)
{
    int count = static_cast<int>(run.player.heroes.size());
    float left = middleFeet.x - (count - 1) * gap / 2.0f;
    for (int i = 0; i < count; i++)
    {
        const HeroState &hero = run.player.heroes[i];
        DrawHeroAt(assets, hero, i, GetHeroSprites(assets, hero.character).idle.scale, {left + i * gap, middleFeet.y});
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
