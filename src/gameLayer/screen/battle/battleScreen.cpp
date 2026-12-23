#include <algorithm>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battleLog.h"
#include "battlePlayback.h"
#include "heroTalk.h"
#include "intentView.h"
#include "planView.h"
#include "combat/autoPlan.h"
#include "screen/ui/widget.h"

static void ClearSelection(BattleScreenState &state)
{
    state.selectedHero = -1;
    state.selectedChoice = -1;
}

static int NextLivingEnemy(const Battle &battle, int from, int step)
{
    int count = static_cast<int>(battle.GetEnemies().size());
    int index = from;
    for (int tries = 0; tries < count; tries++)
    {
        index = (index + step + count) % count;
        if (battle.IsEnemyAlive(index))
        {
            return index;
        }
    }
    return from;
}

static void MoveTarget(BattleScreenState &state, const Battle &battle, int step)
{
    int slot = state.targetSlot + step;
    if (slot >= 0 && slot < CountSkills(battle.GetEnemies()[state.target]))
    {
        state.targetSlot = slot;
        return;
    }
    state.target = NextLivingEnemy(battle, state.target, step);
    state.targetSlot = step > 0 ? 0 : CountSkills(battle.GetEnemies()[state.target]) - 1;
}

static void KeepTargetAlive(BattleScreenState &state, const Battle &battle)
{
    if (!battle.IsEnemyAlive(state.target))
    {
        state.target = NextLivingEnemy(battle, state.target, 1);
        state.targetSlot = 0;
    }
    if (battle.IsEnemyAlive(state.target) && state.targetSlot >= CountSkills(battle.GetEnemies()[state.target]))
    {
        state.targetSlot = 0;
    }
}

static void ClearPlan(BattleScreenState &state, Battle &battle, const Assets &assets, int hero)
{
    battle.ClearChoice(hero);
    ClearSelection(state);
    ShowPanels(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPick);
}

static void PickChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int hero, int choice)
{
    if (battle.GetPlan(hero).choice == choice)
    {
        ClearPlan(state, battle, assets, hero);
        return;
    }
    if (!battle.CanUse(hero, choice))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    bool again = state.selectedHero == hero && state.selectedChoice == choice;
    ClearSelection(state);
    if (!again)
    {
        state.selectedHero = hero;
        state.selectedChoice = choice;
    }
    PlayGameSound(assets.audio, SoundId::CardPick);
}

static void PlaceChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int target, int slot)
{
    if (!battle.Choose(state.selectedHero, state.selectedChoice, target, slot))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    ClearSelection(state);
    ShowPanels(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPlay);
}

static void PickNextChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int hero)
{
    int from = state.selectedHero == hero ? state.selectedChoice + 1 : 0;
    for (int i = from; i < choiceCount; i++)
    {
        if (battle.CanUse(hero, i))
        {
            ClearSelection(state);
            state.selectedHero = hero;
            state.selectedChoice = i;
            PlayGameSound(assets.audio, SoundId::CardPick);
            return;
        }
    }
    ClearSelection(state);
}

static void ClearLastPlan(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    for (int i = battle.GetHeroCount() - 1; i >= 0; i--)
    {
        if (battle.HasPlan(i))
        {
            ClearPlan(state, battle, assets, i);
            return;
        }
    }
}

static bool UpdateKeyboard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (IsKeyPressed(KEY_RIGHT))
    {
        MoveTarget(state, battle, 1);
        return true;
    }
    if (IsKeyPressed(KEY_LEFT))
    {
        MoveTarget(state, battle, -1);
        return true;
    }
    if (IsKeyPressed(KEY_ENTER) && state.selectedHero != -1)
    {
        PlaceChoice(state, battle, assets, state.target, state.targetSlot);
        return true;
    }
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        ClearLastPlan(state, battle, assets);
        return true;
    }
    for (int i = 0; i < battle.GetHeroCount(); i++)
    {
        if (IsKeyPressed(KEY_ONE + i))
        {
            PickNextChoice(state, battle, assets, i);
            return true;
        }
    }
    return false;
}

static void UpdateMouse(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    Vector2 delta = GetMouseDelta();
    int enemy = GetEnemyUnderMouse(battle);
    int slot = 0;
    bool onSkill = GetSkillUnderMouse(state, battle, assets, enemy, slot);
    if (!onSkill && enemy != -1)
    {
        slot = enemy == state.target ? state.targetSlot : 0;
    }
    if (enemy != -1 && (delta.x != 0.0f || delta.y != 0.0f))
    {
        state.target = enemy;
        state.targetSlot = slot;
    }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }

    int hero = -1;
    int choice = -1;
    if (GetChoiceUnderMouse(battle, hero, choice))
    {
        PickChoice(state, battle, assets, hero, choice);
        return;
    }
    if (enemy != -1 && state.selectedHero != -1)
    {
        PlaceChoice(state, battle, assets, enemy, slot);
        return;
    }
    int planned = GetPlanUnderMouse(state, battle, assets);
    if (planned != -1 && battle.HasPlan(planned))
    {
        ClearPlan(state, battle, assets, planned);
    }
}

static void EndTurn(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    ShowPanels(state, battle);
    ClearSelection(state);
    battle.EndPlayerTurn();
    PlayGameSound(assets.audio, SoundId::Click);
    LogBattle(battle, "EndTurn");
}

static void AutoPlan(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    PlanTurn(battle);
    ClearSelection(state);
    ShowPanels(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPlay);
}

ScreenAction UpdateBattleScreen(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime)
{
    UpdatePlayback(state, battle, assets, deltaTime);
    UpdateHeroTalk(state, deltaTime);
    KeepTargetAlive(state, battle);
    if (IsPlayingBack(state))
    {
        return ScreenAction::None;
    }

    if (battle.IsOver())
    {
        bool leaves = IsKeyPressed(KEY_ENTER) || IsClicked(GetContinueButton());
        return leaves ? ScreenAction::LeaveBattle : ScreenAction::None;
    }
    if (IsKeyPressed(KEY_E) || IsClicked(GetEndTurnButton()))
    {
        EndTurn(state, battle, assets);
        return ScreenAction::None;
    }
    if (IsKeyPressed(KEY_A) || IsClicked(GetAutoButton()))
    {
        AutoPlan(state, battle, assets);
        return ScreenAction::None;
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        ClearSelection(state);
        return ScreenAction::None;
    }
    if (!UpdateKeyboard(state, battle, assets))
    {
        UpdateMouse(state, battle, assets);
    }
    return ScreenAction::None;
}
