#include "portraitView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"

const float portraitScale = 2.0f;
const float portraitCenterX = 52.5f;
const float portraitBottom = 83.0f;
const float portraitEdge = 3.0f;
const Color portraitBack{38, 44, 66, 255};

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
