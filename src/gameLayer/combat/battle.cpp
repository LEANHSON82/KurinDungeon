#include "battle.h"
#include <algorithm>
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/damage.h"
#include "combat/enemies/enemyAi.h"
#include "combat/enemies/enemyDatabase.h"
#include "relics/relicDatabase.h"

struct TurnAct
{
    int speed = 0;
    int hero = -1;
    int enemy = -1;
    int slot = 0;
    int tag = 0;
};

Battle::Battle(PlayerState &playerState, const std::vector<EnemyId> &enemyIds, const std::vector<RelicId> &relicIds, std::uint32_t seed,
               BattleRule battleRule, bool hardMode)
    : player(playerState), relics(relicIds), hard(hardMode), rng(seed), rule(battleRule)
{
    for (EnemyId id : enemyIds)
    {
        enemies.push_back(MakeEnemy(id));
        if (rule == BattleRule::StrongEnemies)
        {
            enemies.back().status.strength += strongEnemyStrength;
        }
    }
    enemySlots = static_cast<int>(enemies.size());
    for (const Enemy &enemy : enemies)
    {
        enemySlots = AddsEnemies(enemy.id) ? maxEnemies : enemySlots;
    }
    StaggerCopies();
    enemyFresh.assign(enemies.size(), Statuses{});

    heroes.resize(player.heroes.size());
    for (int i = 0; i < GetHeroCount(); i++)
    {
        heroes[i].bag.Init(player.heroes[i].skills, seed + static_cast<std::uint32_t>(i));
    }
    for (RelicId id : relics)
    {
        AddPower(GetRelic(id));
    }
    for (int i = 1; i < keywordCount; i++)
    {
        Keyword keyword = static_cast<Keyword>(i);
        if (CountKeyword(relics, keyword) >= setSize)
        {
            AddPower(GetSetBonus(keyword));
        }
    }

    RollSpeeds();
    BeginTraits();
    ChooseEnemyIntents();
    TriggerRelics(RelicTrigger::BattleStart);
    StartPlayerTurn();
    CheckResult();
}

void Battle::AddPower(Relic power)
{
    power.effect.value += power.grow * CountStyle(player, power.keyword);
    powers.push_back(power);
}

void Battle::StartPlayerTurn()
{
    for (HeroFighter &hero : heroes)
    {
        hero.plan = PlannedSkill{};
        hero.guardSlot = 0;
        hero.bag.Fill();
    }
    GainEnergy(turnEnergy);
    TriggerRelics(RelicTrigger::TurnStart);
    if (turn == 3)
    {
        TriggerRelics(RelicTrigger::ThirdTurn);
    }
}

void Battle::RollSpeeds()
{
    const int evenSpeeds[maxTeamSize] = {5, 4, 3, 2, 1};
        for (int i = 0; i < GetHeroCount(); i++)
    {
        const CharacterDefinition &definition = GetCharacter(player.heroes[i].character);
        int bonus = HelpsHero(RelicId::ScoutBoots, i) ? bootSpeed : 0;
        heroes[i].speed = HasEvenDice() ? evenSpeeds[i % maxTeamSize] : RollDie({definition.speedLow, definition.speedHigh}) + bonus;
        heroes[i].speed = std::max(1, heroes[i].speed - heroes[i].slowed);
        heroes[i].slowed = 0;
    }
}

int Battle::FindSpecial(int hero, int choice) const
{
    const std::vector<DeckCard> &specials = player.heroes[hero].specials;
    for (int i = 0; i < static_cast<int>(specials.size()); i++)
    {
        if (GetCard(specials[i].id).tier == choice - firstSpecial + 1)
        {
            return i;
        }
    }
    return -1;
}

bool Battle::HasChoice(int hero, int choice) const
{
    if (hero < 0 || hero >= GetHeroCount() || choice < 0 || choice >= choiceCount)
    {
        return false;
    }
    if (choice >= firstSpecial)
    {
        return FindSpecial(hero, choice) != -1;
    }
    return choice == guardChoice || choice < static_cast<int>(heroes[hero].bag.GetOffer().size());
}

DeckCard Battle::GetChoice(int hero, int choice) const
{
    if (choice >= firstSpecial)
    {
        return player.heroes[hero].specials[FindSpecial(hero, choice)];
    }
    if (choice == guardChoice)
    {
        return player.heroes[hero].guard;
    }
    return heroes[hero].bag.GetOffer()[choice];
}

int Battle::GetPlannedCost(int except) const
{
    int cost = 0;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (i != except && heroes[i].plan.choice >= firstSpecial)
        {
            cost += GetEnergyCost(GetCard(heroes[i].plan.card));
        }
    }
    return cost;
}

bool Battle::CanAfford(int hero, int choice) const
{
    return GetPlannedCost(hero) + GetEnergyCost(GetCard(GetChoice(hero, choice))) <= energy;
}

int Battle::GetEnergyLeft() const
{
    return energy - GetPlannedCost(-1);
}

