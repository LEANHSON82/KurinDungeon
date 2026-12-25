#include <algorithm>
#include <vector>
#include <raylib.h>
#include "rewardScreen.h"
#include "cards/cardDatabase.h"
#include "cards/technique.h"
#include "characters/characterDatabase.h"
#include "combat/energy.h"
#include "language/language.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/hallView.h"
#include "screen/teamView.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

const float teamGap = 180.0f;
const float offerHeight = 180.0f;
const float offerPitch = 192.0f;
const Rectangle skipTile{1170.0f, 699.0f, 714.0f, 78.0f};
const Vector2 pictureSpot{84.0f, 90.0f};
const float pictureScale = 4.0f;
const float offerTextX = 162.0f;
const float offerSide = 36.0f;
const float offerNameDown = 26.0f;
const float offerNameText = 42.0f;
const float offerOwnerDown = 74.0f;
const float offerOwnerText = 32.0f;
const float offerDiceX = 60.0f;
const float offerDiceDown = 132.0f;
const Rectangle goldPanel{1170.0f, 123.0f, 714.0f, 315.0f};
const Rectangle relicPanel{1170.0f, 462.0f, 714.0f, 315.0f};

static Rectangle GetOfferTile(int index)
{
    return {hallSide.x, hallSide.y + index * offerPitch, hallSide.width, offerHeight};
}

ScreenAction UpdateRewardScreen(const RunState &run, int &selected)
{
    int count = static_cast<int>(run.rewardChoices.size());
    for (int i = 0; i < count; i++)
    {
        if (IsKeyPressed(KEY_ONE + i) || IsClicked(GetOfferTile(i)))
        {
            selected = i;
        }
    }
    bool confirmed = IsKeyPressed(KEY_ENTER) || IsClicked(hallButton);
    if ((count == 0 && confirmed) || (count > 0 && IsClicked(skipTile)))
    {
        return ScreenAction::RewardSkipped;
    }
    return confirmed && selected < count ? ScreenAction::OfferChosen : ScreenAction::None;
}

static void DrawLoot(const RunState &run, const Assets &assets)
{
    if (!run.hasRewardRelic)
    {
        DrawHallGift(assets, run, false, run.rewardRelic, run.rewardGold, hallSide);
        return;
    }
    DrawHallGift(assets, run, false, run.rewardRelic, run.rewardGold, goldPanel);
    DrawHallGift(assets, run, true, run.rewardRelic, 0, relicPanel);
}

static std::string DescribeOffer(const RunState &run, const SkillOffer &offer)
{
    std::string start = GetCharacter(GetRosterHero(run, offer.hero).character).name + ". ";
    if (offer.technique != TechniqueId::None)
    {
        return start + Tr(GetTechnique(offer.technique).text.c_str());
    }
    return start + (offer.upgrade ? Tr("Upgrade") : DescribeCost(GetCard(offer.card)));
}

static void DrawOffer(const RunState &run, int index, bool lit, const Assets &assets)
{
    const SkillOffer &offer = run.rewardChoices[index];
    DeckCard card = GetOfferCard(run, offer);
    Rectangle tile = GetOfferTile(index);
    float left = tile.x + offerTextX;
    float room = tile.width - offerTextX - offerSide;
    std::string owner = DescribeOffer(run, offer);
    UpdateHover(assets, tile);
    DrawHallTile(assets, tile, lit || IsHovered(tile), WHITE);
    DrawSkillPicture(assets, card, {tile.x + pictureSpot.x, tile.y + pictureSpot.y}, pictureScale, WHITE);
    DrawTextLeftFit(assets.font, GetCardTitle(GetCard(card)).c_str(), {left, tile.y + offerNameDown}, offerNameText, room, lit ? goldColor : textColor);
    DrawTextLeftFit(assets.font, owner.c_str(), {left, tile.y + offerOwnerDown}, offerOwnerText, room, peachColor);
    DrawDiceRow(assets, GetCardChips(GetCard(card)), {left + offerDiceX, tile.y + offerDiceDown}, WHITE);
}

static std::vector<HeroState> GetOfferHeroes(const RunState &run)
{
    std::vector<int> places;
    std::vector<HeroState> heroes;
    for (const SkillOffer &offer : run.rewardChoices)
    {
        if (std::find(places.begin(), places.end(), offer.hero) == places.end())
        {
            places.push_back(offer.hero);
            heroes.push_back(GetRosterHero(run, offer.hero));
        }
    }
    return heroes;
}

void DrawRewardScreen(const RunState &run, int selected, const Scene &scene, const Assets &assets)
{
    int count = static_cast<int>(run.rewardChoices.size());
    int shown = selected;
    bool taught = count > 0 && run.rewardChoices[0].technique != TechniqueId::None;
    DrawHall(assets, taught ? "Technique" : (count > 0 ? "Special" : "You won"));
    std::string gold = std::string(Tr("Reward")) + ": " + TextFormat(Tr("+%d gold"), run.rewardGold);
    DrawHallScene(assets, scene, {}, taught ? gold.c_str() : "Reward");
    DrawTeamLine(assets, count > 0 ? GetOfferHeroes(run) : run.player.heroes, hallTeamFeet, teamGap);
    if (count == 0)
    {
        DrawLoot(run, assets);
        DrawTextLinesLeft(assets.font, "Win normal battles to change your basic skills", {hallTextLeft, hallTitleY}, hallText, hallTextWidth, hallLine, textColor);
        DrawHallHeroes(assets, run, {}, -1);
        DrawHallButton(assets, "Continue", true);
        return;
    }
    for (int i = 0; i < count; i++)
    {
        DrawOffer(run, i, i == selected, assets);
        shown = IsHovered(GetOfferTile(i)) ? i : shown;
    }
    DrawHallSkill(assets, run, run.rewardChoices[shown]);
    bool hovered = IsHovered(skipTile);
    UpdateHover(assets, skipTile);
    DrawHallTile(assets, skipTile, hovered, WHITE);
    DrawTextCenter(assets.font, "Skip", {skipTile.x + skipTile.width / 2.0f, skipTile.y + skipTile.height / 2.0f}, smallText, hovered ? goldColor : textColor);
    DrawHallHeroes(assets, run, {}, run.rewardChoices[shown].hero);
    DrawHallButton(assets, "Choose", true);
}
