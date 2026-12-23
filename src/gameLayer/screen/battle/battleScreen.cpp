#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battleLog.h"
#include "battlePlayback.h"
#include "heroTalk.h"
#include "intentView.h"
#include "matchView.h"
#include "specialView.h"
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

static void SelectPlan(BattleScreenState &state, const Battle &battle, int hero)
{
    const PlannedSkill &plan = battle.GetPlan(hero);
    state.selectedHero = hero;
    state.selectedChoice = plan.choice;
    state.target = plan.target;
    state.targetSlot = plan.slot;
    state.selectedTile = battle.GetGuardSlot(hero);
}

static bool IsPicked(const BattleScreenState &state, const Battle &battle, int hero, int choice)
{
    bool aiming = hero == state.selectedHero && choice == state.selectedChoice;
    return aiming || battle.GetPlan(hero).choice == choice;
}

static void PickChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int hero, int choice, int tile)
{
    if (IsPicked(state, battle, hero, choice))
    {
        ClearPlan(state, battle, assets, hero);
        return;
    }
    if (!battle.CanUse(hero, choice))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    PlannedSkill old = battle.GetPlan(hero);
    battle.ClearChoice(hero);
    state.selectedHero = hero;
    state.selectedChoice = choice;
    state.selectedTile = tile;
    if (old.choice != noChoice && battle.Choose(hero, choice, old.target, old.slot))
    {
        battle.SetGuardSlot(hero, tile);
        ClearSelection(state);
    }
    ShowPanels(state, battle);
    PlayGameSound(assets.audio, choice == guardChoice ? SoundId::Block : SoundId::CardPick);
}

static void SwitchGuard(BattleScreenState &state, Battle &battle, const Assets &assets, int hero, int tile)
{
    if (battle.GetPlan(hero).choice == guardChoice && battle.GetGuardSlot(hero) != tile)
    {
        battle.SetGuardSlot(hero, tile);
        ShowPanels(state, battle);
        return;
    }
    PickChoice(state, battle, assets, hero, guardChoice, tile);
}

static void PlaceChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int target, int slot)
{
    if (!battle.Choose(state.selectedHero, state.selectedChoice, target, slot))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    if (state.selectedChoice == guardChoice)
    {
        battle.SetGuardSlot(state.selectedHero, state.selectedTile);
    }
    ShowPanels(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPlay);
}

static void PickNextChoice(BattleScreenState &state, Battle &battle, const Assets &assets, int hero)
{
    if (!battle.IsHeroAlive(hero))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    const int order[choiceCount] = {0, 1, guardChoice, firstSpecial, firstSpecial + 1, firstSpecial + 2};
    int from = 0;
    for (int i = 0; i < choiceCount; i++)
    {
        from = IsPicked(state, battle, hero, order[i]) ? i + 1 : from;
    }
    for (int i = from; i < choiceCount; i++)
    {
        if (battle.CanUse(hero, order[i]))
        {
            PickChoice(state, battle, assets, hero, order[i], 0);
            return;
        }
    }
    ClearPlan(state, battle, assets, hero);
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

static void MoveAim(BattleScreenState &state, Battle &battle, const Assets &assets, int step)
{
    MoveTarget(state, battle, step);
    if (state.selectedHero != -1)
    {
        PlaceChoice(state, battle, assets, state.target, state.targetSlot);
    }
}

static bool UpdateKeyboard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (IsKeyPressed(KEY_RIGHT))
    {
        MoveAim(state, battle, assets, 1);
        return true;
    }
    if (IsKeyPressed(KEY_LEFT))
    {
        MoveAim(state, battle, assets, -1);
        return true;
    }
    if (IsKeyPressed(KEY_ENTER) && state.selectedHero != -1)
    {
        if (IsAiming(state, battle))
        {
            PlaceChoice(state, battle, assets, state.target, state.targetSlot);
        }
        ClearSelection(state);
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

static void StopHold(BattleScreenState &state)
{
    state.holdHero = -1;
    state.dragging = false;
}

static void UpdateDrag(BattleScreenState &state, Battle &battle, const Assets &assets, int enemy, int slot)
{
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        return;
    }
    int hero = state.holdHero;
    int choice = state.holdChoice;
    StopHold(state);
    if (enemy == -1)
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    state.selectedHero = hero;
    state.selectedChoice = choice;
    state.selectedTile = state.holdTile;
    PlaceChoice(state, battle, assets, enemy, slot);
    ClearSelection(state);
}

static void UpdateHold(BattleScreenState &state, Battle &battle, const Assets &assets, int enemy, int slot, float deltaTime)
{
    if (state.dragging)
    {
        UpdateDrag(state, battle, assets, enemy, slot);
        return;
    }
    int hero = -1;
    int tile = -1;
    bool onTile = GetChoiceUnderMouse(battle, hero, tile);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        state.holdHero = onTile ? hero : -1;
        state.holdTile = tile;
        state.holdChoice = onTile ? GetShownChoice(state, battle, hero, tile) : noChoice;
        state.holdTime = 0.0f;
        return;
    }
    if (state.holdHero == -1)
    {
        return;
    }
    if (hero != state.holdHero || tile != state.holdTile)
    {
        bool usable = battle.CanUse(state.holdHero, state.holdChoice);
        if (!usable || !IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            state.holdHero = -1;
            return;
        }
        state.dragging = true;
        ClearSelection(state);
        PlayGameSound(assets.audio, SoundId::CardPick);
        return;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        state.holdHero = -1;
        PickChoice(state, battle, assets, hero, state.holdChoice, tile);
        return;
    }
    state.holdTime += deltaTime;
    if (state.holdTime >= guardHoldTime)
    {
        state.holdHero = -1;
        SwitchGuard(state, battle, assets, hero, tile);
    }
}

