#include "battle.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "combat/damage.h"
#include "combat/emotion.h"
#include "combat/enemies/enemyAi.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "relics/relicDatabase.h"

Battle::Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
               BattleRule battleRule, bool hardMode)
    : player(playerState), relics(relicIds), hard(hardMode), rng(seed), rule(battleRule)
{
    teamSize = std::max(1, static_cast<int>(player.heroes.size()));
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

    heroStatus.assign(player.heroes.size(), Statuses{});
    heroBlock.assign(player.heroes.size(), 0);
    enemyGave.assign(player.heroes.size(), Statuses{});
    StaggerCopies();
    int heroCount = GetHeroCount();
    std::vector<std::vector<DeckCard>> heroCards(heroCount);
    for (int pass = 0; pass < 2; pass++)
    {
        for (const DeckCard &card : player.masterDeck)
        {
            CardOwner owner = GetCard(card).owner;
            bool shared = owner == CardOwner::Neutral || FindHero(player, owner) < 0;
            if (shared != (pass == 1))
            {
                continue;
            }
            int smallest = -1;
            for (int i = 0; i < heroCount; i++)
            {
                bool fits = shared || GetCharacter(player.heroes[i].character).cardOwner == owner;
                if (fits && (smallest == -1 || heroCards[i].size() < heroCards[smallest].size()))
                {
                    smallest = i;
                }
            }
            heroCards[smallest].push_back(card);
        }
    }
    decks.resize(heroCount);
    for (int i = 0; i < heroCount; i++)
    {
        decks[i].Init(heroCards[i], seed + static_cast<std::uint32_t>(i));
    }
    heroEmotion.assign(heroCount, 0);
    heroFeel.assign(heroCount, 0);
    heroPages.assign(heroCount, {});
    refill.assign(heroCount, false);
    energy.assign(heroCount, 0);
    nextDraw.assign(heroCount, 0);
    nextEnergy.assign(heroCount, 0);
    nextCards.assign(heroCount, {});
    RollSpeeds();
    ChooseEnemyIntents();
    StartPlayerTurn();
    TriggerRelics(RelicTrigger::BattleStart);
    CheckResult();
}

void Battle::StartPlayerTurn()
{
    attacksThisTurn = 0;
    skillsThisTurn = 0;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (turn == 1)
        {
            energy[i] += startingEnergy + CountHeroDice(i) - 1 + nextEnergy[i];
        }
        else
        {
            int regen = std::min(GetMaxEnergy(i), energy[i] + GetEnergyRegen(i));
            energy[i] = refill[i] ? std::max(energy[i], GetMaxEnergy(i)) : std::max(energy[i], regen);
            energy[i] += nextEnergy[i];
        }
        nextEnergy[i] = 0;
    }
    refill.assign(GetHeroCount(), false);
    bool unguarded = turn > 1 && guardedThisTurn == 0;
    guardedThisTurn = 0;
    guardWins = 0;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (heroStatus[i].fortress == 0)
        {
            heroBlock[i] = HasRelic(RelicId::Anchor) ? std::min(heroBlock[i], anchorBlock) : 0;
        }
    }
    if (GetTeamStatus(StatusType::Fortress) == 0)
    {
        int kept = HasRelic(RelicId::Anchor) ? anchorDice : 0;
        if (static_cast<int>(heldDice.size()) > kept)
        {
            heldDice.resize(kept);
        }
    }
    if (unguarded)
    {
        TriggerRelics(RelicTrigger::TurnEndNoBlock);
    }
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (IsHeroAlive(i))
        {
            DrawCards(i, GetTurnDraw(i) + nextDraw[i]);
        }
        for (DeckCard card : nextCards[i])
        {
            decks[i].AddToHand(card);
        }
        nextCards[i].clear();
        nextDraw[i] = 0;
    }
    if (!IsHeroAlive(handHero))
    {
        SelectHero(std::max(0, GetHealthyHero(player)));
    }
    TriggerRelics(RelicTrigger::TurnStart);
    TriggerSmolder();
    OfferEmotion();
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
    return static_cast<int>(heroSpeeds.size());
}

int Battle::GetSlotHero(int slot) const
{
    if (slot < 0 || slot >= static_cast<int>(slotHeroes.size()))
    {
        return -1;
    }
    return slotHeroes[slot];
}

