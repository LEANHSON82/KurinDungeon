#include "strikeView.h"
#include <algorithm>
#include <cmath>
#include "battleMotion.h"
#include "cards/cardDatabase.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float cell = 6.0f;
const float impactTime = 0.5f;
const float strongTime = 0.75f;
const float chestUp = 66.0f;
const float sheetFrame = 0.09f;
const float drawPart = 0.35f;
const float strongSize = 1.6f;
const float wideSize = 0.8f;
const int wideCount = 3;
const float bladeLength = 150.0f;
const float bladeBend = 34.0f;
const float clawGap = 30.0f;
const float jawOpen = 66.0f;
const float jawWide = 90.0f;
const float ringFlat = 0.35f;
const float ringSize = 105.0f;
const float sheetFade = 0.85f;
const float flameSkip = 0.27f;
const int starRays = 8;
const int flurryHits = 5;
const int dropCount = 9;
const int wispCount = 6;
const Color steelColor{244, 240, 228, 255};
const Color bloodColor{196, 58, 58, 255};
const Color venomColor{134, 188, 76, 255};
const Color frostColor{150, 214, 236, 255};
const Color soulColor{176, 122, 226, 255};
const Color fireColor{244, 150, 70, 255};
const Color dustColor{190, 160, 128, 255};
const Color musicColor{240, 146, 190, 255};

struct Stroke
{
    Vector2 chest{};
    Vector2 feet{};
    float part = 0.0f;
    float fade = 1.0f;
    float size = 1.0f;
    float side = 1.0f;
    bool strong = false;
};

static void DrawCell(Vector2 spot, float wide, Color color)
{
    DrawRectangleRec({std::round(spot.x / cell) * cell, std::round(spot.y / cell) * cell, wide * cell, wide * cell}, color);
}

static float Smooth(float part)
{
    float held = std::clamp(part, 0.0f, 1.0f);
    return held * held * (3.0f - 2.0f * held);
}

static float GetLateFade(float part)
{
    return std::min(1.0f, (1.0f - part) * 1.6f);
}

static void DrawBlade(const Stroke &stroke, Vector2 center, float angle, float late, Color color)
{
    float length = bladeLength * stroke.size;
    float reach = Smooth((stroke.part - late) / drawPart);
    int steps = static_cast<int>(length / cell);
    Vector2 along{std::cos(angle), std::sin(angle)};
    for (int i = 0; i <= steps && reach > 0.0f; i++)
    {
        float place = static_cast<float>(i) / static_cast<float>(steps);
        if (place > reach)
        {
            return;
        }
        float round = std::sin(place * PI);
        Vector2 spot{center.x + stroke.side * (along.x * (place - 0.5f) * length + along.y * round * bladeBend), center.y + along.y * (place - 0.5f) * length - along.x * round * bladeBend};
        int thick = 1 + static_cast<int>(round * 2.4f * stroke.size);
        for (int row = 0; row < thick; row++)
        {
            Color shade = row == 0 ? steelColor : color;
            DrawCell({spot.x, spot.y + static_cast<float>(row) * cell}, 1.0f, Fade(shade, stroke.fade));
        }
    }
}

static void DrawStar(Vector2 center, float part, float size, Color color)
{
    if (part <= 0.0f || part >= 1.0f)
    {
        return;
    }
    float inner = Smooth(part) * 48.0f * size;
    float outer = Smooth(part * 1.6f) * 84.0f * size;
    for (int ray = 0; ray < starRays; ray++)
    {
        float angle = PI * 2.0f * static_cast<float>(ray) / static_cast<float>(starRays) + 0.2f;
        float longer = ray % 2 == 0 ? 1.0f : 0.65f;
        for (float far = inner; far <= outer * longer; far += cell)
        {
            float wide = far < inner + cell * 3.0f ? 2.0f : 1.0f;
            DrawCell({center.x + std::cos(angle) * far, center.y + std::sin(angle) * far}, wide, Fade(wide > 1.0f ? steelColor : color, GetLateFade(part)));
        }
    }
}

static void DrawRing(Vector2 center, float part, float size, float flat, Color color)
{
    if (part <= 0.0f || part >= 1.0f)
    {
        return;
    }
    float radius = ringSize * size * Smooth(part);
    int steps = std::max(16, static_cast<int>(radius * PI * 2.0f / cell));
    for (int i = 0; i < steps; i++)
    {
        float angle = PI * 2.0f * static_cast<float>(i) / static_cast<float>(steps);
        DrawCell({center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius * flat}, 2.0f, Fade(color, GetLateFade(part)));
    }
}

