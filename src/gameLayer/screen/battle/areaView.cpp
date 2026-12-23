#include "areaView.h"
#include <algorithm>
#include <cmath>
#include "areaMotion.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float cell = 6.0f;
const Color bloodColor{165, 48, 48, 255};
const Color soundColor{223, 132, 165, 255};
const Color poisonColor{117, 167, 67, 255};
const int crescentRows = 26;
const float crescentThick = 7.0f;
const float crescentBend = 15.0f;
const int crescentTrails = 2;
const float crescentGap = 48.0f;
const float turnTime = 0.11f;
const float spinRadius = 120.0f;
const float spinFlat = 0.4f;
const float spinPace = 13.0f;
const float spinArc = 1.9f;
const int arcSteps = 60;
const float streakTime = 0.45f;
const int ringCount = 3;
const float ringGap = 0.16f;
const float ringFlat = 0.42f;
const float ringReach = 1100.0f;
const float flaskRise = 260.0f;
const float cloudBig = 5.0f;
const float cloudWide = 260.0f;
const float softFade = 0.7f;
const float fadeTime = 0.3f;
const float sweepFade = 0.12f;
const float arrowRise = 1700.0f;
const float noteHigh = 330.0f;

static void DrawCell(float x, float y, float wide, Color color)
{
    DrawRectangleRec({std::round(x / cell) * cell, std::round(y / cell) * cell, wide * cell, cell}, color);
}

static void DrawSheet(const Assets &assets, ShotId id, int frame, Vector2 feet, float bigger, Color tint)
{
    SpriteSheet sheet = assets.shots[static_cast<int>(id)];
    sheet.scale += bigger - 1.0f;
    if (frame >= 0 && frame < sheet.frameCount)
    {
        DrawSprite(sheet, frame, feet, false, tint);
    }
}

static int GetFrame(float age)
{
    return age < 0.0f ? -1 : static_cast<int>(age / shotFrame);
}

static void DrawFading(const Assets &assets, ShotId id, int first, float age, Vector2 feet, float bigger, float strength)
{
    if (age < 0.0f)
    {
        return;
    }
    int last = assets.shots[static_cast<int>(id)].frameCount - 1;
    float over = age - static_cast<float>(last - first) * shotFrame;
    float left = std::clamp(1.0f - over / fadeTime, 0.0f, 1.0f);
    DrawSheet(assets, id, std::min(first + GetFrame(age), last), feet, bigger, Fade(WHITE, strength * left));
}

static void DrawCrescent(Vector2 front, Color color)
{
    for (int row = -crescentRows; row <= crescentRows; row++)
    {
        float up = static_cast<float>(row) / static_cast<float>(crescentRows + 1);
        float curve = std::sqrt(1.0f - up * up);
        float wide = std::max(1.0f, std::round(curve * crescentThick));
        float back = (1.0f - curve) * crescentBend + wide;
        DrawCell(front.x - back * cell, front.y + static_cast<float>(row) * cell, wide, color);
    }
}

static void DrawSweep(const AreaShow &show)
{
    float age = show.time - sweepStart;
    float length = show.spots.back().x + bodyUp * 3.0f - show.from.x;
    float part = age * sweepSpeed / length;
    if (age < 0.0f || part > 1.0f)
    {
        return;
    }
    float fade = std::min(1.0f, age / sweepFade) * (1.0f - part * part * part);
    for (int trail = crescentTrails; trail >= 0; trail--)
    {
        Vector2 front{show.from.x + length * part - trail * crescentGap, show.center.y - bodyUp};
        DrawCrescent(front, Fade(trail == 0 ? textColor : peachColor, fade / (1.0f + trail * 2.0f)));
    }
}

static void DrawArcPart(Vector2 center, float radius, float flat, float start, float length, float wide, Color color)
{
    int steps = std::max(arcSteps, static_cast<int>(radius * length / cell * 1.2f));
    Vector2 last{-1.0f, -1.0f};
    for (int i = 0; i <= steps; i++)
    {
        float angle = start + length * static_cast<float>(i) / static_cast<float>(steps);
        Vector2 spot{std::round((center.x + std::cos(angle) * radius) / cell) * cell, std::round((center.y + std::sin(angle) * radius * flat) / cell) * cell};
        if (spot.x != last.x || spot.y != last.y)
        {
            DrawCell(spot.x, spot.y, wide, color);
        }
        last = spot;
    }
}

