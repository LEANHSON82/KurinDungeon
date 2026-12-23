#include "eventLoader.h"
#include "enumNames.h"
#include "jsonReader.h"
#include "map/dungeonMap.h"

const std::set<std::string> eventFields{"id", "name", "text", "npc", "talk", "choices", "towers", "enemies"};
const std::set<std::string> choiceFields{"label", "talk", "outcomes", "target", "heart", "friend", "winOutcomes", "loseOutcomes", "loseTalk"};
const std::set<std::string> talkFields{"heroLine", "heroMood", "npcLine", "npcMood"};
const std::set<std::string> outcomeFields{"type", "value"};

static bool NeedsValue(OutcomeType type)
{
    switch (type)
    {
    case OutcomeType::GainRelic:
    case OutcomeType::LearnSkill:
    case OutcomeType::Fight:
        return false;
    case OutcomeType::LoseHp:
    case OutcomeType::Heal:
    case OutcomeType::GainGold:
    case OutcomeType::GainMaxHp:
    case OutcomeType::LoseGold:
    case OutcomeType::LoseMaxHp:
    case OutcomeType::UpgradeSkill:
        break;
    }
    return true;
}

static Outcome ReadOutcome(const Json &data)
{
    CheckFields(data, outcomeFields);

    Outcome outcome;
    outcome.type = ReadName(data, "type", outcomeTypeNames);
    if (NeedsValue(outcome.type))
    {
        outcome.value = ReadPositiveNumber(data, "value");
    }
    else if (data.contains("value"))
    {
        throw std::runtime_error("value is not used by this outcome");
    }
    return outcome;
}

static std::vector<Outcome> ReadOutcomes(const Json &list)
{
    std::vector<Outcome> outcomes;
    for (const Json &outcome : list)
    {
        outcomes.push_back(ReadOutcome(outcome));
    }
    return outcomes;
}

static bool HasFight(const std::vector<Outcome> &outcomes)
{
    for (const Outcome &outcome : outcomes)
    {
        if (outcome.type == OutcomeType::Fight)
        {
            return true;
        }
    }
    return false;
}

static Talk ReadTalk(const Json &data)
{
    CheckFields(data, talkFields);

    Talk talk;
    talk.heroLine = data.at("heroLine").get<std::string>();
    talk.heroMood = ReadName(data, "heroMood", moodNames);
    talk.npcLine = data.at("npcLine").get<std::string>();
    talk.npcMood = ReadName(data, "npcMood", moodNames);
    return talk;
}

static EventChoice ReadChoice(const Json &data)
{
    CheckFields(data, choiceFields);

    EventChoice choice;
    choice.label = data.at("label").get<std::string>();
    choice.talk = ReadTalk(data.at("talk"));
    choice.outcomes = ReadOutcomes(data.at("outcomes"));
    bool check = data.contains("target") || data.contains("heart") || data.contains("winOutcomes") || data.contains("loseOutcomes") || data.contains("loseTalk");
    if (check)
    {
        choice.target = ReadPositiveNumber(data, "target");
        choice.heart = ReadName(data, "heart", heartNames);
        choice.winOutcomes = ReadOutcomes(data.at("winOutcomes"));
        choice.loseOutcomes = ReadOutcomes(data.at("loseOutcomes"));
        choice.loseTalk = ReadTalk(data.at("loseTalk"));
        if (choice.winOutcomes.empty() || HasFight(choice.winOutcomes))
        {
            throw std::runtime_error("winOutcomes must give something and cannot be a fight");
        }
    }
    if (data.contains("friend"))
    {
        choice.hasFriend = true;
        choice.friendId = ReadName(data, "friend", characterIdNames);
        if (check || choice.outcomes.empty())
        {
            throw std::runtime_error("a friend choice needs outcomes and cannot be a check");
        }
    }
    return choice;
}

static Event ReadEvent(const Json &data)
{
    CheckFields(data, eventFields);

    Event event;
    event.id = ReadName(data, "id", eventIdNames);
    event.name = data.at("name").get<std::string>();
    event.text = data.at("text").get<std::string>();
    event.npc = ReadName(data, "npc", npcIdNames);
    event.talk = ReadTalk(data.at("talk"));
    for (const Json &choice : data.at("choices"))
    {
        event.choices.push_back(ReadChoice(choice));
    }
    if (event.choices.empty())
    {
        throw std::runtime_error("choices is empty");
    }
    if (data.contains("towers"))
    {
        event.towers = data.at("towers").get<std::vector<int>>();
        if (event.towers.empty())
        {
            throw std::runtime_error("towers list is empty");
        }
        for (int tower : event.towers)
        {
            if (tower < 1 || tower > towerCount)
            {
                throw std::runtime_error("towers must be between 1 and " + std::to_string(towerCount));
            }
        }
    }
    bool fight = false;
    for (const EventChoice &choice : event.choices)
    {
        fight = fight || HasFight(choice.outcomes) || HasFight(choice.loseOutcomes);
    }
    if (fight != data.contains("enemies"))
    {
        throw std::runtime_error("enemies must be given exactly when a choice has a Fight");
    }
    if (fight)
    {
        for (const Json &group : data.at("enemies"))
        {
            event.enemies.push_back(ReadNameList(group, "enemies", enemyIdNames));
        }
        if (static_cast<int>(event.enemies.size()) != towerCount)
        {
            throw std::runtime_error("enemies needs one group for each tower");
        }
    }
    return event;
}

std::vector<Event> ReadEvents(const std::string &path)
{
    return SortById(ReadTable(path, ReadEvent), eventIdNames);
}
