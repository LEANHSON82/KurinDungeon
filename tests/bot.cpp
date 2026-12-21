#include "bot.h"
#include "map/towerEnemies.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/damage.h"
#include "combat/enemies/enemyAi.h"
#include "events/eventDatabase.h"
#include "run/runRules.h"

const int maxBattleTurns = 200;
const int maxCardsPerTurn = 100;
const int maxDeckSize = 22;
const int lowHpPercent = 50;
const float killBonus = 12.0f;
const float blockWeight = 1.2f;
const float drawWeight = 3.0f;
const float energyWeight = 4.0f;
const float statusWeight = 3.5f;
const float hpLossWeight = 1.5f;
const float blockedDamageWeight = 0.5f;
const float summonerWeight = 1.6f;
const float costWeight = 0.25f;

static int GetIncomingDamage(const Battle &battle)
{
    int damage = 0;
    const std::vector<Enemy> &enemies = battle.GetEnemies();
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        for (int slot = 0; slot < CountSkills(enemies[i]) && battle.IsEnemyAlive(i); slot++)
        {
            const Intent &skill = GetSkill(enemies[i], slot);
            bool hits = IsAttack(skill.type) || HasAttackDice(skill.type);
            if (hits && skill.type != IntentType::Pierce)
            {
                damage += battle.ModifyDamage(i, playerActor, GetDieBase(skill)) * skill.hits;
            }
        }
    }
    return std::max(0, damage - battle.GetPlayerBlock() - battle.GetPlannedBlock());
}

static std::vector<int> GetCardTargets(const Battle &battle, const Card &card, int target)
{
    std::vector<int> targets;
    if (card.target == Target::SingleEnemy)
    {
        targets.push_back(target);
    }
    if (card.target == Target::AllEnemies)
    {
        for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
        {
            if (battle.IsEnemyAlive(i))
            {
                targets.push_back(i);
            }
        }
    }
    return targets;
}

static int Modify(const Battle &battle, int enemyIndex, int base, bool first)
{
    Statuses source = battle.GetStatuses(playerActor);
    if (!first)
    {
        source.strength = std::min(0, source.strength);
    }
    return ModifyDamage(base, source, battle.GetStatuses(enemyIndex));
}

static int CountPlannedAttacks(const Battle &battle)
{
    int count = battle.GetAttacksThisTurn();
    for (const PlannedCard &planned : battle.GetPlan())
    {
        count += GetCard(planned.card).kind == CardKind::Attack ? 1 : 0;
    }
    return count;
}

static int GetHitDamage(const Battle &battle, const Effect &effect, int enemyIndex, int block, bool first)
{
    const Enemy &enemy = battle.GetEnemies()[enemyIndex];
    switch (effect.type)
    {
    case EffectType::Damage:
        return Modify(battle, enemyIndex, effect.value, first);
    case EffectType::DamageFromBurn:
        return Modify(battle, enemyIndex, enemy.status.burn + battle.GetPlannedStatus(enemyIndex, StatusType::Burn), first);
    case EffectType::DamageFromBlock:
        return Modify(battle, enemyIndex, block, first);
    case EffectType::DamageFromThorns:
        return Modify(battle, enemyIndex, battle.GetStatuses(playerActor).thorns, first);
    case EffectType::DamagePerAttack:
        return Modify(battle, enemyIndex, effect.value * (CountPlannedAttacks(battle) + 1), first);
    default:
        return 0;
    }
}