static void DrawSpin(const BattleScreenState &state)
{
    const AreaShow &show = state.show;
    if (show.time >= show.length)
    {
        return;
    }
    Vector2 hero = state.heroes[GetHeroIndex(state.duelHero)].spot;
    float fade = std::min(1.0f, (show.length - show.time) * 3.0f);
    for (int blade = 0; blade < 2; blade++)
    {
        float start = show.time * spinPace + PI * static_cast<float>(blade);
        DrawArcPart({hero.x, hero.y - bodyUp}, spinRadius, spinFlat, start, spinArc, 2.0f, Fade(textColor, fade));
        DrawArcPart({hero.x, hero.y - bodyUp + cell}, spinRadius, spinFlat, start, spinArc * 0.7f, 2.0f, Fade(peachColor, fade * 0.7f));
    }
}

static void DrawDash(const AreaShow &show)
{
    for (int leg = 0; leg + 1 < static_cast<int>(show.path.size()); leg++)
    {
        float age = show.time - dashStart - static_cast<float>(leg) * (dashLeg + dashRest);
        if (age < 0.0f || age > dashLeg + streakTime)
        {
            continue;
        }
        float reach = std::min(1.0f, age / dashLeg);
        float fade = std::min(1.0f, (dashLeg + streakTime - age) / streakTime);
        Vector2 from = show.path[leg];
        Vector2 to = show.path[leg + 1];
        float width = to.x + bodyUp * 2.5f - from.x;
        int steps = static_cast<int>(std::abs(width) * reach / cell);
        for (int i = 0; i < steps; i++)
        {
            float part = static_cast<float>(i) * cell / std::abs(width);
            float x = from.x + width * part;
            float y = from.y + (to.y - from.y) * part - bodyUp;
            DrawCell(x, y, 1.0f, Fade(textColor, fade));
            DrawCell(x, y + cell, 1.0f, Fade(bloodColor, fade));
            DrawCell(x, y - cell, 1.0f, Fade(bloodColor, fade * part));
        }
    }
}

static void DrawFlames(const AreaShow &show, const Assets &assets)
{
    for (int i = 0; i < static_cast<int>(show.spots.size()); i++)
    {
        float age = show.time - sweepStart - static_cast<float>(i) * flameStep;
        DrawSheet(assets, ShotId::Hellfire, GetFrame(age), show.spots[i], 1.0f, WHITE);
    }
}

static void DrawRain(const AreaShow &show, const Assets &assets)
{
    float up = show.time - shotFrame * 2.0f;
    for (int i = 0; i < 3 && up > 0.0f; i++)
    {
        float y = show.from.y - bodyUp * 1.5f - up * arrowRise + static_cast<float>(i) * 40.0f;
        for (int row = 0; row < 6; row++)
        {
            DrawCell(show.from.x + 40.0f + static_cast<float>(i) * 24.0f, y + static_cast<float>(row) * cell, 1.0f, row == 0 ? textColor : poisonColor);
        }
    }
    for (int i = 0; i < static_cast<int>(show.spots.size()); i++)
    {
        float age = show.time - rainStart - static_cast<float>(i) * rainStep;
        DrawFading(assets, ShotId::GhostRain, 0, age, show.spots[i], 2.0f, softFade);
    }
}

static void DrawThrow(const AreaShow &show, const Assets &assets)
{
    float part = show.time / throwTime;
    if (part < 1.0f)
    {
        float lift = std::sin(part * PI) * flaskRise;
        Vector2 spot{show.from.x + (show.center.x - show.from.x) * part, show.from.y + (show.center.y - show.from.y) * part - lift};
        DrawSheet(assets, ShotId::Flask, 0, spot, 2.0f, WHITE);
        return;
    }
    float age = show.time - throwTime;
    float side = std::min(1.0f, age * burstSpeed / cloudWide) * cloudWide;
    DrawFading(assets, ShotId::GhostRain, 3, age, show.center, cloudBig, softFade);
    DrawFading(assets, ShotId::GhostRain, 3, age - shotFrame, {show.center.x - side, show.center.y}, cloudBig - 2.0f, softFade);
    DrawFading(assets, ShotId::GhostRain, 3, age - shotFrame * 2.0f, {show.center.x + side, show.center.y}, cloudBig - 2.0f, softFade);
}

