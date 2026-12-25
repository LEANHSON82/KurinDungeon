#include <string>
#include <vector>
#include <raylib.h>
#include "heroPanel.h"
#include "cards/cardDatabase.h"
#include "cards/skillBag.h"
#include "characters/characterDatabase.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/stage.h"
#include "screen/typeMark.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const Rectangle panelRect{1320.0f, 118.0f, 560.0f, 840.0f};
const Rectangle panelPicture{1332.0f, 130.0f, 536.0f, 330.0f};
const float panelMiddle = 1600.0f;
const float heroFeetY = 428.0f;
const float forestLeft = 140.0f;
const float forestUp = 101.0f;
const float nameY = 496.0f;
const float nameText = 52.0f;
const float jobY = 542.0f;
const float jobText = 38.0f;
const float jobRoom = 500.0f;
const float healthY = 590.0f;
const float healthText = 38.0f;
const float healthIconScale = 2.0f;
const float healthGap = 36.0f;
const Rectangle traitArea{1332.0f, 616.0f, 536.0f, 124.0f};
const float styleY = 648.0f;
const float styleText = 36.0f;
const float styleScale = 2.0f;
const float styleSpace = 32.0f;
const float typesY = 708.0f;
const float typeText = 34.0f;
const float typeGap = 18.0f;
const float typePitch = 42.0f;
const float typeSpace = 30.0f;
const Vector2 hintSize{1000.0f, 230.0f};
const float hintGap = 12.0f;
const float hintSide = 54.0f;
const float hintTop = 44.0f;
const float hintLine = 50.0f;
const int basicCount = 4;
const float skillsLeft = 1340.0f;
const float skillsTop = 748.0f;
const float skillPitch = 130.0f;
const float skillHeight = 196.0f;
const float skillPictureDown = 72.0f;
const float skillScale = 4.0f;
const float skillCountDown = 158.0f;
const float skillCountText = 40.0f;
const float guardScale = 2.0f;

static Rectangle GetSkillArea(int index)
{
    return {skillsLeft + index * skillPitch, skillsTop, skillPitch, skillHeight};
}

static std::vector<CardId> GetShownSkills(const CharacterDefinition &character)
{
    std::vector<CardId> skills = character.skills;
    skills.push_back(character.guard);
    return skills;
}

static float GetIconTextWidth(const Assets &assets, Texture2D icon, float scale, const char *text, float size)
{
    return icon.width * scale + styleGap + MeasureTextEx(assets.font, Tr(text), size, 0.0f).x;
}

static float DrawIconText(const Assets &assets, Texture2D icon, float scale, const char *text, float size, Vector2 leftCenter, Color color)
{
    float iconSize = icon.width * scale;
    float textLeft = leftCenter.x + iconSize + styleGap;
    DrawIcon(icon, {leftCenter.x + iconSize / 2.0f, leftCenter.y}, scale, WHITE);
    DrawTextLeft(assets.font, text, {textLeft, leftCenter.y - size / 2.0f}, size, color);
    return textLeft + MeasureTextEx(assets.font, Tr(text), size, 0.0f).x;
}

static void DrawHealthAndSpeed(const Assets &assets, const CharacterDefinition &character, int wins)
{
    std::string health = TextFormat("%d", character.maxHp);
    std::string speed = TextFormat("%d-%d", character.speedLow, character.speedHigh);
    std::string won = wins > 0 ? TextFormat(Tr("   Wins %d"), wins) : "";
    float width = GetIconTextWidth(assets, assets.heartIcon, healthIconScale, health.c_str(), healthText) + healthGap;
    width += GetIconTextWidth(assets, assets.speedHero, healthIconScale, speed.c_str(), healthText);
    width += MeasureTextEx(assets.font, won.c_str(), healthText, 0.0f).x;
    float x = panelMiddle - width / 2.0f;
    x = DrawIconText(assets, assets.heartIcon, healthIconScale, health.c_str(), healthText, {x, healthY}, textColor) + healthGap;
    x = DrawIconText(assets, assets.speedHero, healthIconScale, speed.c_str(), healthText, {x, healthY}, textColor);
    DrawTextLeft(assets.font, won.c_str(), {x, healthY - healthText / 2.0f}, healthText, peachColor);
}

static void DrawStyles(const Assets &assets, const CharacterDefinition &character)
{
    float width = -styleSpace;
    for (Keyword style : character.styles)
    {
        width += GetIconTextWidth(assets, GetKeywordIcon(assets, style), styleScale, GetKeywordName(style), styleText) + styleSpace;
    }
    float x = panelMiddle - width / 2.0f;
    for (Keyword style : character.styles)
    {
        x = DrawIconText(assets, GetKeywordIcon(assets, style), styleScale, GetKeywordName(style), styleText, {x, styleY}, textColor) + styleSpace;
    }
}

static float GetTypesWidth(const Assets &assets, const char *label)
{
    return MeasureTextEx(assets.font, Tr(label), typeText, 0.0f).x + typeGap + typeMarkSize + typePitch;
}

