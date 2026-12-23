#include "cardView.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "gameConfig.h"
#include "cards/cardDatabase.h"
#include "language/language.h"
#include "ui/image.h"
#include "ui/style.h"
#include "ui/text.h"
#include "ui/widget.h"

const float tooltipWideWidth = 640.0f;
const float tooltipPadding = 84.0f;
const float tooltipNameY = 46.0f;
const float tooltipKindY = 98.0f;
const float tooltipEffectsY = 142.0f;
const float bigCardScale = 10.0f;
const float bigPictureY = 160.0f;
const float bigNameY = 114.0f;
const float bigNameWidth = 216.0f;
const float bigNameSize = 44.0f;
const float cardFrameScale = 3.0f;
const float cardPictureScale = 6.0f;
const float cardPictureY = 96.0f;
const float cardNameY = 198.0f;
const float cardNameSize = 30.0f;
const float giftCardY = 500.0f;
const float giftTextY = 316.0f;
const float giftGlowScale = 8.0f;
const float cardNameWidth = 132.0f;
const float tooltipTopLimit = 118.0f;
const float chipSide = 12.0f;
const float chipTop = 146.0f;
const float chipHeight = 36.0f;
const float chipShade = 0.85f;
const float chipDieScale = 2.0f;
const float chipText = 28.0f;
const float chipGap = 3.0f;
const float smallDieScale = 1.0f;
const float pairText = 27.0f;
const float crowdText = 22.0f;
const float pictureEdge = 2.0f;
const float dieLineTop = 20.0f;
const float dieLineHeight = 29.0f;
const float dieLineText = 30.0f;

static Texture2D GetCardFrame(const Assets &assets, CardKind kind)
{
    return kind == CardKind::Attack ? assets.attackFrame : assets.skillFrame;
}

void AddChip(std::vector<DieChip> &chips, EffectType kind, DiceRange range)
{
    if (range.high <= 0)
    {
        return;
    }
    if (!chips.empty() && chips.back().kind == kind && chips.back().range.low == range.low && chips.back().range.high == range.high)
    {
        chips.back().count++;
        return;
    }
    chips.push_back({kind, range, 1});
}

Texture2D GetDieIcon(const Assets &assets, EffectType kind)
{
    switch (kind)
    {
    case EffectType::Block:
        return assets.dieBlockPips;
    case EffectType::Evade:
        return assets.dieEvadePips;
    case EffectType::Counter:
        return assets.dieCounterPips;
    default:
        return assets.dieHeroPips;
    }
}

static void DrawChip(const Assets &assets, const DieChip &chip, Vector2 center, float iconScale, float size, Color tint)
{
    Texture2D die = GetDieIcon(assets, chip.kind);
    const char *text = chip.count > 1 ? TextFormat("%d-%d x%d", chip.range.low, chip.range.high, chip.count) : TextFormat("%d-%d", chip.range.low, chip.range.high);
    float dieWidth = die.width * iconScale;
    float gap = chipGap * iconScale;
    float textWidth = MeasureTextEx(assets.font, text, size, 0.0f).x;
    float left = center.x - (dieWidth + gap + textWidth) / 2.0f;
    DrawIcon(die, {left + dieWidth / 2.0f, center.y}, iconScale, tint);
    DrawTextCenter(assets.font, text, {left + dieWidth + gap + textWidth / 2.0f, center.y}, size, tint);
}

void DrawChips(const Assets &assets, const std::vector<DieChip> &chips, Rectangle rect, Color tint)
{
    if (chips.empty())
    {
        return;
    }
    float grow = rect.width / cardWidth;
    Rectangle strip{rect.x + chipSide * grow, rect.y + chipTop * grow, rect.width - chipSide * grow * 2.0f, chipHeight * grow};
    DrawRectangleRec(strip, Fade(shadeColor, chipShade));
    float y = strip.y + strip.height / 2.0f;
    int count = static_cast<int>(chips.size());
    if (count == 1)
    {
        DrawChip(assets, chips[0], {strip.x + strip.width / 2.0f, y}, std::round(chipDieScale * grow), chipText * grow, tint);
        return;
    }
    for (int i = 0; i < count; i++)
    {
        float x = strip.x + strip.width * (i + 0.5f) / count;
        DrawChip(assets, chips[i], {x, y}, std::round(smallDieScale * grow), (count == 2 ? pairText : crowdText) * grow, tint);
    }
}