static void DrawDrops(const Stroke &stroke, float up, float down, Color color)
{
    for (int i = 0; i < dropCount; i++)
    {
        float spread = static_cast<float>(i - dropCount / 2) * 15.0f * stroke.size;
        float speed = 0.7f + 0.3f * static_cast<float>(i * 5 % 4);
        float x = stroke.chest.x + spread * (0.5f + stroke.part);
        float y = stroke.chest.y - up * speed * stroke.part + down * stroke.part * stroke.part;
        DrawCell({x, y}, i % 3 == 0 ? 3.0f : 2.0f, Fade(color, stroke.fade));
    }
}

static void DrawStab(const Stroke &stroke)
{
    float length = bladeLength * 1.3f * stroke.size;
    float reach = Smooth(stroke.part / drawPart);
    for (float far = 0.0f; far <= length * reach; far += cell)
    {
        float place = far / length;
        Vector2 spot{stroke.chest.x + stroke.side * (far - length * 0.7f), stroke.chest.y};
        DrawCell(spot, 1.0f, Fade(steelColor, stroke.fade * (0.3f + place * 0.7f)));
        if (place > 0.3f)
        {
            DrawCell({spot.x, spot.y + cell}, 1.0f, Fade(peachColor, stroke.fade * place));
        }
        if (stroke.strong && place > 0.2f)
        {
            DrawCell({spot.x, spot.y - cell}, 1.0f, Fade(goldColor, stroke.fade * place));
        }
    }
    DrawStar(stroke.chest, stroke.part * 1.2f - 0.2f, 0.6f * stroke.size, goldColor);
}

static void DrawBite(const Stroke &stroke)
{
    float open = jawOpen * stroke.size * (1.0f - Smooth(stroke.part / drawPart)) + cell;
    float half = jawWide * stroke.size / 2.0f;
    for (float x = -half; x <= half; x += cell)
    {
        int tooth = static_cast<int>(std::abs(x) / cell) % 4;
        int rows = tooth == 0 ? 4 : (tooth == 2 ? 1 : 2);
        float curve = std::abs(x) * 0.25f;
        for (int row = 0; row < rows; row++)
        {
            float inside = static_cast<float>(row) * cell;
            Color color = Fade(row == 0 ? bloodColor : steelColor, stroke.fade);
            DrawCell({stroke.chest.x + x, stroke.chest.y - open - 24.0f + curve + inside}, 1.0f, color);
            DrawCell({stroke.chest.x + x, stroke.chest.y + open + 24.0f - curve - inside}, 1.0f, color);
        }
    }
}

static void DrawQuake(const Stroke &stroke)
{
    DrawRing(stroke.feet, stroke.part, 1.5f * stroke.size, ringFlat, dustColor);
    DrawRing(stroke.feet, stroke.part - 0.15f, 1.5f * stroke.size, ringFlat, steelColor);
    int rockStep = stroke.size < 1.0f ? 4 : 2;
    for (int i = 0; i < dropCount; i += rockStep)
    {
        float place = static_cast<float>(i - dropCount / 2) * 27.0f * stroke.size;
        float high = std::sin(stroke.part * PI) * (24.0f + static_cast<float>(i * 7 % 5) * 9.0f) * stroke.size;
        for (float y = 0.0f; y <= high; y += cell)
        {
            float wide = y < high * 0.35f ? 4.0f : (y < high * 0.7f ? 3.0f : 1.0f);
            DrawCell({stroke.feet.x + place - wide * cell / 2.0f, stroke.feet.y - y}, wide, Fade(y < high * 0.7f ? dustColor : steelColor, stroke.fade));
        }
    }
}

static void DrawFlurry(const Stroke &stroke, Color color)
{
    const Vector2 places[flurryHits] = {{-30.0f, -36.0f}, {36.0f, 6.0f}, {-18.0f, 30.0f}, {24.0f, -48.0f}, {0.0f, -6.0f}};
    for (int i = 0; i < flurryHits; i++)
    {
        Vector2 spot{stroke.chest.x + places[i].x * stroke.size, stroke.chest.y + places[i].y * stroke.size};
        DrawStar(spot, (stroke.part - static_cast<float>(i) * 0.13f) * 2.2f, 0.5f * stroke.size, color);
    }
}

