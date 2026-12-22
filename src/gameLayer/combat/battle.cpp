#include "battle.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/damage.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "relics/relicDatabase.h"

Battle::Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
               BattleRule battleRule, bool hardMode)
    : player(playerState), relics(relicIds), hard(hardMode), rng(seed), rule(battleRule)
{
    int neededSlots = 0;
    for (EnemyId id : enemyIds)
    {
        neededSlots += std::max(1, GetEnemyDefinition(id).splitCount);
        enemies.push_back(MakeEnemy(id));
        if (rule == BattleRule::StrongEnemies)
        {
            enemies.back().status.strength += strongEnemyStrength;
        }
        if (AddsEnemies(id))
        {
            enemySlots = maxEnemies;
        }
    }
    enemySlots = std::max(enemySlots, neededSlots);

    StaggerCopies();
    deck.Init(player.masterDeck, seed);
    ChooseEnemyIntents();
    StartPlayerTurn();
    TriggerRelics(RelicTrigger::BattleStart);
    CheckResult();
}

void Battle::StartPlayerTurn()
{
    attacksThisTurn = 0;
    skillsThisTurn = 0;
    if (!clashes || turn == 1)
    {
        energy += startingEnergy + nextEnergy;
    }
    else
    {
        energy = refill ? std::max(energy, GetMaxEnergy()) : std::max(energy, std::min(GetMaxEnergy(), energy + lightRegen));
        energy += nextEnergy;
    }
    refill = false;
    RollSpeeds();
    guardedThisTurn = 0;
    guardWins = 0;
    if (playerStatus.fortress == 0)
    {
        playerBlock = HasRelic(RelicId::Anchor) ? std::min(playerBlock, anchorBlock) : 0;
        int kept = HasRelic(RelicId::Anchor) ? anchorDice : 0;
        if (static_cast<int>(heldDice.size()) > kept)
        {
            heldDice.resize(kept);
        }
    }
    DrawCards(GetTurnDraw() + nextDraw);
    for (DeckCard card : nextCards)
    {
        deck.AddToHand(card);
    }
    nextCards.clear();
    nextDraw = 0;
    nextEnergy = 0;
    TriggerRelics(RelicTrigger::TurnStart);
    TriggerSmolder();
    if (turn == 3)
    {
        TriggerRelics(RelicTrigger::ThirdTurn);
    }
}

bool Battle::HasRelic(RelicId id) const
{
    return std::find(relics.begin(), relics.end(), id) != relics.end();
}

int Battle::PickRandomEnemy()
{
    std::vector<int> alive;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            alive.push_back(i);
        }
    }
    if (alive.empty())
    {
        return -1;
    }
    std::uniform_int_distribution<int> pick(0, static_cast<int>(alive.size()) - 1);
    return alive[pick(rng)];
}

int Battle::CountSpeedSlots() const
{
    return speedSlots + (emotion >= emotionSlotLevel ? 1 : 0);
}

void Battle::RollSpeeds()
{
    heroSpeeds.clear();
    const DiceRange bands[speedSlots] = {{4, speedHigh}, {3, 5}, {speedLow, 3}};
    for (int i = 0; i < CountSpeedSlots(); i++)
    {
        heroSpeeds.push_back(RollDie(i < speedSlots ? bands[i] : DiceRange{speedLow, speedHigh}));
    }
    std::sort(heroSpeeds.begin(), heroSpeeds.end(), std::greater<int>());
}

int Battle::GetMaxEnergy() const
{
    return std::min(maxLight, startingEnergy + emotion) + (HasRelic(RelicId::MagicBattery) ? batteryEnergy : 0);
}

int Battle::GetEmotionNeed() const
{
    const int needs[maxEmotion] = {3, 3, 5, 7, 9};
    return emotion < maxEmotion ? needs[emotion] : 0;
}

void Battle::Feel(int mine, int theirs)
{
    emotionPoints += mine != theirs ? 1 : 0;
}

void Battle::RaiseEmotion()
{
    while (emotion < maxEmotion && emotionPoints >= GetEmotionNeed())
    {
        emotionPoints -= GetEmotionNeed();
        emotion++;
        refill = true;
    }
}

bool Battle::IsHeroSlotFree(int heroSlot) const
{
    if (heroSlot < 0 || heroSlot >= static_cast<int>(heroSpeeds.size()))
    {
        return false;
    }
    for (const PlannedCard &planned : plan)
    {
        if (planned.heroSlot == heroSlot)
        {
            return false;
        }
    }
    return true;
}

bool Battle::Meets(int heroSlot, int enemyIndex, int slot) const
{
    if (!CanClash(enemyIndex, slot) || heroSlot < 0 || heroSlot >= static_cast<int>(heroSpeeds.size()))
    {
        return false;
    }
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    return skill.aim == heroSlot || heroSpeeds[heroSlot] > skill.speed;
}

int Battle::GetClasher(int enemyIndex, int slot) const
{
    int best = -1;
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        const PlannedCard &planned = plan[i];
        bool aims = enemyIndex < static_cast<int>(planned.slots.size()) && planned.slots[enemyIndex] == slot;
        if (aims && Meets(planned.heroSlot, enemyIndex, slot) && (best == -1 || planned.heroSlot < plan[best].heroSlot))
        {
            best = i;
        }
    }
    return best;
}

bool Battle::CanTakeClash(int heroSlot, int enemyIndex, int slot) const
{
    int clasher = GetClasher(enemyIndex, slot);
    return Meets(heroSlot, enemyIndex, slot) && (clasher == -1 || heroSlot < plan[clasher].heroSlot);
}