int Battle::CountHeroDice(int hero) const
{
    const int baseDice[speedSlots] = {3, 2, 1};
    int dice = baseDice[std::min(teamSize, speedSlots) - 1];
    return dice + (heroEmotion[hero] >= emotionDieLevel ? 1 : 0);
}

int Battle::GetFreeHeroSlot(int hero) const
{
    int best = -1;
    for (int slot = 0; slot < CountSpeedSlots(); slot++)
    {
        if (slotHeroes[slot] == hero && IsHeroSlotFree(slot) && (best == -1 || IsFaster(slot, best)))
        {
            best = slot;
        }
    }
    return best;
}

bool Battle::IsHeroAlive(int hero) const
{
    return hero >= 0 && hero < GetHeroCount() && player.heroes[hero].hp > 0;
}

bool Battle::IsFaster(int heroSlot, int other) const
{
    return heroSpeeds[heroSlot] > heroSpeeds[other] || (heroSpeeds[heroSlot] == heroSpeeds[other] && heroSlot < other);
}

void Battle::RollSpeeds()
{
    heroSpeeds.clear();
    slotHeroes.clear();
    for (int i = 0; i < GetHeroCount(); i++)
    {
        const CharacterDefinition &hero = GetCharacter(player.heroes[i].character);
        for (int die = 0; die < CountHeroDice(i) && IsHeroAlive(i); die++)
        {
            const int evenSpeeds[maxSpeedSlots] = {5, 4, 2, 3, 6, 1};
            int slot = static_cast<int>(heroSpeeds.size());
            int speed = HasEvenDice() ? evenSpeeds[slot % maxSpeedSlots] : RollDie({hero.speedLow, hero.speedHigh});
            heroSpeeds.push_back(speed);
            slotHeroes.push_back(i);
        }
    }
}

int Battle::GetMaxEnergy(int hero) const
{
    int bonus = HasRelic(RelicId::MagicBattery) ? batteryEnergy : 0;
    return std::min(maxLight, startingEnergy + heroEmotion[hero]) + CountHeroDice(hero) - 1 + bonus;
}

int Battle::GetEnergyRegen(int hero) const
{
    return lightRegen * CountHeroDice(hero) + heroEmotion[hero] / emotionPerRegen;
}

int Battle::GetEmotionNeed(int hero) const
{
    const int needs[maxEmotion] = {2, 3, 4, 5, 6};
    return heroEmotion[hero] < maxEmotion ? needs[heroEmotion[hero]] : 0;
}

void Battle::Feel(int hero, int mine, int theirs)
{
    if (hero >= 0 && hero < GetHeroCount())
    {
        heroFeel[hero] += mine != theirs ? 1 : 0;
    }
}

void Battle::RaiseEmotion()
{
    for (int hero = 0; hero < GetHeroCount(); hero++)
    {
        while (heroEmotion[hero] < maxEmotion && heroFeel[hero] >= GetEmotionNeed(hero))
        {
            heroFeel[hero] -= GetEmotionNeed(hero);
            heroEmotion[hero]++;
            refill[hero] = true;
            emotionQueue.push_back(hero);
        }
    }
}

void Battle::OfferEmotion()
{
    while (emotionChoices.empty() && !emotionQueue.empty())
    {
        int hero = emotionQueue.front();
        CardOwner owner = GetCharacter(player.heroes[hero].character).cardOwner;
        std::vector<int> pool;
        for (int i = 0; i < CountEmotionPages() && IsHeroAlive(hero); i++)
        {
            const EmotionPage &page = GetEmotionPage(i);
            bool fits = page.owner == CardOwner::Neutral || page.owner == owner;
            bool taken = std::find(heroPages[hero].begin(), heroPages[hero].end(), i) != heroPages[hero].end();
            if (fits && !taken)
            {
                pool.push_back(i);
            }
        }
        while (!pool.empty() && static_cast<int>(emotionChoices.size()) < emotionOffer)
        {
            std::uniform_int_distribution<int> pick(0, static_cast<int>(pool.size()) - 1);
            int chosen = pick(rng);
            emotionChoices.push_back(pool[chosen]);
            pool.erase(pool.begin() + chosen);
        }
        if (emotionChoices.empty())
        {
            emotionQueue.erase(emotionQueue.begin());
        }
    }
}

