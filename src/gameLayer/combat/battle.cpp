#include "battle.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/damage.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "relics/relicDatabase.h"

Battle::Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
               BattleRule battleRule)
    : player(playerState), relics(relicIds), rule(battleRule)
{
    for (EnemyId id : enemyIds)
    {
        enemies.push_back(CreateEnemy(id));
        if (rule == BattleRule::StrongEnemies)
        {
            enemies.back().status.strength = strongEnemyStrength;
        }
        if (AddsEnemies(id))
        {
            enemySlots = maxEnemies;
        }
    }
    enemySlots = std::max(enemySlots, static_cast<int>(enemies.size()));

    deck.Init(player.masterDeck, seed);
    ChooseEnemyIntents();
    StartPlayerTurn();
    TriggerRelics(RelicTrigger::BattleStart);
    CheckResult();
}

void Battle::StartPlayerTurn()
{
    energy = startingEnergy;
    if (playerStatus.fortress == 0)
    {
        playerBlock = 0;
    }
    deck.DrawCards(handSize);
    TriggerRelics(RelicTrigger::TurnStart);
}

void Battle::TriggerRelics(RelicTrigger trigger)
{
    for (RelicId id : relics)
    {
        const Relic &relic = GetRelic(id);
        if (relic.trigger != trigger)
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

bool Battle::CanPlayCard(int handIndex, int targetIndex) const
{
    if (result != BattleResult::InProgress || !deck.IsValidHandIndex(handIndex))
    {
        return false;
    }

    const Card &card = GetCard(deck.GetHand()[handIndex]);
    if (rule == BattleRule::NoSkills && card.kind == CardKind::Skill)
    {
        return false;
    }
    if (card.target == Target::SingleEnemy && !IsEnemyAlive(targetIndex))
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
        GainBlock(playerActor, playerActor, effect.value);
        break;
    case EffectType::DrawCards:
        deck.DrawCards(effect.value);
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
            deck.AddToHand({effect.card, false});
        }
        break;
    case EffectType::GainGold:
    case EffectType::DamageFromBlock:
    case EffectType::DamageFromBurn:
    case EffectType::DoublePoison:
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
        DealDamage(playerActor, enemyIndex, effect.value);
    }
    else if (effect.type == EffectType::DamageFromBlock)
    {
        DealDamage(playerActor, enemyIndex, playerBlock);
    }
    else if (effect.type == EffectType::DamageFromBurn)
    {
        DealDamage(playerActor, enemyIndex, enemies[enemyIndex].status.burn);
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

bool Battle::PlayCard(int handIndex, int targetIndex)
{
    if (!CanPlayCard(handIndex, targetIndex))
    {
        return false;
    }

    const Card &card = GetCard(deck.GetHand()[handIndex]);
    int repeats = 1;
    if (card.cost == costX)
    {
        repeats = energy;
        energy = 0;
    }
    else
    {
        energy -= card.cost;
    }

    std::vector<int> targets = GetTargets(card, targetIndex);
    for (int repeat = 0; repeat < repeats && result == BattleResult::InProgress; repeat++)
    {
        for (const Effect &effect : card.effects)
        {
            ApplyEffectToPlayer(effect, card.target);
            for (int enemyIndex : targets)
            {
                ApplyEffectToEnemy(effect, enemyIndex);
            }

            CheckResult();
            if (result != BattleResult::InProgress)
            {
                break;
            }
        }
    }

    if (card.kind == CardKind::Attack && result == BattleResult::InProgress)
    {
        TriggerRelics(RelicTrigger::AttackPlayed);
    }
    deck.RemovePlayedCard(handIndex, card.exhaust || card.kind == CardKind::Power);
    return true;
}

void Battle::EndPlayerTurn()
{
    if (result != BattleResult::InProgress)
    {
        return;
    }

    deck.DiscardHand();
    Statuses playerBefore = playerStatus;
    ExecuteEnemyTurn();

    if (result != BattleResult::InProgress)
    {
        return;
    }

    TickStatuses(playerStatus, playerBefore);
    for (Enemy &enemy : enemies)
    {
        TickStatuses(enemy.status, enemy.status);
    }
    turn++;
    ChooseEnemyIntents();

    TakeDamageOverTime(playerActor);
    CheckResult();
    if (result != BattleResult::InProgress)
    {
        return;
    }
    StartPlayerTurn();
}

void Battle::ChooseEnemyIntents()
{
    for (Enemy &enemy : enemies)
    {
        if (enemy.hp > 0)
        {
            ChooseNextIntent(enemy);
        }
    }
}

void Battle::PerformIntent(int enemyIndex)
{
    Intent intent = enemies[enemyIndex].intent;

    switch (intent.type)
    {
    case IntentType::Attack:
    case IntentType::Pierce:
        for (int hit = 0; hit < intent.hits && IsEnemyAlive(enemyIndex); hit++)
        {
            DealDamage(enemyIndex, playerActor, intent.value, intent.type == IntentType::Pierce);
        }
        break;
    case IntentType::Drain:
        HealEnemy(enemyIndex, DealDamage(enemyIndex, playerActor, intent.value));
        break;
    case IntentType::Defend:
        GainBlock(enemyIndex, enemyIndex, intent.value);
        break;
    case IntentType::DefendAll:
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            if (IsEnemyAlive(i))
            {
                GainBlock(enemyIndex, i, intent.value);
            }
        }
        break;
    case IntentType::HealAll:
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            HealEnemy(i, intent.value);
        }
        break;
    case IntentType::Buff:
        ApplyStatus(enemyIndex, enemyIndex, StatusType::Strength, intent.value);
        break;
    case IntentType::Debuff:
        ApplyStatus(enemyIndex, playerActor, intent.status, intent.value);
        break;
    case IntentType::Charge:
        break;
    case IntentType::Summon:
        for (int i = 0; i < intent.value; i++)
        {
            SummonEnemy(enemyIndex);
        }
        break;
    }
}