bool Battle::WillClash(int enemyIndex, int slot) const
{
    return GetClasher(enemyIndex, slot) != -1;
}

int Battle::GetAimedSkill(int heroSlot, int enemyIndex) const
{
    if (!IsEnemyAlive(enemyIndex))
    {
        return -1;
    }
    int count = CountSkills(enemies[enemyIndex]);
    for (int slot = 0; slot < count; slot++)
    {
        if (CanClash(enemyIndex, slot) && GetSkill(enemies[enemyIndex], slot).aim == heroSlot)
        {
            return slot;
        }
    }
    for (int slot = 0; slot < count; slot++)
    {
        if (Meets(heroSlot, enemyIndex, slot))
        {
            return slot;
        }
    }
    return 0;
}

int Battle::PickHeroSlot(int enemyIndex, int slot) const
{
    int count = static_cast<int>(heroSpeeds.size());
    int slowest = -1;
    int fastest = -1;
    for (int i = 0; i < count; i++)
    {
        if (IsHeroSlotFree(i))
        {
            slowest = i;
            fastest = fastest == -1 ? i : fastest;
        }
    }
    if (enemyIndex == -1)
    {
        return fastest;
    }
    if (!CanClash(enemyIndex, slot))
    {
        return slowest;
    }
    if (IsHeroSlotFree(GetSkill(enemies[enemyIndex], slot).aim))
    {
        return GetSkill(enemies[enemyIndex], slot).aim;
    }
    for (int i = count - 1; i >= 0; i--)
    {
        if (IsHeroSlotFree(i) && Meets(i, enemyIndex, slot))
        {
            return i;
        }
    }
    return slowest;
}

int Battle::GetTurnDraw() const
{
    if (!clashes || turn == 1)
    {
        return handSize;
    }
    int room = maxHand - static_cast<int>(deck.GetHand().size());
    return std::max(0, std::min(drawPerTurn, room));
}

bool Battle::MarkOnce(std::vector<bool> &marks, int enemyIndex)
{
    if (!clashes || !playingCard || enemyIndex < 0 || enemyIndex >= static_cast<int>(marks.size()))
    {
        return true;
    }
    bool first = !marks[enemyIndex];
    marks[enemyIndex] = true;
    return first;
}

void Battle::DrawCards(int count)
{
    if (resolving)
    {
        nextDraw += count;
        return;
    }
    int before = deck.GetReshuffles();
    deck.DrawCards(count);
    if (deck.GetReshuffles() > before)
    {
        TriggerRelics(RelicTrigger::DeckShuffled);
    }
}

void Battle::OnPlayerHurt()
{
    if (player.hp == 0)
    {
        return;
    }
    if (!wasHurt)
    {
        wasHurt = true;
        TriggerRelics(RelicTrigger::FirstHpLoss);
    }
    if (!enemyTurn)
    {
        TriggerRelics(RelicTrigger::HpLostOnTurn);
    }
}

void Battle::OnEnemyKilled(int enemyIndex)
{
    int poison = enemies[enemyIndex].status.poison;
    if (poison > 0 && HasRelic(RelicId::VenomJar))
    {
        int next = PickRandomEnemy();
        if (next != -1)
        {
            ApplyStatus(playerActor, next, StatusType::Poison, poison);
        }
    }
    TriggerRelics(RelicTrigger::EnemyKilled);
}

void Battle::TriggerRelics(RelicTrigger trigger, int count)
{
    for (RelicId id : relics)
    {
        const Relic &relic = GetRelic(id);
        if (relic.trigger != trigger || count % relic.every != 0)
        {
            continue;
        }

        ApplyEffectToPlayer(relic.effect, relic.target);
        if (relic.target == Target::AllEnemies)
        {
            for (int i = 0; i < static_cast<int>(enemies.size()); i++)
            {
                ApplyEffectToEnemy(relic.effect, i);
            }
        }
        if (relic.target == Target::SingleEnemy)
        {
            ApplyEffectToEnemy(relic.effect, PickRandomEnemy());
        }
    }
}

void Battle::TriggerRadiance()
{
    bool ready = clashes ? guardWins > 0 : playerBlock >= radianceBlock;
    if (playerStatus.radiance == 0 || !ready)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        LoseHp(i, playerStatus.radiance);
    }
    CheckResult();
}

void Battle::TriggerRhythm()
{
    if (attacksThisTurn % rhythmAttacks == 0)
    {
        DrawCards(playerStatus.rhythm);
    }
}

void Battle::TriggerCinders()
{
    int target = PickRandomEnemy();
    if (playerStatus.cinders == 0 || target == -1)
    {
        return;
    }
    LoseHp(target, playerStatus.cinders);
    CheckResult();
}

void Battle::TriggerSmolder()
{
    if (playerStatus.smolder == 0)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            ApplyStatus(playerActor, i, StatusType::Burn, playerStatus.smolder);
        }
    }
}

bool Battle::IsEnemyAlive(int index) const
{
    return index >= 0 && index < static_cast<int>(enemies.size()) && enemies[index].hp > 0;
}

const Statuses &Battle::GetStatuses(int actor) const
{
    if (actor == playerActor)
    {
        return playerStatus;
    }
    return enemies[actor].status;
}

int Battle::ModifyDamage(int source, int target, int base) const
{
    return ::ModifyDamage(base, GetStatuses(source), GetStatuses(target));
}

int &Battle::EditHp(int actor)
{
    return actor == playerActor ? player.hp : enemies[actor].hp;
}

int &Battle::EditBlock(int actor)
{
    return actor == playerActor ? playerBlock : enemies[actor].block;
}

Statuses &Battle::EditStatuses(int actor)
{
    return actor == playerActor ? playerStatus : enemies[actor].status;
}

