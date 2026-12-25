#include "cardView.h"
#include "typeMark.h"
#include "assets/toneImage.h"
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

const float pictureTop = 7.0f;
const Vector2 fullPicture{40.0f, 47.0f};
const float smallPicture = 27.0f;
const float tooltipWideWidth = 640.0f;
const float tooltipPadding = 84.0f;
const float tooltipNameY = 46.0f;
const float tooltipKindY = 98.0f;
const float hitIn = 9.0f;
const float tooltipEffectsY = 142.0f;
const float bigCardScale = 10.0f;
const float bigPictureY = 160.0f;
const float bigNameY = 148.0f;
const float bigNameWidth = 216.0f;
const float bigNameSize = 44.0f;
const float smallMarkIn = 22.0f;
const float smallNameY = 90.0f;
const float smallNameText = 30.0f;
const float smallNameRoom = 142.0f;
const float smallNameLine = 27.0f;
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
const float crowdText = 20.0f;
const float pipSize = 12.0f;
const float pipInk = 3.0f;
const float pipStep = 15.0f;
const float dieLineTop = 20.0f;
const float dieLineHeight = 29.0f;
const float dieLineText = 30.0f;
const float dieRowPitch = 150.0f;

static Texture2D GetCardFrame(const Assets &assets, const Card &card)
{
    return assets.cardFrames[static_cast<int>(GetSkillTone(card))];
}

static void AddChip(std::vector<DieChip> &chips, EffectType kind, DiceRange range)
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

static const char *GetChipText(const DieChip &chip)
{
    if (chip.count > 1)
    {
        return TextFormat("%d-%d x%d", chip.range.low, chip.range.high, chip.count);
    }
    return TextFormat("%d-%d", chip.range.low, chip.range.high);
}

static void DrawChip(const Assets &assets, const DieChip &chip, Vector2 center, float iconScale, float size, Color tint)
{
    Texture2D die = GetDieIcon(assets, chip.kind);
    const char *text = GetChipText(chip);
    float dieWidth = die.width * iconScale;
    float gap = chipGap * iconScale;
    float textWidth = MeasureTextEx(assets.font, text, size, 0.0f).x;
    float left = center.x - (dieWidth + gap + textWidth) / 2.0f;
    DrawIcon(die, {left + dieWidth / 2.0f, center.y}, iconScale, tint);
    DrawTextCenter(assets.font, text, {left + dieWidth + gap + textWidth / 2.0f, center.y}, size, tint);
}

static void DrawChips(const Assets &assets, const std::vector<DieChip> &chips, Rectangle rect, Color tint)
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

void DrawPipRow(const std::vector<Color> &pips, Vector2 center, Color tint)
{
    int count = static_cast<int>(pips.size());
    float left = std::round(center.x - (count * pipStep + pipInk) / 2.0f);
    float top = std::round(center.y - pipStep / 2.0f);
    DrawRectangleRec({left, top, count * pipStep + pipInk, pipStep + pipInk}, edgeColor);
    for (int i = 0; i < count; i++)
    {
        DrawRectangleRec({left + pipInk + i * pipStep, top + pipInk, pipSize, pipSize}, ColorTint(pips[i], tint));
    }
}

static void DrawToneEdge(Vector2 center, Vector2 size, Color edge, Color tint)
{
    Rectangle rect{std::round(center.x - size.x / 2.0f), std::round(center.y - size.y / 2.0f), size.x, size.y};
    Color ink = Fade(GetEdgeColor(edge), tint.a / 255.0f);
    DrawRectangleRec({rect.x - tileRim - tileInk, rect.y - tileRim, rect.width + (tileRim + tileInk) * 2.0f, rect.height + tileRim * 2.0f}, ink);
    DrawRectangleRec({rect.x - tileRim, rect.y - tileRim - tileInk, rect.width + tileRim * 2.0f, rect.height + (tileRim + tileInk) * 2.0f}, ink);
    DrawRectangleRec({rect.x - tileRim, rect.y - tileRim, rect.width + tileRim * 2.0f, rect.height + tileRim * 2.0f}, ColorTint(edge, tint));
}

static void DrawPicture(Texture2D picture, Rectangle rect, Color tint)
{
    if (rect.width <= smallTile)
    {
        DrawPart(picture, {fullPicture.x, 0.0f, smallPicture, smallPicture}, rect, tint);
        return;
    }
    float scale = std::max(std::ceil(rect.width / fullPicture.x), std::ceil(rect.height / fullPicture.y));
    float width = rect.width / scale;
    float height = rect.height / scale;
    float top = std::min((fullPicture.y - height) / 2.0f, pictureTop);
    DrawPart(picture, {(fullPicture.x - width) / 2.0f, top, width, height}, rect, tint);
}

void DrawToneTile(Texture2D picture, Vector2 center, Vector2 size, Color edge, Color tint)
{
    DrawToneEdge(center, size, edge, tint);
    DrawPicture(picture, {std::round(center.x - size.x / 2.0f), std::round(center.y - size.y / 2.0f), size.x, size.y}, tint);
}

void DrawTileHit(HitType hit, Vector2 center, Vector2 size, Color tint)
{
    DrawHitMark(hit, {center.x - size.x / 2.0f + hitIn, center.y + size.y / 2.0f - hitIn}, edgeColor, tint);
}

