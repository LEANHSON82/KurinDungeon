#pragma once
#include <string>
#include <vector>
#include "characters/character.h"
#include "combat/enemies/enemyDefinition.h"

enum class LessonGoal
{
    Read,
    PickSkill,
    AimSkill,
    PlanTeam,
    UseGuard,
    UseSpecial,
    EndTurn,
    Fight,
};

struct LessonStep
{
    LessonGoal goal = LessonGoal::Read;
    std::string text;
};

struct Lesson
{
    std::string name;
    std::vector<CharacterId> heroes;
    std::vector<EnemyId> enemies;
    std::vector<LessonStep> steps;
};

const std::vector<Lesson> &GetLessons();
