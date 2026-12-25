#include <algorithm>
#include <string>
#include <raylib.h>
#include "eventScreen.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "events/eventDatabase.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "run/heroCheck.h"
#include "run/roster.h"
#include "screen/cardView.h"
#include "screen/changeView.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const int smallD = 0x111;
const float rollSpeed = 20.0f;
const int rollStep = 7;
const float choiceSide = 36.0f;
const float choiceNameText = 42.0f;
const float choiceInfoText = 34.0f;
const float choiceInfoLine = 36.0f;
const Rectangle checkPanel{1170.0f, 123.0f, 714.0f, 552.0f};
const Rectangle checkBack{1170.0f, 699.0f, 714.0f, 78.0f};
const float checkSide = 42.0f;
const float checkText = 34.0f;
const float checkNumber = 50.0f;
const float needRow = 172.0f;
const float helpRow = 222.0f;
const float leftRow = 272.0f;
const Rectangle skillTile{1200.0f, 312.0f, 654.0f, 162.0f};
const Vector2 skillSpot{75.0f, 81.0f};
const float skillScale = 4.0f;
const float skillTextX = 150.0f;
const float skillHeadDown = 26.0f;
const float skillNameDown = 56.0f;
const float skillDiceX = 60.0f;
const float skillDiceDown = 92.0f;
const Rectangle chanceBar{1206.0f, 501.0f, 642.0f, 54.0f};
const float chanceEdge = 3.0f;
const float chanceShade = 0.6f;
const float stakeTop = 574.0f;
const float stakeText = 33.0f;
const float stakeLine = 34.0f;
const float resultText = 44.0f;
const float resultLine = 52.0f;
const float resultTop = 174.0f;
const float giftY = 440.0f;
const float rollText = 200.0f;
const float giftGlowSize = 6.0f;
const float giftRelicSize = 8.0f;
const float giftSkillSize = 6.0f;
const float giftSkillPitch = 260.0f;
const float changeMiddle = 370.0f;
const float changePitch = 236.0f;
const float changeTile = 48.0f;
const float changeTextX = 132.0f;
const float giftNameY = 580.0f;
const float giftGoldY = 746.0f;
const float goldText = 72.0f;
const float giftTextY = 630.0f;
const float giftText = 32.0f;
const float giftLine = 38.0f;
const float eventTextRow = 520.0f;

static bool CanPick(const RunState &run, int choice, int hero)
{
    return CanTryCheck(run, choice, hero) && GetCheckChance(run, GetEvent(run.event).choices[choice], GetRosterHero(run, hero)) > 0;
}

static int GetBestHero(const RunState &run, int choice)
{
    int best = -1;
    int bestChance = 0;
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        int chance = GetCheckChance(run, GetEvent(run.event).choices[choice], GetRosterHero(run, i));
        if (CanPick(run, choice, i) && chance > bestChance)
        {
            best = i;
            bestChance = chance;
        }
    }
    return best;
}

static bool CanSelect(const RunState &run, int choice)
{
    bool needsHero = GetEvent(run.event).choices[choice].target > 0;
    return CanChooseEvent(run, choice) && (!needsHero || GetBestHero(run, choice) != -1);
}

static std::string GetChoiceName(const EventChoice &choice)
{
    std::string label = Tr(choice.label.c_str());
    return label.substr(0, label.find(": "));
}

static std::string StartBig(const std::string &text)
{
    int size = 0;
    int first = GetCodepointNext(text.c_str(), &size);
    bool smallLetter = (first >= 'a' && first <= 'z') || first == smallD;
    if (!smallLetter)
    {
        return text;
    }
    int bigSize = 0;
    const char *big = CodepointToUTF8(first == smallD ? first - 1 : first - 'a' + 'A', &bigSize);
    return std::string(big, bigSize) + text.substr(size);
}

