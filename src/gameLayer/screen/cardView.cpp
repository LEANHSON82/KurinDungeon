#include "cardView.h"
#include <algorithm>
#include <string>
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "language/language.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float tooltipMinWidth = 420.0f;
const float tooltipPadding = 84.0f;
const float tooltipNameY = 46.0f;
const float tooltipKindY = 98.0f;
const float tooltipEffectsY = 142.0f;
const float costBadgeScale = 5.0f;
const float costTextDrop = 12.0f;
const float bigCardScale = 10.0f;
const float bigPictureY = 160.0f;
const float bigNameY = 106.0f;
const float bigNameWidth = 250.0f;
const float cardFrameScale = 6.0f;
const float cardPictureScale = 6.0f;
const float cardPictureY = 96.0f;
const float cardNameY = 198.0f;
const float cardNameSize = 30.0f;
const float giftCardY = 500.0f;
const float giftTextY = 316.0f;
const float giftGlowScale = 8.0f;
const float cardNameWidth = 148.0f;

void DrawCostBadge(const Assets &assets, Vector2 center, const Card &card)
{
    DrawIcon(assets.energyFull, center, costBadgeScale, WHITE);
    DrawTextOutlined(assets.font, GetCostText(card).c_str(), {center.x, center.y + costTextDrop}, smallText, textColor);
}

static Texture2D GetCardFrame(const Assets &assets, CardKind kind)
{
    switch (kind)
    {
    case CardKind::Attack:
        return assets.attackFrame;
    case CardKind::Skill:
        return assets.skillFrame;
    case CardKind::Power:
        return assets.powerFrame;
    }
    return assets.attackFrame;
}

void DrawCardFace(const Assets &assets, DeckCard id, Rectangle rect, Color tint, Color nameColor)
{
    const Card &card = GetCard(id);
    float centerX = rect.x + rect.width / 2.0f;
    DrawIcon(assets.cardPictures[static_cast<int>(id.id)], {centerX, rect.y + cardPictureY}, cardPictureScale, tint);
    DrawIcon(GetCardFrame(assets, card.kind), {centerX, rect.y + rect.height / 2.0f}, cardFrameScale, tint);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {centerX, rect.y + cardNameY}, cardNameSize, cardNameWidth, nameColor);
}

void DrawBigCard(const Assets &assets, DeckCard id, Vector2 center)
{
    const Card &card = GetCard(id);
    float pictureY = center.y - bigCardHeight / 2.0f + bigPictureY;
    DrawIcon(assets.cardPictures[static_cast<int>(id.id)], {center.x, pictureY}, bigCardScale, WHITE);
    DrawIcon(GetCardFrame(assets, card.kind), center, bigCardScale, WHITE);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {center.x, center.y + bigNameY}, bigText, bigNameWidth, textColor);
    DrawCostBadge(assets, {center.x - bigCardWidth / 2.0f, center.y - bigCardHeight / 2.0f}, card);
}

void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const std::string &effects)
{
    const Card &card = GetCard(id);
    float textWidth = MeasureTextEx(assets.font, effects.c_str(), smallText, 0.0f).x;
    float width = std::max(tooltipMinWidth, textWidth + tooltipPadding);
    float left = std::max(0.0f, std::min(bottomCenter.x - width / 2.0f, screenWidth - width));
    Rectangle box{left, bottomCenter.y - cardTooltipHeight, width, cardTooltipHeight};
    DrawTooltipPanel(assets, box);

    float x = box.x + box.width / 2.0f;
    DrawTextCenter(assets.font, GetCardName(card).c_str(), {x, box.y + tooltipNameY}, bigText, goldColor);
    DrawTextCenter(assets.font, TextFormat(Tr("%s - Cost %s"), Tr(GetKindName(card.kind)), GetCostText(card).c_str()), {x, box.y + tooltipKindY}, smallText, peachColor);
    DrawTextCenter(assets.font, effects.c_str(), {x, box.y + tooltipEffectsY}, smallText, textColor);
}

void DrawCardGift(const Assets &assets, DeckCard id)
{
    const Card &card = GetCard(id);
    Vector2 center{screenWidth / 2.0f, giftCardY};
    DrawIcon(assets.giftGlow, center, giftGlowScale, WHITE);
    DrawCardFace(assets, id, {center.x - cardWidth / 2.0f, center.y - cardHeight / 2.0f, cardWidth, cardHeight}, WHITE, textColor);
    DrawTextOutlined(assets.font, DescribeEffects(card).c_str(), {center.x, giftTextY}, smallText, textColor);
}
