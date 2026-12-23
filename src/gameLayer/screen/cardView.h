#pragma once
#include <string>
#include <raylib.h>
#include "assets/assets.h"
#include <vector>
#include "cards/card.h"
#include "combat/clash.h"

const float cardWidth = 168.0f;
const float cardHeight = 252.0f;
const float cardTooltipHeight = 190.0f;
const float bigCardWidth = 280.0f;
const float bigCardHeight = 420.0f;
const float cardTooltipWidth = 900.0f;
const float cardTooltipLine = 44.0f;

struct DieChip
{
    EffectType kind = EffectType::Damage;
    DiceRange range;
    int count = 1;
};

const float tileRim = 6.0f;
const float tileInk = 3.0f;
const float smallTile = 54.0f;
const Vector2 basicPicture{24.0f, 28.0f};

const Color heroPip{235, 237, 233, 255};
const Color enemyPip{207, 87, 60, 255};
const Color guardPip{115, 190, 211, 255};
const Color evadePip{168, 202, 88, 255};
const Color counterPip{222, 158, 65, 255};
const Color brokenPip{62, 50, 58, 255};

void DrawPipRow(const std::vector<Color> &pips, Vector2 center, Color tint);
void AddChip(std::vector<DieChip> &chips, EffectType kind, DiceRange range);
Texture2D GetDieIcon(const Assets &assets, EffectType kind);
void DrawChips(const Assets &assets, const std::vector<DieChip> &chips, Rectangle rect, Color tint);
std::vector<DieChip> GetCardChips(const Card &card);
void DrawToneTile(Texture2D picture, Vector2 center, Vector2 size, Color edge, Color tint);
void DrawTileHit(HitType hit, Vector2 center, Vector2 size, Color tint);
std::string DescribeTypes(const Card &card);
void DrawPicture(Texture2D picture, Rectangle rect, Color tint);
void DrawCardPicture(const Assets &assets, DeckCard id, Rectangle rect, Color tint);
void DrawSkillTile(const Assets &assets, DeckCard id, Vector2 center, Color tint);
void DrawPlainTile(const Assets &assets, DeckCard id, Vector2 center, Color tint);
void DrawSkillPicture(const Assets &assets, DeckCard id, Vector2 center, float scale, Color tint);
void DrawSkillDice(const Assets &assets, const std::vector<DieChip> &chips, Vector2 topCenter, Color tint);
void DrawDiceRow(const Assets &assets, const std::vector<DieChip> &chips, Vector2 firstCenter, Color tint);
void DrawCardInfo(const Assets &assets, DeckCard id, Rectangle rect, Color tint);

void DrawBigCard(const Assets &assets, DeckCard id, Vector2 center);
void DrawSmallCard(const Assets &assets, DeckCard id, Vector2 center, float scale, bool detailed);
float GetCardTooltipHeight(const Assets &assets, const std::string &effects, float maxWidth = cardTooltipWidth);
void DrawCardTooltip(const Assets &assets, DeckCard id, Vector2 bottomCenter, const std::string &effects, float maxWidth = cardTooltipWidth);
