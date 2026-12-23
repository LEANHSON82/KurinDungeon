#include <algorithm>
#include <raylib.h>
#include "battleScreen.h"
#include "battleLayout.h"
#include "battleLog.h"
#include "battlePlayback.h"
#include "emotionView.h"
#include "handMotion.h"
#include "heroTalk.h"
#include "intentView.h"
#include "planView.h"
#include "cards/cardDatabase.h"
#include "screen/cardView.h"
#include "screen/ui/widget.h"

const int selectKeyCount = 9;
const float refuseLength = 0.35f;
const float tiredLength = 1.2f;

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

static void SwitchHero(BattleScreenState &state, Battle &battle, const Assets &assets, int hero)
{
    if (hero == battle.GetHandHero() || !battle.IsHeroAlive(hero) || !battle.SelectHero(hero))
    {
        return;
    }
    state.selectedCard = -1;
    state.hand.clear();
    ShowResources(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPick);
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

static void AimAtFreeSkill(BattleScreenState &state, const Battle &battle, int card)
{
    if (battle.CanPlayCard(card, state.target, state.targetSlot))
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        for (int slot = 0; slot < CountSkills(battle.GetEnemies()[i]); slot++)
        {
            if (battle.CanPlayCard(card, i, slot))
            {
                state.target = i;
                state.targetSlot = slot;
                return;
            }
        }
    }
}

static void PlaySelectedCard(BattleScreenState &state, Battle &battle, const Assets &assets, int target, int slot)
{
    int index = state.selectedCard;
    DeckCard id = battle.GetDeck().GetHand()[index];
    const Card &card = GetCard(id);
    int heroSlot = -1;
    if (battle.TakesSkill(card))
    {
        heroSlot = GetChosenHeroSlot(state, battle, card.target == Target::AllEnemies ? -1 : target, slot);
    }
    if (!battle.PlayCard(index, target, slot, heroSlot))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    int placed = static_cast<int>(battle.GetPlan().size()) - 1;
    for (int i = 0; i < static_cast<int>(battle.GetPlan().size()); i++)
    {
        const PlannedCard &planned = battle.GetPlan()[i];
        if (planned.card == id && planned.heroSlot == heroSlot)
        {
            placed = i;
        }
    }
    Rectangle dock = GetDockRect(state, battle, assets, placed);
    ThrowCard(state, id, index, {dock.x + dock.width / 2.0f - cardWidth / 2.0f, dock.y + dock.height / 2.0f - cardHeight / 2.0f});
    ShowResources(state, battle);
    LogBattle(battle, TextFormat("PlayCard %s", card.name.c_str()));
    PlayGameSound(assets.audio, SoundId::CardPlay);
    state.selectedCard = -1;
}

static void ClickCard(BattleScreenState &state, Battle &battle, const Assets &assets, int card)
{
    if (!CanPlaySomewhere(battle, card))
    {
        RefuseCard(state, battle, assets, card);
        return;
    }
    const Card &clicked = GetCard(battle.GetDeck().GetHand()[card]);
    if (battle.TakesSkill(clicked))
    {
        state.selectedCard = card == state.selectedCard ? -1 : card;
        AimAtFreeSkill(state, battle, card);
        PlayGameSound(assets.audio, SoundId::CardPick);
        return;
    }
    state.selectedCard = card;
    PlaySelectedCard(state, battle, assets, -1, 0);
    state.selectedCard = -1;
}

static void ClickBattlefield(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    int enemy = GetEnemyUnderMouse(battle);
    int slot = 0;
    bool onSkill = GetSkillUnderMouse(state, battle, assets, enemy, slot);
    if (enemy == -1)
    {
        return;
    }
    if (card.target == Target::AllEnemies)
    {
        PlaySelectedCard(state, battle, assets, -1, 0);
        return;
    }
    if (!onSkill)
    {
        slot = enemy == state.target ? state.targetSlot : 0;
    }
    PlaySelectedCard(state, battle, assets, enemy, slot);
}

