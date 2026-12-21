#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battleLog.h"
#include "battlePlayback.h"
#include "handMotion.h"
#include "heroTalk.h"
#include "cards/cardDatabase.h"
#include "screen/ui/widget.h"

const int selectKeyCount = 9;
const float refuseLength = 0.35f;
const float tiredLength = 1.2f;
const float cardGoalRise = 220.0f;
const float cardGoalLeft = 84.0f;

static Vector2 GetThrowGoal(const Battle &battle, const Card &card, int target)
{
    int slots = battle.GetEnemySlots();
    Vector2 feet = GetActorFeet(playerActor, slots);
    if (card.target == Target::SingleEnemy)
    {
        feet = GetActorFeet(target, slots);
    }
    else if (card.target == Target::AllEnemies)
    {
        feet = GetActorFeet(slots / 2, slots);
    }
    return {feet.x - cardGoalLeft, feet.y - cardGoalRise};
}

static void RefuseCard(BattleScreenState &state, const Battle &battle, const Assets &assets, int index)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[index]);
    state.selectedCard = -1;
    state.refusedCard = index;
    state.refuseTime = refuseLength;
    state.tiredTime = card.cost > battle.GetEnergy() ? tiredLength : 0.0f;
    ShowHeroMood(state, Mood::Tired);
    PlayGameSound(assets.audio, SoundId::Denied);
}

static int NextLivingEnemy(const Battle &battle, int from, int step)
{
    int count = static_cast<int>(battle.GetEnemies().size());
    int index = from;
    for (int tries = 0; tries < count; tries++)
    {
        index += step;
        if (index < 0)
        {
            index = count - 1;
        }
        if (index >= count)
        {
            index = 0;
        }
        if (battle.IsEnemyAlive(index))
        {
            return index;
        }
    }
    return from;
}

static void PlaySelectedCard(BattleScreenState &state, Battle &battle, const Assets &assets, int target)
{
    int index = state.selectedCard;
    DeckCard id = battle.GetDeck().GetHand()[index];
    const Card &card = GetCard(id);
    if (!battle.PlayCard(index, target))
    {
        return;
    }
    ThrowCard(state, id, index, GetThrowGoal(battle, card, target));
    ShoutCardName(state, card);
    ShowResources(state, battle);
    LogBattle(battle, TextFormat("PlayCard %s", card.name.c_str()));
    PlayGameSound(assets.audio, SoundId::CardPlay);
    state.selectedCard = -1;
}

static void ClickCard(BattleScreenState &state, Battle &battle, const Assets &assets, int card)
{
    if (!battle.CanPlayCard(card, state.target))
    {
        RefuseCard(state, battle, assets, card);
        return;
    }
    if (GetCard(battle.GetDeck().GetHand()[card]).target != Target::Self)
    {
        state.selectedCard = card == state.selectedCard ? -1 : card;
        PlayGameSound(assets.audio, SoundId::CardPick);
        return;
    }
    state.selectedCard = card;
    PlaySelectedCard(state, battle, assets, -1);
    state.selectedCard = -1;
}

static void ClickBattlefield(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    int enemy = GetEnemyUnderMouse(battle);

    switch (card.target)
    {
    case Target::SingleEnemy:
        if (enemy != -1)
        {
            PlaySelectedCard(state, battle, assets, enemy);
        }
        break;
    case Target::AllEnemies:
        if (enemy != -1)
        {
            PlaySelectedCard(state, battle, assets, -1);
        }
        break;
    case Target::Self:
        break;
    }
}

static void ConfirmSelectedCard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (state.selectedCard == -1)
    {
        return;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    PlaySelectedCard(state, battle, assets, card.target == Target::SingleEnemy ? state.target : -1);
}

static bool UpdateKeyboard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (IsKeyPressed(KEY_RIGHT))
    {
        state.target = NextLivingEnemy(battle, state.target, 1);
        return true;
    }
    if (IsKeyPressed(KEY_LEFT))
    {
        state.target = NextLivingEnemy(battle, state.target, -1);
        return true;
    }
    if (IsKeyPressed(KEY_ENTER))
    {
        ConfirmSelectedCard(state, battle, assets);
        return true;
    }

    int handCount = static_cast<int>(battle.GetDeck().GetHand().size());
    for (int i = 0; i < selectKeyCount && i < handCount; i++)
    {
        if (IsKeyPressed(KEY_ONE + i))
        {
            ClickCard(state, battle, assets, i);
            return true;
        }
    }
    return false;
}

static void UpdateMouse(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    Vector2 delta = GetMouseDelta();
    int enemy = GetEnemyUnderMouse(battle);
    if (enemy != -1 && (delta.x != 0.0f || delta.y != 0.0f))
    {
        state.target = enemy;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }

    int card = GetCardUnderMouse(static_cast<int>(state.hand.size()));
    if (card != -1)
    {
        ClickCard(state, battle, assets, card);
    }
    else if (state.selectedCard != -1)
    {
        ClickBattlefield(state, battle, assets);
    }
}

ScreenAction UpdateBattleScreen(BattleScreenState &state, Battle &battle, const Assets &assets, float deltaTime)
{
    if (IsEntering(state) && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER)))
    {
        FinishEntrance(state);
        return ScreenAction::None;
    }
    UpdatePlayback(state, battle, assets, deltaTime);
    UpdateHand(state, battle, assets, deltaTime);
    UpdateHeroTalk(state, deltaTime);
    if (!battle.IsEnemyAlive(state.target))
    {
        state.target = NextLivingEnemy(battle, state.target, 1);
    }
    if (IsPlayingBack(state))
    {
        return ScreenAction::None;
    }

    if (battle.GetResult() != BattleResult::InProgress)
    {
        if (IsKeyPressed(KEY_ENTER) || IsClicked(GetContinueButton()))
        {
            return ScreenAction::LeaveBattle;
        }
        return ScreenAction::None;
    }

    if (IsKeyPressed(KEY_E) || IsClicked(GetEndTurnButton()))
    {
        ThrowWholeHand(state, battle);
        battle.EndPlayerTurn();
        PlayGameSound(assets.audio, SoundId::Click);
        state.selectedCard = -1;
        LogBattle(battle, "EndTurn");
        return ScreenAction::None;
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        state.selectedCard = -1;
        return ScreenAction::None;
    }

    if (UpdateKeyboard(state, battle, assets))
    {
        return ScreenAction::None;
    }
    UpdateMouse(state, battle, assets);
    return ScreenAction::None;
}
