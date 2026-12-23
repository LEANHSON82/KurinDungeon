#include "typeMark.h"
#include <cmath>
#include "assets/toneImage.h"
#include "combat/skillTone.h"
#include "screen/ui/style.h"

const int glyphSize = 7;
const float glyphCell = 3.0f;
const float markEdge = 3.0f;
const Color hitBack{247, 230, 191, 255};

static const char *const *GetHitGlyph(HitType hit)
{
    static const char *const slash[glyphSize] = {".....##", "....###", "...###.", "#.###..", ".###...", "..##...", "##..#.."};
    static const char *const pierce[glyphSize] = {"...####", "....###", "...####", "..###.#", ".###...", "###....", "##....."};
    static const char *const blunt[glyphSize] = {".####..", "######.", "######.", ".######", "...####", "..##.#.", "##....."};
    switch (hit)
    {
    case HitType::Pierce:
        return pierce;
    case HitType::Blunt:
        return blunt;
    default:
        return slash;
    }
}

static const char *const *GetElementGlyph(DamageType type)
{
    static const char *const sword[glyphSize] = {".......", "..###..", ".#...#.", ".#...#.", ".#...#.", "..###..", "......."};
    static const char *const flame[glyphSize] = {"...#...", "..##...", "..###.#", ".######", "#######", "##...##", ".##.##."};
    static const char *const drop[glyphSize] = {"...#...", "...#...", "..###..", ".#####.", ".#####.", ".##.##.", "..###.."};
    static const char *const star[glyphSize] = {"...#...", "...#...", "..###..", "#######", "..###..", "...#...", "...#..."};
    switch (type)
    {
    case DamageType::Fire:
        return flame;
    case DamageType::Poison:
        return drop;
    case DamageType::Magic:
        return star;
    default:
        return sword;
    }
}

static void DrawMark(const char *const *rows, Vector2 center, Color edge, Color back, Color tint)
{
    float half = std::floor(typeMarkSize / 2.0f);
    Rectangle box{std::round(center.x - half), std::round(center.y - half), typeMarkSize, typeMarkSize};
    DrawRectangleRec({box.x - markEdge, box.y - markEdge, box.width + markEdge * 2.0f, box.height + markEdge * 2.0f}, ColorTint(edge, tint));
    DrawRectangleRec(box, ColorTint(back, tint));
    float room = (typeMarkSize - glyphSize * glyphCell) / 2.0f;
    for (int y = 0; y < glyphSize; y++)
    {
        for (int x = 0; x < glyphSize; x++)
        {
            if (rows[y][x] == '#')
            {
                DrawRectangleRec({box.x + room + x * glyphCell, box.y + room + y * glyphCell, glyphCell, glyphCell}, ColorTint(inkColor, tint));
            }
        }
    }
}

void DrawHitMark(HitType hit, Vector2 center, Color edge, Color tint)
{
    DrawMark(GetHitGlyph(hit), center, edge, hitBack, tint);
}

void DrawElementMark(DamageType type, Vector2 center, Color edge, Color tint)
{
    DrawMark(GetElementGlyph(type), center, edge, GetToneColor(GetDamageTone(type)), tint);
}
