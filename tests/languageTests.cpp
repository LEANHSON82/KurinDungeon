#include <string>
#include "combat/enemies/enemy.h"
#include "testing.h"
#include "cards/cardDatabase.h"
#include "cards/technique.h"
#include "characters/characterDatabase.h"
#include "characters/heroLines.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/status.h"
#include "events/eventDatabase.h"
#include "language/language.h"
#include "map/theme.h"
#include "relics/relicDatabase.h"

static bool HasVietnamese(const std::string &english)
{
    SetLanguage(Language::Vietnamese);
    bool translated = Tr(english.c_str()) != english;
    SetLanguage(Language::English);
    return translated;
}

TEST(EnglishTextStaysTheSame)
{
    CHECK(std::string(Tr("Strike")) == "Strike");
    CHECK(std::string(Tr("no such text")) == "no such text");
}

TEST(VietnameseChangesKnownTextAndKeepsUnknownText)
{
    SetLanguage(Language::Vietnamese);
    std::string settings = Tr("Settings");
    std::string unknown = Tr("no such text");
    SetLanguage(Language::English);
    CHECK(settings != "Settings");
    CHECK(unknown == "no such text");
}

TEST(EveryCardRelicAndEnemyNameHasVietnamese)
{
    for (int i = 0; i < cardCount; i++)
    {
        CHECK(HasVietnamese(GetCard(static_cast<CardId>(i)).name));
    }
    for (int i = 0; i < relicCount; i++)
    {
        CHECK(HasVietnamese(GetRelic(static_cast<RelicId>(i)).name));
    }
    for (int i = 0; i < enemyTypeCount; i++)
    {
        CHECK(HasVietnamese(GetEnemyDefinition(static_cast<EnemyId>(i)).name));
    }
    for (int i = 0; i < characterCount; i++)
    {
        CHECK(HasVietnamese(GetCharacter(static_cast<CharacterId>(i)).job));
    }
}

TEST(EveryTechniqueHasVietnamese)
{
    for (int i = 1; i < techniqueCount; i++)
    {
        const Technique &technique = GetTechnique(static_cast<TechniqueId>(i));
        CHECK(HasVietnamese(technique.name));
        CHECK(HasVietnamese(technique.text));
    }
}

TEST(EveryNpcNameHasVietnamese)
{
    for (int i = 0; i < npcCount; i++)
    {
        CHECK(HasVietnamese(GetNpcName(static_cast<NpcId>(i))));
    }
}

TEST(EveryHeroLineHasVietnamese)
{
    for (int hero = 0; hero < characterCount; hero++)
    {
        for (int moment = 0; moment < heroMomentCount; moment++)
        {
            std::vector<std::string> lines = GetHeroLines(static_cast<CharacterId>(hero), static_cast<HeroMoment>(moment));
            CHECK(!lines.empty());
            for (const std::string &line : lines)
            {
                CHECK(HasVietnamese(line));
            }
        }
    }
}

TEST(EveryEventAndStatusHasVietnamese)
{
    for (int i = 0; i < eventCount; i++)
    {
        const Event &event = GetEvent(static_cast<EventId>(i));
        CHECK(HasVietnamese(event.name));
        CHECK(HasVietnamese(event.text));
        CHECK(HasVietnamese(event.talk.heroLine));
        CHECK(HasVietnamese(event.talk.npcLine));
        for (const EventChoice &choice : event.choices)
        {
            CHECK(HasVietnamese(choice.label));
            CHECK(HasVietnamese(choice.talk.heroLine));
            CHECK(HasVietnamese(choice.talk.npcLine));
        }
    }
    for (int i = 0; i < statusCount; i++)
    {
        const StatusDefinition &status = GetStatusDefinition(static_cast<StatusType>(i));
        CHECK(HasVietnamese(status.name));
        CHECK(HasVietnamese(status.description));
    }
}

TEST(EveryHeroThemeAndKeywordTextHasVietnamese)
{
    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &hero = GetCharacter(static_cast<CharacterId>(i));
        CHECK(HasVietnamese(hero.passiveName));
        CHECK(HasVietnamese(hero.passiveText));
        CHECK(HasVietnamese(hero.role));
    }
    for (int i = 0; i < themeCount; i++)
    {
        CHECK(HasVietnamese(GetTheme(static_cast<ThemeId>(i)).name));
        CHECK(HasVietnamese(GetTheme(static_cast<ThemeId>(i)).text));
    }
    for (int i = 1; i < keywordCount; i++)
    {
        CHECK(HasVietnamese(GetKeywordName(static_cast<Keyword>(i))));
    }
    for (int i = 0; i < relicCount; i++)
    {
        const Relic &relic = GetRelic(static_cast<RelicId>(i));
        CHECK(relic.text.empty() || HasVietnamese(relic.text));
    }
}

TEST(EveryEnemyMoveHasVietnamese)
{
    for (int i = 0; i < enemyTypeCount; i++)
    {
        const EnemyDefinition &enemy = GetEnemyDefinition(static_cast<EnemyId>(i));
        for (const Intent &move : GetAllMoves(enemy))
        {
            CHECK(HasVietnamese(move.name));
        }
    }
}

TEST(EveryTraitAndBattleNoteHasVietnamese)
{
    for (int i = 1; i < traitCount; i++)
    {
        const TraitDefinition &trait = GetTraitDefinition(static_cast<EnemyTrait>(i));
        CHECK(HasVietnamese(trait.name));
        CHECK(HasVietnamese(trait.text));
    }
    for (int i = 0; i < noteCount; i++)
    {
        CHECK(HasVietnamese(GetNoteText(static_cast<BattleNote>(i))));
    }
}

TEST(CardDescriptionFollowsTheLanguage)
{
    const Card &meteor = GetCard(CardId::Meteor);
    std::string english = DescribeEffects(meteor);
    SetLanguage(Language::Vietnamese);
    std::string vietnamese = DescribeEffects(meteor);
    SetLanguage(Language::English);
    CHECK(english != vietnamese);
    CHECK(vietnamese.find("14-42") != std::string::npos);
}
