#include "portraitView.h"
#include <algorithm>
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float portraitScale = 2.0f;
const float portraitCenterX = 52.5f;
const float portraitBottom = 83.0f;
const float portraitEdge = 3.0f;
const float badgeBottom = 78.0f;
const float badgeEdge = 3.0f;
const Color portraitBack{78, 64, 73, 255};

void DrawPortrait(const Assets &assets, CharacterId hero, Rectangle rect, Color tint, Color edge)
{
    Rectangle frame{rect.x - portraitEdge, rect.y - portraitEdge, rect.width + portraitEdge * 2.0f, rect.height + portraitEdge * 2.0f};
    DrawRectangleRec(frame, edge);
    DrawRectangleRec(rect, portraitBack);
    float width = rect.width / portraitScale;
    float height = rect.height / portraitScale;
    Rectangle face{portraitCenterX - width / 2.0f, portraitBottom - height, width, height};
    DrawPart(assets.heroFaces[static_cast<int>(hero)], face, rect, tint);
}

void DrawFaceBadge(const Assets &assets, CharacterId hero, Rectangle rect, Color edge)
{
    DrawRectangleRec({rect.x - badgeEdge * 2.0f, rect.y - badgeEdge * 2.0f, rect.width + badgeEdge * 4.0f, rect.height + badgeEdge * 4.0f}, inkColor);
    DrawRectangleRec({rect.x - badgeEdge, rect.y - badgeEdge, rect.width + badgeEdge * 2.0f, rect.height + badgeEdge * 2.0f}, edge);
    DrawRectangleRec(rect, portraitBack);
    float width = rect.width / portraitScale;
    float height = rect.height / portraitScale;
    Rectangle face{portraitCenterX - width / 2.0f, std::max(0.0f, badgeBottom - height), width, height};
    DrawPart(assets.heroFaces[static_cast<int>(hero)], face, rect, WHITE);
}