static float ScoreDamage(const Battle &battle, const Card &card, int enemyIndex, int slot)
{
    const Enemy &enemy = battle.GetEnemies()[enemyIndex];
    const Intent &skill = GetSkill(enemy, std::max(0, slot));
    float total = 0.0f;
    float saved = 0.0f;
    int hpLoss = 0;
    int block = battle.GetPlayerBlock() + battle.GetPlannedBlock();
    bool clash = card.kind == CardKind::Attack && battle.CanClash(enemyIndex, slot);
    bool guards = HasGuardDie(skill.type);
    float diceLeft = clash ? static_cast<float>(skill.hits) : 0.0f;
    float hpLeft = static_cast<float>(std::max(0, enemy.hp + enemy.block - battle.GetPlannedDamage(enemyIndex)));
    DiceRange theirs = clash ? battle.GetEnemyDice(enemyIndex, slot) : DiceRange{};
    int theirDamage = clash && !guards ? battle.ModifyDamage(enemyIndex, playerActor, GetDieBase(skill)) : 0;
    bool first = true;
    for (const Effect &effect : card.effects)
    {
        if (effect.type == EffectType::Block)
        {
            block += effect.value;
        }
        if (effect.type == EffectType::TriggerPoison)
        {
            hpLoss += enemy.status.poison + battle.GetPlannedStatus(enemyIndex, StatusType::Poison);
        }
        int damage = GetHitDamage(battle, effect, enemyIndex, block, first);
        first = first && !IsHit(effect.type);
        if (damage <= 0)
        {
            continue;
        }
        float met = std::min(1.0f, diceLeft);
        if (guards)
        {
            total += damage - met * std::min(damage, skill.die);
            diceLeft -= met;
            continue;
        }
        float win = GetWinPercent(GetDiceRange(damage), theirs) / 100.0f;
        total += damage * (1.0f - met + met * win);
        saved += met * win * theirDamage;
        diceLeft -= met * win;
    }

    float blocked = std::min(total, static_cast<float>(enemy.block));
    float dealt = std::min(total - blocked + hpLoss, hpLeft);
    float score = dealt + blocked * blockedDamageWeight + saved * blockWeight;
    if (total + hpLoss > 0 && hpLeft > 0.0f && dealt >= hpLeft)
    {
        score += killBonus;
    }
    if (CanSummon(enemy.id))
    {
        score *= summonerWeight;
    }
    return score;
}

static float ScoreSelfEffect(const Battle &battle, const Effect &effect, Target target, int &incoming)
{
    const PlayerState &player = battle.GetPlayer();
    switch (effect.type)
    {
    case EffectType::Block:
    {
        int useful = std::min(effect.value, incoming);
        incoming -= useful;
        return useful * blockWeight;
    }
    case EffectType::DrawCards:
        return effect.value * drawWeight;
    case EffectType::GainEnergy:
        return effect.value * energyWeight;
    case EffectType::LoseHp:
        return -effect.value * hpLossWeight;
    case EffectType::Heal:
        return static_cast<float>(std::min(effect.value, player.maxHp - player.hp));
    case EffectType::ApplyStatus:
        return target == Target::Self ? effect.value * statusWeight : 0.0f;
    case EffectType::AddCard:
        return effect.value * drawWeight;
    case EffectType::Damage:
    case EffectType::GainGold:
    case EffectType::DamageFromBlock:
    case EffectType::DamageFromBurn:
    case EffectType::DoublePoison:
    case EffectType::DamageFromThorns:
    case EffectType::DamagePerAttack:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        break;
    }
    return 0.0f;
}

static int CountEnemiesAlive(const Battle &battle)
{
    int count = 0;
    for (int i = 0; i < static_cast<int>(battle.GetEnemies().size()); i++)
    {
        count += battle.IsEnemyAlive(i) ? 1 : 0;
    }
    return count;
}