static void DrawFrost(const Stroke &stroke)
{
    for (int i = -3; i <= 3; i++)
    {
        float high = (96.0f - static_cast<float>(std::abs(i)) * 21.0f) * stroke.size * Smooth(stroke.part / drawPart);
        for (float y = 0.0f; y <= high; y += cell)
        {
            float lean = static_cast<float>(i) * (18.0f + y * 0.18f);
            float wide = y < high * 0.5f ? 3.0f : (y < high * 0.8f ? 2.0f : 1.0f);
            DrawCell({stroke.feet.x + lean * stroke.size, stroke.feet.y - y}, wide, Fade(i % 2 == 0 ? frostColor : steelColor, stroke.fade * sheetFade));
        }
    }
}

static void DrawWisps(const Stroke &stroke, Color color)
{
    float radius = 120.0f * stroke.size * (1.0f - Smooth(stroke.part));
    for (int i = 0; i < wispCount; i++)
    {
        for (int tail = 0; tail < 6; tail++)
        {
            float angle = PI * 2.0f * static_cast<float>(i) / static_cast<float>(wispCount) + stroke.part * 3.5f - static_cast<float>(tail) * 0.12f;
            float wide = tail < 2 ? 2.0f : 1.0f;
            DrawCell({stroke.chest.x + std::cos(angle) * radius, stroke.chest.y + std::sin(angle) * radius * 0.7f}, wide, Fade(tail == 0 ? steelColor : color, stroke.fade * (1.0f - static_cast<float>(tail) * 0.14f)));
        }
    }
}

static void DrawPalm(const Stroke &stroke)
{
    for (int i = 0; i < 3; i++)
    {
        float part = stroke.part * 1.3f - static_cast<float>(i) * 0.15f;
        Vector2 spot{stroke.chest.x + stroke.side * static_cast<float>(i) * 42.0f * stroke.size, stroke.chest.y};
        DrawRing(spot, part, (0.8f - static_cast<float>(i) * 0.15f) * stroke.size, 1.4f, i % 2 == 0 ? goldColor : steelColor);
    }
}

static void DrawSheet(const Stroke &stroke, const Assets &assets, ShotId id, float time, float bigger)
{
    SpriteSheet sheet = assets.shots[static_cast<int>(id)];
    sheet.scale += (stroke.strong ? 1.0f : 0.0f) + bigger;
    int frame = static_cast<int>(time / sheetFrame);
    if (frame < sheet.frameCount)
    {
        DrawSprite(sheet, frame, stroke.feet, false, Fade(WHITE, sheetFade * stroke.fade));
    }
}

static void DrawNotes(const Stroke &stroke, const Assets &assets)
{
    for (int i = 0; i < 3; i++)
    {
        Stroke note = stroke;
        note.strong = false;
        note.feet.x += static_cast<float>(i - 1) * 54.0f * stroke.size;
        note.feet.y -= stroke.part * 60.0f + static_cast<float>(i % 2) * 30.0f;
        DrawSheet(note, assets, ShotId::Note, 0.0f, 0.0f);
    }
    DrawRing(stroke.chest, stroke.part, stroke.size, 1.0f, musicColor);
}

