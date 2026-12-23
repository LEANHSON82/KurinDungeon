#include "matchView.h"
#include <cmath>
#include <string>
#include "assets/toneImage.h"
#include "battleLayout.h"
#include "battlePlayback.h"
#include "dashboardView.h"
#include "infoView.h"
#include "intentView.h"
#include "specialView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/autoPlan.h"
#include "combat/enemies/enemyDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/heroColor.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle heroBox{12.0f, 106.0f, 628.0f, 186.0f};
const Rectangle oddsBox{652.0f, 106.0f, 616.0f, 186.0f};
const Rectangle enemyBox{1280.0f, 106.0f, 628.0f, 186.0f};
const float pictureIn = 76.0f;
const float pictureDown = 93.0f;
const float pictureScale = 4.0f;
const Vector2 enemyPicture{96.0f, 112.0f};
const float wordsIn = 140.0f;
const float wordsWidth = 464.0f;
const float nameY = 36.0f;
const float nameText = 40.0f;
const float effectY = 82.0f;
const float effectText = 40.0f;
const float smallEffectText = 30.0f;
const float effectLine = 38.0f;
const float smallEffectLine = 28.0f;
const int effectRows = 3;
const float reasonY = 34.0f;
const float reasonText = 40.0f;
const float percentY = 80.0f;
const float openY = 62.0f;
const float victimY = 116.0f;
const float barY = 122.0f;
const float worthY = 155.0f;
const float oddsRoom = 540.0f;
const float barWidth = 480.0f;
const float barHeight = 24.0f;
const float barEdge = 6.0f;

Focus GetFocus(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    Focus focus;
    if (IsPlayingBack(state) || battle.IsOver() || IsChoosingSpecial(state))
    {
        return focus;
    }
    if (state.dragging)
    {
        int enemy = GetEnemyUnderMouse(battle);
        int slot = 0;
        bool aimed = GetSkillUnderMouse(state, battle, assets, enemy, slot) || enemy != -1;
        return {state.holdHero, GetTileChoice(battle, state.holdHero, state.holdTile), aimed ? state.target : -1, state.targetSlot, true};
    }
    int hero = -1;
    int tile = -1;
    if (GetChoiceUnderMouse(battle, hero, tile))
    {
        int choice = GetTileChoice(battle, hero, tile);
        if (battle.CanUse(hero, choice))
        {
            bool planned = battle.GetPlan(hero).choice == choice;
            PlannedSkill spot = planned ? battle.GetPlan(hero) : FindTarget(battle, hero, choice);
            return {hero, choice, spot.target, spot.slot, true};
        }
    }
    if (state.selectedHero != -1 && battle.CanChoose(state.selectedHero, state.selectedChoice, state.target, state.targetSlot))
    {
        return {state.selectedHero, state.selectedChoice, state.target, state.targetSlot, true};
    }
    int enemy = -1;
    int slot = 0;
    if (GetSkillUnderMouse(state, battle, assets, enemy, slot))
    {
        int clasher = battle.GetClasher(enemy, slot);
        return {clasher, clasher == -1 ? noChoice : battle.GetPlan(clasher).choice, enemy, slot, false};
    }
    hero = GetHeroUnderMouse(battle);
    if (hero != -1 && battle.HasPlan(hero) && battle.IsEnemyAlive(battle.GetPlan(hero).target))
    {
        const PlannedSkill &plan = battle.GetPlan(hero);
        return {hero, plan.choice, plan.target, plan.slot, false};
    }
    return focus;
}

static std::string JoinEffects(std::string effects)
{
    std::size_t comma = effects.find(", ");
    while (comma != std::string::npos)
    {
        effects.replace(comma, 1, ";");
        comma = effects.find(", ", comma);
    }
    return effects;
}

