#include "cardView.h"
#include <algorithm>
#include <string>
#include "cards/cardDatabase.h"
#include "language/language.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float tooltipMinWidth = 420.0f;
const float tooltipPadding = 60.0f;
const float tooltipNameY = 44.0f;
const float tooltipKindY = 100.0f;
const float tooltipEffectsY = 144.0f;
const float costBadgeScale = 6.0f;
const float slotBadgeOverlap = 16.0f;
const float kindBarGap = 8.0f;
const float kindBarHeight = 8.0f;
const float rowPadding = 30.0f;
const float rowTextGap = 36.0f;
const float rowNameY = 24.0f;
const float rowDetailsY = 88.0f;

void DrawCostBadge(const Assets &assets, Vector2 topLeft, const Card &card, bool playable)
{
    Vector2 center{topLeft.x + costBadgeSize / 2.0f, topLeft.y + costBadgeSize / 2.0f};
    DrawIcon(playable ? assets.costSlot : assets.costSlotLocked, center, costBadgeScale, WHITE);
    DrawTextCenter(assets.font, GetCostText(card).c_str(), center, smallText, inkColor);
}

static Texture2D GetKindBar(const Assets &assets, CardKind kind)
{
    switch (kind)
    {
    case CardKind::Attack:
        return assets.redBar;
    case CardKind::Skill:
        return assets.tealBar;
    case CardKind::Power:
        return assets.orangeBar;
    }
    return assets.redBar;
}

void DrawKindBar(const Assets &assets, Vector2 iconCenter, CardKind kind, bool playable)
{
    Rectangle bar{iconCenter.x - slotSize / 2.0f, iconCenter.y + slotSize / 2.0f + kindBarGap, slotSize, kindBarHeight};
    DrawBar(GetKindBar(assets, kind), bar, playable ? WHITE : unplayableTint);
}

void DrawCardSlot(const Assets &assets, DeckCard id, Rectangle rect, bool playable, bool selected)
{
    const Card &card = GetCard(id);
    Color tint = playable ? WHITE : unplayableTint;
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};

    if (selected)
    {
        DrawSelection(assets, rect);
    }
    DrawIcon(assets.cardArt[static_cast<int>(id.id)], center, slotScale, tint);
    DrawKindBar(assets, center, card.kind, playable);
    DrawCostBadge(assets, {rect.x - slotBadgeOverlap, rect.y - slotBadgeOverlap}, card, playable);
}

void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const Statuses &source, const Statuses &victim)
{
    const Card &card = GetCard(id);
    std::string effects = DescribeEffects(card, source, victim);
    float textWidth = MeasureTextEx(assets.font, effects.c_str(), smallText, 0.0f).x;
    float width = std::max(tooltipMinWidth, textWidth + tooltipPadding);
    Rectangle box{bottomCenter.x - width / 2.0f, bottomCenter.y - cardTooltipHeight, width, cardTooltipHeight};
    DrawTooltipPanel(assets, box);

    float x = box.x + box.width / 2.0f;
    DrawTextOutlined(assets.font, GetCardName(card).c_str(), {x, box.y + tooltipNameY}, bigText, goldColor);
    DrawTextCenter(assets.font, TextFormat(Tr("%s - Cost %s"), Tr(GetKindName(card.kind)), GetCostText(card).c_str()), {x, box.y + tooltipKindY}, smallText, peachColor);
    DrawTextCenter(assets.font, effects.c_str(), {x, box.y + tooltipEffectsY}, smallText, textColor);
}

void DrawCardRow(const Assets &assets, DeckCard id, Rectangle rect)
{
    const Card &card = GetCard(id);
    DrawRowPanel(assets, rect);

    Rectangle slot{rect.x + rowPadding, rect.y + (rect.height - slotSize) / 2.0f, slotSize, slotSize};
    DrawCardSlot(assets, id, slot, true, false);

    float textX = slot.x + slot.width + rowTextGap;
    std::string details = std::string(Tr(GetKindName(card.kind))) + " - " + DescribeEffects(card);
    DrawTextLeft(assets.font, GetCardName(card).c_str(), {textX, rect.y + rowNameY}, bigText, textColor);
    DrawTextLeftFit(assets.font, details.c_str(), {textX, rect.y + rowDetailsY}, smallText, rect.x + rect.width - rowPadding - textX, peachColor);
}