void Battle::GainEnergy(int amount)
{
    energy = AddEnergy(energy, amount);
}

void Battle::EarnEnergy(int mine, int theirs)
{
    if (charged || mine <= theirs)
    {
        return;
    }
    charged = true;
    GainEnergy(clashEnergy);
    events.back().energy = clashEnergy;
}

bool Battle::CanUse(int hero, int choice) const
{
    if (IsOver() || !IsHeroAlive(hero) || !HasChoice(hero, choice))
    {
        return false;
    }
    if (choice >= firstSpecial)
    {
        return !IsLocked(hero) && CanAfford(hero, choice);
    }
    return rule != BattleRule::NoSkills || choice != guardChoice;
}

bool Battle::CanChoose(int hero, int choice, int target, int slot) const
{
    return CanUse(hero, choice) && IsEnemyAlive(target) && slot >= 0 && slot < CountSkills(enemies[target]);
}

bool Battle::Choose(int hero, int choice, int target, int slot)
{
    if (!CanChoose(hero, choice, target, slot))
    {
        return false;
    }
    heroes[hero].plan = {choice, GetChoice(hero, choice), target, slot};
    if (choice != guardChoice)
    {
        heroes[hero].guardSlot = 0;
    }
    return true;
}

void Battle::ClearChoice(int hero)
{
    if (hero >= 0 && hero < GetHeroCount())
    {
        heroes[hero].plan = PlannedSkill{};
        heroes[hero].guardSlot = 0;
    }
}

void Battle::SetGuardSlot(int hero, int slot)
{
    if (hero >= 0 && hero < GetHeroCount() && slot >= 0 && slot < offerSize)
    {
        heroes[hero].guardSlot = slot;
    }
}

bool Battle::IsHeroAlive(int hero) const
{
    return hero >= 0 && hero < GetHeroCount() && player.heroes[hero].hp > 0;
}

int Battle::CountHeroesAlive() const
{
    int count = 0;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        count += IsHeroAlive(i) ? 1 : 0;
    }
    return count;
}

int Battle::GetMoraleLimit() const
{
    return moraleLimit + (HasRelic(RelicId::MagicBattery) ? 1 : 0);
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

bool Battle::Meets(int hero, int enemyIndex, int slot) const
{
    if (!IsHeroAlive(hero) || !CanClash(enemyIndex, slot))
    {
        return false;
    }
    const Intent &skill = GetSkill(enemies[enemyIndex], slot);
    return skill.aim == hero || heroes[hero].speed > skill.speed;
}

int Battle::GetClasher(int enemyIndex, int slot) const
{
    int best = -1;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        const PlannedSkill &plan = heroes[i].plan;
        bool aims = plan.choice != noChoice && plan.target == enemyIndex && plan.slot == slot;
        if (aims && Meets(i, enemyIndex, slot) && (best == -1 || heroes[i].speed > heroes[best].speed))
        {
            best = i;
        }
    }
    return best;
}

bool Battle::CanTakeClash(int hero, int enemyIndex, int slot) const
{
    int clasher = GetClasher(enemyIndex, slot);
    bool faster = clasher == -1 || clasher == hero || heroes[hero].speed > heroes[clasher].speed || (heroes[hero].speed == heroes[clasher].speed && hero < clasher);
    return Meets(hero, enemyIndex, slot) && faster;
}

bool Battle::IsEndHero(int hero, bool fastest) const
{
    for (int i = 0; i < GetHeroCount(); i++)
    {
        bool ahead = fastest ? heroes[i].speed > heroes[hero].speed : heroes[i].speed < heroes[hero].speed;
        if (IsHeroAlive(i) && ahead)
        {
            return false;
        }
    }
    return true;
}

int Battle::GetDieBonus(int hero, int enemyIndex, int slot, bool clashing) const
{
    int bonus = 0;
    if (!clashing && HelpsHero(RelicId::LightQuiver, hero))
    {
        bonus += quiverDie;
    }
    bool ambush = player.heroes[hero].character == CharacterId::Assassin && IsEnemyAlive(enemyIndex);
    if (ambush && heroes[hero].speed > GetSkill(enemies[enemyIndex], slot).speed)
    {
        bonus += ambushDie;
    }
    return bonus;
}

static DiceRange Shift(DiceRange range, int amount)
{
    if (range.high <= 0)
    {
        return range;
    }
    return {std::max(1, range.low + amount), std::max(1, range.high + amount)};
}