bool Battle::ChooseEmotion(int index)
{
    if (index < 0 || index >= static_cast<int>(emotionChoices.size()) || IsOver())
    {
        return false;
    }
    int hero = emotionQueue.front();
    int chosen = emotionChoices[index];
    actingHero = hero;
    ApplyEffectToPlayer(GetEmotionPage(chosen).effect, Target::Self);
    actingHero = -1;
    heroPages[hero].push_back(chosen);
    emotionQueue.erase(emotionQueue.begin());
    emotionChoices.clear();
    OfferEmotion();
    return true;
}

bool Battle::IsHeroSlotFree(int heroSlot) const
{
    if (!IsHeroAlive(GetSlotHero(heroSlot)))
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
        if (aims && Meets(planned.heroSlot, enemyIndex, slot) && (best == -1 || IsFaster(planned.heroSlot, plan[best].heroSlot)))
        {
            best = i;
        }
    }
    return best;
}

bool Battle::CanTakeClash(int heroSlot, int enemyIndex, int slot) const
{
    int clasher = GetClasher(enemyIndex, slot);
    return Meets(heroSlot, enemyIndex, slot) && (clasher == -1 || IsFaster(heroSlot, plan[clasher].heroSlot));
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

bool Battle::CanUseHero(const Card &, int heroSlot) const
{
    return GetSlotHero(heroSlot) == handHero && IsHeroSlotFree(heroSlot);
}

bool Battle::SelectHero(int hero)
{
    if (hero < 0 || hero >= GetHeroCount())
    {
        return false;
    }
    handHero = hero;
    return true;
}

int Battle::GetGiftHero(bool cards) const
{
    if (IsHeroAlive(actingHero))
    {
        return actingHero;
    }
    int best = -1;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        int have = cards ? static_cast<int>(decks[i].GetHand().size()) : energy[i];
        int bestHave = best == -1 ? 0 : (cards ? static_cast<int>(decks[best].GetHand().size()) : energy[best]);
        if (IsHeroAlive(i) && (best == -1 || have < bestHave))
        {
            best = i;
        }
    }
    return std::max(0, best);
}

void Battle::GiveEnergy(int amount)
{
    int hero = GetGiftHero(false);
    if (resolving)
    {
        nextEnergy[hero] += amount;
        return;
    }
    energy[hero] += amount;
}

int Battle::PickHeroSlot(const Card &card, int enemyIndex, int slot) const
{
    if (IsEnemyAlive(enemyIndex) && CanClash(enemyIndex, slot) && CanUseHero(card, GetSkill(enemies[enemyIndex], slot).aim))
    {
        return GetSkill(enemies[enemyIndex], slot).aim;
    }
    int best = -1;
    for (int mine = 0; mine < CountSpeedSlots(); mine++)
    {
        bool meets = IsEnemyAlive(enemyIndex) && Meets(mine, enemyIndex, slot);
        bool bestMeets = best != -1 && IsEnemyAlive(enemyIndex) && Meets(best, enemyIndex, slot);
        bool better = best == -1 || (meets && !bestMeets) || (meets == bestMeets && IsFaster(mine, best));
        if (CanUseHero(card, mine) && better)
        {
            best = mine;
        }
    }
    return best;
}

int Battle::GetTurnDraw(int hero) const
{
    if (turn == 1)
    {
        return handSize;
    }
    int room = maxHand - static_cast<int>(decks[hero].GetHand().size());
    return std::max(0, std::min(drawPerTurn, room));
}

bool Battle::MarkOnce(std::vector<bool> &marks, int enemyIndex)
{
    if (!playingCard || enemyIndex < 0 || enemyIndex >= static_cast<int>(marks.size()))
    {
        return true;
    }
    bool first = !marks[enemyIndex];
    marks[enemyIndex] = true;
    return first;
}

void Battle::DrawCards(int hero, int count)
{
    if (resolving)
    {
        nextDraw[hero] += count;
        return;
    }
    int before = decks[hero].GetReshuffles();
    decks[hero].DrawCards(count);
    if (decks[hero].GetReshuffles() > before)
    {
        TriggerRelics(RelicTrigger::DeckShuffled);
    }
}

void Battle::OnPlayerHurt(int hero)
{
    if (player.heroes[hero].hp == 0)
    {
        return;
    }
    int wasActing = actingHero;
    actingHero = hero;
    if (!wasHurt)
    {
        wasHurt = true;
        TriggerRelics(RelicTrigger::FirstHpLoss);
    }
    actingHero = wasActing;
}