static std::string GetChoiceInfo(const EventChoice &choice)
{
    std::string label = Tr(choice.label.c_str());
    std::size_t split = label.find(": ");
    if (split == std::string::npos)
    {
        return "";
    }
    return StartBig(label.substr(split + 2));
}

static std::string DescribeBlock(const RunState &run, int choice)
{
    const EventChoice &data = GetEvent(run.event).choices[choice];
    if (data.hasFriend && !IsFriendReady(run, choice))
    {
        return TextFormat(Tr("needs %s"), GetCharacter(data.friendId).name.c_str());
    }
    return Tr(CanChooseEvent(run, choice) ? "no one can do it" : GetEventBlock(run, choice));
}

static std::vector<HallChoice> GetChoices(const RunState &run)
{
    std::vector<HallChoice> list;
    const std::vector<EventChoice> &choices = GetEvent(run.event).choices;
    for (int i = 0; i < static_cast<int>(choices.size()); i++)
    {
        const EventChoice &choice = choices[i];
        HallChoice shown;
        shown.name = GetChoiceName(choice);
        shown.info = GetChoiceInfo(choice);
        shown.open = CanSelect(run, i);
        if (!shown.open)
        {
            shown.note = DescribeBlock(run, i);
        }
        else if (choice.hasFriend)
        {
            shown.note = Tr("certain");
        }
        else if (choice.target > 0)
        {
            shown.note = TextFormat(Tr("%s, needs %d"), Tr(GetHeartName(choice.heart)), choice.target + run.tower * targetPerTower);
        }
        list.push_back(shown);
    }
    return list;
}

static ScreenAction UpdatePicking(EventScreenState &state, const RunState &run, int &chosenIndex, int &hero)
{
    if (IsKeyPressed(KEY_BACKSPACE) || IsClicked(checkBack))
    {
        state.picking = -1;
        return ScreenAction::None;
    }
    int slot = GetClickedSlot(run);
    if (slot != -1 && CanPick(run, state.picking, slot))
    {
        state.hero = slot;
    }
    if (state.hero != -1 && (IsKeyPressed(KEY_ENTER) || IsClicked(hallButton)))
    {
        chosenIndex = state.picking;
        hero = state.hero;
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
        bool done = IsKeyPressed(KEY_ENTER) || IsClicked(hallButton);
        return done ? ScreenAction::EventLeft : ScreenAction::None;
    }
    if (state.picking != -1)
    {
        return UpdatePicking(state, run, chosenIndex, hero);
    }

    if (!UpdateHallChoices(GetChoices(run), state.choice))
    {
        return ScreenAction::None;
    }
    if (GetEvent(run.event).choices[state.choice].target > 0)
    {
        state.picking = state.choice;
        state.hero = GetBestHero(run, state.choice);
        return ScreenAction::None;
    }
    chosenIndex = state.choice;
    return ScreenAction::EventChoiceMade;
}

static Color GetChanceColor(int chance)
{
    if (chance >= highChance)
    {
        return goldColor;
    }
    return chance >= mediumChance ? textColor : warnColor;
}

static void DrawTextRight(const Assets &assets, const char *text, Vector2 rightCenter, float size, Color color)
{
    float width = MeasureTextEx(assets.font, Tr(text), size, 0.0f).x;
    DrawTextCenter(assets.font, text, {rightCenter.x - width / 2.0f, rightCenter.y}, size, color);
}

static void DrawRow(const Assets &assets, const char *name, int value, float y, Color color)
{
    DrawTextLeft(assets.font, name, {checkPanel.x + checkSide, y - checkText / 2.0f}, checkText, textColor);
    DrawTextRight(assets, TextFormat("%d", value), {checkPanel.x + checkPanel.width - checkSide, y}, checkNumber, color);
}