DiceRange Battle::GetHeroDice(int hero, const Effect &effect, int enemyIndex, int bonus) const
{
    Statuses mine = heroes[hero].status;
    Statuses theirs = IsEnemyAlive(enemyIndex) ? enemies[enemyIndex].status : Statuses{};
    int base = effect.value;
    switch (effect.type)
    {
    case EffectType::DamageFromBurn:
        base = theirs.burn;
        break;
    case EffectType::DamageFromThorns:
        base = mine.thorns;
        break;
    case EffectType::DamageFromBleed:
        base = theirs.bleed;
        break;
    case EffectType::DamageFromMomentum:
        base = mine.momentum * effect.value;
        mine.momentum = 0;
        break;
    case EffectType::DamageWhenHurt:
        base = player.heroes[hero].hp * 2 < player.heroes[hero].maxHp ? effect.value : 0;
        break;
    default:
        break;
    }
    if (base <= 0)
    {
        return {0, 0};
    }
    if (IsGuard(effect.type))
    {
        return Shift(GetDiceRange(base + bonus), heroes[hero].morale);
    }
    if (player.heroes[hero].character == CharacterId::Wizard && theirs.burn > 0)
    {
        bonus += kindleHit;
    }
    const HeroState &state = player.heroes[hero];
    if (state.character == CharacterId::Berserker && state.hp * 2 < state.maxHp)
    {
        bonus += rageDie;
    }
    mine.strength += mine.momentum;
    return Shift(GetDiceRange(::ModifyDamage(base + bonus, mine, theirs)), heroes[hero].morale);
}

DiceRange Battle::GetEnemyDice(int enemyIndex, int slot, int hero) const
{
    return GetIntentDice(enemyIndex, GetSkill(enemies[enemyIndex], slot), hero);
}

DiceRange Battle::GetIntentDice(int enemyIndex, const Intent &skill, int hero) const
{
    const Statuses &theirs = enemies[enemyIndex].status;
    bool hexed = player.heroes[hero].character == CharacterId::Hexer && (theirs.weak > 0 || theirs.vulnerable > 0);
    int base = HasGuardDie(skill.type) ? skill.die : ModifyDamage(enemyIndex, GetHeroActor(hero), GetDieBase(skill) + GetTraitDie(enemyIndex, skill, hero));
    return Shift(GetDiceRange(base), hexed ? -hexDie : 0);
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

static bool ActsFirst(const TurnAct &a, const TurnAct &b)
{
    return a.speed > b.speed;
}

void Battle::ResolveTurn()
{
    energy = GetEnergyLeft();
    std::vector<bool> played(heroes.size(), false);
    std::vector<TurnAct> acts;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (HasPlan(i))
        {
            acts.push_back({heroes[i].speed, i, -1, 0, 0});
        }
    }
    for (int enemy = 0; enemy < static_cast<int>(enemies.size()); enemy++)
    {
        for (int slot = 0; IsEnemyAlive(enemy) && slot < CountSkills(enemies[enemy]); slot++)
        {
            acts.push_back({GetSkill(enemies[enemy], slot).speed, -1, enemy, slot, enemies[enemy].tag});
        }
    }
    std::stable_sort(acts.begin(), acts.end(), ActsFirst);

    for (const TurnAct &act : acts)
    {
        if (IsOver())
        {
            break;
        }
        if (act.hero != -1)
        {
            PlayHero(act.hero, played);
            continue;
        }
        if (!IsSameEnemy(act.enemy, act.tag) || GetSkill(enemies[act.enemy], act.slot).done)
        {
            continue;
        }
        int clasher = GetClasher(act.enemy, act.slot);
        if (clasher != -1)
        {
            PlayHero(clasher, played);
        }
        else
        {
            RunSkill(act.enemy, act.slot, PickLivingHero(GetSkill(enemies[act.enemy], act.slot).aim));
        }
    }
}

void Battle::PlayHero(int hero, std::vector<bool> &played)
{
    if (played[hero])
    {
        return;
    }
    played[hero] = true;
    PlannedSkill plan = heroes[hero].plan;
    heroes[hero].plan = PlannedSkill{};
    if (!IsHeroAlive(hero))
    {
        return;
    }
    if (plan.choice < firstSpecial)
    {
        heroes[hero].bag.Use(plan.choice == guardChoice ? heroes[hero].guardSlot : plan.choice);
    }
    else
    {
        ForgetSpecial(player.heroes[hero], plan.card.id);
    }
    AddEvent(BattleEventType::CardStart, GetHeroActor(hero), GetHeroActor(hero), hero);
    bool clashing = Meets(hero, plan.target, plan.slot);
    if (!IsEnemyAlive(plan.target))
    {
        plan.target = GetFirstEnemyAlive();
        plan.slot = 0;
        clashing = false;
    }
    if (plan.slot >= CountSkills(enemies[plan.target]))
    {
        plan.slot = 0;
    }
    int tag = enemies[plan.target].tag;
    ResolveSkill(hero, plan, clashing);
    if (clashing && !IsOver() && IsSameEnemy(plan.target, tag) && !GetSkill(enemies[plan.target], plan.slot).done)
    {
        RunSkill(plan.target, plan.slot, PickLivingHero(hero));
    }
}

static bool NeedsEnemy(EffectType type)
{
    switch (type)
    {
    case EffectType::ApplyStatus:
    case EffectType::DoublePoison:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        return true;
    default:
        return IsHit(type);
    }
}