static void TakeBackCard(BattleScreenState &state, Battle &battle, const Assets &assets, int row)
{
    if (!battle.TakeBack(row))
    {
        PlayGameSound(assets.audio, SoundId::Denied);
        return;
    }
    state.selectedCard = -1;
    ShowResources(state, battle);
    PlayGameSound(assets.audio, SoundId::CardPick);
}

static void TakeBackLastCard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    for (int i = static_cast<int>(battle.GetPlan().size()) - 1; i >= 0; i--)
    {
        if (!battle.GetPlan()[i].locked)
        {
            TakeBackCard(state, battle, assets, i);
            return;
        }
    }
}

static void ConfirmSelectedCard(BattleScreenState &state, Battle &battle, const Assets &assets)
{
    if (state.selectedCard == -1)
    {
        return;
    }
    const Card &card = GetCard(battle.GetDeck().GetHand()[state.selectedCard]);
    PlaySelectedCard(state, battle, assets, NeedsSkill(battle, card) ? state.target : -1, state.targetSlot);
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
    if (IsKeyPressed(KEY_ENTER))
    {
        ConfirmSelectedCard(state, battle, assets);
        return true;
    }
    if (IsKeyPressed(KEY_TAB))
    {
        int count = battle.GetHeroCount();
        for (int step = 1; step < count; step++)
        {
            int hero = (battle.GetHandHero() + step) % count;
            if (battle.IsHeroAlive(hero))
            {
                SwitchHero(state, battle, assets, hero);
                break;
            }
        }
        return true;
    }
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        TakeBackLastCard(state, battle, assets);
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
    int slot = 0;
    bool onSkill = GetSkillUnderMouse(state, battle, assets, enemy, slot);
    if (enemy != -1 && (delta.x != 0.0f || delta.y != 0.0f))
    {
        state.targetSlot = onSkill ? slot : (enemy == state.target ? state.targetSlot : 0);
        state.target = enemy;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return;
    }

    int row = GetPlanUnderMouse(state, battle, assets);
    if (row != -1)
    {
        TakeBackCard(state, battle, assets, row);
        return;
    }

    int heroSlot = GetHeroSlotUnderMouse(state, battle, assets);
    if (heroSlot != -1)
    {
        SwitchHero(state, battle, assets, battle.GetSlotHero(heroSlot));
        state.chosenSlot = heroSlot;
        return;
    }
    int hero = GetHeroUnderMouse(battle);
    if (hero != -1)
    {
        SwitchHero(state, battle, assets, hero);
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
    UpdatePlayback(state, battle, assets, deltaTime);
    UpdateHand(state, battle, assets, deltaTime);
    UpdateHeroTalk(state, deltaTime);
    if (!battle.IsEnemyAlive(state.target))
    {
        state.target = NextLivingEnemy(battle, state.target, 1);
        state.targetSlot = 0;
    }
    if (battle.IsEnemyAlive(state.target) && state.targetSlot >= CountSkills(battle.GetEnemies()[state.target]))
    {
        state.targetSlot = 0;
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

    if (battle.IsChoosingEmotion())
    {
        int picked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? GetEmotionUnderMouse(battle) : -1;
        for (int i = 0; i < static_cast<int>(battle.GetEmotionChoices().size()); i++)
        {
            picked = IsKeyPressed(KEY_ONE + i) ? i : picked;
        }
        if (picked != -1 && battle.ChooseEmotion(picked))
        {
            state.hand.clear();
            ShowResources(state, battle);
            PlayGameSound(assets.audio, SoundId::CardPick);
        }
        return ScreenAction::None;
    }

    if (IsKeyPressed(KEY_E) || IsClicked(GetEndTurnButton()))
    {
        state.shownPlan = battle.GetPlan();
        state.shownSpeeds = battle.GetHeroSpeeds();
        state.shownSlotHeroes = battle.GetSlotHeroes();
        state.chosenSlot = -1;
        state.activePlan = -1;
        state.shownDone.assign(state.shownPlan.size(), false);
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