static float DrawTypes(const Assets &assets, const char *label, HitType hit, Heart heart, float x)
{
    DrawTextLeft(assets.font, label, {x, typesY - typeText / 2.0f}, typeText, peachColor);
    x += MeasureTextEx(assets.font, Tr(label), typeText, 0.0f).x + typeGap + typeMarkSize / 2.0f;
    DrawHitMark(hit, {x, typesY}, edgeColor, WHITE);
    DrawHeartMark(heart, {x + typePitch, typesY}, edgeColor, WHITE);
    return x + typePitch + typeMarkSize / 2.0f + typeSpace;
}

static void DrawWeakness(const Assets &assets, const CharacterDefinition &character)
{
    float width = GetTypesWidth(assets, "Weak to") + typeSpace + GetTypesWidth(assets, "Resists");
    float x = DrawTypes(assets, "Weak to", character.weakHit, GetFearedHeart(character.heart), panelMiddle - width / 2.0f);
    DrawTypes(assets, "Resists", character.resistHit, GetBeatenHeart(character.heart), x);
}

static void DrawBasicSkill(const Assets &assets, CardId skill, int index)
{
    Rectangle area = GetSkillArea(index);
    float middle = area.x + area.width / 2.0f;
    DrawSkillPicture(assets, {skill, false}, {middle, area.y + skillPictureDown}, skillScale, WHITE);
    if (index == basicCount - 1)
    {
        DrawIcon(GetKeywordIcon(assets, Keyword::Guard), {middle, area.y + skillCountDown}, guardScale, WHITE);
        return;
    }
    DrawTextCenter(assets.font, TextFormat("x%d", GetSkillCopies(index)), {middle, area.y + skillCountDown}, skillCountText, peachColor);
}

static void DrawSkillHint(const Assets &assets, CardId skill, int index)
{
    Rectangle area = GetSkillArea(index);
    std::string effects = DescribeEffects(GetCard({skill, false}));
    if (index < basicCount - 1)
    {
        effects += std::string(", ") + TextFormat(Tr("%d in the deck of %d"), GetSkillCopies(index), bagSize);
    }
    DrawCardTooltip(assets, {skill, false}, {area.x + area.width / 2.0f, area.y}, effects);
}

static void DrawTraitHint(const Assets &assets, const CharacterDefinition &character)
{
    const std::string lines[]{Tr(character.role.c_str()), std::string(Tr(character.passiveName.c_str())) + ": " + Tr(character.passiveText.c_str()), DescribeWeakness(character)};
    const Color colors[]{goldColor, tealColor, textColor};
    Rectangle box{panelRect.x - hintSize.x - hintGap, traitArea.y - hintSize.y / 2.0f, hintSize.x, hintSize.y};
    DrawTooltipPanel(assets, box);
    for (int i = 0; i < 3; i++)
    {
        DrawTextLeftFit(assets.font, lines[i].c_str(), {box.x + hintSide, box.y + hintTop + i * hintLine}, styleText, hintSize.x - hintSide * 2.0f, colors[i]);
    }
}

static void DrawHeroPicture(const Assets &assets, CharacterId id)
{
    Rectangle part{forestLeft, assets.forest.backdrop.height - forestUp, panelPicture.width / worldScale, panelPicture.height / worldScale};
    DrawPart(assets.forest.backdrop, part, panelPicture, WHITE);
    DrawPart(assets.forest.ground, part, panelPicture, WHITE);
    const SpriteSheet &idle = GetHeroSprites(assets, id).idle;
    DrawSprite(idle, GetLoopFrame(idle, static_cast<float>(GetTime())), {panelMiddle, heroFeetY}, false, WHITE);
}

void DrawHeroPanel(const Assets &assets, CharacterId id, int wins, bool picked)
{
    const CharacterDefinition &character = GetCharacter(id);
    std::vector<CardId> skills = GetShownSkills(character);
    DrawPanel(assets, panelRect);
    DrawHeroPicture(assets, id);
    DrawTextOutlined(assets.titleFont, character.name.c_str(), {panelMiddle, nameY}, nameText, picked ? goldColor : textColor);
    DrawTextFit(assets.font, character.job.c_str(), {panelMiddle, jobY}, jobText, jobRoom, peachColor);
    DrawHealthAndSpeed(assets, character, wins);
    DrawStyles(assets, character);
    DrawWeakness(assets, character);
    for (int i = 0; i < basicCount; i++)
    {
        DrawBasicSkill(assets, skills[i], i);
    }
}

void DrawHeroPanelHints(const Assets &assets, CharacterId id)
{
    const CharacterDefinition &character = GetCharacter(id);
    std::vector<CardId> skills = GetShownSkills(character);
    for (int i = 0; i < basicCount; i++)
    {
        if (IsHovered(GetSkillArea(i)))
        {
            DrawSkillHint(assets, skills[i], i);
        }
    }
    if (IsHovered(traitArea))
    {
        DrawTraitHint(assets, character);
    }
}