void Battle::ResolveSkill(int hero, const PlannedSkill &plan, bool clashing)
{
    const Card &card = GetCard(plan.card);
    actor = hero;
    duelEnemy = plan.target;
    duelTag = enemies[plan.target].tag;
    duelSlot = clashing ? plan.slot : -1;
    aimedSlot = plan.slot;
    dieBonus = 0;
    firstDie = true;
    landed = true;
    pricked = false;
    angered = false;
    scorched = false;
    charged = !EarnsEnergy(card);
    counted = false;
    duelBurn = 0;
    for (const Effect &effect : card.effects)
    {
        bool targetAlive = IsSameEnemy(duelEnemy, duelTag);
        if (targetAlive)
        {
            duelBurn = enemies[duelEnemy].status.burn;
        }
        if (!targetAlive && effect.type == EffectType::SpreadBurn)
        {
            SpreadBurn(-1, duelBurn);
        }
        if (!targetAlive && NeedsEnemy(effect.type))
        {
            continue;
        }
        ApplySkillEffect(card, effect);
        CheckResult();
        if (result == BattleResult::Lost || !IsHeroAlive(hero))
        {
            break;
        }
        if (!IsSameEnemy(duelEnemy, duelTag))
        {
            duelSlot = -1;
            if (card.target == Target::AllEnemies && !IsOver())
            {
                duelEnemy = GetFirstEnemyAlive();
                duelTag = enemies[duelEnemy].tag;
                aimedSlot = 0;
            }
        }
    }
    if (card.kind == CardKind::Attack && !IsOver())
    {
        attacksUsed++;
        TriggerRelics(RelicTrigger::AttackUsed, attacksUsed);
        CheckResult();
    }
    actor = -1;
}

void Battle::ApplySkillEffect(const Card &card, const Effect &effect)
{
    if (IsHit(effect.type))
    {
        RollHeroDie(card, effect);
        return;
    }
    if (IsGuard(effect.type))
    {
        RollGuardDie(effect);
        return;
    }
    switch (effect.type)
    {
    case EffectType::BoostNextDie:
        dieBonus += landed ? effect.value : 0;
        break;
    case EffectType::FastBoost:
        dieBonus += IsEndHero(actor, true) ? effect.value : 0;
        break;
    case EffectType::SlowBoost:
        dieBonus += IsEndHero(actor, false) ? effect.value : 0;
        break;
    case EffectType::ApplyStatus:
    case EffectType::DoublePoison:
    case EffectType::TriggerPoison:
    case EffectType::SpreadBurn:
        ApplyRider(card, effect);
        break;
    default:
        ApplyTeamEffect(effect, actor);
        break;
    }
}

void Battle::SpendEnemyDie()
{
    Intent &skill = EditSkill(enemies[duelEnemy], duelSlot);
    skill.hits--;
    skill.met = true;
}

void Battle::RollHeroDie(const Card &card, const Effect &effect)
{
    bool clashing = CanClash(duelEnemy, duelSlot);
    int bonus = dieBonus + (firstDie ? GetDieBonus(actor, duelEnemy, aimedSlot, duelSlot != -1) : 0);
    DiceRange dice = GetHeroDice(actor, effect, duelEnemy, bonus);
    if (effect.type == EffectType::DamageFromMomentum)
    {
        heroes[actor].status.momentum = 0;
    }
    dieBonus = 0;
    if (dice.high <= 0)
    {
        landed = false;
        return;
    }
    firstDie = false;
    int roll = RollDie(dice);
    if (!clashing)
    {
        LandHeroDie(card, roll, true, duelSlot != -1);
        return;
    }

    bool guards = HasGuardDie(GetSkill(enemies[duelEnemy], duelSlot).type);
    int theirs = RollDie(GetEnemyDice(duelEnemy, duelSlot, actor));
    SpendEnemyDie();
    AddEvent(BattleEventType::Clash, GetHeroActor(actor), duelEnemy, roll);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = GetSkill(enemies[duelEnemy], duelSlot).hits;
    events.back().slot = duelSlot;
    events.back().guarded = guards;
    EarnEnergy(roll, theirs);
    NoteClash(duelEnemy, actor, roll, theirs);
    bool tieLost = roll == theirs && !guards && HasTrait(enemies[duelEnemy], EnemyTrait::HeavyBlade);
    events.back().tieLost = tieLost;
    int enemy = duelEnemy;
    int slot = duelSlot;
    if (!guards)
    {
        Bleed(duelEnemy);
    }
    Feel(actor, roll, theirs);
    if (!IsSameEnemy(enemy, duelTag))
    {
        landed = true;
        return;
    }
    landed = roll > theirs;
    if (landed && guards)
    {
        BreakSkill(enemy, slot);
    }
    if (landed)
    {
        dieBonus += player.heroes[actor].character == CharacterId::Monk ? flowDie : 0;
        LandHeroDie(card, roll, false, false);
    }
    else if ((theirs > roll && !guards) || tieLost)
    {
        LandEnemyDie(enemy, slot, actor, theirs);
    }
}

