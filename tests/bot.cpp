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

static int botHero = playerActor;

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
            if (hits && skill.type != IntentType::Pierce && !battle.WillClash(i, slot))
            {
                damage += battle.ModifyDamage(i, GetHeroActor(battle.GetSkillHero(i, slot)), GetDieBase(skill)) * skill.hits;
            }
        }
    }
    return damage;
}

static std::vector<int> GetCardTargets(const Battle &battle, const Card &card, int target)
{
    std::vector<int> targets;
    if (card.target != Target::AllEnemies && battle.IsEnemyAlive(target))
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
    Statuses source = battle.GetStatuses(botHero);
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

static int GetHitDamage(const Battle &battle, const Effect &effect, int enemyIndex, int bonus, bool first)
{
    const Enemy &enemy = battle.GetEnemies()[enemyIndex];
    switch (effect.type)
    {
    case EffectType::Damage:
        return Modify(battle, enemyIndex, effect.value + bonus, first);
    case EffectType::DamageFromBurn:
        return Modify(battle, enemyIndex, enemy.status.burn + battle.GetPlannedStatus(enemyIndex, StatusType::Burn), first);
    case EffectType::DamageFromThorns:
        return Modify(battle, enemyIndex, battle.GetStatuses(botHero).thorns, first);
    case EffectType::DamagePerAttack:
        return Modify(battle, enemyIndex, effect.value * (CountPlannedAttacks(battle) + 1), first);
    default:
        return 0;
    }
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

static bool IsEndHero(const Battle &battle, int heroSlot, bool fastest)
{
    if (heroSlot < 0)
    {
        return false;
    }
    const std::vector<int> &speeds = battle.GetHeroSpeeds();
    for (int i = 0; i < static_cast<int>(speeds.size()); i++)
    {
        bool other = fastest ? speeds[i] > speeds[heroSlot] : speeds[i] < speeds[heroSlot];
        if (i != heroSlot && battle.IsHeroAlive(battle.GetSlotHero(i)) && other)
        {
            return false;
        }
    }
    return true;
}

static float ScoreDice(const Battle &battle, const Card &card, int enemyIndex, int slot, int heroSlot)
{
    const Enemy &enemy = battle.GetEnemies()[enemyIndex];
    bool meets = battle.CanTakeClash(heroSlot, enemyIndex, slot);
    const Intent &skill = GetSkill(enemy, std::max(0, slot));
    bool guards = HasGuardDie(skill.type);
    bool strikes = meets && HasAttackDice(skill.type);
    float diceLeft = meets ? static_cast<float>(skill.hits) : 0.0f;
    float hpLeft = static_cast<float>(std::max(0, enemy.hp + enemy.block - battle.GetPlannedDamage(enemyIndex)));
    DiceRange theirs = meets ? battle.GetEnemyDice(enemyIndex, slot) : DiceRange{};
    int theirDamage = strikes ? battle.ModifyDamage(enemyIndex, botHero, GetDieBase(skill)) : 0;
    int poison = enemy.status.poison + battle.GetPlannedStatus(enemyIndex, StatusType::Poison);
    int burn = enemy.status.burn + battle.GetPlannedStatus(enemyIndex, StatusType::Burn);
    float total = 0.0f;
    float saved = 0.0f;
    float hpLoss = 0.0f;
    float riders = 0.0f;
    float land = 1.0f;
    float bonus = 0.0f;
    bool first = true;
    for (const Effect &effect : card.effects)
    {
        int extra = static_cast<int>(bonus + 0.5f);
        float met = std::min(1.0f, std::max(0.0f, diceLeft));
        if (IsHit(effect.type))
        {
            int damage = GetHitDamage(battle, effect, enemyIndex, extra, first);
            first = false;
            bonus = 0.0f;
            if (damage <= 0)
            {
                land = 0.0f;
            }
            else if (card.kind != CardKind::Attack || met <= 0.0f)
            {
                total += damage;
                land = 1.0f;
            }
            else if (guards)
            {
                total += damage - met * std::min(damage, skill.die);
                diceLeft -= met;
                land = 1.0f;
            }
            else
            {
                float win = GetWinPercent(GetDiceRange(damage), theirs) / 100.0f;
                land = 1.0f - met + met * win;
                total += damage * land;
                saved += met * win * theirDamage;
                diceLeft -= met;
            }
        }
        else if (effect.type == EffectType::Block)
        {
            int guard = effect.value + extra;
            bonus = 0.0f;
            land = strikes ? met * GetWinPercent(GetDiceRange(guard), theirs) / 100.0f : 0.0f;
            saved += strikes ? met * std::min(guard, theirDamage) : 0.0f;
            diceLeft -= strikes ? met : 0.0f;
        }
        else if (effect.type == EffectType::Evade)
        {
            float win = strikes ? GetWinPercent(GetDiceRange(effect.value + extra), theirs) / 100.0f : 0.0f;
            float alive = met;
            int count = static_cast<int>(diceLeft + 0.5f);
            bonus = 0.0f;
            land = met * win;
            for (int i = 0; i < count && strikes; i++)
            {
                saved += alive * win * theirDamage;
                diceLeft -= alive;
                alive *= win;
            }
        }
        else if (effect.type == EffectType::Counter)
        {
            int incoming = GetIncomingDamage(battle) - (strikes ? theirDamage * skill.hits : 0);
            int hit = Modify(battle, enemyIndex, effect.value + extra, true);
            riders += incoming > 0 ? (hit + std::min(hit, incoming) * blockWeight) / 2.0f : 0.0f;
            bonus = 0.0f;
        }
        else if (effect.type == EffectType::BoostNextDie)
        {
            bonus += effect.value * land;
        }
        else if (effect.type == EffectType::FastBoost)
        {
            bonus += IsEndHero(battle, heroSlot, true) ? effect.value : 0;
        }
        else if (effect.type == EffectType::SlowBoost)
        {
            bonus += IsEndHero(battle, heroSlot, false) ? effect.value : 0;
        }
        else if (card.target == Target::Self)
        {
            continue;
        }
        else if (effect.type == EffectType::TriggerPoison)
        {
            hpLoss += poison * land;
        }
        else if (effect.type == EffectType::ApplyStatus)
        {
            riders += effect.value * statusWeight * land;
        }
        else if (effect.type == EffectType::DoublePoison)
        {
            riders += poison * statusWeight * land;
        }
        else if (effect.type == EffectType::SpreadBurn)
        {
            riders += burn * (CountEnemiesAlive(battle) - 1) * statusWeight * land;
        }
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
    return score + riders;
}

static float ScoreSelfEffect(const Battle &battle, const Effect &effect, Target target)
{
    const HeroState &player = battle.GetPlayer().heroes[GetHeroIndex(botHero)];
    switch (effect.type)
    {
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
    default:
        break;
    }
    return 0.0f;
}

static float ScoreCard(const Battle &battle, int handIndex, int target, int slot, int heroSlot)
{
    const Card &card = GetCard(battle.GetDeck().GetHand()[handIndex]);
    botHero = GetHeroActor(battle.GetHandHero());
    float score = 0.0f;
    for (const Effect &effect : card.effects)
    {
        score += ScoreSelfEffect(battle, effect, card.target);
    }

    for (int enemyIndex : GetCardTargets(battle, card, target))
    {
        int enemySlot = card.target == Target::AllEnemies ? battle.GetAimedSkill(heroSlot, enemyIndex) : slot;
        score += ScoreDice(battle, card, enemyIndex, enemySlot, heroSlot);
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
    int bestHeroSlot = -1;
    int bestHero = -1;
    float bestScore = 0.0f;
    int enemyCount = static_cast<int>(battle.GetEnemies().size());
    int heroSlots = static_cast<int>(battle.GetHeroSpeeds().size());

    for (int hero = 0; hero < battle.GetHeroCount(); hero++)
    {
        battle.SelectHero(hero);
        int handCount = static_cast<int>(battle.GetDeck().GetHand().size());
        for (int card = 0; card < handCount; card++)
        {
            bool takes = battle.TakesSkill(GetCard(battle.GetDeck().GetHand()[card]));
            for (int target = -1; target < enemyCount; target++)
            {
                int slots = target == -1 ? 1 : CountSkills(battle.GetEnemies()[target]);
                for (int slot = 0; slot < slots; slot++)
                {
                    for (int heroSlot = takes ? heroSlots - 1 : -1; heroSlot >= (takes ? 0 : -1); heroSlot--)
                    {
                        if (!battle.CanPlayCard(card, target, slot, heroSlot))
                        {
                            continue;
                        }
                        float score = ScoreCard(battle, card, target, slot, heroSlot);
                        if (score > bestScore)
                        {
                            bestScore = score;
                            bestCard = card;
                            bestTarget = target;
                            bestSlot = slot;
                            bestHeroSlot = heroSlot;
                            bestHero = hero;
                        }
                    }
                }
            }
        }
    }

    if (bestCard == -1)
    {
        return false;
    }
    battle.SelectHero(bestHero);
    return battle.PlayCard(bestCard, bestTarget, bestSlot, bestHeroSlot);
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
    return GetTeamHp(run.player) * 100 / GetTeamMaxHp(run.player);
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
    bool healIsUseful = (GetTeamMaxHp(run.player) - GetTeamHp(run.player)) * 100 >= GetTeamMaxHp(run.player) * GetRestHeal(run);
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

RunReport PlayRun(std::uint32_t seed, RunState &run, const BotOptions &options)
{
    RunReport report;
    StartNewRun(run, seed, options.hard, options.starter);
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
        report.hpAfterFloor.push_back(GetTeamHp(run.player));
        if (run.map.GetRoom(next).type == RoomType::Boss)
        {
            if (IsLastTower(run))
            {
                report.won = true;
                return report;
            }
            EnterNextTower(run);
            if (!run.joinChoices.empty())
            {
                std::uniform_int_distribution<int> pick(0, static_cast<int>(run.joinChoices.size()) - 1);
                RecruitHero(run, pick(run.rng));
            }
        }
    }
}

RunReport PlayRun(std::uint32_t seed)
{
    RunState run;
    return PlayRun(seed, run);
}