static void ClickActor(BattleScreenState &state, Battle &battle, const Assets &assets, int actor, int slot)
{
    if (IsHero(actor))
    {
        if (battle.HasPlan(GetHeroIndex(actor)))
        {
            SelectPlan(state, battle, GetHeroIndex(actor));
            PlayGameSound(assets.audio, SoundId::CardPick);
        }
        return;
    }
    if (state.selectedHero != -1)
    {
        PlaceChoice(state, battle, assets, actor, slot);
        ClearSelection(state);
    }
}

static void OpenSpecials(BattleScreenState &state, const Assets &assets, int hero)
{
    ClearSelection(state);
    state.holdActor = noActor;
    state.specialHero = hero;
    PlayGameSound(assets.audio, SoundId::Click);
}

static void UpdateSpecials(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        state.specialHero = -1;
        return;
    }
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }
    int hero = state.specialHero;
    int special = GetSpecialUnderMouse();
    if (special != -1 && !battle.CanUse(hero, firstSpecial + special))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    state.specialHero = -1;
    if (special != -1)
    {
        PickChoice(state, battle, assets, hero, firstSpecial + special, specialTile);
    }
}

static void UpdateActorHold(BattleScreenState &state, Battle &battle, const Assets &assets, int enemy, int slot, float deltaTime)
{
    int hero = GetHeroUnderMouse(battle);
    int actor = enemy;
    if (enemy == -1)
    {
        actor = hero == -1 ? noActor : GetHeroActor(hero);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        state.holdActor = actor;
        state.holdActorTime = 0.0f;
        state.holdFace = GetFaceUnderMouse(battle) != -1;
        return;
    }
    if (state.holdActor == noActor)
    {
        return;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        state.holdActorTime += deltaTime;
        if (state.holdFace && actor != state.holdActor)
        {
            state.holdActor = noActor;
        }
        else if (state.holdFace && state.holdActorTime >= guardHoldTime)
        {
            OpenSpecials(state, assets, hero);
        }
        return;
    }
    bool quick = state.holdActorTime < infoHoldTime && actor == state.holdActor;
    state.holdActor = noActor;
    if (quick)
    {
        ClickActor(state, battle, assets, actor, slot);
    }
}

static void UpdateMouse(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime)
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
    else if (enemy == -1 && state.selectedHero != -1 && battle.HasPlan(state.selectedHero))
    {
        SelectPlan(state, battle, state.selectedHero);
    }
    UpdateHold(state, battle, assets, enemy, slot, deltaTime);
    UpdateActorHold(state, battle, assets, enemy, slot, deltaTime);
}

static void EndTurn(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    ShowPanels(state, battle);
    ClearSelection(state);
    battle.EndPlayerTurn();
    StartRush(state);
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
    state.specialShow = MoveToward(state.specialShow, IsChoosingSpecial(state) ? 1.0f : 0.0f, deltaTime / specialFadeTime);
    if (IsPlayingBack(state))
    {
        StopHold(state);
        state.holdActor = noActor;
        state.specialHero = -1;
        return ScreenAction::None;
    }

    if (battle.IsOver())
    {
        bool leaves = IsKeyPressed(KEY_ENTER) || IsClicked(GetContinueButton());
        return leaves ? ScreenAction::LeaveBattle : ScreenAction::None;
    }
    if (IsChoosingSpecial(state))
    {
        UpdateSpecials(state, battle, assets);
        return ScreenAction::None;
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
        StopHold(state);
        return ScreenAction::None;
    }
    if (!UpdateKeyboard(state, battle, assets))
    {
        UpdateMouse(state, battle, assets, deltaTime);
    }
    return ScreenAction::None;
}