static void DrawChanceBar(const Assets &assets, int chance)
{
    Color color = GetChanceColor(chance);
    Rectangle inside{chanceBar.x + chanceEdge, chanceBar.y + chanceEdge, chanceBar.width - chanceEdge * 2.0f, chanceBar.height - chanceEdge * 2.0f};
    DrawRectangleRec(chanceBar, edgeColor);
    DrawRectangleRec({inside.x, inside.y, inside.width * chance / 100.0f, inside.height}, Fade(color, chanceShade));
    DrawRectangleRec({inside.x, inside.y, inside.width * chance / 100.0f, chanceEdge * 2.0f}, color);
    std::string text = std::string(Tr("Chance")) + ": " + Tr(GetChanceName(chance)) + TextFormat(", %d%%", chance);
    DrawTextOutlined(assets.font, text.c_str(), {chanceBar.x + chanceBar.width / 2.0f, chanceBar.y + chanceBar.height / 2.0f}, smallText, textColor);
}

static void DrawCheck(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const EventChoice &choice = GetEvent(run.event).choices[state.picking];
    const HeroState &hero = GetRosterHero(run, state.hero);
    const char *name = GetCharacter(hero.character).name.c_str();
    int target = choice.target + run.tower * targetPerTower;
    int left = GetCheckTarget(run, choice, hero);
    DrawHallPanel(assets, checkPanel);
    DrawRow(assets, "Total needed", target, needRow, goldColor);
    if (GetCharacter(hero.character).heart == choice.heart)
    {
        DrawRow(assets, TextFormat(Tr("%s has the heart of %s"), name, Tr(GetHeartName(choice.heart))), left - target, helpRow, goldColor);
    }
    else
    {
        DrawTextLeftFit(assets.font, TextFormat(Tr("Heart of %s: %d less"), Tr(GetHeartName(choice.heart)), heartHelp), {checkPanel.x + checkSide, helpRow - checkText / 2.0f}, checkText, checkPanel.width - checkSide * 2.0f, peachColor);
    }
    DrawRow(assets, "Still needed", left, leftRow, goldColor);

    DeckCard skill = GetStrongestSkill(hero);
    DrawHallTile(assets, skillTile, false, WHITE);
    DrawSkillPicture(assets, skill, {skillTile.x + skillSpot.x, skillTile.y + skillSpot.y}, skillScale, WHITE);
    float textX = skillTile.x + skillTextX;
    float room = skillTile.width - skillTextX - choiceSide;
    DrawTextLeftFit(assets.font, TextFormat(Tr("%s rolls the strongest skill"), name), {textX, skillTile.y + skillHeadDown}, choiceInfoText, room, peachColor);
    DrawTextLeftFit(assets.font, GetCardName(GetCard(skill)).c_str(), {textX, skillTile.y + skillNameDown}, choiceNameText, room, goldColor);
    DrawDiceRow(assets, GetCardChips(GetCard(skill)), {textX + skillDiceX, skillTile.y + skillDiceDown + choiceInfoLine / 2.0f}, WHITE);

    DrawChanceBar(assets, GetCheckChance(run, choice, hero));
    DrawTextLines(assets.font, GetChoiceInfo(choice).c_str(), {checkPanel.x + checkPanel.width / 2.0f, stakeTop + stakeLine / 2.0f}, stakeText, checkPanel.width - checkSide * 2.0f, stakeLine, textColor);
    bool hovered = IsHovered(checkBack);
    UpdateHover(assets, checkBack);
    DrawHallTile(assets, checkBack, hovered, WHITE);
    DrawTextCenter(assets.font, "Back", {checkBack.x + checkBack.width / 2.0f, checkBack.y + checkBack.height / 2.0f}, smallText, hovered ? goldColor : textColor);
}