static void DrawImpact(const Impact &impact, const Stroke &stroke, const Assets &assets)
{
    switch (impact.style)
    {
    case StrikeStyle::Slash:
        DrawBlade(stroke, stroke.chest, 0.7f, 0.0f, peachColor);
        break;
    case StrikeStyle::Cross:
        DrawBlade(stroke, stroke.chest, 0.8f, 0.0f, goldColor);
        DrawBlade(stroke, stroke.chest, -0.8f, 0.2f, goldColor);
        break;
    case StrikeStyle::Stab:
        DrawStab(stroke);
        break;
    case StrikeStyle::Claw:
        for (int i = -1; i <= 1; i++)
        {
            DrawBlade(stroke, {stroke.chest.x + static_cast<float>(i) * clawGap * stroke.size, stroke.chest.y}, 1.1f, static_cast<float>(i + 1) * 0.05f, bloodColor);
        }
        break;
    case StrikeStyle::Bite:
        DrawBite(stroke);
        break;
    case StrikeStyle::Crush:
        DrawStar(stroke.chest, stroke.part, 1.2f * stroke.size, goldColor);
        DrawRing(stroke.feet, stroke.part, stroke.size, ringFlat, dustColor);
        break;
    case StrikeStyle::Quake:
        DrawQuake(stroke);
        break;
    case StrikeStyle::Flurry:
        DrawFlurry(stroke, goldColor);
        break;
    case StrikeStyle::Flame:
        DrawSheet(stroke, assets, ShotId::Hellfire, impact.time + flameSkip, stroke.strong ? 0.0f : -2.0f);
        break;
    case StrikeStyle::Blast:
        DrawSheet(stroke, assets, ShotId::Hellfire, impact.time + flameSkip, 0.0f);
        DrawStar(stroke.chest, stroke.part, 1.6f * stroke.size, fireColor);
        DrawRing(stroke.feet, stroke.part, 2.0f * stroke.size, ringFlat, fireColor);
        break;
    case StrikeStyle::Frost:
        DrawFrost(stroke);
        break;
    case StrikeStyle::Venom:
        DrawDrops(stroke, 110.0f, 0.0f, venomColor);
        DrawRing(stroke.feet, stroke.part, stroke.size, ringFlat, venomColor);
        break;
    case StrikeStyle::Blood:
        DrawBlade(stroke, stroke.chest, 0.4f, 0.0f, bloodColor);
        DrawDrops(stroke, 60.0f, 130.0f, bloodColor);
        break;
    case StrikeStyle::Soul:
        DrawWisps(stroke, soulColor);
        break;
    case StrikeStyle::Doom:
        DrawSheet(stroke, assets, ShotId::NightPillar, impact.time, stroke.strong ? 0.0f : -3.0f);
        DrawRing(stroke.feet, stroke.part, 1.4f * stroke.size, ringFlat, soulColor);
        break;
    case StrikeStyle::Holy:
        DrawSheet(stroke, assets, ShotId::HolyLight, impact.time, 0.0f);
        DrawRing(stroke.feet, stroke.part, 1.2f * stroke.size, ringFlat, goldColor);
        break;
    case StrikeStyle::Melody:
        DrawNotes(stroke, assets);
        break;
    case StrikeStyle::Palm:
        DrawPalm(stroke);
        break;
    case StrikeStyle::Roar:
        DrawRing(stroke.chest, stroke.part, 0.9f * stroke.size, 1.0f, warnColor);
        DrawRing(stroke.chest, stroke.part - 0.2f, 0.9f * stroke.size, 1.0f, warnColor);
        break;
    case StrikeStyle::None:
    case StrikeStyle::Count:
        break;
    }
}

static float GetImpactTime(const Impact &impact)
{
    return impact.strong ? strongTime : impactTime;
}

void AddImpact(BattleScreenState &state, const BattleEvent &event)
{
    Impact impact;
    impact.target = event.target;
    impact.source = event.source;
    if (IsHero(event.source))
    {
        int hero = GetHeroIndex(event.source);
        if (hero != state.activeHero || state.area != AreaStyle::None || state.panels[hero].plan.choice == noChoice)
        {
            return;
        }
        const Card &card = GetCard(state.panels[hero].plan.card);
        impact.style = card.strike;
        impact.strong = card.tier > 0;
    }
    else
    {
        const ActorView &enemy = state.enemies[event.source];
        if (enemy.active < 0 || enemy.active >= static_cast<int>(enemy.skills.size()))
        {
            return;
        }
        impact.style = enemy.skills[enemy.active].strike;
        impact.strong = enemy.skills[enemy.active].special;
    }
    if (impact.style != StrikeStyle::None)
    {
        state.impacts.push_back(impact);
    }
}

void UpdateImpacts(BattleScreenState &state, float deltaTime)
{
    std::vector<Impact> left;
    for (Impact impact : state.impacts)
    {
        impact.time += deltaTime;
        if (impact.time < GetImpactTime(impact))
        {
            left.push_back(impact);
        }
    }
    state.impacts = left;
}

void DrawImpacts(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    for (const Impact &impact : state.impacts)
    {
        Stroke stroke;
        stroke.feet = GetActorSpot(state, battle, impact.target);
        stroke.chest = {stroke.feet.x, stroke.feet.y - chestUp};
        stroke.part = impact.time / GetImpactTime(impact);
        stroke.fade = std::min(1.0f, (1.0f - stroke.part) * 2.0f);
        stroke.size = impact.strong ? strongSize : 1.0f;
        stroke.side = IsHero(impact.source) ? 1.0f : -1.0f;
        stroke.strong = impact.strong;
        if (static_cast<int>(state.impacts.size()) >= wideCount)
        {
            stroke.size = wideSize;
            stroke.strong = false;
        }
        DrawImpact(impact, stroke, assets);
    }
}