void Battle::OnEnemyKilled(int enemyIndex)
{
    int poison = enemies[enemyIndex].status.poison;
    if (poison > 0 && HasRelic(RelicId::VenomJar))
    {
        int next = PickRandomEnemy();
        if (next != -1)
        {
            ApplyStatus(GetActor(), next, StatusType::Poison, poison);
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

        relicEffect = true;
        ApplyEffectToPlayer(relic.effect, relic.target);
        relicEffect = false;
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

int Battle::GetTeamStatus(StatusType type) const
{
    int total = 0;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        total += IsHeroAlive(i) ? GetStatus(heroStatus[i], type) : 0;
    }
    return total;
}

int Battle::GetActor() const
{
    if (IsHeroAlive(actingHero))
    {
        return GetHeroActor(actingHero);
    }
    return GetHeroActor(std::max(0, GetHealthyHero(player)));
}

void Battle::ApplyStatusToHeroes(StatusType type, int amount)
{
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (IsHeroAlive(i))
        {
            ApplyStatus(GetHeroActor(i), GetHeroActor(i), type, amount);
        }
    }
}

void Battle::TriggerRadiance()
{
    int radiance = GetTeamStatus(StatusType::Radiance);
    if (radiance == 0 || guardWins == 0)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        LoseHp(i, radiance);
    }
    CheckResult();
}

void Battle::TriggerRhythm()
{
    if (attacksThisTurn % rhythmAttacks == 0)
    {
        for (int i = 0; i < GetHeroCount(); i++)
        {
            if (IsHeroAlive(i) && GetStatus(heroStatus[i], StatusType::Rhythm) > 0)
            {
                DrawCards(i, GetStatus(heroStatus[i], StatusType::Rhythm));
            }
        }
    }
}

void Battle::TriggerCinders()
{
    int target = PickRandomEnemy();
    int cinders = GetTeamStatus(StatusType::Cinders);
    if (cinders == 0 || target == -1)
    {
        return;
    }
    LoseHp(target, cinders);
    CheckResult();
}

void Battle::TriggerSmolder()
{
    int smolder = GetTeamStatus(StatusType::Smolder);
    if (smolder == 0)
    {
        return;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (IsEnemyAlive(i))
        {
            ApplyStatus(GetActor(), i, StatusType::Burn, smolder);
        }
    }
}

bool Battle::IsEnemyAlive(int index) const
{
    return index >= 0 && index < static_cast<int>(enemies.size()) && enemies[index].hp > 0;
}

const Statuses &Battle::GetStatuses(int actor) const
{
    if (IsHero(actor))
    {
        return heroStatus[GetHeroIndex(actor)];
    }
    return enemies[actor].status;
}

int Battle::ModifyDamage(int source, int target, int base) const
{
    return ::ModifyDamage(base, GetStatuses(source), GetStatuses(target));
}

int &Battle::EditHp(int actor)
{
    return IsHero(actor) ? player.heroes[GetHeroIndex(actor)].hp : enemies[actor].hp;
}

int &Battle::EditBlock(int actor)
{
    return IsHero(actor) ? heroBlock[GetHeroIndex(actor)] : enemies[actor].block;
}

Statuses &Battle::EditStatuses(int actor)
{
    return IsHero(actor) ? heroStatus[GetHeroIndex(actor)] : enemies[actor].status;
}