static std::vector<HeroNote> GetTryNotes(const RunState &run, int choice)
{
    std::vector<HeroNote> notes;
    int team = static_cast<int>(run.player.heroes.size());
    for (int i = 0; i < GetRosterSize(run); i++)
    {
        const HeroState &hero = GetRosterHero(run, i);
        int chance = GetCheckChance(run, GetEvent(run.event).choices[choice], hero);
        HeroNote note;
        note.open = CanPick(run, choice, i);
        note.color = note.open ? GetChanceColor(chance) : unplayableTint;
        note.text = GetCharacter(hero.character).name;
        if (i < team)
        {
            note.text = Tr(CanTryCheck(run, choice, i) ? GetChanceName(chance) : GetTryBlock(run, choice, i));
        }
        notes.push_back(note);
    }
    return notes;
}

static int GetShownRoll(const EventScreenState &state)
{
    if (state.rollTime <= 0.0f)
    {
        return state.result.total;
    }
    return 1 + static_cast<int>(state.rollTime * rollSpeed) * rollStep % (state.result.target + rollStep);
}

static std::string DescribeRoll(const EventScreenState &state)
{
    const EventResult &result = state.result;
    const char *name = GetCharacter(result.hero).name.c_str();
    if (state.rollTime > 0.0f)
    {
        return TextFormat(Tr("%s rolls, needs %d"), name, result.target);
    }
    const char *text = result.won ? "%s rolled %d, needed %d: success!" : "%s rolled %d, needed %d: failed";
    return TextFormat(Tr(text), name, result.total, result.target);
}

static void DrawGoldChange(const Assets &assets, int gold, Vector2 center, float size)
{
    if (gold != 0)
    {
        const char *text = gold > 0 ? TextFormat(Tr("+%d gold"), gold) : TextFormat(Tr("-%d gold"), -gold);
        DrawTextCenter(assets.font, text, center, size, gold > 0 ? goldColor : warnColor);
    }
}

static void DrawUpgrades(const Assets &assets, const std::vector<DeckCard> &skills)
{
    int count = static_cast<int>(skills.size());
    float left = hallSide.x + checkSide;
    float width = hallSide.width - checkSide * 2.0f - changeTextX;
    for (int i = 0; i < count; i++)
    {
        DeckCard before = skills[i];
        before.upgraded = false;
        float y = changeMiddle + (i - (count - 1) / 2.0f) * changePitch;
        DrawSkillPicture(assets, skills[i], {left + changeTile, y + changeTile}, skillScale, WHITE);
        DrawSkillChange(assets, before, skills[i], {left + changeTextX, y}, width);
    }
}

static void DrawNewSkills(const Assets &assets, const std::vector<DeckCard> &skills, float middle, float width)
{
    int count = static_cast<int>(skills.size());
    for (int i = 0; i < count; i++)
    {
        float x = middle + (i - (count - 1) / 2.0f) * giftSkillPitch;
        DrawSkillPicture(assets, skills[i], {x, giftY}, giftSkillSize, WHITE);
        DrawTextFit(assets.font, GetCardName(GetCard(skills[i])).c_str(), {middle, giftNameY + i * resultLine}, resultText, width, goldColor);
    }
    if (count == 1)
    {
        DrawTextLines(assets.font, DescribeEffects(GetCard(skills[0])).c_str(), {middle, giftTextY}, giftText, width, giftLine, textColor);
    }
}

static void DrawGivenRelic(const Assets &assets, RelicId id, Vector2 center, float width)
{
    std::string text = TextFormat(Tr("Given away: %s"), Tr(GetRelic(id).name.c_str()));
    DrawTextFit(assets.font, text.c_str(), center, giftText, width, peachColor);
}

