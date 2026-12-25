#include "specialView.h"
#include <vector>
#include "dashboardView.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "gameConfig.h"
#include "language/language.h"
#include "screen/cardView.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float specialPitch = 440.0f;
const float specialTop = 230.0f;
const float specialTile = 280.0f;
const float specialNameY = 554.0f;
const float specialNameText = 44.0f;
const float specialTitleY = 150.0f;
const float specialCostY = 604.0f;
const float specialStateY = 650.0f;
const float specialTextY = 704.0f;
const float specialTextRoom = 420.0f;
const float specialTextLine = 34.0f;
const float specialHintY = 1026.0f;
const float specialLift = 18.0f;
const float cardsFrom = 0.5f;
const float specialShade = 238.0f;

static Rectangle GetSpecialCard(int index)
{
    float left = (screenWidth - (highestTier - 1) * specialPitch - specialTile) / 2.0f;
    return {left + index * specialPitch, specialTop, specialTile, specialTile};
}

bool IsChoosingSpecial(const BattleScreenState &state)
{
    return state.specialHero != -1;
}

int GetSpecialUnderMouse()
{
    for (int i = 0; i < highestTier; i++)
    {
        if (IsHovered(GetSpecialCard(i)))
        {
            return i;
        }
    }
    return -1;
}

static void DrawSpecial(const BattleScreenState &state, const Battle &battle, const Assets &assets, int index, CardId id)
{
    int hero = state.specialHero;
    int choice = firstSpecial + index;
    const HeroPanel &panel = state.panels[hero];
    const Card &card = GetCard(id);
    bool known = panel.known[choice];
    bool usable = known && panel.usable[choice];
    Rectangle rect = GetSpecialCard(index);
    float middle = rect.x + rect.width / 2.0f;
    float lift = UpdateHover(assets, rect) * specialLift;
    rect.y -= usable ? lift : 0.0f;
    if (usable && (panel.plan.choice == choice || IsHovered(rect)))
    {
        DrawSelection(assets, rect);
    }
    Color tint = usable ? WHITE : unplayableTint;
    DrawSquareSkill(assets, {id}, rect, tint);
    DrawTextFit(assets.font, GetCardName(card).c_str(), {middle, specialNameY}, specialNameText, specialTextRoom, usable ? textColor : unplayableTint);
    DrawTextFit(assets.font, DescribeCost(card).c_str(), {middle, specialCostY}, smallText, specialTextRoom, usable ? goldColor : peachColor);
    const char *text = panel.plan.choice == choice ? "Chosen" : "Ready";
    if (known && battle.IsLocked(hero))
    {
        text = "Locked this turn";
    }
    else if (!usable)
    {
        text = known ? "Not enough energy yet" : "Find it in shops and events";
    }
    DrawTextFit(assets.font, text, {middle, specialStateY}, smallText, specialTextRoom, usable ? tealColor : (known ? warnColor : unplayableTint));
    DrawEffectLines(assets.font, DescribeChoice(battle, hero, {id}, -1), {middle, specialTextY}, smallText, specialTextRoom, specialTextLine, known ? textColor : unplayableTint);
}

void DrawSpecials(const BattleScreenState &state, const Battle &battle, const Assets &assets)
{
    if (state.specialShow <= 0.0f)
    {
        return;
    }
    DrawScreenShade(static_cast<unsigned char>(specialShade * state.specialShow));
    if (!IsChoosingSpecial(state) || state.specialShow < cardsFrom)
    {
        return;
    }
    const CharacterDefinition &character = GetCharacter(battle.GetPlayer().heroes[state.specialHero].character);
    std::string title = std::string(Tr("Special skills")) + " - " + Tr(character.name.c_str());
    DrawHeading(assets.titleFont, title.c_str(), {screenWidth / 2.0f, specialTitleY}, titleText, goldColor);
    std::vector<CardId> cards = GetSpecialSkills(character.cardOwner);
    for (int i = 0; i < static_cast<int>(cards.size()) && i < highestTier; i++)
    {
        DrawSpecial(state, battle, assets, i, cards[i]);
    }
    DrawTextOutlined(assets.font, "Each card works once, then it is gone. Click outside to go back", {screenWidth / 2.0f, specialHintY}, smallText, peachColor);
    DrawEnergy(state, assets);
}