static void DrawCardHit(const Card &card, Vector2 center, Vector2 size, Color tint)
{
    if (card.kind == CardKind::Attack)
    {
        DrawTileHit(card.hit, center, size, tint);
    }
}

std::string DescribeTypes(const Card &card)
{
    if (card.kind != CardKind::Attack)
    {
        return Tr(GetKindName(card.kind));
    }
    return std::string(Tr(GetHitName(card.hit))) + " - " + Tr(GetHeartName(card.heart));
}

void DrawCardPicture(const Assets &assets, DeckCard id, Rectangle rect, Color tint)
{
    DrawPicture(assets.cardPictures[static_cast<int>(id.id)], rect, tint);
}

static void DrawEdgedPicture(const Assets &assets, DeckCard id, Vector2 center, Vector2 size, Color tint)
{
    DrawToneTile(assets.cardPictures[static_cast<int>(id.id)], center, size, GetToneColor(GetSkillTone(GetCard(id))), tint);
}

void DrawSkillTile(const Assets &assets, DeckCard id, Vector2 center, Color tint)
{
    DrawEdgedPicture(assets, id, center, {smallTile, smallTile}, tint);
    DrawCardHit(GetCard(id), center, {smallTile, smallTile}, tint);
}

void DrawSquareSkill(const Assets &assets, DeckCard id, Rectangle rect, Color tint)
{
    Vector2 center{rect.x + rect.width / 2.0f, rect.y + rect.height / 2.0f};
    DrawEdgedPicture(assets, id, center, {rect.width, rect.height}, tint);
    DrawCardHit(GetCard(id), center, {rect.width, rect.height}, tint);
}

void DrawPlainTile(const Assets &assets, DeckCard id, Vector2 center, Color tint)
{
    DrawEdgedPicture(assets, id, center, {smallTile, smallTile}, tint);
}

void DrawSkillPicture(const Assets &assets, DeckCard id, Vector2 center, float scale, Color tint)
{
    Vector2 size{basicPicture.x * scale, basicPicture.y * scale};
    DrawEdgedPicture(assets, id, center, size, tint);
    DrawCardHit(GetCard(id), center, size, tint);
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

void DrawDiceRow(const Assets &assets, const std::vector<DieChip> &chips, Vector2 firstCenter, Color tint)
{
    for (const DieChip &chip : chips)
    {
        DrawChip(assets, chip, firstCenter, chipDieScale, dieLineText, tint);
        firstCenter.x += dieRowPitch;
    }
}

static void DrawCardInfo(const Assets &assets, DeckCard id, Rectangle rect, Color tint)
{
    DrawChips(assets, GetCardChips(GetCard(id)), rect, tint);
}

static void DrawCardBody(const Assets &assets, DeckCard id, Vector2 center, float scale)
{
    Vector2 size{basicPicture.x * scale, basicPicture.y * scale};
    float pictureY = center.y + (bigPictureY - bigCardHeight / 2.0f) * scale / bigCardScale;
    DrawCardPicture(assets, id, {center.x - size.x / 2.0f, pictureY - size.y / 2.0f, size.x, size.y}, WHITE);
    DrawIcon(GetCardFrame(assets, GetCard(id)), center, scale, WHITE);
}

void DrawBigCard(const Assets &assets, DeckCard id, Vector2 center)
{
    DrawCardBody(assets, id, center, bigCardScale);
    DrawTextFit(assets.font, GetCardName(GetCard(id)).c_str(), {center.x, center.y + bigNameY}, bigNameSize, bigNameWidth, textColor);
    DrawCardInfo(assets, id, {center.x - bigCardWidth / 2.0f, center.y - bigCardHeight / 2.0f, bigCardWidth, bigCardHeight}, WHITE);
}

void DrawSmallCard(const Assets &assets, DeckCard id, Vector2 center, float scale)
{
    const Card &card = GetCard(id);
    float part = scale / bigCardScale;
    Rectangle rect{center.x - bigCardWidth * part / 2.0f, center.y - bigCardHeight * part / 2.0f, bigCardWidth * part, bigCardHeight * part};
    DrawCardBody(assets, id, center, scale);
    if (card.kind == CardKind::Attack)
    {
        DrawHitMark(card.hit, {rect.x + smallMarkIn, rect.y + smallMarkIn}, edgeColor, WHITE);
    }
    DrawCardInfo(assets, id, rect, WHITE);
    std::string name = GetCardName(card);
    int lines = CountTextLines(assets.font, name.c_str(), smallNameText, smallNameRoom);
    float top = center.y + smallNameY - (lines - 1) * smallNameLine / 2.0f;
    DrawTextLines(assets.font, name.c_str(), {center.x, top}, smallNameText, smallNameRoom, smallNameLine, id.upgraded ? goldColor : textColor);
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
    DrawTextCenter(assets.font, GetCardTitle(card).c_str(), {x, box.y + tooltipNameY}, bigText, goldColor);
    DrawTextCenter(assets.font, DescribeTypes(card).c_str(), {x, box.y + tooltipKindY}, smallText, peachColor);
    DrawEffectLines(assets.font, effects, {x, box.y + tooltipEffectsY}, smallText, room, cardTooltipLine, textColor);
}

