#pragma once

enum class Heart
{
    Guile,
    Fury,
    Valor,
    Dream,
    Count,
};

const int heartCount = static_cast<int>(Heart::Count);

Heart GetBeatenHeart(Heart heart);
Heart GetFearedHeart(Heart heart);
int GetHeartBonus(Heart attacker, Heart defender);
const char *GetHeartName(Heart heart);