bool Battle::CanPlayCard(int handIndex, int targetIndex, int slot, int heroSlot) const
{
    if (IsOver() || !deck.IsValidHandIndex(handIndex))
    {
        return false;
    }

    const Card &card = GetCard(deck.GetHand()[handIndex]);
    if (rule == BattleRule::NoSkills && card.kind == CardKind::Skill && (!clashes || CountBlockDice(card) == 0))
    {
        return false;
    }
    if (card.target == Target::SingleEnemy && !IsEnemyAlive(targetIndex))
    {
        return false;
    }
    if (!IsFree(card, targetIndex, slot))
    {
        return false;
    }
    if (TakesSkill(card) && (heroSlot == -1 ? PickHeroSlot(-1, 0) == -1 : !IsHeroSlotFree(heroSlot)))
    {
        return false;
    }

    return card.cost == costX || energy >= card.cost;
}

std::vector<int> Battle::GetTargets(const Card &card, int targetIndex) const
{
    std::vector<int> targets;
    switch (card.target)
    {
    case Target::Self:
        break;
    case Target::SingleEnemy:
        targets.push_back(targetIndex);
        break;
    case Target::AllEnemies:
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            if (IsEnemyAlive(i))
            {
                targets.push_back(i);
            }
        }
        break;
    }
    return targets;
}

void Battle::ApplyEffectToPlayer(const Effect &effect, Target target)
{
    switch (effect.type)
    {
    case EffectType::Damage:
        break;
    case EffectType::Block:
        RollBlock(effect.value);
        break;
    case EffectType::Evade:
        RollEvade(effect.value);
        break;
    case EffectType::Counter:
        if (clashes)
        {
            StoreDie(true, effect.value + rollBonus);
        }
        else
        {
            GainBlock(playerActor, playerActor, effect.value);
        }
        break;
    case EffectType::BoostNextDie:
        if (HasLanded(planTarget))
        {
            dieBonus += effect.value;
        }
        break;
    case EffectType::FastBoost:
        dieBonus += playingSlot == 0 ? effect.value : 0;
        break;
    case EffectType::SlowBoost:
        dieBonus += playingSlot != -1 && playingSlot == CountSpeedSlots() - 1 ? effect.value : 0;
        break;
    case EffectType::WinDraw:
        DrawCards(wonClash ? effect.value : 0);
        break;
    case EffectType::DrawCards:
        DrawCards(effect.value);
        break;
    case EffectType::GainEnergy:
        energy += effect.value;
        break;
    case EffectType::LoseHp:
        LoseHp(playerActor, effect.value);
        break;
    case EffectType::ApplyStatus:
        if (target == Target::Self)
        {
            ApplyStatus(playerActor, playerActor, effect.status, effect.value);
        }
        break;
    case EffectType::Heal:
        HealPlayer(effect.value);
        break;
    case EffectType::AddCard:
        for (int i = 0; i < effect.value; i++)
        {
            if (resolving)
            {
                nextCards.push_back({effect.card, false});
            }
            else
            {
                deck.AddToHand({effect.card, false});
            }
        }
        break;
    case EffectType::GainGold:
    case EffectType::DamageFromBurn:
    case EffectType::DoublePoison:
    case EffectType::DamageFromThorns:
    case EffectType::DamagePerAttack:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        break;
    }
}

void Battle::ApplyEffectToEnemy(const Effect &effect, int enemyIndex)
{
    if (!IsEnemyAlive(enemyIndex))
    {
        return;
    }

    if (effect.type == EffectType::Damage)
    {
        HitEnemy(enemyIndex, effect.value);
    }
    else if (effect.type == EffectType::DamageFromBurn)
    {
        HitEnemy(enemyIndex, enemies[enemyIndex].status.burn);
    }
    else if (effect.type == EffectType::DamageFromThorns && playerStatus.thorns > 0)
    {
        HitEnemy(enemyIndex, playerStatus.thorns);
    }
    else if (effect.type == EffectType::DamagePerAttack)
    {
        HitEnemy(enemyIndex, effect.value * attacksThisTurn);
    }
    else if (!HasLanded(enemyIndex))
    {
        return;
    }
    else if (effect.type == EffectType::TriggerPoison)
    {
        LoseHp(enemyIndex, enemies[enemyIndex].status.poison);
    }
    else if (effect.type == EffectType::SpreadBurn)
    {
        SpreadBurn(enemyIndex);
    }
    else if (effect.type == EffectType::DoublePoison)
    {
        ApplyStatus(playerActor, enemyIndex, StatusType::Poison, enemies[enemyIndex].status.poison);
    }
    else if (effect.type == EffectType::ApplyStatus)
    {
        ApplyStatus(playerActor, enemyIndex, effect.status, effect.value);
    }
}

void Battle::SetClashes(bool on)
{
    clashes = on;
    if (on)
    {
        return;
    }
    for (Enemy &enemy : enemies)
    {
        enemy.step -= static_cast<int>(enemy.more.size());
        enemy.more.clear();
    }
}

bool Battle::CanClash(int enemyIndex, int slot) const
{
    if (!clashes || !IsEnemyAlive(enemyIndex) || slot < 0 || slot >= CountSkills(enemies[enemyIndex]))
    {
        return false;
    }
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    return skill.type != IntentType::Explode && skill.hits > 0 && !skill.done;
}

bool Battle::HasDuel(int enemyIndex, int slot) const
{
    for (const PlannedCard &planned : plan)
    {
        if (enemyIndex < static_cast<int>(planned.slots.size()) && planned.slots[enemyIndex] == slot)
        {
            return true;
        }
    }
    return false;
}