int Battle::GetHeroPercent(int hero, HitType hit, Heart heart) const
{
    const CharacterDefinition &character = GetCharacter(player.heroes[hero].character);
    int percent = 100 + GetHitBonus(hit, character.weakHit, character.resistHit) + GetHeartBonus(heart, character.heart);
    return std::max(lowestPercent, percent);
}

int Battle::DealTyped(int source, int target, int roll, int percent, bool pierce)
{
    std::size_t next = events.size();
    int amount = roll > 0 ? std::max(1, roll * percent / 100) : 0;
    int dealt = DealRoll(source, target, amount, pierce);
    if (next < events.size())
    {
        events[next].weak = percent > 100;
        events[next].resisted = percent < 100;
    }
    return dealt;
}

void Battle::LandHeroDie(const Card &card, int roll, bool direct, bool spent)
{
    landed = true;
    int hero = GetHeroActor(actor);
    int main = duelEnemy;
    std::size_t next = events.size();
    crushing = card.hit == HitType::Blunt;
    DealTyped(hero, main, roll, GetEnemyPercent(main, card.hit, card.heart, enemies[main].struck));
    enemies[main].struck = true;
    HeatCore(main, card.heart);
    BurnAttacker(main);
    if (direct && next < events.size())
    {
        events[next].direct = true;
        events[next].spent = spent;
    }
    bool toxic = direct && player.heroes[actor].character == CharacterId::Archer;
    if (toxic && IsEnemyAlive(main))
    {
        ApplyStatus(hero, main, StatusType::Poison, toxicHit);
    }
    for (int i = 0; i < static_cast<int>(enemies.size()) && card.target == Target::AllEnemies; i++)
    {
        if (i != main && IsEnemyAlive(i))
        {
            DealTyped(hero, i, roll, GetEnemyPercent(i, card.hit, card.heart, enemies[i].struck));
            enemies[i].struck = true;
            HeatCore(i, card.heart);
        }
    }
    crushing = false;
}

bool Battle::FaceEnemyDie(const Effect &effect, DiceRange dice)
{
    int hero = actor;
    int enemy = duelEnemy;
    int slot = duelSlot;
    int theirs = RollDie(GetEnemyDice(enemy, slot, hero));
    int mine = RollDie(dice);
    SpendEnemyDie();
    AddEvent(BattleEventType::Guard, enemy, GetHeroActor(hero), mine);
    events.back().otherRoll = theirs;
    events.back().hitsLeft = GetSkill(enemies[enemy], slot).hits;
    events.back().slot = slot;
    events.back().evade = effect.type == EffectType::Evade;
    events.back().counter = effect.type == EffectType::Counter;
    bool tieLost = theirs == mine && effect.type == EffectType::Evade && HasTrait(enemies[enemy], EnemyTrait::HeavyBlade);
    events.back().tieLost = tieLost;
    EarnEnergy(mine, theirs);
    NoteClash(enemy, hero, mine, theirs);
    Bleed(enemy);
    Feel(hero, mine, theirs);
    if (!IsSameEnemy(enemy, duelTag))
    {
        return true;
    }
    if (effect.type == EffectType::Evade)
    {
        if (theirs > mine || tieLost)
        {
            LandEnemyDie(enemy, slot, hero, theirs);
        }
        return mine > theirs;
    }
    LandEnemyDie(enemy, slot, hero, std::max(0, theirs - mine));
    if (effect.type == EffectType::Counter && mine > theirs && IsSameEnemy(enemy, duelTag))
    {
        DealRoll(GetHeroActor(hero), enemy, mine);
    }
    return mine > theirs;
}

void Battle::RollGuardDie(const Effect &effect)
{
    DiceRange dice = GetHeroDice(actor, effect, duelEnemy, dieBonus);
    dieBonus = 0;
    bool faces = CanClash(duelEnemy, duelSlot) && HasAttackDice(GetSkill(enemies[duelEnemy], duelSlot).type);
    landed = false;
    if (!faces)
    {
        if (effect.type != EffectType::Evade)
        {
            GainBlock(GetHeroActor(actor), GetHeroActor(actor), RollDie(dice));
        }
        return;
    }
    landed = FaceEnemyDie(effect, dice);
    bool again = landed && effect.type == EffectType::Evade;
    while (again && !IsOver() && IsSameEnemy(duelEnemy, duelTag) && CanClash(duelEnemy, duelSlot))
    {
        again = FaceEnemyDie(effect, dice);
    }
    if (landed)
    {
        WinGuard(actor);
    }
}

void Battle::WinGuard(int hero)
{
    bool counters = player.heroes[hero].character == CharacterId::Knight;
    if (counters && IsSameEnemy(duelEnemy, duelTag))
    {
        LoseHp(duelEnemy, counterHurt);
        CheckResult();
    }
    if (!IsOver())
    {
        TriggerRelics(RelicTrigger::GuardWon);
    }
}

