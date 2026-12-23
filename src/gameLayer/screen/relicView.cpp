#include "relicView.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "gameConfig.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float relicIconScale = 4.0f;
const float relicSlot = 88.0f;
const int relicsPerRow = 6;
const float relicRowHeight = 84.0f;
const float relicDrop = 58.0f;
const float tooltipMinWidth = 380.0f;
const float tooltipPadding = 108.0f;
const float tooltipHeight = 162.0f;
const float tooltipLine = 44.0f;
const float tooltipGap = 12.0f;
const float relicTipGap = 54.0f;
const float giftIconScale = 6.0f;
const float giftBobSpeed = 2.5f;
const float giftNameRise = 150.0f;
const float giftTextRise = 98.0f;

static Vector2 GetRelicCenter(Vector2 topLeft, int index)
{
    int row = index / relicsPerRow;
    int column = index % relicsPerRow;
    return {topLeft.x + relicSlot * (column + 0.5f), topLeft.y + relicDrop + relicRowHeight * row};
}

std::string GetRelicTitle(const Relic &relic)
{
    std::string title = Tr(relic.name.c_str());
    if (relic.keyword != Keyword::None)
    {
        title += std::string(" (") + Tr(GetKeywordName(relic.keyword)) + ")";
    }
    return title;
}

static std::string DescribeSet(Keyword keyword, const std::vector<RelicId> &owned)
{
    const char *name = Tr(GetKeywordName(keyword));
    std::string start = TextFormat(Tr("%s set %d/%d: "), name, CountKeyword(owned, keyword), setSize);
    return start + DescribeRelic(GetSetBonus(keyword));
}

void DrawRelicTooltip(const Assets &assets, RelicId id, const std::vector<RelicId> &owned, Vector2 topLeft)
{
    const Relic &relic = GetRelic(id);
    std::string title = GetRelicTitle(relic);
    std::string description = DescribeRelic(relic);
    bool hasSet = relic.keyword != Keyword::None;
    std::string set = hasSet ? DescribeSet(relic.keyword, owned) : "";
    float textWidth = std::max(MeasureTextEx(assets.font, description.c_str(), smallText, 0.0f).x, MeasureTextEx(assets.font, set.c_str(), smallText, 0.0f).x);
    textWidth = std::max(textWidth, MeasureTextEx(assets.font, title.c_str(), bigText, 0.0f).x);
    float width = std::max(tooltipMinWidth, textWidth + tooltipPadding);
    float x = std::max(0.0f, std::min(topLeft.x, screenWidth - width - tooltipGap));
    Rectangle box{x, topLeft.y, width, tooltipHeight + (hasSet ? tooltipLine : 0.0f)};
    DrawTooltipPanel(assets, box);

    float centerX = box.x + box.width / 2.0f;
    DrawTextCenter(assets.font, title.c_str(), {centerX, box.y + 56.0f}, bigText, goldColor);
    DrawTextCenter(assets.font, description.c_str(), {centerX, box.y + 110.0f}, smallText, textColor);
    if (hasSet)
    {
        DrawTextCenter(assets.font, set.c_str(), {centerX, box.y + 110.0f + tooltipLine}, smallText, tealColor);
    }
}

void DrawRelicBar(const Assets &assets, const std::vector<RelicId> &relics, Vector2 topLeft)
{
    int count = static_cast<int>(relics.size());
    if (count == 0)
    {
        return;
    }

    int rows = (count + relicsPerRow - 1) / relicsPerRow;
    int hovered = -1;
    for (int i = 0; i < count; i++)
    {
        Vector2 center = GetRelicCenter(topLeft, i);
        DrawIcon(assets.relicArt[static_cast<int>(relics[i])], center, relicIconScale, WHITE);
        Rectangle slot{center.x - relicSlot / 2.0f, center.y - relicSlot / 2.0f, relicSlot, relicSlot};
        if (IsHovered(slot))
        {
            hovered = i;
        }
    }

    if (hovered != -1)
    {
        DrawRelicTooltip(assets, relics[hovered], relics, {topLeft.x + tooltipGap, topLeft.y + rows * relicRowHeight + tooltipGap + relicTipGap});
    }
}

void DrawRelicGift(const Assets &assets, RelicId id, Vector2 center)
{
    const Relic &relic = GetRelic(id);
    float bob = std::sin(static_cast<float>(GetTime()) * giftBobSpeed) * uiScale;
    DrawIcon(assets.giftGlow, center, uiScale, WHITE);
    DrawIcon(assets.relicArt[static_cast<int>(id)], {center.x, center.y + bob}, giftIconScale, WHITE);
    DrawTextOutlined(assets.font, GetRelicTitle(relic).c_str(), {center.x, center.y - giftNameRise}, bigText, goldColor);
    DrawTextOutlined(assets.font, DescribeRelic(relic).c_str(), {center.x, center.y - giftTextRise}, smallText, textColor);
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
