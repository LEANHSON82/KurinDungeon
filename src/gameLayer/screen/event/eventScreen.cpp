#include <algorithm>
#include <string>
#include <raylib.h>
#include "eventScreen.h"
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "events/eventDatabase.h"
#include "relics/relicDatabase.h"
#include "run/heroCheck.h"
#include "run/roster.h"
#include "screen/cardView.h"
#include "screen/relicView.h"
#include "screen/rosterView.h"
#include "screen/stage.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Vector2 giftCenter{960.0f, 490.0f};
const float rollSpeed = 20.0f;
const int rollStep = 7;
const float pickTitleY = 74.0f;
const float pickHintY = 878.0f;
const float pickBackY = 948.0f;
const float panelSide = 28.0f;
const float panelLine = 44.0f;
const float panelText = 36.0f;
const float ruleTop = 150.0f;
const float ruleLine = 42.0f;
const float skillPictureY = 440.0f;
const float skillPictureScale = 5.0f;
const float skillNameY = 340.0f;
const float skillDiceY = 516.0f;
const float needY = 594.0f;
const float needHeadY = 60.0f;
const float needTextY = 106.0f;

static Rectangle GetPickBackButton()
{
    return CenteredRect(pickBackY, 360.0f, buttonHeight);
}

static bool CanPick(const RunState &run, int choice, int hero)
{
    return CanTryCheck(run, choice, hero) && GetCheckChance(run, GetEvent(run.event).choices[choice], GetRosterHero(run, hero)) > 0;
}

static ScreenAction UpdatePicking(EventScreenState &state, const RunState &run, int &chosenIndex, int &hero)
{
    if (IsKeyPressed(KEY_BACKSPACE) || IsClicked(GetPickBackButton()))
    {
        state.picking = -1;
        return ScreenAction::None;
    }
    CharacterId id = CharacterId::Knight;
    if (GetClickedHero(id) && CanPick(run, state.picking, FindRosterHero(run, id)))
    {
        chosenIndex = state.picking;
        hero = FindRosterHero(run, id);
        return ScreenAction::EventChoiceMade;
    }
    return ScreenAction::None;
}

ScreenAction UpdateEventScreen(EventScreenState &state, const RunState &run, int &chosenIndex, int &hero, float deltaTime)
{
    if (state.rollTime > 0.0f)
    {
        state.rollTime = std::max(0.0f, state.rollTime - deltaTime);
        return ScreenAction::None;
    }
    if (state.chosen != -1)
    {
        bool done = IsKeyPressed(KEY_ENTER) || IsClicked(GetShortAnswerButton(0, 1));
        return done ? ScreenAction::EventLeft : ScreenAction::None;
    }
    if (state.picking != -1)
    {
        return UpdatePicking(state, run, chosenIndex, hero);
    }

    const std::vector<EventChoice> &choices = GetEvent(run.event).choices;
    int count = static_cast<int>(choices.size());
    for (int i = 0; i < count; i++)
    {
        if (!CanChooseEvent(run, i) || !(IsKeyPressed(KEY_ONE + i) || IsClicked(GetAnswerButton(i, count))))
        {
            continue;
        }
        if (choices[i].target > 0)
        {
            state.picking = i;
            return ScreenAction::None;
        }
        chosenIndex = i;
        return ScreenAction::EventChoiceMade;
    }
    return ScreenAction::None;
}

static Color GetChanceColor(int chance)
{
    if (chance >= highChance)
    {
        return tealColor;
    }
    return chance >= mediumChance ? goldColor : redColor;
}

static void DrawCheckRule(const RunState &run, const EventChoice &choice, const Assets &assets)
{
    float middle = rosterPanel.x + rosterPanel.width / 2.0f;
    float width = rosterPanel.width - panelSide * 2.0f;
    int target = choice.target + run.tower * targetPerTower;
    const char *keyword = Tr(GetKeywordName(choice.keyword));
    DrawTextFit(assets.font, TextFormat(Tr("Needs %d"), target), {middle, rosterPanel.y + needHeadY}, bigText, width, goldColor);
    DrawTextFit(assets.font, TextFormat(Tr("%s heroes: only %d"), keyword, target - keywordHelp), {middle, rosterPanel.y + needTextY}, panelText, width, tealColor);
    DrawTextLines(assets.font, "The hero rolls every die of their strongest skill. The total must reach the number.", {middle, rosterPanel.y + ruleTop + panelLine / 2.0f}, panelText, width, ruleLine, peachColor);
}