static void DrawCircles(const AreaShow &show, const Assets &assets)
{
    float age = show.time - circleTime;
    for (const Vector2 &spot : show.spots)
    {
        int frame = std::min(GetFrame(age), assets.shots[static_cast<int>(ShotId::NightCircle)].frameCount - 1);
        DrawSheet(assets, ShotId::NightCircle, frame, spot, 1.0f, Fade(WHITE, std::min(1.0f, (show.length - show.time) * 4.0f)));
    }
}

static void DrawRise(const AreaShow &show, const Assets &assets)
{
    for (int i = 0; i < static_cast<int>(show.spots.size()); i++)
    {
        float age = show.time - pillarTime - static_cast<float>(i) * pillarStep;
        DrawSheet(assets, ShotId::NightPillar, GetFrame(age), show.spots[i], 1.0f, WHITE);
    }
}

static void DrawRings(const AreaShow &show)
{
    for (int i = 0; i < ringCount; i++)
    {
        float radius = (show.time - ringStart - static_cast<float>(i) * ringGap) * ringSpeed;
        if (radius > cell * 4.0f && radius < ringReach)
        {
            float fade = 1.0f - radius / ringReach;
            DrawArcPart({show.from.x, show.from.y - bodyUp}, radius, ringFlat, 0.0f, PI * 2.0f, 2.0f, Fade(i % 2 == 0 ? soundColor : textColor, fade));
        }
    }
}

static void DrawNotes(const AreaShow &show, const Assets &assets)
{
    for (int i = 0; i < static_cast<int>(show.spots.size()); i++)
    {
        float age = show.time - noteStart - static_cast<float>(i) * noteStep;
        if (age >= 0.0f && age < noteFall)
        {
            float part = age / noteFall;
            DrawSheet(assets, ShotId::Note, 0, {show.spots[i].x, show.spots[i].y - (1.0f - part * part) * noteHigh}, 2.0f, Fade(WHITE, std::min(1.0f, part * 4.0f)));
        }
        DrawSheet(assets, ShotId::HolyLight, GetFrame(age - noteFall), show.spots[i], 2.0f, Fade(WHITE, softFade));
    }
}

bool IsTurnedInArea(const BattleScreenState &state, int actor)
{
    if (state.area != AreaStyle::Spin || actor != state.duelHero || state.show.time < 0.0f || state.show.time >= state.show.length)
    {
        return false;
    }
    return static_cast<int>(state.show.time / turnTime) % 2 == 1;
}

void DrawAreaGround(const BattleScreenState &state, const Assets &assets)
{
    if (state.area == AreaStyle::Rise && state.show.time >= 0.0f && state.show.time < state.show.length)
    {
        DrawCircles(state.show, assets);
    }
}

void DrawAreaShow(const BattleScreenState &state, const Assets &assets)
{
    const AreaShow &show = state.show;
    if (show.time < 0.0f || show.time >= show.length || show.spots.empty())
    {
        return;
    }
    switch (state.area)
    {
    case AreaStyle::Sweep:
        DrawSweep(show);
        break;
    case AreaStyle::Spin:
        DrawSpin(state);
        break;
    case AreaStyle::Dash:
        DrawDash(show);
        break;
    case AreaStyle::Flames:
        DrawFlames(show, assets);
        break;
    case AreaStyle::Rain:
        DrawRain(show, assets);
        break;
    case AreaStyle::Throw:
        DrawThrow(show, assets);
        break;
    case AreaStyle::Rise:
        DrawRise(show, assets);
        break;
    case AreaStyle::Rings:
        DrawRings(show);
        break;
    case AreaStyle::Notes:
        DrawNotes(show, assets);
        break;
    default:
        break;
    }
}