static void DrawResult(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const EventChoice &choice = GetEvent(run.event).choices[state.chosen];
    float middle = hallSide.x + hallSide.width / 2.0f;
    float width = hallSide.width - checkSide * 2.0f;
    std::string text = state.result.checked ? DescribeRoll(state) : Tr(choice.label.c_str());
    Color color = state.result.checked && !state.result.won && state.rollTime <= 0.0f ? warnColor : goldColor;
    DrawHallPanel(assets, hallSide);
    DrawTextLines(assets.font, text.c_str(), {middle, resultTop}, resultText, width, resultLine, color);
    bool rolling = state.rollTime > 0.0f;
    if (state.gaveRelic)
    {
        DrawGivenRelic(assets, state.givenRelic, {middle, giftGoldY}, width);
    }
    if (rolling || (!state.gotRelic && state.skills.empty()))
    {
        if (state.result.checked)
        {
            DrawTextCenter(assets.font, TextFormat("%d", GetShownRoll(state)), {middle, giftY}, rollText, color);
        }
        if (!rolling)
        {
            DrawGoldChange(assets, state.goldChange, {middle, state.result.checked ? giftNameY : giftY}, goldText);
        }
        return;
    }
    DrawGoldChange(assets, state.goldChange, {middle, giftGoldY}, resultText);
    if (!state.gotRelic && state.skills[0].upgraded)
    {
        DrawUpgrades(assets, state.skills);
        return;
    }
    DrawIcon(assets.giftGlow, {middle, giftY}, giftGlowSize, WHITE);
    if (!state.gotRelic)
    {
        DrawNewSkills(assets, state.skills, middle, width);
        return;
    }
    const Relic &relic = GetRelic(run.relics.back());
    DrawIcon(assets.relicArt[static_cast<int>(relic.id)], {middle, giftY}, giftRelicSize, WHITE);
    DrawTextFit(assets.font, GetRelicTitle(relic).c_str(), {middle, giftNameY}, resultText, width, goldColor);
    DrawTextLines(assets.font, DescribeRelic(relic).c_str(), {middle, giftTextY}, giftText, width, giftLine, textColor);
}

static const char *GetSideTitle(const EventScreenState &state)
{
    if (state.chosen != -1)
    {
        return "Result";
    }
    return state.picking != -1 ? "Who will try?" : "Choices";
}

void DrawEventScreen(const EventScreenState &state, const RunState &run, const Assets &assets)
{
    const Event &event = GetEvent(run.event);
    bool done = state.chosen != -1 && state.rollTime <= 0.0f;
    Talk talk = event.talk;
    if (done)
    {
        const EventChoice &choice = event.choices[state.chosen];
        talk = state.result.won ? choice.talk : choice.loseTalk;
    }
    CharacterId speaker = GetSpeaker(run.player);
    if (state.chosen != -1 && state.result.checked)
    {
        speaker = state.result.hero;
    }
    else if (state.chosen != -1 && event.choices[state.chosen].hasFriend)
    {
        speaker = event.choices[state.chosen].friendId;
    }
    else if (state.picking != -1 && state.hero != -1)
    {
        speaker = GetRosterHero(run, state.hero).character;
    }

    DrawHall(assets, GetSideTitle(state));
    DrawHallScene(assets, GetEventScene(assets, event.id), GetEventProp(assets, event.id), event.name.c_str());
    float y = DrawTextLinesLeft(assets.font, event.text.c_str(), {hallTextLeft, eventTextRow}, hallText, hallTextWidth, hallLine, textColor);
    y = DrawHallTalk(assets, GetCharacter(speaker).name.c_str(), talk.heroLine.c_str(), y, peachColor);
    DrawHallTalk(assets, GetNpcName(event.npc), talk.npcLine.c_str(), y, goldColor);

    if (state.chosen != -1)
    {
        DrawResult(state, run, assets);
        DrawHallHeroes(assets, run, {}, state.result.checked ? FindRosterHero(run, state.result.hero) : -1);
        DrawHallButton(assets, "Continue", done);
        return;
    }
    if (state.picking != -1 && state.hero != -1)
    {
        DrawCheck(state, run, assets);
        DrawHallHeroes(assets, run, GetTryNotes(run, state.picking), state.hero);
        DrawHallButton(assets, "Roll!", true);
        return;
    }
    DrawHallChoices(assets, GetChoices(run), state.choice);
    DrawHallHeroes(assets, run, {}, -1);
    DrawHallButton(assets, "Choose", CanSelect(run, state.choice));
}