static void DrawWords(const Assets &assets, const std::string &name, SkillTone tone, const std::string &text, float left, float top, float nameLeft)
{
    float nameWidth = wordsWidth;
    float nameMiddle = nameLeft + nameWidth / 2.0f;
    DrawTextFit(assets.font, name.c_str(), {nameMiddle, top + nameY}, nameText, nameWidth, GetToneColor(tone));
    bool fits = CountTextLines(assets.font, text.c_str(), effectText, wordsWidth) <= effectRows;
    DrawTextLines(assets.font, text.c_str(), {left + wordsWidth / 2.0f, top + effectY}, fits ? effectText : smallEffectText, wordsWidth, fits ? effectLine : smallEffectLine, textColor);
}

static void DrawHeroSkill(const Battle &battle, const Assets &assets, const Focus &focus)
{
    DeckCard id = battle.GetChoice(focus.hero, focus.choice);
    DrawPanel(assets, heroBox);
    DrawSkillPicture(assets, id, {heroBox.x + pictureIn, heroBox.y + pictureDown}, pictureScale, WHITE);
    SkillTone tone = GetSkillTone(GetCard(id));
    float left = heroBox.x + wordsIn;
    std::string effects = DescribeChoice(battle, focus.hero, id, focus.enemy);
    if (focus.choice >= firstSpecial)
    {
        effects = DescribeCost(GetCard(id)) + ". " + effects;
    }
    DrawWords(assets, GetCardName(GetCard(id)) + " (" + DescribeTypes(GetCard(id)) + ")", tone, JoinEffects(effects), left, heroBox.y, left);
}

static void DrawEnemySkill(const Battle &battle, const Assets &assets, const Focus &focus)
{
    const Enemy &enemy = battle.GetEnemies()[focus.enemy];
    const Intent &skill = GetSkill(enemy, focus.slot);
    const std::vector<Texture2D> &pictures = assets.skills[static_cast<int>(enemy.id)];
    DrawPanel(assets, enemyBox);
    if (skill.picture < static_cast<int>(pictures.size()))
    {
        DrawIntentPicture(pictures[skill.picture], {enemyBox.x + enemyBox.width - pictureIn, enemyBox.y + pictureDown}, pictureScale, GetIntentTone(skill), WHITE);
    }
    float left = enemyBox.x + enemyBox.width - wordsIn - wordsWidth;
    std::string name = Tr(skill.name.c_str());
    if (DealsDamage(skill.type))
    {
        name += std::string(" (") + Tr(GetHitName(skill.hit)) + " - " + Tr(GetHeartName(skill.heart)) + ")";
        DrawTileHit(skill.hit, {enemyBox.x + enemyBox.width - pictureIn, enemyBox.y + pictureDown}, enemyPicture, WHITE);
    }
    DrawWords(assets, name, GetIntentTone(skill), DescribeIntent(battle, focus.enemy, focus.slot), left, enemyBox.y, left);
}

static const char *GetReason(const Battle &battle, int hero, int target, int slot)
{
    const Intent &skill = GetSkill(battle.GetEnemies()[target], slot);
    if (!battle.CanClash(target, slot))
    {
        return Tr("This skill has no dice: yours acts freely");
    }
    if (!battle.Meets(hero, target, slot))
    {
        return TextFormat(Tr("Speed %d is not above %d: no clash, a free hit"), battle.GetSpeed(hero), skill.speed);
    }
    if (!battle.CanTakeClash(hero, target, slot))
    {
        return Tr("A faster hero already clashes here: a free hit");
    }
    if (skill.aim == hero)
    {
        return Tr("This skill aims at this hero: the dice clash");
    }
    return TextFormat(Tr("Speed %d beats %d: this hero takes the clash"), battle.GetSpeed(hero), skill.speed);
}

static const char *GetVerdict(int winPercent)
{
    if (winPercent >= goodOdds)
    {
        return "Strong: %d%% to win";
    }
    return winPercent < badOdds ? "Risky: %d%% to win" : "Even: %d%% to win";
}