void Battle::SummonEnemy(int summoner)
{
    Enemy summoned = CreateEnemy(GetEnemyDefinition(enemies[summoner].id).summon);
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0)
        {
            enemies[i] = summoned;
            AddEvent(BattleEventType::Summon, summoner, i, 0);
            return;
        }
    }

    if (static_cast<int>(enemies.size()) < maxEnemies)
    {
        enemies.push_back(summoned);
        AddEvent(BattleEventType::Summon, summoner, static_cast<int>(enemies.size()) - 1, 0);
    }
}

void Battle::KillSummonedEnemies(int summoner)
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp > 0)
        {
            enemies[i].hp = 0;
            AddEvent(BattleEventType::Death, summoner, i, 0);
        }
    }
}

int Battle::PlaceEnemy(int preferredSlot, EnemyId id)
{
    Enemy placed = CreateEnemy(id);
    ChooseNextIntent(placed);
    if (enemies[preferredSlot].hp == 0)
    {
        enemies[preferredSlot] = placed;
        return preferredSlot;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (enemies[i].hp == 0 && !AddsEnemies(enemies[i].id))
        {
            enemies[i] = placed;
            return i;
        }
    }
    if (static_cast<int>(enemies.size()) < maxEnemies)
    {
        enemies.push_back(placed);
        return static_cast<int>(enemies.size()) - 1;
    }
    return -1;
}

void Battle::SplitEnemy(int enemyIndex)
{
    const EnemyDefinition &definition = GetEnemyDefinition(enemies[enemyIndex].id);
    int count = definition.splitCount;
    EnemyId child = definition.splitInto;
    for (int i = 0; i < count; i++)
    {
        int slot = PlaceEnemy(enemyIndex, child);
        if (slot != -1)
        {
            AddEvent(BattleEventType::Split, enemyIndex, slot, 0);
        }
    }
}

void Battle::ExecuteEnemyTurn()
{
    std::vector<int> actors;
    std::vector<EnemyId> actorIds;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        enemies[i].block = 0;
        if (IsEnemyAlive(i))
        {
            actors.push_back(i);
            actorIds.push_back(enemies[i].id);
        }
    }

    for (int index = 0; index < static_cast<int>(actors.size()); index++)
    {
        int i = actors[index];
        EnemyId actor = actorIds[index];
        if (enemies[i].id != actor)
        {
            continue;
        }
        TakeDamageOverTime(i);
        CheckResult();
        if (result != BattleResult::InProgress)
        {
            return;
        }
        if (!IsEnemyAlive(i) || enemies[i].id != actor)
        {
            continue;
        }

        PerformIntent(i);

        CheckResult();
        if (result != BattleResult::InProgress)
        {
            return;
        }
    }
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
        statuses.burn /= 2;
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
    int &hp = EditHp(target);
    int hpBefore = hp;
    if (hpBefore == 0)
    {
        return 0;
    }

    int noBlock = 0;
    ApplyDamage(ModifyDamage(source, target, amount), hp, pierce ? noBlock : EditBlock(target));
    AddEvent(BattleEventType::Damage, source, target, hpBefore - hp);
    if (hp == 0)
    {
        AddEvent(BattleEventType::Death, source, target, 0);
    }
    HurtAttacker(source, target);
    if (target != playerActor && hp > 0 && hp < hpBefore)
    {
        int anger = GetEnemyDefinition(enemies[target].id).anger;
        if (anger > 0)
        {
            ApplyStatus(target, target, StatusType::Strength, anger);
        }
    }
    return hpBefore - hp;
}

void Battle::HurtAttacker(int attacker, int target)
{
    int thorns = GetStatuses(target).thorns;
    if (thorns > 0 && attacker != target && EditHp(target) > 0)
    {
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

void Battle::HealEnemy(int enemyIndex, int amount)
{
    Enemy &enemy = enemies[enemyIndex];
    int hpBefore = enemy.hp;
    if (hpBefore == 0 || amount <= 0)
    {
        return;
    }

    enemy.hp = std::min(enemy.hp + amount, GetEnemyDefinition(enemy.id).maxHp);
    AddEvent(BattleEventType::Heal, enemyIndex, enemyIndex, enemy.hp - hpBefore);
}

void Battle::ApplyStatus(int source, int target, StatusType type, int amount)
{
    AddStatus(EditStatuses(target), type, amount);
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
    events.push_back({type, source, target, value, status, EditHp(target), EditBlock(target)});
}

std::vector<BattleEvent> Battle::TakeEvents()
{
    std::vector<BattleEvent> taken;
    taken.swap(events);
    return taken;
}