static float ScoreCard(const Battle &battle, int handIndex, int target, int slot)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[handIndex]);
    int incoming = GetIncomingDamage(battle);
    if (card.target == Target::Self && battle.CanClash(target, slot))
    {
        const Intent &skill = GetSkill(battle.GetEnemies()[target], slot);
        int hit = HasAttackDice(skill.type) ? battle.ModifyDamage(target, playerActor, GetDieBase(skill)) : 0;
        incoming = std::min(incoming, hit);
    }
    float score = 0.0f;
    for (const Effect &effect : card.effects)
    {
        score += ScoreSelfEffect(battle, effect, card.target, incoming);
    }

    for (int enemyIndex : GetCardTargets(battle, card, target))
    {
        int enemySlot = card.target == Target::AllEnemies ? battle.GetFreeSlot(enemyIndex) : slot;
        score += ScoreDamage(battle, card, enemyIndex, enemySlot);
        bool clash = card.kind == CardKind::Attack && battle.CanClash(enemyIndex, enemySlot);
        int diceLeft = clash ? GetSkill(battle.GetEnemies()[enemyIndex], enemySlot).hits : 0;
        DiceRange theirs = clash ? battle.GetEnemyDice(enemyIndex, enemySlot) : DiceRange{};
        float land = 1.0f;
        bool first = true;
        for (const Effect &effect : card.effects)
        {
            int damage = GetHitDamage(battle, effect, enemyIndex, battle.GetPlayerBlock() + battle.GetPlannedBlock(), first);
            if (IsHit(effect.type))
            {
                first = false;
                land = diceLeft > 0 ? GetWinPercent(GetDiceRange(damage), theirs) / 100.0f : 1.0f;
                diceLeft--;
            }
            if (effect.type == EffectType::ApplyStatus)
            {
                score += effect.value * statusWeight * land;
            }
            if (effect.type == EffectType::DoublePoison)
            {
                score += (battle.GetEnemies()[enemyIndex].status.poison + battle.GetPlannedStatus(enemyIndex, StatusType::Poison)) * statusWeight * land;
            }
            if (effect.type == EffectType::SpreadBurn)
            {
                score += (battle.GetEnemies()[enemyIndex].status.burn + battle.GetPlannedStatus(enemyIndex, StatusType::Burn)) * (CountEnemiesAlive(battle) - 1) * statusWeight * land;
            }
        }
    }
    if (card.cost == costX)
    {
        int energy = battle.GetEnergy();
        return score * energy / (energy + 1.0f);
    }
    return score / (card.cost * costWeight + 1.0f);
}

static bool PlayBestCard(Battle &battle)
{
    int bestCard = -1;
    int bestTarget = -1;
    int bestSlot = 0;
    float bestScore = 0.0f;
    int handCount = static_cast<int>(battle.GetDeck().GetHand().size());
    int enemyCount = static_cast<int>(battle.GetEnemies().size());

    for (int card = 0; card < handCount; card++)
    {
        for (int target = -1; target < enemyCount; target++)
        {
            int slots = target == -1 ? 1 : CountSkills(battle.GetEnemies()[target]);
            for (int slot = 0; slot < slots; slot++)
            {
                if (!battle.CanPlayCard(card, target, slot))
                {
                    continue;
                }
                float score = ScoreCard(battle, card, target, slot);
                if (score > bestScore)
                {
                    bestScore = score;
                    bestCard = card;
                    bestTarget = target;
                    bestSlot = slot;
                }
            }
        }
    }

    if (bestCard == -1)
    {
        return false;
    }
    return battle.PlayCard(bestCard, bestTarget, bestSlot);
}

bool PlayBattle(Battle &battle)
{
    while (battle.GetResult() == BattleResult::InProgress && battle.GetTurn() < maxBattleTurns)
    {
        int played = 0;
        while (played < maxCardsPerTurn && PlayBestCard(battle))
        {
            played++;
        }
        battle.EndPlayerTurn();
        battle.TakeEvents();
    }
    return battle.GetResult() == BattleResult::Won;
}

static int GetHpPercent(const RunState &run)
{
    return run.player.hp * 100 / run.player.maxHp;
}

static int ScoreRoom(RoomType type, int hpPercent)
{
    bool hurt = hpPercent < lowHpPercent;
    switch (type)
    {
    case RoomType::Rest:
        return hurt ? 10 : 3;
    case RoomType::Treasure:
        return 8;
    case RoomType::Event:
        return 6;
    case RoomType::Shop:
        return 5;
    case RoomType::Combat:
        return hurt ? 2 : 7;
    case RoomType::Forge:
        return 6;
    case RoomType::Shrine:
        return 5;
    case RoomType::Elite:
        return hurt ? 0 : 4;
    case RoomType::Arena:
        return hurt ? 0 : 3;
    case RoomType::Boss:
        return 1;
    case RoomType::Start:
        break;
    }
    return 0;
}

