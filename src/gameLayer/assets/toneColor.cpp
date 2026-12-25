#include "toneColor.h"

const Color toneColors[skillToneCount] = {
    {207, 87, 60, 255},
    {232, 162, 60, 255},
    {117, 167, 67, 255},
    {198, 81, 151, 255},
    {79, 143, 186, 255},
};

Color GetToneColor(SkillTone tone)
{
    return toneColors[static_cast<int>(tone)];
}
