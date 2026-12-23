#pragma once
#include <raylib.h>
#include "combat/skillTone.h"

void PaintInTone(Image &image, SkillTone tone);
void PaintGray(Image &image);
Color GetToneColor(SkillTone tone);
