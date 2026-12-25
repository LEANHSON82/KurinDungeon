#include "style.h"

const Color edgeBase{40, 28, 38, 255};
const float edgePart = 0.14f;

static unsigned char MixPart(unsigned char base, unsigned char color)
{
    return static_cast<unsigned char>(base + (color - base) * edgePart);
}

Color GetEdgeColor(Color color)
{
    return {MixPart(edgeBase.r, color.r), MixPart(edgeBase.g, color.g), MixPart(edgeBase.b, color.b), 255};
}