int Battle::GetFreeSlot(int enemyIndex) const
{
    if (!IsEnemyAlive(enemyIndex))
    {
        return -1;
    }
    for (int slot = 0; slot < CountSkills(enemies[enemyIndex]); slot++)
    {
        if (!HasDuel(enemyIndex, slot))
        {
            return slot;
        }
    }
    return -1;
}

bool Battle::TakesSkill(const Card &card) const
{
    return clashes && (card.target != Target::Self || CountBlockDice(card) > 0);
}

bool Battle::IsFree(const Card &card, int enemyIndex, int slot) const
{
    if (!TakesSkill(card) || card.target == Target::AllEnemies)
    {
        return true;
    }
    return IsEnemyAlive(enemyIndex) && slot >= 0 && slot < CountSkills(enemies[enemyIndex]);
}

bool Battle::HasLanded(int enemyIndex) const
{
    return enemyIndex < 0 || enemyIndex >= static_cast<int>(landed.size()) || landed[enemyIndex];
}

void Battle::SetLanded(int enemyIndex, bool hit)
{
    if (enemyIndex >= 0 && enemyIndex < static_cast<int>(landed.size()))
    {
        landed[enemyIndex] = hit;
    }
}

int Battle::GetDuelSlot(int enemyIndex) const
{
    if (enemyIndex < 0 || enemyIndex >= static_cast<int>(duelSlots.size()))
    {
        return -1;
    }
    int slot = duelSlots[enemyIndex];
    return CanClash(enemyIndex, slot) ? slot : -1;
}

DiceRange Battle::GetPlayerDice(int enemyIndex, int base) const
{
    return GetDiceRange(ModifyDamage(playerActor, enemyIndex, base));
}

DiceRange Battle::GetEnemyDice(int enemyIndex, int slot) const
{
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    if (HasGuardDie(skill.type))
    {
        return GetDiceRange(skill.die);
    }
    return GetDiceRange(ModifyDamage(enemyIndex, playerActor, GetDieBase(skill)));
}

int Battle::RollDie(DiceRange range)
{
    std::uniform_int_distribution<int> roll(range.low, range.high);
    return roll(rng);
}

void Battle::LandEnemyDie(int enemyIndex, int slot, int roll)
{
    Intent skill = GetSkill(enemies[enemyIndex], slot);
    int dealt = DealRoll(enemyIndex, playerActor, roll, skill.type == IntentType::Pierce);
    if (skill.type == IntentType::Drain)
    {
        HealEnemy(enemyIndex, enemyIndex, dealt);
    }
    if (skill.type == IntentType::Debuff && roll > 0 && !IsOver())
    {
        ApplyStatus(enemyIndex, playerActor, skill.status, skill.value);
    }
}

int Battle::BreakGuard(int enemyIndex, int slot, int mine)
{
    int guard = RollDie(GetEnemyDice(enemyIndex, slot));
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    skill.hits--;
    AddEvent(BattleEventType::Clash, playerActor, enemyIndex, mine);
    events.back().otherRoll = guard;
    events.back().hitsLeft = skill.hits;
    events.back().guarded = true;
    events.back().slot = slot;
    Feel(mine, guard);
    return std::max(0, mine - guard);
}

bool Battle::WinClash(int enemyIndex, int slot, int mine)
{
    int theirs = RollDie(GetEnemyDice(enemyIndex, slot));
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    skill.hits--;
    AddEvent(BattleEventType::Clash, playerActor, enemyIndex, mine);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = skill.hits;
    events.back().slot = slot;
    Feel(mine, theirs);
    if (theirs > mine)
    {
        LandEnemyDie(enemyIndex, slot, theirs);
    }
    return mine > theirs;
}

bool Battle::GuardDie(int enemyIndex, int slot, int amount)
{
    int theirs = RollDie(GetEnemyDice(enemyIndex, slot));
    int guard = RollDie(GetDiceRange(amount));
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    skill.hits--;
    guardedThisTurn++;
    AddEvent(BattleEventType::Guard, enemyIndex, playerActor, guard);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = skill.hits;
    events.back().slot = slot;
    Feel(guard, theirs);
    LandEnemyDie(enemyIndex, slot, std::max(0, theirs - guard));
    return guard > theirs;
}

bool Battle::EvadeDice(int enemyIndex, int slot, int amount)
{
    bool won = false;
    while (!IsOver() && CanClash(enemyIndex, slot))
    {
        int theirs = RollDie(GetEnemyDice(enemyIndex, slot));
        int mine = RollDie(GetDiceRange(amount));
        Intent &skill = EditSkill(enemies[enemyIndex], slot);
        skill.hits--;
        guardedThisTurn++;
        AddEvent(BattleEventType::Guard, enemyIndex, playerActor, mine);
        events.back().otherRoll = theirs;
        events.back().hitsLeft = skill.hits;
        events.back().slot = slot;
        events.back().evade = true;
        Feel(mine, theirs);
        if (mine > theirs)
        {
            won = true;
            continue;
        }
        if (theirs > mine)
        {
            LandEnemyDie(enemyIndex, slot, theirs);
        }
        break;
    }
    return won;
}

std::vector<int> Battle::GetGuardTargets() const
{
    std::vector<int> targets;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i == planTarget || (planTarget == -1 && GetDuelSlot(i) != -1))
        {
            targets.push_back(i);
        }
    }
    return targets;
}

void Battle::WinGuard()
{
    guardWins++;
    if (IsOver())
    {
        return;
    }
    bool wasPlaying = playingCard;
    playingCard = false;
    TriggerRelics(RelicTrigger::GuardWon);
    playingCard = wasPlaying;
}