static void DrawPicking(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    const EventChoice &choice = event.choices[state.picking];
    float middle = rosterPanel.x + rosterPanel.width / 2.0f;
    float width = rosterPanel.width - panelSide * 2.0f;
    DrawSceneBackdrop(assets, GetEventScene(assets, event.id), 130, "Who will try?", pickTitleY);
    DrawPlants(assets.screenPlants);
    DrawTooltipPanel(assets, rosterPanel);
    DrawCheckRule(run, choice, assets);
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        int chance = GetCheckChance(run, choice, hero);
        RosterCell cell;
        bool healthy = CanTryCheck(run, state.picking, i);
        cell.open = healthy && chance > 0;
        cell.note = Tr(healthy ? GetChanceName(chance) : (hero.hp > 0 ? "Too hurt" : "Fallen"));
        cell.noteColor = cell.open ? GetChanceColor(chance) : unplayableTint;
        DrawRosterHero(assets, hero, cell);
        if (cell.open && IsHovered(GetRosterCell(hero.character)))
        {
            DeckCard skill = GetStrongestSkill(hero);
            DrawTextFit(assets.font, GetCardName(GetCard(skill)).c_str(), {middle, rosterPanel.y + skillNameY}, smallText, width, textColor);
            DrawSkillPicture(assets, skill, {middle, rosterPanel.y + skillPictureY}, skillPictureScale, WHITE);
            DrawSkillDice(assets, GetCardChips(GetCard(skill)), {middle, rosterPanel.y + skillDiceY}, textColor);
            DrawTextFit(assets.font, TextFormat(Tr("Needs %d: %d%%"), GetCheckTarget(run, choice, hero), chance), {middle, rosterPanel.y + needY}, smallText, width, GetChanceColor(chance));
        }
    }
    DrawTextFit(assets.font, choice.label.c_str(), {screenWidth / 2.0f, pickHintY}, smallText, screenWidth - panelSide * 4.0f, textColor);
    DrawButton(assets, GetPickBackButton(), "Back", false);
}

static std::string DescribeRoll(const EventScreenState &state)
{
    const EventResult &result = state.result;
    const char *name = GetCharacter(result.hero).name.c_str();
    if (state.rollTime > 0.0f)
    {
        int shown = 1 + static_cast<int>(state.rollTime * rollSpeed) * rollStep % (result.target + rollStep);
        return TextFormat(Tr("%s rolls: %d"), name, shown);
    }
    const char *text = result.won ? "%s rolled %d, needed %d: success!" : "%s rolled %d, needed %d: failed";
    return TextFormat(Tr(text), name, result.total, result.target);
}

static void DrawChoices(const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    int count = static_cast<int>(event.choices.size());
    for (int i = 0; i < count; i++)
    {
        Rectangle button = GetAnswerButton(i, count);
        const EventChoice &choice = event.choices[i];
        std::string label = TextFormat("%d. %s", i + 1, Tr(choice.label.c_str()));
        if (choice.target > 0)
        {
            label += TextFormat(" [%s]", Tr(GetKeywordName(choice.keyword)));
        }
        if (CanChooseEvent(run, i))
        {
            DrawButton(assets, button, label.c_str(), i == 0);
        }
        else
        {
            DrawLockedButton(assets, button, TextFormat("%s (%s)", label.c_str(), Tr(GetEventBlock(run, i))));
        }
    }
}

static void DrawGift(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    if (state.rollTime > 0.0f)
    {
        return;
    }
    if (state.gotRelic)
    {
        DrawGiftStone(assets);
        DrawRelicGift(assets, run.relics.back(), giftCenter);
    }
    else if (state.gotSkill)
    {
        DrawCardGift(assets, state.skill);
    }
}

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    if (state.picking != -1)
    {
        DrawPicking(state, run, assets);
        return;
    }
    const Event &event = GetEvent(run.event);
    const Scene &scene = GetEventScene(assets, event.id);
    DrawStageScene(scene);
    if ((!state.gotRelic && !state.gotSkill) || state.rollTime > 0.0f)
    {
        DrawProp(GetEventProp(assets, event.id), scene.propDrop);
    }
    DrawStageBar(assets.screenPlants);
    DrawFireflies(assets);
    DrawRibbon(assets, event.name.c_str(), {screenWidth / 2.0f, headerY});
    DrawRunStatus(assets, run);

    if (state.chosen == -1)
    {
        DrawStageText(assets, event.text.c_str());
        DrawTalk(assets, run.player, event.npc, event.talk);
        DrawChoices(run, assets);
        return;
    }

    const EventChoice &choice = event.choices[state.chosen];
    DrawStageText(assets, state.result.checked ? DescribeRoll(state).c_str() : choice.label.c_str());
    DrawGift(state, run, assets);
    CharacterId speaker = state.result.checked ? state.result.hero : GetSpeaker(run.player);
    if (state.rollTime > 0.0f)
    {
        DrawTalkAs(assets, speaker, GetMoodFromHp(run.player), event.npc, event.talk);
        return;
    }
    DrawTalkAs(assets, speaker, GetMoodFromHp(run.player), event.npc, state.result.won ? choice.talk : choice.loseTalk);
    DrawButton(assets, GetShortAnswerButton(0, 1), "Continue", true);
}