bool Battle::CanPlayCard(int handIndex, int targetIndex, int slot, int heroSlot) const
{
    if (IsOver() || !IsHeroAlive(handHero) || !decks[handHero].IsValidHandIndex(handIndex))
    {
        return false;
    }

    const Card &card = GetCard(decks[handHero].GetHand()[handIndex]);
    if (rule == BattleRule::NoSkills && card.kind == CardKind::Skill)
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
    if (TakesSkill(card) && (heroSlot == -1 ? PickHeroSlot(card, targetIndex, slot) == -1 : !CanUseHero(card, heroSlot)))
    {
        return false;
    }
    return card.cost == costX ? energy[handHero] > 0 : energy[handHero] >= card.cost;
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
        StoreDie(true, effect.value + rollBonus);
        break;
    case EffectType::BoostNextDie:
        if (wonClash)
        {
            dieBonus += effect.value;
        }
        break;
    case EffectType::FastBoost:
        dieBonus += IsEndSlot(true) ? effect.value : 0;
        break;
    case EffectType::SlowBoost:
        dieBonus += IsEndSlot(false) ? effect.value : 0;
        break;
    case EffectType::WinDraw:
        DrawCards(GetGiftHero(true), wonClash ? effect.value : 0);
        break;
    case EffectType::DrawCards:
        DrawCards(GetGiftHero(true), effect.value);
        break;
    case EffectType::GainEnergy:
        GiveEnergy(effect.value);
        break;
    case EffectType::LoseHp:
        LoseHp(GetHeroActor(IsHeroAlive(actingHero) ? actingHero : GetHealthyHero(player)), effect.value);
        if (!enemyTurn && !relicEffect)
        {
            TriggerRelics(RelicTrigger::HpLostOnTurn);
        }
        break;
    case EffectType::ApplyStatus:
        if (target == Target::Self && IsHeroAlive(actingHero))
        {
            ApplyStatus(GetActor(), GetActor(), effect.status, effect.value);
        }
        else if (target == Target::Self)
        {
            ApplyStatusToHeroes(effect.status, effect.value);
        }
        break;
    case EffectType::GainStatus:
        ApplyStatus(GetActor(), GetActor(), effect.status, effect.value);
        break;
    case EffectType::Heal:
        HealPlayer(IsHeroAlive(actingHero) && !relicEffect ? actingHero : GetHurtHero(player), effect.value);
        break;
    case EffectType::AddCard:
        for (int i = 0; i < effect.value; i++)
        {
            if (resolving)
            {
                nextCards[GetGiftHero(true)].push_back({effect.card, false});
            }
            else
            {
                decks[GetGiftHero(true)].AddToHand({effect.card, false});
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
    else if (effect.type == EffectType::DamageFromThorns && GetStatuses(GetActor()).thorns > 0)
    {
        HitEnemy(enemyIndex, GetStatuses(GetActor()).thorns);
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
        ApplyStatus(GetActor(), enemyIndex, StatusType::Poison, enemies[enemyIndex].status.poison);
    }
    else if (effect.type == EffectType::ApplyStatus)
    {
        ApplyStatus(GetActor(), enemyIndex, effect.status, effect.value);
    }
}

bool Battle::CanClash(int enemyIndex, int slot) const
{
    if (!IsEnemyAlive(enemyIndex) || slot < 0 || slot >= CountSkills(enemies[enemyIndex]))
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
    return card.target != Target::Self || CountBlockDice(card) > 0;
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

DiceRange Battle::GetPlayerDice(int enemyIndex, int base, int hero) const
{
    return GetDiceRange(ModifyDamage(IsHeroAlive(hero) ? GetHeroActor(hero) : GetActor(), enemyIndex, base));
}

int Battle::GetSkillHero(int enemyIndex, int slot) const
{
    if (IsHeroAlive(GetSlotHero(playingSlot)))
    {
        return GetSlotHero(playingSlot);
    }
    if (IsHeroAlive(targetHero))
    {
        return targetHero;
    }
    int clasher = GetClasher(enemyIndex, slot);
    int hero = clasher != -1 ? plan[clasher].hero : std::max(0, GetSlotHero(GetSkill(enemies[enemyIndex], slot).aim));
    for (int step = 0; step < GetHeroCount() && !IsHeroAlive(hero); step++)
    {
        hero = (hero + 1) % GetHeroCount();
    }
    return std::max(0, hero);
}

bool Battle::IsEndSlot(bool fastest) const
{
    if (!IsHeroAlive(GetSlotHero(playingSlot)))
    {
        return false;
    }
    for (int i = 0; i < CountSpeedSlots(); i++)
    {
        if (i != playingSlot && IsHeroAlive(GetSlotHero(i)) && IsFaster(i, playingSlot) == fastest)
        {
            return false;
        }
    }
    return true;
}

DiceRange Battle::GetEnemyDice(int enemyIndex, int slot) const
{
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    if (HasGuardDie(skill.type))
    {
        return GetDiceRange(skill.die);
    }
    return GetDiceRange(ModifyDamage(enemyIndex, GetHeroActor(GetSkillHero(enemyIndex, slot)), GetDieBase(skill)));
}

int Battle::RollDie(DiceRange range)
{
    if (HasEvenDice())
    {
        return (range.low + range.high) / 2;
    }
    std::uniform_int_distribution<int> roll(range.low, range.high);
    return roll(rng);
}

void Battle::LandEnemyDie(int enemyIndex, int slot, int roll)
{
    Intent skill = GetSkill(enemies[enemyIndex], slot);
    int hero = GetHeroActor(GetSkillHero(enemyIndex, slot));
    int dealt = DealRoll(enemyIndex, hero, roll, skill.type == IntentType::Pierce);
    if (skill.type == IntentType::Drain)
    {
        HealEnemy(enemyIndex, enemyIndex, dealt);
    }
    if (skill.type == IntentType::Debuff && roll > 0 && !IsOver())
    {
        ApplyStatus(enemyIndex, hero, skill.status, skill.value);
    }
    if (skill.type == IntentType::Buff && roll > 0 && IsEnemyAlive(enemyIndex) && !IsOver())
    {
        ApplyStatus(enemyIndex, enemyIndex, StatusType::Strength, skill.value);
    }
}

int Battle::BreakGuard(int enemyIndex, int slot, int mine)
{
    int guard = RollDie(GetEnemyDice(enemyIndex, slot));
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    skill.hits--;
    AddEvent(BattleEventType::Clash, GetActor(), enemyIndex, mine);
    events.back().otherRoll = guard;
    events.back().hitsLeft = skill.hits;
    events.back().guarded = true;
    events.back().slot = slot;
    Feel(GetHeroIndex(GetActor()), mine, guard);
    return mine > guard ? mine : 0;
}

bool Battle::WinClash(int enemyIndex, int slot, int mine)
{
    int theirs = RollDie(GetEnemyDice(enemyIndex, slot));
    Intent &skill = EditSkill(enemies[enemyIndex], slot);
    skill.hits--;
    AddEvent(BattleEventType::Clash, GetActor(), enemyIndex, mine);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = skill.hits;
    events.back().slot = slot;
    Feel(GetHeroIndex(GetActor()), mine, theirs);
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
    AddEvent(BattleEventType::Guard, enemyIndex, GetHeroActor(GetSkillHero(enemyIndex, slot)), guard);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = skill.hits;
    events.back().slot = slot;
    Feel(GetSkillHero(enemyIndex, slot), guard, theirs);
    LandEnemyDie(enemyIndex, slot, std::max(0, theirs - guard));
    return guard >= theirs;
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
        AddEvent(BattleEventType::Guard, enemyIndex, GetHeroActor(GetSkillHero(enemyIndex, slot)), mine);
        events.back().otherRoll = theirs;
        events.back().hitsLeft = skill.hits;
        events.back().slot = slot;
        events.back().evade = true;
        Feel(GetSkillHero(enemyIndex, slot), mine, theirs);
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
    if (!playingCard)
    {
        StoreDie(false, amount);
        return;
    }
    if (planTarget == -1)
    {
        landed.assign(enemies.size(), false);
    }
    for (int enemyIndex : GetGuardTargets())
    {
        int slot = GetDuelSlot(enemyIndex);
        bool faces = amount > 0 && slot != -1 && HasAttackDice(GetSkill(enemies[enemyIndex], slot).type);
        bool won = faces && GuardDie(enemyIndex, slot, amount + rollBonus);
        wonClash = won;
        if (faces)
        {
            SetLanded(enemyIndex, won);
        }
        if (won)
        {
            WinGuard();
        }
    }
}

void Battle::RollEvade(int amount)
{
    if (!playingCard)
    {
        RollBlock(amount);
        return;
    }
    if (planTarget == -1)
    {
        landed.assign(enemies.size(), false);
    }
    for (int enemyIndex : GetGuardTargets())
    {
        int slot = GetDuelSlot(enemyIndex);
        bool faces = amount > 0 && slot != -1 && HasAttackDice(GetSkill(enemies[enemyIndex], slot).type);
        bool won = faces && EvadeDice(enemyIndex, slot, amount + rollBonus);
        wonClash = won;
        if (faces)
        {
            SetLanded(enemyIndex, won);
        }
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
    AddEvent(BattleEventType::Block, GetActor(), GetActor(), 0);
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
    int hero = GetHeroActor(GetSkillHero(enemyIndex, 0));
    if (!die.attack)
    {
        heldDice.erase(heldDice.begin());
        int guard = RollDie(GetDiceRange(die.base));
        AddEvent(BattleEventType::Guard, enemyIndex, hero, guard);
        events.back().otherRoll = roll;
        events.back().hitsLeft = -1;
        return std::max(0, roll - guard);
    }
    int mine = RollDie(GetPlayerDice(enemyIndex, die.base, GetHeroIndex(hero)));
    AddEvent(BattleEventType::Clash, hero, enemyIndex, mine);
    events.back().otherRoll = roll;
    events.back().hitsLeft = -1;
    events.back().counter = true;
    Feel(GetHeroIndex(hero), mine, roll);
    if (mine <= roll)
    {
        heldDice.erase(heldDice.begin());
        return mine == roll ? 0 : roll;
    }
    DealRoll(hero, enemyIndex, mine);
    return 0;
}

void Battle::HitEnemy(int enemyIndex, int amount)
{
    if (!playingCard || amount <= 0)
    {
        DealDamage(GetActor(), enemyIndex, amount);
    }
    else
    {
        Statuses later = GetStatuses(GetActor());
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
        std::size_t next = events.size();
        DealRoll(GetActor(), enemyIndex, roll);
        if (resolving && slot == -1 && next < events.size())
        {
            bool aimed = enemyIndex < static_cast<int>(duelSlots.size()) && duelSlots[enemyIndex] != -1;
            events[next].direct = true;
            events[next].spent = aimed && GetSkill(enemies[enemyIndex], duelSlots[enemyIndex]).hits <= 0;
        }
    }
    int toxicTips = GetStatuses(GetActor()).toxicTips;
    if (toxicTips > 0 && IsEnemyAlive(enemyIndex))
    {
        ApplyStatus(GetActor(), enemyIndex, StatusType::Poison, toxicTips);
    }
}

void Battle::SpreadBurn(int enemyIndex)
{
    int burn = enemies[enemyIndex].status.burn;
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i != enemyIndex && burn > 0 && IsEnemyAlive(i))
        {
            ApplyStatus(GetActor(), i, StatusType::Burn, burn);
        }
    }
}

bool Battle::PlayCard(int handIndex, int targetIndex, int slot, int heroSlot)
{
    if (!CanPlayCard(handIndex, targetIndex, slot, heroSlot))
    {
        return false;
    }

    DeckCard played = decks[handHero].TakeFromHand(handIndex);
    const Card &card = GetCard(played);
    int before = energy[handHero];
    actingHero = handHero;
    int repeats = PayForCard(card);
    std::vector<int> slots(enemies.size(), -1);
    if (!TakesSkill(card))
    {
        targetIndex = -1;
        heroSlot = -1;
    }
    else if (card.target == Target::AllEnemies)
    {
        targetIndex = -1;
        heroSlot = heroSlot == -1 ? PickHeroSlot(card, -1, 0) : heroSlot;
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            slots[i] = GetAimedSkill(heroSlot, i);
        }
    }
    else
    {
        heroSlot = heroSlot == -1 ? PickHeroSlot(card, targetIndex, slot) : heroSlot;
        slots[targetIndex] = slot;
    }
    bool locked = UseFlowEffects(card, repeats);
    actingHero = -1;
    int place = 0;
    while (place < static_cast<int>(plan.size()) && (heroSlot == -1 ? plan[place].heroSlot == -1 : plan[place].heroSlot == -1 || IsFaster(plan[place].heroSlot, heroSlot)))
    {
        place++;
    }
    plan.insert(plan.begin() + place, {played, targetIndex, before - energy[handHero], repeats, locked, slots, heroSlot, handHero});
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
    energy[plan[planIndex].hero] += plan[planIndex].paid;
    decks[plan[planIndex].hero].AddToHand(plan[planIndex].card);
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
    landed.assign(enemies.size(), true);
    if (!IsOver())
    {
        TriggerCardRelics(card);
    }
    CheckResult();
    decks[std::max(0, actingHero)].PutAway(played, card.exhaust || card.kind == CardKind::Power);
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
    if (!IsHeroAlive(card.hero))
    {
        decks[card.hero].PutAway(card.card, false);
        return;
    }
    actingHero = card.hero;
    AddEvent(BattleEventType::CardStart, GetActor(), GetActor(), index);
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
    targetHero = card.hero;
    for (int enemy = 0; enemy < static_cast<int>(duels.size()) && !IsOver(); enemy++)
    {
        if (duels[enemy] != -1 && IsEnemyAlive(enemy) && enemies[enemy].id == ids[enemy])
        {
            RunSkill(enemy, duels[enemy]);
        }
    }
    targetHero = -1;
    actingHero = -1;
}

static bool ActsFirst(const TurnAct &a, const TurnAct &b)
{
    return a.speed > b.speed;
}

void Battle::ResolveTurn()
{
    std::vector<int> before = energy;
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
            decks[planned[i].hero].PutAway(planned[i].card, false);
        }
    }
    if (count > 0 && !IsOver())
    {
        AddEvent(BattleEventType::CardStart, GetActor(), GetActor(), count);
    }
    resolving = false;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        nextEnergy[i] += std::max(0, energy[i] - before[i]);
        energy[i] = std::min(energy[i], before[i]);
    }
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
                damage += ModifyDamage(GetHeroActor(planned.hero), enemyIndex, effect.value) * planned.repeats;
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
        int spent = std::min(energy[handHero], maxRepeats);
        energy[handHero] -= spent;
        return spent;
    }
    energy[handHero] -= card.cost;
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

    while (IsChoosingEmotion())
    {
        ChooseEmotion(0);
    }
    enemyGave.assign(player.heroes.size(), Statuses{});
    playerGave.assign(enemies.size(), Statuses{});
    ResolveTurn();
    CheckResult();
    if (IsOver())
    {
        return;
    }
    TriggerRadiance();
    FinishEnemies();
    if (IsOver())
    {
        return;
    }
    for (int hero = 0; hero < GetHeroCount(); hero++)
    {
        Statuses heroBefore = heroStatus[hero];
        for (int i = 0; i < statusCount; i++)
        {
            StatusType type = static_cast<StatusType>(i);
            AddStatus(heroBefore, type, -GetStatus(enemyGave[hero], type));
        }
        TickStatuses(heroStatus[hero], heroBefore);
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        Statuses before = enemies[i].status;
        for (int type = 0; type < statusCount && i < static_cast<int>(playerGave.size()); type++)
        {
            AddStatus(before, static_cast<StatusType>(type), -GetStatus(playerGave[i], static_cast<StatusType>(type)));
        }
        TickStatuses(enemies[i].status, before);
    }
    turn++;
    RaiseEmotion();
    RollSpeeds();
    ChooseEnemyIntents();

    for (int hero = 0; hero < GetHeroCount() && !IsOver(); hero++)
    {
        if (IsHeroAlive(hero))
        {
            TakeDamageOverTime(GetHeroActor(hero));
            CheckResult();
        }
    }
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
        bool slowBurn = !IsHero(actor) && HasRelic(RelicId::OilLamp);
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
    int hero = GetHeroActor(IsHeroAlive(targetHero) ? targetHero : std::max(0, GetHealthyHero(player)));
    int roll = RollDie(GetDiceRange(ModifyDamage(enemyIndex, hero, amount)));
    if (!pierce)
    {
        roll = FaceHeldDice(enemyIndex, roll);
    }
    return DealRoll(enemyIndex, hero, roll, pierce);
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
    if (IsHero(target) && hpAfter < hpBefore)
    {
        OnPlayerHurt(GetHeroIndex(target));
    }
    if (!IsHero(target) && hpAfter == 0)
    {
        OnEnemyKilled(target);
    }
    if (!IsHero(target) && hp > 0 && hp < hpBefore)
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
        if (IsHero(attacker) && !MarkOnce(pricked, target))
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
    if (!IsHero(target) && hp == 0)
    {
        OnEnemyKilled(target);
    }
    if (IsHero(target) && hp < hpBefore)
    {
        OnPlayerHurt(GetHeroIndex(target));
    }
}

void Battle::HealPlayer(int hero, int amount)
{
    if (!IsHeroAlive(hero))
    {
        return;
    }
    int hpBefore = player.heroes[hero].hp;
    HealHero(player.heroes[hero], amount);
    AddEvent(BattleEventType::Heal, GetHeroActor(hero), GetHeroActor(hero), player.heroes[hero].hp - hpBefore);
}

void Battle::ApplyStatus(int source, int target, StatusType type, int amount)
{
    AddStatus(EditStatuses(target), type, amount);
    if (!IsHero(source) && IsHero(target) && amount > 0)
    {
        AddStatus(enemyGave[GetHeroIndex(target)], type, amount);
    }
    if (IsHero(source) && target >= 0 && target < static_cast<int>(playerGave.size()) && amount > 0)
    {
        AddStatus(playerGave[target], type, amount);
    }
    AddEvent(BattleEventType::Status, source, target, amount, type);
}

void Battle::CheckResult()
{
    if (GetTeamHp(player) <= 0)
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