void Battle::RollBlock(int amount)
{
    if (!clashes)
    {
        GainBlock(playerActor, playerActor, amount);
        return;
    }
    if (!playingCard)
    {
        StoreDie(false, amount);
        return;
    }
    for (int enemyIndex : GetGuardTargets())
    {
        int slot = GetDuelSlot(enemyIndex);
        bool faces = amount > 0 && slot != -1 && HasAttackDice(GetSkill(enemies[enemyIndex], slot).type);
        bool won = faces && GuardDie(enemyIndex, slot, amount + rollBonus);
        wonClash = won;
        SetLanded(enemyIndex, won);
        if (won)
        {
            WinGuard();
        }
    }
}

void Battle::RollEvade(int amount)
{
    if (!clashes || !playingCard)
    {
        RollBlock(amount);
        return;
    }
    for (int enemyIndex : GetGuardTargets())
    {
        int slot = GetDuelSlot(enemyIndex);
        bool faces = amount > 0 && slot != -1 && HasAttackDice(GetSkill(enemies[enemyIndex], slot).type);
        bool won = faces && EvadeDice(enemyIndex, slot, amount + rollBonus);
        wonClash = won;
        SetLanded(enemyIndex, won);
        if (won)
        {
            WinGuard();
        }
    }
}

void Battle::StoreDie(bool attack, int amount)
{
    if (amount <= 0)
    {
        return;
    }
    heldDice.push_back({attack, amount});
    AddEvent(BattleEventType::Block, playerActor, playerActor, 0);
    events.back().otherRoll = amount;
    events.back().counter = attack;
}

int Battle::FaceHeldDice(int enemyIndex, int roll)
{
    if (roll <= 0 || heldDice.empty() || !IsEnemyAlive(enemyIndex))
    {
        return roll;
    }
    HeldDie die = heldDice.front();
    if (!die.attack)
    {
        heldDice.erase(heldDice.begin());
        int guard = RollDie(GetDiceRange(die.base));
        AddEvent(BattleEventType::Guard, enemyIndex, playerActor, guard);
        events.back().otherRoll = roll;
        events.back().hitsLeft = -1;
        return std::max(0, roll - guard);
    }
    int mine = RollDie(GetPlayerDice(enemyIndex, die.base));
    AddEvent(BattleEventType::Clash, playerActor, enemyIndex, mine);
    events.back().otherRoll = roll;
    events.back().hitsLeft = -1;
    events.back().counter = true;
    Feel(mine, roll);
    if (mine <= roll)
    {
        heldDice.erase(heldDice.begin());
        return mine == roll ? 0 : roll;
    }
    DealRoll(playerActor, enemyIndex, mine);
    return 0;
}

void Battle::HitEnemy(int enemyIndex, int amount)
{
    if (!clashes || !playingCard || amount <= 0)
    {
        DealDamage(playerActor, enemyIndex, amount);
    }
    else
    {
        Statuses later = playerStatus;
        later.strength = std::min(0, later.strength);
        amount += rollBonus;
        DiceRange range = dieIndex == 0 ? GetPlayerDice(enemyIndex, amount) : GetDiceRange(::ModifyDamage(amount, later, GetStatuses(enemyIndex)));
        int roll = RollDie(range);
        int slot = GetDuelSlot(enemyIndex);
        wonClash = false;
        if (playingAttack && slot != -1)
        {
            bool guards = HasGuardDie(GetSkill(enemies[enemyIndex], slot).type);
            roll = guards ? BreakGuard(enemyIndex, slot, roll) : (WinClash(enemyIndex, slot, roll) ? roll : 0);
            SetLanded(enemyIndex, roll > 0);
            wonClash = roll > 0;
            if (roll <= 0)
            {
                return;
            }
        }
        else
        {
            SetLanded(enemyIndex, true);
        }
        DealRoll(playerActor, enemyIndex, roll);
    }
    if (playerStatus.toxicTips > 0 && IsEnemyAlive(enemyIndex))
    {
        ApplyStatus(playerActor, enemyIndex, StatusType::Poison, playerStatus.toxicTips);
    }
}

void Battle::SpreadBurn(int enemyIndex)
{
    int burn = enemies[enemyIndex].status.burn;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i != enemyIndex && burn > 0 && IsEnemyAlive(i))
        {
            ApplyStatus(playerActor, i, StatusType::Burn, burn);
        }
    }
}

bool Battle::PlayCard(int handIndex, int targetIndex, int slot, int heroSlot)
{
    if (!CanPlayCard(handIndex, targetIndex, slot, heroSlot))
    {
        return false;
    }

    DeckCard played = deck.TakeFromHand(handIndex);
    const Card &card = GetCard(played);
    int before = energy;
    int repeats = PayForCard(card);
    if (clashes)
    {
        std::vector<int> slots(enemies.size(), -1);
        if (!TakesSkill(card))
        {
            targetIndex = -1;
            heroSlot = -1;
        }
        else if (card.target == Target::AllEnemies)
        {
            targetIndex = -1;
            heroSlot = heroSlot == -1 ? PickHeroSlot(-1, 0) : heroSlot;
            for (int i = 0; i < static_cast<int>(enemies.size()); i++)
            {
                slots[i] = GetAimedSkill(heroSlot, i);
            }
        }
        else
        {
            slots[targetIndex] = slot;
            heroSlot = heroSlot == -1 ? PickHeroSlot(targetIndex, slot) : heroSlot;
        }
        bool locked = UseFlowEffects(card, repeats);
        int place = 0;
        while (place < static_cast<int>(plan.size()) && plan[place].heroSlot <= heroSlot)
        {
            place++;
        }
        plan.insert(plan.begin() + place, {played, targetIndex, before - energy, repeats, locked, slots, heroSlot});
        return true;
    }
    ResolveCard(played, targetIndex, repeats, {});
    return true;
}