static int ChooseNextRoom(const RunState &run)
{
    int best = -1;
    int bestScore = -1;
    for (int next : run.map.GetRoom(run.currentRoom).next)
    {
        int score = ScoreRoom(run.map.GetRoom(next).type, GetHpPercent(run));
        if (score > bestScore)
        {
            bestScore = score;
            best = next;
        }
    }
    return best;
}

static int ChooseRewardCard(RunState &run, bool randomRewards)
{
    if (static_cast<int>(run.player.masterDeck.size()) >= maxDeckSize)
    {
        return -1;
    }

    if (randomRewards && !run.rewardChoices.empty())
    {
        std::uniform_int_distribution<int> pick(0, static_cast<int>(run.rewardChoices.size()) - 1);
        return pick(run.rng);
    }

    int best = -1;
    int bestRarity = -1;
    for (int i = 0; i < static_cast<int>(run.rewardChoices.size()); i++)
    {
        int rarity = static_cast<int>(GetCard(run.rewardChoices[i]).rarity);
        if (rarity > bestRarity)
        {
            bestRarity = rarity;
            best = i;
        }
    }
    return best;
}

static int ChooseDeckCard(const RunState &run, bool best)
{
    int chosen = -1;
    int chosenRarity = 0;
    for (int i = 0; i < static_cast<int>(run.player.masterDeck.size()); i++)
    {
        if (best && !CanUpgradeDeckCard(run, i))
        {
            continue;
        }
        int rarity = static_cast<int>(GetCard(run.player.masterDeck[i]).rarity);
        bool better = best ? rarity > chosenRarity : rarity < chosenRarity;
        if (chosen == -1 || better)
        {
            chosen = i;
            chosenRarity = rarity;
        }
    }
    return chosen;
}

static void UpgradeBestCard(RunState &run)
{
    int card = ChooseDeckCard(run, true);
    if (card != -1)
    {
        UpgradeDeckCard(run, card);
    }
}

static void VisitRest(RunState &run)
{
    bool healIsUseful = run.player.maxHp - run.player.hp >= GetRestHeal(run);
    if (healIsUseful || ChooseDeckCard(run, true) == -1)
    {
        RestAtFire(run);
    }
    else
    {
        UpgradeBestCard(run);
    }
}

static void VisitShrine(RunState &run)
{
    if (GetHpPercent(run) >= lowHpPercent && CanOfferBlood(run))
    {
        OfferBlood(run);
    }
    else if (CanRemoveDeckCard(run))
    {
        OfferCard(run, ChooseDeckCard(run, false));
    }
}

static void BuyShopCards(RunState &run)
{
    for (int i = 0; i < static_cast<int>(run.shop.cards.size()); i++)
    {
        if (static_cast<int>(run.player.masterDeck.size()) < maxDeckSize)
        {
            BuyItem(run, i);
        }
    }
}

static void VisitShop(RunState &run)
{
    int cardCountInShop = static_cast<int>(run.shop.cards.size());
    BuyItem(run, cardCountInShop);
    if (CanBuyRemoval(run))
    {
        BuyRemoval(run, ChooseDeckCard(run, false));
    }
    BuyShopCards(run);
    if (run.gold >= GetRerollPrice(run) + removePrice && static_cast<int>(run.player.masterDeck.size()) < maxDeckSize)
    {
        RerollShop(run);
        BuyShopCards(run);
    }
}

static bool FightRoom(RunState &run, RunReport &report, bool randomRewards)
{
    const Room &room = run.map.GetRoom(run.currentRoom);
    Battle battle(run.player, room.enemies, run.relics, static_cast<std::uint32_t>(run.rng()), room.rule, run.hard);
    if (!PlayBattle(battle))
    {
        return false;
    }

    report.battlesWon++;
    if (room.type != RoomType::Boss || !IsLastTower(run))
    {
        GiveBattleRewards(run);
        AddRewardCard(run, ChooseRewardCard(run, randomRewards));
    }
    return true;
}