std::vector<DieChip> GetCardChips(const Card &card)
{
    std::vector<DieChip> chips;
    for (const Effect &effect : card.effects)
    {
        if (IsDie(effect.type))
        {
            AddChip(chips, IsHit(effect.type) ? EffectType::Damage : effect.type, GetDiceRange(effect.value));
        }
    }
    return chips;
}

void DrawSkillPicture(const Assets &assets, DeckCard id, Vector2 center, float scale, Color tint)
{
    Texture2D picture = assets.cardPictures[static_cast<int>(id.id)];
    float width = picture.width * scale;
    float height = picture.height * scale;
    Rectangle rect{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    Color edge = GetCard(id).kind == CardKind::Attack ? redColor : tealColor;
    DrawRectangleRec({rect.x - pictureEdge * 2.0f, rect.y - pictureEdge * 2.0f, rect.width + pictureEdge * 4.0f, rect.height + pictureEdge * 4.0f}, inkColor);
    DrawRectangleRec({rect.x - pictureEdge, rect.y - pictureEdge, rect.width + pictureEdge * 2.0f, rect.height + pictureEdge * 2.0f}, edge);
    DrawIcon(picture, center, scale, tint);
}

void DrawSkillDice(const Assets &assets, const std::vector<DieChip> &chips, Vector2 topCenter, Color tint)
{
    float y = topCenter.y + dieLineTop;
    for (const DieChip &chip : chips)
    {
        DrawChip(assets, chip, {topCenter.x, y}, smallDieScale, dieLineText, tint);
        y += dieLineHeight;
    }
}

void DrawCardInfo(const Assets &assets, DeckCard id, Rectangle rect, Color tint)
{
    DrawChips(assets, GetCardChips(GetCard(id)), rect, tint);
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
    DrawIcon(GetCardFrame(assets, card.kind), center, bigCardScale / 2.0f, WHITE);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {center.x, center.y + bigNameY}, bigNameSize, bigNameWidth, textColor);
    DrawCardInfo(assets, id, {center.x - bigCardWidth / 2.0f, center.y - bigCardHeight / 2.0f, bigCardWidth, bigCardHeight}, WHITE);
}

float GetCardTooltipHeight(const Assets &assets, const std::string &effects, float maxWidth)
{
    float room = std::min(maxWidth, tooltipWideWidth) - tooltipPadding;
    int lines = CountEffectLines(assets.font, effects, smallText, room);
    return cardTooltipHeight + (lines - 1) * cardTooltipLine;
}

void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const std::string &effects, float maxWidth)
{
    const Card &card = GetCard(id);
    float width = std::min(maxWidth, tooltipWideWidth);
    float room = width - tooltipPadding;
    float height = GetCardTooltipHeight(assets, effects, maxWidth);
    float left = std::max(0.0f, std::min(bottomCenter.x - width / 2.0f, screenWidth - width));
    Rectangle box{left, std::max(tooltipTopLimit, bottomCenter.y - height), width, height};
    DrawTooltipPanel(assets, box);

    float x = box.x + box.width / 2.0f;
    DrawTextCenter(assets.font, GetCardName(card).c_str(), {x, box.y + tooltipNameY}, bigText, goldColor);
    DrawTextCenter(assets.font, Tr(GetKindName(card.kind)), {x, box.y + tooltipKindY}, smallText, peachColor);
    DrawEffectLines(assets.font, effects, {x, box.y + tooltipEffectsY}, smallText, room, cardTooltipLine, textColor);
}

void DrawCardGift(const Assets &assets, DeckCard id)
{
    const Card &card = GetCard(id);
    Vector2 center{screenWidth / 2.0f, giftCardY};
    DrawIcon(assets.giftGlow, center, giftGlowScale, WHITE);
    Rectangle rect{center.x - cardWidth / 2.0f, center.y - cardHeight / 2.0f, cardWidth, cardHeight};
    DrawCardFace(assets, id, rect, WHITE, textColor);
    DrawCardInfo(assets, id, rect, WHITE);
    DrawTextOutlined(assets.font, DescribeEffects(card).c_str(), {center.x, giftTextY}, smallText, textColor);
}