static bool IsFlow(EffectType type)
{
    return type == EffectType::DrawCards || type == EffectType::GainEnergy || type == EffectType::AddCard;
}

bool Battle::UseFlowEffects(const Card &card, int repeats)
{
    bool used = false;
    for (int repeat = 0; repeat < repeats; repeat++)
    {
        for (const Effect &effect : card.effects)
        {
            if (IsFlow(effect.type))
            {
                ApplyEffectToPlayer(effect, card.target);
                used = true;
            }
        }
    }
    return used;
}

bool Battle::TakeBack(int planIndex)
{
    if (IsOver() || planIndex < 0 || planIndex >= static_cast<int>(plan.size()) || plan[planIndex].locked)
    {
        return false;
    }
    energy += plan[planIndex].paid;
    deck.AddToHand(plan[planIndex].card);
    plan.erase(plan.begin() + planIndex);
    return true;
}

void Battle::ResolveCard(DeckCard played, int targetIndex, int repeats, const std::vector<int> &slots)
{
    const Card &card = GetCard(played);
    if (card.kind == CardKind::Attack)
    {
        attacksThisTurn++;
        attacksThisBattle++;
        if (attacksThisTurn == 1 && HasRelic(RelicId::LightQuiver))
        {
            repeats *= 2;
        }
    }

    if (resolving && card.target == Target::SingleEnemy && !IsEnemyAlive(targetIndex))
    {
        targetIndex = GetFirstEnemyAlive();
    }
    else
    {
        duelSlots = slots;
    }
    playingAttack = card.kind == CardKind::Attack;
    playingCard = true;
    planTarget = targetIndex;
    landed.assign(enemies.size(), true);
    angered.assign(enemies.size(), false);
    pricked.assign(enemies.size(), false);
    dieIndex = 0;
    dieBonus = 0;
    rollBonus = 0;
    wonClash = false;
    ApplyCardEffects(card, GetTargets(card, targetIndex), repeats);
    rollBonus = 0;
    playingAttack = false;
    playingCard = false;
    duelSlots.clear();
    planTarget = -1;
    if (!IsOver())
    {
        TriggerCardRelics(card);
    }
    CheckResult();
    deck.PutAway(played, card.exhaust || card.kind == CardKind::Power);
}

int Battle::GetFirstEnemyAlive() const
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            return i;
        }
    }
    return -1;
}

void Battle::PlayPlanned(const std::vector<PlannedCard> &planned, std::vector<bool> &played, int index)
{
    const PlannedCard &card = planned[index];
    played[index] = true;
    AddEvent(BattleEventType::CardStart, playerActor, playerActor, index);
    std::vector<int> duels = card.slots;
    std::vector<EnemyId> ids;
    for (int enemy = 0; enemy < static_cast<int>(duels.size()); enemy++)
    {
        ids.push_back(enemies[enemy].id);
        if (duels[enemy] != -1 && !Meets(card.heroSlot, enemy, duels[enemy]))
        {
            duels[enemy] = -1;
        }
    }
    playingSlot = card.heroSlot;
    ResolveCard(card.card, card.target, card.repeats, duels);
    playingSlot = -1;
    for (int enemy = 0; enemy < static_cast<int>(duels.size()) && !IsOver(); enemy++)
    {
        if (duels[enemy] != -1 && IsEnemyAlive(enemy) && enemies[enemy].id == ids[enemy])
        {
            RunSkill(enemy, duels[enemy]);
        }
    }
}

static bool ActsFirst(const TurnAct &a, const TurnAct &b)
{
    return a.speed > b.speed;
}

void Battle::ResolveTurn()
{
    int before = energy;
    resolving = true;
    std::vector<PlannedCard> planned = plan;
    plan.clear();
    int count = static_cast<int>(planned.size());
    std::vector<bool> played(count, false);
    std::vector<TurnAct> acts;
    for (int i = 0; i < count; i++)
    {
        int slot = planned[i].heroSlot;
        acts.push_back({slot == -1 ? speedHigh + 1 : heroSpeeds[slot], i, -1, 0, EnemyId::Slime});
    }
    for (int enemy = 0; enemy < static_cast<int>(enemies.size()); enemy++)
    {
        for (int slot = 0; IsEnemyAlive(enemy) && slot < CountSkills(enemies[enemy]); slot++)
        {
            acts.push_back({GetSkill(enemies[enemy], slot).speed, -1, enemy, slot, enemies[enemy].id});
        }
    }
    std::stable_sort(acts.begin(), acts.end(), ActsFirst);
    for (const TurnAct &act : acts)
    {
        if (IsOver())
        {
            break;
        }
        if (act.card != -1)
        {
            if (!played[act.card])
            {
                PlayPlanned(planned, played, act.card);
            }
            continue;
        }
        if (!IsEnemyAlive(act.enemy) || enemies[act.enemy].id != act.id || GetSkill(enemies[act.enemy], act.slot).done)
        {
            continue;
        }
        int clasher = -1;
        for (int i = 0; i < count && clasher == -1; i++)
        {
            bool aims = act.enemy < static_cast<int>(planned[i].slots.size()) && planned[i].slots[act.enemy] == act.slot;
            if (!played[i] && aims && Meets(planned[i].heroSlot, act.enemy, act.slot))
            {
                clasher = i;
            }
        }
        if (clasher != -1)
        {
            PlayPlanned(planned, played, clasher);
        }
        else
        {
            RunSkill(act.enemy, act.slot);
        }
    }
    for (int i = 0; i < count; i++)
    {
        if (!played[i])
        {
            deck.PutAway(planned[i].card, false);
        }
    }
    if (count > 0 && !IsOver())
    {
        AddEvent(BattleEventType::CardStart, playerActor, playerActor, count);
    }
    resolving = false;
    nextEnergy += std::max(0, energy - before);
    energy = std::min(energy, before);
}

