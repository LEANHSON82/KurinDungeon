#include <random>
#include <raylib.h>
#include "tutorialScreen.h"
#include "lesson.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "screen/battle/battleLog.h"
#include "screen/battle/battlePlayback.h"
#include "screen/emblemView.h"
#include "screen/heroColor.h"
#include "screen/menu/menuScreen.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float boardWidth = 760.0f;
const float boardHeight = 560.0f;
const float boardY = 230.0f;
const float firstButtonY = 116.0f;
const float buttonGap = 98.0f;
const float lessonButtonWidth = 560.0f;
const Rectangle leaveButton{1650.0f, 22.0f, 240.0f, buttonHeight};
const Rectangle tipPanel{14.0f, 684.0f, 492.0f, 244.0f};
const Rectangle nextButton{326.0f, 700.0f, 160.0f, 60.0f};
const Rectangle guideEmblem{36.0f, 706.0f, 48.0f, 48.0f};
const float guideNameX = 98.0f;
const float guideNameY = 710.0f;
const float tipX = 34.0f;
const float tipY = 770.0f;
const float tipText = 32.0f;
const float tipWidth = 452.0f;
const float tipLine = 36.0f;
const CharacterId guide = CharacterId::Knight;

static Rectangle GetListButton(int row)
{
    return CenteredRect(boardY + firstButtonY + row * buttonGap, lessonButtonWidth, buttonHeight);
}

static const LessonStep &GetStep(const TutorialState &state)
{
    return GetLessons()[state.lesson].steps[state.step];
}

static void StartLesson(TutorialState &state, int number, const Assets &assets)
{
    const Lesson &lesson = GetLessons()[number];
    state = TutorialState{};
    state.lesson = number;
    for (CharacterId id : lesson.heroes)
    {
        HeroState hero = MakeHero(id);
        LearnSpecial(hero, GetSpecialSkills(GetCharacter(id).cardOwner)[0]);
        state.player.heroes.push_back(hero);
    }
    state.battle = std::make_unique<Battle>(state.player, lesson.enemies, std::vector<RelicId>{}, std::random_device{}(), BattleRule::Practice);
    PrepareBattleView(state.view, *state.battle);
    state.view.scene = assets.forest;
}

static ScreenAction UpdateLessonList(TutorialState &state, const Assets &assets)
{
    int count = static_cast<int>(GetLessons().size());
    for (int i = 0; i < count; i++)
    {
        if (IsClicked(GetListButton(i)))
        {
            StartLesson(state, i, assets);
            PlayGameSound(assets.audio, SoundId::Encounter);
            return ScreenAction::None;
        }
    }
    if (IsClicked(GetListButton(count)))
    {
        return ScreenAction::HelpPressed;
    }
    bool leaves = IsKeyPressed(KEY_ESCAPE) || IsClicked(GetListButton(count + 1));
    return leaves ? ScreenAction::BackPressed : ScreenAction::None;
}

static bool IsTeamPlanned(const Battle &battle)
{
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        if (battle.IsHeroAlive(i) && !battle.HasPlan(i))
        {
            return false;
        }
    }
    return true;
}

static bool IsStepDone(const TutorialState &state)
{
    const Battle &battle = *state.battle;
    switch (GetStep(state).goal)
    {
    case LessonGoal::Read:
        return IsClicked(nextButton);
    case LessonGoal::PickSkill:
        return state.view.selectedHero != -1 || state.view.dragging || battle.HasPlan(0);
    case LessonGoal::AimSkill:
        return battle.HasPlan(0);
    case LessonGoal::PlanTeam:
        return IsTeamPlanned(battle);
    case LessonGoal::UseGuard:
        return battle.GetPlan(0).choice == guardChoice;
    case LessonGoal::UseSpecial:
        return battle.GetPlan(0).choice >= firstSpecial || !battle.HasChoice(0, firstSpecial);
    case LessonGoal::EndTurn:
        return battle.GetTurn() > state.stepTurn;
    case LessonGoal::Fight:
        return false;
    }
    return false;
}

static void OpenNextStep(TutorialState &state)
{
    state.step++;
    state.stepTurn = state.battle->GetTurn();
    if (GetStep(state).goal == LessonGoal::UseSpecial)
    {
        state.battle->GainEnergy(energyLimit);
        ShowPanels(state.view, *state.battle);
    }
}

ScreenAction UpdateTutorialScreen(TutorialState &state, const Assets &assets, float deltaTime)
{
    if (!state.battle)
    {
        return UpdateLessonList(state, assets);
    }
    ScreenAction action = UpdateBattleScreen(state.view, *state.battle, assets, deltaTime);
    if (action == ScreenAction::LeaveBattle || (state.view.specialHero == -1 && IsClicked(leaveButton)))
    {
        state = TutorialState{};
        return ScreenAction::None;
    }
    if (!IsPlayingBack(state.view) && !state.battle->IsOver() && IsStepDone(state))
    {
        OpenNextStep(state);
        PlayGameSound(assets.audio, SoundId::Click);
    }
    return ScreenAction::None;
}

static void DrawLessonList(const Assets &assets)
{
    int count = static_cast<int>(GetLessons().size());
    DrawMenuBackdrop(assets);
    DrawBoard(assets, CenteredRect(boardY, boardWidth, boardHeight), "Tutorial");
    for (int i = 0; i < count; i++)
    {
        DrawButton(assets, GetListButton(i), GetLessons()[i].name.c_str(), i == 0);
    }
    DrawButton(assets, GetListButton(count), "Rule book", false);
    DrawButton(assets, GetListButton(count + 1), "Back", false);
}

static void DrawTip(const LessonStep &step, const Assets &assets)
{
    Color color = GetHeroColor(guide);
    DrawPanel(assets, tipPanel);
    DrawEmblemBadge(assets, guide, guideEmblem, color);
    DrawTextLeft(assets.font, GetCharacter(guide).name.c_str(), {guideNameX, guideNameY}, smallText, color);
    DrawTextLinesLeft(assets.font, step.text.c_str(), {tipX, tipY}, tipText, tipWidth, tipLine, textColor);
    if (step.goal == LessonGoal::Read)
    {
        DrawButton(assets, nextButton, "Got it", true);
    }
}

void DrawTutorialScreen(const TutorialState &state, const Assets &assets)
{
    if (!state.battle)
    {
        DrawLessonList(assets);
        return;
    }
    DrawBattleScreen(state.view, *state.battle, assets);
    if (state.view.specialHero != -1)
    {
        return;
    }
    DrawButton(assets, leaveButton, "Leave", false);
    if (!IsPlayingBack(state.view) && !state.battle->IsOver())
    {
        DrawTip(GetStep(state), assets);
    }
}
