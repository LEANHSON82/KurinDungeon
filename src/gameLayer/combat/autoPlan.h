#pragma once
#include "battle.h"

struct SkillGuess
{
    float damage = 0.0f;
    float saved = 0.0f;
    float extra = 0.0f;
    int winPercent = 0;
    bool clashing = false;
};

SkillGuess GuessSkill(const Battle &battle, int hero, int choice, int target, int slot);
PlannedSkill FindTarget(const Battle &battle, int hero, int choice);
void PlanTurn(Battle &battle, bool useSpecials = false);
bool PlanChoice(Battle &battle, int hero, int choice);