int Battle::GetOpposedDice(int enemyIndex, int slot) const
{
    if (!CanClash(enemyIndex, slot))
    {
        return 0;
    }
    int dice = 0;
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    int clasher = GetClasher(enemyIndex, slot);
    for (int i = 0; i < static_cast<int>(plan.size()); i++)
    {
        const PlannedCard &planned = plan[i];
        const Card &card = GetCard(planned.card);
        if (i != clasher)
        {
            continue;
        }
        if (card.kind == CardKind::Attack)
        {
            dice += CountHitDice(card) * planned.repeats;
        }
        if (HasAttackDice(skill.type))
        {
            dice += CountBlockDice(card) * planned.repeats;
        }
    }
    return std::min(dice, skill.hits);
}

int Battle::GetPlannedDamage(int enemyIndex) const
{
    int damage = 0;
    for (const PlannedCard &planned : plan)
    {
        const Card &card = GetCard(planned.card);
        if (planned.target != enemyIndex && card.target != Target::AllEnemies)
        {
            continue;
        }
        for (const Effect &effect : card.effects)
        {
            if (effect.type == EffectType::Damage)
            {
                damage += ModifyDamage(playerActor, enemyIndex, effect.value) * planned.repeats;
            }
        }
    }
    return damage;
}

int Battle::GetPlannedStatus(int enemyIndex, StatusType type) const
{
    int amount = 0;
    for (const PlannedCard &planned : plan)
    {
        const Card &card = GetCard(planned.card);
        bool aimed = (card.target == Target::SingleEnemy && planned.target == enemyIndex) || card.target == Target::AllEnemies;
        for (const Effect &effect : card.effects)
        {
            if (aimed && effect.type == EffectType::ApplyStatus && effect.status == type)
            {
                amount += effect.value * planned.repeats;
            }
        }
    }
    return amount;
}

int Battle::PayForCard(const Card &card)
{
    if (card.cost == costX)
    {
        int spent = clashes ? std::min(energy, maxRepeats) : energy;
        energy -= spent;
        return spent;
    }
    energy -= card.cost;
    return 1;
}

void Battle::ApplyCardEffects(const Card &card, const std::vector<int> &targets, int repeats)
{
    std::vector<EnemyId> ids;
    for (int enemyIndex : targets)
    {
        ids.push_back(enemies[enemyIndex].id);
    }
    for (int repeat = 0; repeat < repeats; repeat++)
    {
        for (const Effect &effect : card.effects)
        {
            if (resolving && IsFlow(effect.type))
            {
                continue;
            }
            bool die = IsHit(effect.type) || IsDie(effect.type);
            rollBonus = die ? dieBonus : 0;
            dieBonus = die ? 0 : dieBonus;
            ApplyEffectToPlayer(effect, card.target);
            for (int i = 0; i < static_cast<int>(targets.size()); i++)
            {
                if (enemies[targets[i]].id == ids[i])
                {
                    ApplyEffectToEnemy(effect, targets[i]);
                }
            }
            dieIndex += IsHit(effect.type) ? 1 : 0;

            CheckResult();
            if (IsOver())
            {
                return;
            }
        }
    }
}

void Battle::TriggerCardRelics(const Card &card)
{
    if (card.kind == CardKind::Attack)
    {
        TriggerRelics(RelicTrigger::AttackPlayed, attacksThisBattle);
        TriggerRhythm();
    }
    if (card.kind == CardKind::Skill)
    {
        skillsThisTurn++;
        skillsThisBattle++;
        TriggerRelics(RelicTrigger::SkillPlayed, skillsThisBattle);
        if (skillsThisTurn == 1)
        {
            TriggerRelics(RelicTrigger::FirstSkill);
        }
    }
    if (card.kind == CardKind::Power)
    {
        TriggerRelics(RelicTrigger::PowerPlayed);
    }
    if (card.exhaust)
    {
        TriggerRelics(RelicTrigger::CardExhausted);
        TriggerCinders();
    }
}

void Battle::EndPlayerTurn()
{
    if (IsOver())
    {
        return;
    }

    Statuses playerBefore = playerStatus;
    if (clashes)
    {
        enemyGave = Statuses{};
        ResolveTurn();
        CheckResult();
        if (IsOver())
        {
            return;
        }
        if (guardedThisTurn == 0)
        {
            TriggerRelics(RelicTrigger::TurnEndNoBlock);
        }
        TriggerRadiance();
        FinishEnemies();
        if (IsOver())
        {
            return;
        }
        playerBefore = playerStatus;
        for (int i = 0; i < statusCount; i++)
        {
            StatusType type = static_cast<StatusType>(i);
            AddStatus(playerBefore, type, -GetStatus(enemyGave, type));
        }
    }
    else
    {
        if (playerBlock == 0)
        {
            TriggerRelics(RelicTrigger::TurnEndNoBlock);
        }
        TriggerRadiance();
        if (IsOver())
        {
            return;
        }
        deck.DiscardHand();
        energy = HasRelic(RelicId::MagicBattery) ? std::min(energy, batteryEnergy) : 0;
        playerBefore = playerStatus;
        enemyTurn = true;
        ExecuteEnemyTurn();
        enemyTurn = false;
        if (IsOver())
        {
            return;
        }
    }

    TickStatuses(playerStatus, playerBefore);
    for (Enemy &enemy : enemies)
    {
        TickStatuses(enemy.status, enemy.status);
    }
    turn++;
    RaiseEmotion();
    ChooseEnemyIntents();

    TakeDamageOverTime(playerActor);
    CheckResult();
    if (IsOver())
    {
        return;
    }
    StartPlayerTurn();
}

