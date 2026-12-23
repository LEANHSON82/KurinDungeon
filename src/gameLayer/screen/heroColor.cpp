#include "heroColor.h"

Color GetHeroColor(CharacterId id)
{
    const Color colors[characterCount] = {
        {246, 142, 190, 255},
        {244, 204, 72, 255},
        {244, 240, 228, 255},
        {92, 186, 244, 255},
        {172, 116, 246, 255},
        {150, 218, 82, 255},
        {246, 152, 70, 255},
        {196, 146, 104, 255},
        {92, 110, 240, 255},
        {76, 214, 180, 255},
    };
    return colors[static_cast<int>(id)];
}
