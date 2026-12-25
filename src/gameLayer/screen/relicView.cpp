#include "relicView.h"
#include <algorithm>
#include <string>
#include "characters/characterDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float tooltipMinWidth = 380.0f;
const float tooltipPadding = 108.0f;
const float tooltipHeight = 162.0f;
const float tooltipLine = 44.0f;
const float tooltipGap = 12.0f;

std::string GetRelicTitle(const Relic &relic)
{
    std::string title = Tr(relic.name.c_str());
    if (relic.keyword != Keyword::None)
    {
        title += std::string(" (") + Tr(GetKeywordName(relic.keyword)) + ")";
    }
    return title;
}

std::vector<CharacterId> GetTeamIds(const PlayerState &player)
{
    std::vector<CharacterId> team;
    for (const HeroState &hero : player.heroes)
    {
        team.push_back(hero.character);
    }
    return team;
}

std::string DescribeSuits(Keyword keyword, const std::vector<CharacterId> &team)
{
    std::string names;
    for (CharacterId id : team)
    {
        const CharacterDefinition &character = GetCharacter(id);
        if (HasStyle(character, keyword))
        {
            names += (names.empty() ? "" : ", ") + character.name;
        }
    }
    if (names.empty())
    {
        return TextFormat(Tr("No %s hero in the team"), Tr(GetKeywordName(keyword)));
    }
    return Tr("Suits: ") + names;
}

std::string DescribeSet(Keyword keyword, const std::vector<RelicId> &owned)
{
    const char *name = Tr(GetKeywordName(keyword));
    std::string start = TextFormat(Tr("%s set %d/%d: "), name, CountKeyword(owned, keyword), setSize);
    return start + DescribeRelic(GetSetBonus(keyword));
}

void DrawRelicTooltip(const Assets &assets, const RunState &run, RelicId id, Vector2 topLeft)
{
    const Relic &relic = GetRelic(id);
    std::string title = GetRelicTitle(relic);
    std::string description = DescribeRelic(relic);
    bool hasSet = relic.keyword != Keyword::None;
    std::string set = hasSet ? DescribeSet(relic.keyword, run.relics) : "";
    std::string suits = hasSet ? DescribeSuits(relic.keyword, GetTeamIds(run.player)) : "";
    float textWidth = std::max(MeasureTextEx(assets.font, description.c_str(), smallText, 0.0f).x, MeasureTextEx(assets.font, set.c_str(), smallText, 0.0f).x);
    textWidth = std::max(textWidth, MeasureTextEx(assets.font, title.c_str(), bigText, 0.0f).x);
    float width = std::max(tooltipMinWidth, textWidth + tooltipPadding);
    float x = std::max(0.0f, std::min(topLeft.x, screenWidth - width - tooltipGap));
    Rectangle box{x, topLeft.y, width, tooltipHeight + (hasSet ? tooltipLine * 2.0f : 0.0f)};
    DrawTooltipPanel(assets, box);

    float centerX = box.x + box.width / 2.0f;
    DrawTextCenter(assets.font, title.c_str(), {centerX, box.y + 56.0f}, bigText, goldColor);
    DrawTextCenter(assets.font, description.c_str(), {centerX, box.y + 110.0f}, smallText, textColor);
    if (hasSet)
    {
        DrawTextCenter(assets.font, suits.c_str(), {centerX, box.y + 110.0f + tooltipLine}, smallText, goldColor);
        DrawTextCenter(assets.font, set.c_str(), {centerX, box.y + 110.0f + tooltipLine * 2.0f}, smallText, tealColor);
    }
}

void DrawGoldAmount(const Assets &assets, const char *text, Vector2 center)
{
    const float iconWidth = 16.0f * goldIconScale;
    const float spacing = 14.0f;
    float textWidth = MeasureTextEx(assets.font, text, bigText, 0.0f).x;
    float left = center.x - (iconWidth + spacing + textWidth) / 2.0f;
    DrawIcon(assets.goldIcon, {left + iconWidth / 2.0f, center.y}, goldIconScale, WHITE);
    Vector2 textCenter{left + iconWidth + spacing + textWidth / 2.0f, center.y};
    DrawTextOutlined(assets.font, text, textCenter, bigText, goldColor);
}