void Battle::TakeDamageOverTime(int actor)
{
    Statuses &statuses = EditStatuses(actor);
    if (statuses.poison > 0)
    {
        LoseHp(actor, statuses.poison);
        statuses.poison--;
    }
    if (statuses.burn > 0)
    {
        LoseHp(actor, statuses.burn);
        bool slowBurn = actor != playerActor && HasRelic(RelicId::OilLamp);
        statuses.burn = slowBurn ? statuses.burn - std::max(1, statuses.burn / 3) : statuses.burn / 2;
    }
}

void Battle::TickStatuses(Statuses &statuses, const Statuses &hadAtStart)
{
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        if (GetStatusDefinition(type).countsDown && GetStatus(hadAtStart, type) > 0 && GetStatus(statuses, type) > 0)
        {
            AddStatus(statuses, type, -1);
        }
    }
}

int Battle::DealDamage(int source, int target, int amount, bool pierce)
{
    return DealRoll(source, target, ModifyDamage(source, target, amount), pierce);
}

int Battle::HitPlayer(int enemyIndex, int amount, bool pierce)
{
    if (!clashes)
    {
        return DealDamage(enemyIndex, playerActor, amount, pierce);
    }
    int roll = RollDie(GetDiceRange(ModifyDamage(enemyIndex, playerActor, amount)));
    if (!pierce)
    {
        roll = FaceHeldDice(enemyIndex, roll);
    }
    return DealRoll(enemyIndex, playerActor, roll, pierce);
}

int Battle::DealRoll(int source, int target, int amount, bool pierce)
{
    int &hp = EditHp(target);
    int hpBefore = hp;
    if (hpBefore == 0)
    {
        return 0;
    }

    int noBlock = 0;
    ApplyDamage(amount, hp, pierce ? noBlock : EditBlock(target));
    AddEvent(BattleEventType::Damage, source, target, hpBefore - hp);
    if (hp == 0)
    {
        AddEvent(BattleEventType::Death, source, target, 0);
    }
    int hpAfter = hp;
    HurtAttacker(source, target);
    if (target == playerActor && hpAfter < hpBefore)
    {
        OnPlayerHurt();
    }
    if (target != playerActor && hpAfter == 0)
    {
        OnEnemyKilled(target);
    }
    if (target != playerActor && hp > 0 && hp < hpBefore)
    {
        int anger = GetEnemyDefinition(enemies[target].id).anger;
        if (anger > 0 && MarkOnce(angered, target))
        {
            ApplyStatus(target, target, StatusType::Strength, anger);
        }
    }
    return hpBefore - hpAfter;
}

void Battle::HurtAttacker(int attacker, int target)
{
    int thorns = GetStatuses(target).thorns;
    if (thorns > 0 && attacker != target && EditHp(target) > 0)
    {
        if (attacker == playerActor && !MarkOnce(pricked, target))
        {
            return;
        }
        LoseHp(attacker, thorns);
    }
}

void Battle::GainBlock(int source, int target, int amount)
{
    EditBlock(target) += amount;
    AddEvent(BattleEventType::Block, source, target, amount);
}

void Battle::LoseHp(int target, int amount)
{
    int &hp = EditHp(target);
    int hpBefore = hp;
    if (hpBefore == 0)
    {
        return;
    }

    hp = std::max(0, hp - std::max(0, amount));
    AddEvent(BattleEventType::HpLoss, target, target, hpBefore - hp);
    if (hp == 0)
    {
        AddEvent(BattleEventType::Death, target, target, 0);
    }
    if (target != playerActor && hp == 0)
    {
        OnEnemyKilled(target);
    }
    if (target == playerActor && hp < hpBefore)
    {
        OnPlayerHurt();
    }
}

void Battle::HealPlayer(int amount)
{
    int hpBefore = player.hp;
    if (hpBefore == 0)
    {
        return;
    }

    player.hp = std::min(player.hp + std::max(0, amount), player.maxHp);
    AddEvent(BattleEventType::Heal, playerActor, playerActor, player.hp - hpBefore);
}

void Battle::ApplyStatus(int source, int target, StatusType type, int amount)
{
    AddStatus(EditStatuses(target), type, amount);
    if (source != playerActor && target == playerActor && amount > 0)
    {
        AddStatus(enemyGave, type, amount);
    }
    AddEvent(BattleEventType::Status, source, target, amount, type);
}

void Battle::CheckResult()
{
    if (player.hp <= 0)
    {
        result = BattleResult::Lost;
        return;
    }

    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0 && CanSummon(enemies[i].id))
        {
            KillSummonedEnemies(i);
        }
        if (enemies[i].hp == 0 && GetEnemyDefinition(enemies[i].id).splitCount > 0)
        {
            SplitEnemy(i);
        }
    }

    for (const Enemy &enemy : enemies)
    {
        if (enemy.hp > 0)
        {
            return;
        }
    }
    result = BattleResult::Won;
}

void Battle::AddEvent(BattleEventType type, int source, int target, int value, StatusType status)
{
    events.push_back({type, source, target, value, status, EditHp(target), EditBlock(target), 0, 0});
}

std::vector<BattleEvent> Battle::TakeEvents()
{
    std::vector<BattleEvent> taken;
    taken.swap(events);
    return taken;
}