void Battle::CheerTeam(int hero)
{
    int lowest = -1;
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (i != hero && IsHeroAlive(i) && (lowest == -1 || heroes[i].morale < heroes[lowest].morale))
        {
            lowest = i;
        }
    }
    if (lowest != -1)
    {
        heroes[lowest].morale = std::min(GetMoraleLimit(), heroes[lowest].morale + 1);
    }
}

void Battle::Feel(int hero, int mine, int theirs)
{
    HeroFighter &fighter = heroes[hero];
    bool duelist = player.heroes[hero].character == CharacterId::Duelist;
    if (mine > theirs)
    {
        fighter.morale = std::min(GetMoraleLimit(), fighter.morale + 1);
        if (duelist && fighter.status.momentum < maxMomentum)
        {
            ApplyStatus(GetHeroActor(hero), GetHeroActor(hero), StatusType::Momentum, 1);
        }
        if (player.heroes[hero].character == CharacterId::Bard)
        {
            CheerTeam(hero);
        }
        TriggerRelics(RelicTrigger::ClashWon);
    }
    if (mine < theirs)
    {
        fighter.morale = std::max(-moraleLimit, fighter.morale - 1);
        fighter.status.momentum /= 2;
    }
}

void Battle::ApplyRider(const Card &card, const Effect &effect)
{
    if (!landed)
    {
        return;
    }
    if (card.target != Target::AllEnemies)
    {
        PlaceRider(effect, duelEnemy);
        return;
    }
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        PlaceRider(effect, i);
    }
}

void Battle::SpreadBurn(int from, int burn)
{
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        if (i != from && burn > 0 && IsEnemyAlive(i))
        {
            ApplyStatus(GetHeroActor(PickLivingHero(actor)), i, StatusType::Burn, burn);
        }
    }
}

void Battle::PlaceRider(const Effect &effect, int enemyIndex)
{
    if (!IsEnemyAlive(enemyIndex))
    {
        return;
    }
    int hero = GetHeroActor(PickLivingHero(actor));
    const Statuses &theirs = enemies[enemyIndex].status;
    switch (effect.type)
    {
    case EffectType::ApplyStatus:
        ApplyStatus(hero, enemyIndex, effect.status, effect.value);
        break;
    case EffectType::DoublePoison:
        if (theirs.poison > 0)
        {
            ApplyStatus(hero, enemyIndex, StatusType::Poison, theirs.poison);
        }
        break;
    case EffectType::TriggerPoison:
        LoseHp(enemyIndex, theirs.poison);
        break;
    case EffectType::SpreadBurn:
        SpreadBurn(enemyIndex, theirs.burn);
        break;
    default:
        break;
    }
}

void Battle::ApplyTeamEffect(const Effect &effect, int hero)
{
    int hurt = GetHurtHero(player);
    switch (effect.type)
    {
    case EffectType::GainStatus:
        ApplyStatus(GetHeroActor(hero), GetHeroActor(hero), effect.status, effect.value);
        break;
    case EffectType::LoseHp:
        LoseHp(GetHeroActor(hero), std::min(effect.value, player.heroes[hero].hp - 1));
        break;
    case EffectType::HealAlly:
        HealPlayer(hurt, effect.value);
        break;
    case EffectType::GiveStatus:
    case EffectType::ApplyStatus:
    case EffectType::HealTeam:
    case EffectType::TeamBlock:
    case EffectType::TeamMorale:
        for (int i = 0; i < GetHeroCount(); i++)
        {
            ApplyHeroEffect(effect, i);
        }
        break;
    default:
        break;
    }
}

void Battle::ApplyHeroEffect(const Effect &effect, int hero)
{
    if (!IsHeroAlive(hero))
    {
        return;
    }
    switch (effect.type)
    {
    case EffectType::HealTeam:
        HealPlayer(hero, effect.value);
        break;
    case EffectType::TeamBlock:
        GainBlock(GetHeroActor(hero), GetHeroActor(hero), effect.value);
        break;
    case EffectType::TeamMorale:
        heroes[hero].morale = std::min(GetMoraleLimit(), heroes[hero].morale + effect.value);
        break;
    default:
        ApplyStatus(GetHeroActor(hero), GetHeroActor(hero), effect.status, effect.value);
        break;
    }
}

bool Battle::HasRelic(RelicId id) const
{
    return ::HasRelic(relics, id);
}