static bool IsRiskyChoice(const EventChoice &choice)
{
    for (const Outcome &outcome : choice.outcomes)
    {
        if (outcome.type == OutcomeType::LoseHp || outcome.type == OutcomeType::Fight)
        {
            return true;
        }
    }
    return false;
}

static int PickEventChoice(const RunState &run)
{
    const Event &event = GetEvent(run.event);
    bool hurt = GetHpPercent(run) < lowHpPercent;
    int fallback = -1;
    for (int i = 0; i < static_cast<int>(event.choices.size()); i++)
    {
        if (!CanChooseEvent(run, i))
        {
            continue;
        }
        if (!hurt || !IsRiskyChoice(event.choices[i]))
        {
            return i;
        }
        if (fallback == -1)
        {
            fallback = i;
        }
    }
    return fallback;
}

static bool VisitEvent(RunState &run, RunReport &report, bool randomRewards)
{
    ApplyEventChoice(run, PickEventChoice(run));
    if (!run.eventEnemies.empty())
    {
        Battle battle(run.player, run.eventEnemies, run.relics, static_cast<std::uint32_t>(run.rng()), BattleRule::None, run.hard);
        if (!PlayBattle(battle))
        {
            return false;
        }
        report.battlesWon++;
        GiveBattleRewards(run);
    }
    if (!run.rewardChoices.empty())
    {
        AddRewardCard(run, ChooseRewardCard(run, randomRewards));
        run.rewardChoices.clear();
    }
    return true;
}

static bool VisitRoom(RunState &run, RunReport &report, bool randomRewards)
{
    RollRoomContents(run);
    switch (run.map.GetRoom(run.currentRoom).type)
    {
    case RoomType::Combat:
    case RoomType::Elite:
    case RoomType::Arena:
    case RoomType::Boss:
        return FightRoom(run, report, randomRewards);
    case RoomType::Rest:
        VisitRest(run);
        break;
    case RoomType::Forge:
        UpgradeBestCard(run);
        break;
    case RoomType::Shrine:
        VisitShrine(run);
        break;
    case RoomType::Shop:
        VisitShop(run);
        break;
    case RoomType::Event:
        return VisitEvent(run, report, randomRewards);
    case RoomType::Treasure:
        OpenTreasure(run);
        break;
    case RoomType::Start:
        break;
    }
    return true;
}

int GetFloorsBelow(int tower)
{
    int floors = 0;
    for (int i = 0; i < tower; i++)
    {
        floors += GetTowerEnemies(i).floors + 1;
    }
    return floors;
}

RunReport PlayRun(CharacterId character, std::uint32_t seed, RunState &run, const BotOptions &options)
{
    RunReport report;
    StartNewRun(run, character, seed, options.hard);
    for (CardId card : options.extraCards)
    {
        run.player.masterDeck.push_back({card, false});
    }

    while (true)
    {
        int next = ChooseNextRoom(run);
        if (next == -1 || !run.map.CanVisit(run.currentRoom, next))
        {
            return report;
        }

        run.currentRoom = next;
        report.lastFloor = GetFloorsBelow(run.tower) + run.map.GetRoom(next).floor;
        report.roomsVisited.push_back(run.map.GetRoom(next).type);
        if (!VisitRoom(run, report, options.randomRewards))
        {
            return report;
        }

        run.map.MarkCleared(next);
        report.hpAfterFloor.push_back(run.player.hp);
        if (run.map.GetRoom(next).type == RoomType::Boss)
        {
            if (IsLastTower(run))
            {
                report.won = true;
                return report;
            }
            EnterNextTower(run);
        }
    }
}

RunReport PlayRun(CharacterId character, std::uint32_t seed)
{
    RunState run;
    return PlayRun(character, seed, run);
}