static void DrawVictim(const Battle &battle, const Assets &assets, const Focus &focus, Vector2 center)
{
    if (!IsUnanswered(battle, focus.enemy, focus.slot))
    {
        return;
    }
    const Intent &skill = GetSkill(battle.GetEnemies()[focus.enemy], focus.slot);
    CharacterId aim = battle.GetPlayer().heroes[skill.aim].character;
    if (skill.wide)
    {
        DrawTextFit(assets.font, "It will hit the whole team", center, bigText, oddsRoom, textColor);
        return;
    }
    DrawTextFit(assets.font, TextFormat(Tr("It will hit %s"), GetCharacter(aim).name.c_str()), center, bigText, oddsRoom, GetHeroColor(aim));
}

static void DrawOdds(const Battle &battle, const Assets &assets, const Focus &focus)
{
    float middle = oddsBox.x + oddsBox.width / 2.0f;
    DrawPanel(assets, oddsBox);
    if (focus.enemy == -1)
    {
        DrawTextFit(assets.font, "Drop it on an enemy skill", {middle, oddsBox.y + oddsBox.height / 2.0f}, smallText, oddsRoom, goldColor);
        return;
    }
    if (focus.hero == -1)
    {
        DrawTextFit(assets.font, "Nobody clashes with this skill yet", {middle, oddsBox.y + openY}, smallText, oddsRoom, warnColor);
        DrawVictim(battle, assets, focus, {middle, oddsBox.y + victimY});
        return;
    }
    SkillGuess guess = GuessSkill(battle, focus.hero, focus.choice, focus.enemy, focus.slot);
    DrawTextFit(assets.font, GetReason(battle, focus.hero, focus.enemy, focus.slot), {middle, oddsBox.y + reasonY}, reasonText, oddsRoom, peachColor);
    if (guess.clashing)
    {
        DrawTextFit(assets.font, TextFormat(Tr(GetVerdict(guess.winPercent)), guess.winPercent), {middle, oddsBox.y + percentY}, bigText, oddsRoom, GetOddsColor(guess.winPercent));
        Rectangle bar{middle - barWidth / 2.0f, oddsBox.y + barY - barHeight / 2.0f, barWidth, barHeight};
        Rectangle inside{bar.x + barEdge, bar.y + barEdge, bar.width - barEdge * 2.0f, bar.height - barEdge * 2.0f};
        DrawRectangleRec(bar, inkColor);
        DrawRectangleRec(inside, redColor);
        DrawRectangleRec({inside.x, inside.y, inside.width * guess.winPercent / 100.0f, inside.height}, tealColor);
    }
    else
    {
        DrawTextFit(assets.font, "Free hit", {middle, oddsBox.y + (percentY + barY) / 2.0f}, bigText, oddsRoom, textColor);
    }
    int damage = static_cast<int>(std::round(guess.damage));
    int saved = static_cast<int>(std::round(guess.saved));
    int percent = battle.GetEnemyPercent(focus.enemy, GetCard(battle.GetChoice(focus.hero, focus.choice)).hit, GetCard(battle.GetChoice(focus.hero, focus.choice)).heart);
    bool strikes = GetCard(battle.GetChoice(focus.hero, focus.choice)).kind == CardKind::Attack;
    std::string worth = TextFormat(Tr("About %d damage dealt, %d stopped"), damage, saved);
    if (strikes && percent != 100)
    {
        worth = std::string(TextFormat(Tr(percent > 100 ? "Weak point %+d%%" : "Resisted %+d%%"), percent - 100)) + ". " + worth;
    }
    DrawTextFit(assets.font, worth.c_str(), {middle, oddsBox.y + worthY}, reasonText, oddsRoom, strikes && percent > 100 ? goldColor : (strikes && percent < 100 ? warnColor : tealColor));
}

void DrawMatch(const BattleScreenState &state, const Battle &battle, const Assets &assets, const Focus &focus)
{
    if ((focus.enemy == -1 && focus.hero == -1) || IsReadingInfo(state))
    {
        return;
    }
    if (focus.hero != -1)
    {
        DrawHeroSkill(battle, assets, focus);
    }
    DrawOdds(battle, assets, focus);
    if (focus.enemy != -1)
    {
        DrawEnemySkill(battle, assets, focus);
    }
}