bool Battle::HelpsHero(RelicId id, int hero) const
{
    return HasRelic(id) && HasStyle(GetCharacter(player.heroes[hero].character), GetRelic(id).keyword);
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

int Battle::PickLivingHero(int preferred)
{
    if (IsHeroAlive(preferred))
    {
        return preferred;
    }
    return std::max(0, GetHealthyHero(player));
}

void Battle::ApplyOwnPower(const Relic &power)
{
    for (int i = 0; i < GetHeroCount(); i++)
    {
        if (HasStyle(GetCharacter(player.heroes[i].character), power.keyword))
        {
            ApplyHeroEffect(power.effect, i);
        }
    }
}

void Battle::TriggerRelics(RelicTrigger trigger, int count)
{
    for (const Relic &power : powers)
    {
        if (power.trigger != trigger || count % power.every != 0)
        {
            continue;
        }
        bool wasLanded = landed;
        landed = true;
        if (power.own)
        {
            ApplyOwnPower(power);
        }
        else if (power.target == Target::Self)
        {
            ApplyTeamEffect(power.effect, PickLivingHero(actor));
        }
        int only = power.target == Target::SingleEnemy ? PickRandomEnemy() : -1;
        for (int i = 0; i < static_cast<int>(enemies.size()); i++)
        {
            bool chosen = power.target == Target::AllEnemies || i == only;
            bool spared = power.cursed && enemies[i].status.weak <= 0 && enemies[i].status.vulnerable <= 0;
            if (!chosen || spared || !IsEnemyAlive(i))
            {
                continue;
            }
            if (power.effect.type == EffectType::LoseHp)
            {
                LoseHp(i, power.effect.value);
            }
            else
            {
                PlaceRider(power.effect, i);
            }
        }
        landed = wasLanded;
    }
}

void Battle::OnEnemyKilled(int enemyIndex)
{
    LeaveGrave(enemyIndex, crushing);
    for (int i = 0; i < static_cast<int>(enemies.size()) && HasTrait(enemies[enemyIndex], EnemyTrait::LastGift); i++)
    {
        if (i != enemyIndex && IsEnemyAlive(i))
        {
            HealEnemy(i, i, lastGiftHeal);
        }
    }
    int poison = enemies[enemyIndex].status.poison;
    int next = PickRandomEnemy();
    if (poison > 0 && next != -1 && HasRelic(RelicId::VenomJar))
    {
        ApplyStatus(GetHeroActor(PickLivingHero(actor)), next, StatusType::Poison, poison);
    }
    TriggerRelics(RelicTrigger::EnemyKilled);
}

bool Battle::IsEnemyAlive(int index) const
{
    return index >= 0 && index < static_cast<int>(enemies.size()) && enemies[index].hp > 0;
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
    return 0;
}

const Statuses &Battle::GetStatuses(int who) const
{
    return IsHero(who) ? heroes[GetHeroIndex(who)].status : enemies[who].status;
}

int Battle::ModifyDamage(int source, int target, int base) const
{
    return ::ModifyDamage(base, GetStatuses(source), GetStatuses(target));
}

int &Battle::EditHp(int who)
{
    return IsHero(who) ? player.heroes[GetHeroIndex(who)].hp : enemies[who].hp;
}

int &Battle::EditBlock(int who)
{
    return IsHero(who) ? heroes[GetHeroIndex(who)].block : enemies[who].block;
}

Statuses &Battle::EditStatuses(int who)
{
    return IsHero(who) ? heroes[GetHeroIndex(who)].status : enemies[who].status;
}

void Battle::EndPlayerTurn()
{
    if (IsOver())
    {
        return;
    }
    for (HeroFighter &hero : heroes)
    {
        hero.fresh = Statuses{};
    }
    enemyFresh.assign(enemies.size(), Statuses{});
    ResolveTurn();
    CheckResult();
    if (!IsOver())
    {
        FinishTurn();
    }
}

void Battle::FinishTurn()
{
    for (int i = 0; i < static_cast<int>(enemies.size()) && !IsOver(); i++)
    {
        enemies[i].block = 0;
        if (IsEnemyAlive(i))
        {
            TakeDamageOverTime(i);
            CheckResult();
        }
    }
    for (int i = 0; i < GetHeroCount() && !IsOver(); i++)
    {
        if (IsHeroAlive(i))
        {
            TakeDamageOverTime(GetHeroActor(i));
            CheckResult();
        }
    }
    if (IsOver())
    {
        return;
    }
    for (int i = 0; i < GetHeroCount(); i++)
    {
        TickStatuses(heroes[i].status, heroes[i].fresh);
        heroes[i].locked = std::max(0, heroes[i].locked - 1);
        if (!HasRelic(RelicId::Anchor))
        {
            heroes[i].block = 0;
        }
        if (IsHeroAlive(i) && player.heroes[i].character == CharacterId::Alchemist)
        {
            HealPlayer(GetHurtHero(player), medicineHeal);
        }
    }
    enemyFresh.resize(enemies.size());
    for (int i = 0; i < static_cast<int>(enemies.size()); i++)
    {
        TickStatuses(enemies[i].status, enemyFresh[i]);
    }
    EndTraits();
    turn++;
    RollSpeeds();
    BeginTraits();
    ChooseEnemyIntents();
    StartPlayerTurn();
    CheckResult();
}

void Battle::Bleed(int who)
{
    int bleed = GetStatuses(who).bleed;
    if (bleed > 0)
    {
        LoseHp(who, bleed, true);
        CheckResult();
    }
}

void Battle::TakeDamageOverTime(int who)
{
    if (GetStatuses(who).poison > 0)
    {
        EditStatuses(who).poison--;
        LoseHp(who, GetStatuses(who).poison + 1);
    }
    if (EditHp(who) > 0 && GetStatuses(who).burn > 0)
    {
        int burn = GetStatuses(who).burn;
        bool slowBurn = !IsHero(who) && HasRelic(RelicId::OilLamp);
        EditStatuses(who).burn = slowBurn ? burn - std::max(1, burn / 3) : burn / 2;
        LoseHp(who, burn);
    }
    EditStatuses(who).bleed /= 2;
}

void Battle::TickStatuses(Statuses &statuses, const Statuses &fresh)
{
    for (int i = 0; i < statusCount; i++)
    {
        StatusType type = static_cast<StatusType>(i);
        int old = GetStatus(statuses, type) - GetStatus(fresh, type);
        if (GetStatusDefinition(type).countsDown && old > 0)
        {
            AddStatus(statuses, type, -1);
        }
    }
}

int Battle::DealRoll(int source, int target, int amount, bool pierce)
{
    int hpBefore = EditHp(target);
    if (hpBefore == 0)
    {
        return 0;
    }

    int noBlock = 0;
    ApplyDamage(amount, EditHp(target), pierce ? noBlock : EditBlock(target));
    int hpAfter = EditHp(target);
    AddEvent(BattleEventType::Damage, source, target, hpBefore - hpAfter);
    if (hpAfter == 0 && TryRise(target))
    {
        return hpBefore;
    }
    if (hpAfter == 0)
    {
        AddEvent(BattleEventType::Death, source, target, 0);
    }
    HurtAttacker(source, target);
    if (hpAfter < hpBefore)
    {
        NoteHpLoss(target);
    }
    if (!IsHero(target) && hpAfter == 0)
    {
        OnEnemyKilled(target);
    }
    if (!IsHero(target) && hpAfter > 0 && hpAfter < hpBefore)
    {
        int anger = GetEnemyDefinition(enemies[target].id).anger;
        if (anger > 0 && !angered)
        {
            angered = true;
            ApplyStatus(target, target, StatusType::Strength, anger);
        }
    }
    return hpBefore - hpAfter;
}

void Battle::NoteHpLoss(int target)
{
    if (IsHero(target) && !wasHurt)
    {
        wasHurt = true;
        TriggerRelics(RelicTrigger::FirstHpLoss);
    }
}

void Battle::HurtAttacker(int attacker, int target)
{
    int thorns = GetStatuses(target).thorns;
    if (thorns <= 0 || attacker == target || EditHp(target) == 0)
    {
        return;
    }
    if (IsHero(attacker))
    {
        if (pricked)
        {
            return;
        }
        pricked = true;
    }
    LoseHp(attacker, thorns);
}

void Battle::GainBlock(int source, int target, int amount)
{
    EditBlock(target) += amount;
    AddEvent(BattleEventType::Block, source, target, amount);
}

void Battle::LoseHp(int target, int amount, bool bleed)
{
    int hpBefore = EditHp(target);
    if (hpBefore == 0 || amount <= 0)
    {
        return;
    }
    EditHp(target) = std::max(0, hpBefore - amount);
    int hpAfter = EditHp(target);
    AddEvent(BattleEventType::HpLoss, target, target, hpBefore - hpAfter);
    events.back().bleed = bleed;
    if (hpAfter == 0 && !TryRise(target))
    {
        AddEvent(BattleEventType::Death, target, target, 0);
        if (!IsHero(target))
        {
            OnEnemyKilled(target);
        }
    }
    NoteHpLoss(target);
}

void Battle::HealPlayer(int hero, int amount)
{
    if (!IsHeroAlive(hero))
    {
        return;
    }
    int hpBefore = player.heroes[hero].hp;
    HealHero(player.heroes[hero], amount);
    int healed = player.heroes[hero].hp - hpBefore;
    if (healed > 0)
    {
        AddEvent(BattleEventType::Heal, GetHeroActor(hero), GetHeroActor(hero), healed);
    }
}

void Battle::ApplyStatus(int source, int target, StatusType type, int amount)
{
    AddStatus(EditStatuses(target), type, amount);
    if (!IsHero(source) && IsHero(target))
    {
        AddStatus(heroes[GetHeroIndex(target)].fresh, type, amount);
    }
    if (IsHero(source) && !IsHero(target) && target < static_cast<int>(enemyFresh.size()))
    {
        AddStatus(enemyFresh[target], type, amount);
    }
    AddEvent(BattleEventType::Status, source, target, amount, type);
}

void Battle::CheckResult()
{
    if (IsOver())
    {
        return;
    }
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
    BattleEvent event;
    event.type = type;
    event.source = source;
    event.target = target;
    event.value = value;
    event.status = status;
    event.hpAfter = EditHp(target);
    event.blockAfter = EditBlock(target);
    events.push_back(event);
}

std::vector<BattleEvent> Battle::TakeEvents()
{
    std::vector<BattleEvent> taken;
    taken.swap(events);
    return taken;
}
