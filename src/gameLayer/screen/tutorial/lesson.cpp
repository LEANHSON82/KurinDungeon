#include "lesson.h"

static Lesson MakeDuelLesson()
{
    Lesson lesson;
    lesson.name = "Lesson 1: one on one";
    lesson.heroes = {CharacterId::Knight};
    lesson.enemies = {EnemyId::Slime};
    lesson.steps = {
        {LessonGoal::Read, "Hi, I am Kurin! See the tile above the slime? That is the attack it is about to use."},
        {LessonGoal::PickSkill, "The two tiles at the bottom are my skills for this turn. Click one of them."},
        {LessonGoal::AimSkill, "Now click the tile above the slime. I will run out and meet that attack."},
        {LessonGoal::EndTurn, "Press End Turn. We both roll our dice, and the higher roll lands the hit."},
        {LessonGoal::Read, "The signs next to its HP bar are its weak points. A skill with the same sign or colour hurts 50% more."},
        {LessonGoal::UseGuard, "Time to block! Hold the mouse on a skill until it turns into my shield, then click the attack to stop."},
        {LessonGoal::EndTurn, "Shield up! Press End Turn and see how much gets through."},
        {LessonGoal::UseSpecial, "Winning clashes fills the energy bar. I topped it up for you: hold my emblem, pick the special skill, then click the slime."},
        {LessonGoal::EndTurn, "This is my favourite part. End Turn!"},
        {LessonGoal::Fight, "That is all you need. Finish it off, or press Leave when you have had enough."},
    };
    return lesson;
}

static Lesson MakeTeamLesson()
{
    Lesson lesson;
    lesson.name = "Lesson 2: the whole team";
    lesson.heroes = {CharacterId::Knight, CharacterId::Archer, CharacterId::Wizard, CharacterId::Bard, CharacterId::Monk};
    lesson.enemies = {EnemyId::Slime, EnemyId::Skeleton, EnemyId::Orc};
    lesson.steps = {
        {LessonGoal::Read, "Everyone is here! Five attacks are coming, and each of us can use one skill this turn."},
        {LessonGoal::Read, "The number in the small arrow is speed. A faster hero can step in and take an attack meant for a friend."},
        {LessonGoal::PlanTeam, "Give each of us a skill. A red frame means nobody is stopping that attack yet."},
        {LessonGoal::EndTurn, "Everyone knows what to do. Press End Turn!"},
        {LessonGoal::Read, "Tip: gang up on one enemy. Once it falls, there are fewer attacks to worry about."},
        {LessonGoal::Read, "Tip: hold the mouse on anyone to read about them. Every enemy has a trick of its own."},
        {LessonGoal::Read, "Tip: the round arrow button plans the basic skills for all of us. Special skills are still your call."},
        {LessonGoal::Fight, "You have the hang of it. Win this one and the tower is waiting!"},
    };
    return lesson;
}

const std::vector<Lesson> &GetLessons()
{
    static const std::vector<Lesson> lessons{MakeDuelLesson(), MakeTeamLesson()};
    return lessons;
}
