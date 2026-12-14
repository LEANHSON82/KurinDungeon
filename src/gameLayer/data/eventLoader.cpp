#include "eventLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::set<std::string> eventFields{"id", "name", "text", "npc", "talk", "choices"};
const std::set<std::string> choiceFields{"label", "talk", "outcomes"};
const std::set<std::string> talkFields{"heroLine", "heroMood", "npcLine", "npcMood"};
const std::set<std::string> outcomeFields{"type", "value"};

static Outcome ReadOutcome(const Json &data)
{
    CheckFields(data, outcomeFields);

    Outcome outcome;
    outcome.type = ReadName(data, "type", outcomeTypeNames);
    if (outcome.type != OutcomeType::GainRelic && outcome.type != OutcomeType::GainCard)
    {
        outcome.value = ReadPositiveNumber(data, "value");
    }
    return outcome;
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
    for (const Json &outcome : data.at("outcomes"))
    {
        choice.outcomes.push_back(ReadOutcome(outcome));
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
    return event;
}

std::vector<Event> ReadEvents(const std::string &path)
{
    return SortById(ReadTable(path, ReadEvent), eventIdNames);
}
