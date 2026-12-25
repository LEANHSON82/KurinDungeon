#pragma once
#include <raylib.h>
#include "combat/skillTone.h"

void PaintInTone(Image &image, SkillTone tone);
Color GetToneColor(SkillTone tone);
Color GetFrameColor(SkillTone tone);
