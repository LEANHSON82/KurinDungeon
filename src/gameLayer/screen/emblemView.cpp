#include "emblemView.h"
#include <algorithm>
#include <cmath>
#include "screen/heroColor.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float emblemSize = 24.0f;
const float emblemRoom = 12.0f;
const float emblemEdge = 3.0f;
const Color fieldBase{44, 34, 46, 255};
const float fieldPart = 0.12f;

static Rectangle GrowRect(Rectangle rect, float size)
{
    return {rect.x - size, rect.y - size, rect.width + size * 2.0f, rect.height + size * 2.0f};
}

static Color GetFieldColor(CharacterId hero)
{
    Color color = GetHeroColor(hero);
    float red = fieldBase.r + (color.r - fieldBase.r) * fieldPart;
    float green = fieldBase.g + (color.g - fieldBase.g) * fieldPart;
    float blue = fieldBase.b + (color.b - fieldBase.b) * fieldPart;
    return {static_cast<unsigned char>(red), static_cast<unsigned char>(green), static_cast<unsigned char>(blue), 255};
}

void DrawEmblem(const Assets &assets, CharacterId hero, Rectangle rect, Color tint)
{
    float scale = std::floor((std::min(rect.width, rect.height) - emblemRoom) / emblemSize);
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawRectangleRec(rect, ColorTint(GetFieldColor(hero), tint));
    DrawIcon(assets.heroEmblems[static_cast<int>(hero)], center, scale, tint);
}

void DrawFramedEmblem(const Assets &assets, CharacterId hero, Rectangle rect, Color tint, Color edge)
{
    DrawRectangleRec(GrowRect(rect, emblemEdge), edge);
    DrawEmblem(assets, hero, rect, tint);
}

void DrawEmblemBadge(const Assets &assets, CharacterId hero, Rectangle rect, Color edge)
{
    DrawRectangleRec(GrowRect(rect, emblemEdge * 2.0f), edgeColor);
    DrawFramedEmblem(assets, hero, rect, WHITE, edge);
}
