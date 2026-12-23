#include <raylib.h>
#include "rewardScreen.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/energy.h"
#include "language/language.h"
#include "relics/relicDatabase.h"
#include "run/roster.h"
#include "run/runRules.h"
#include "screen/cardView.h"
#include "screen/hallView.h"
#include "screen/relicView.h"
#include "screen/ui/image.h"
#include "screen/ui/style.h"
#include "screen/ui/text.h"
#include "screen/ui/widget.h"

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
const Vector2 goldSpot{170.0f, 160.0f};
const Vector2 relicSpot{120.0f, 250.0f};
const float relicScale = 4.0f;
const float relicTextX = 180.0f;
const float relicTextRoom = 560.0f;
const float relicRow = 22.0f;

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
    if (run.rewardGold == 0)
    {
        return;
    }
    DrawGoldAmount(assets, TextFormat("+%d", run.rewardGold), goldSpot);
    if (!run.hasRewardRelic)
    {
        return;
    }
    const Relic &relic = GetRelic(run.rewardRelic);
    std::string title = GetRelicTitle(relic);
    std::string text = DescribeRelic(relic);
    float titleSize = FitSize(assets.font, title.c_str(), smallText, relicTextRoom);
    float textSize = FitSize(assets.font, text.c_str(), hallText, relicTextRoom);
    float titleWidth = MeasureTextEx(assets.font, title.c_str(), titleSize, 0.0f).x;
    float textWidth = MeasureTextEx(assets.font, text.c_str(), textSize, 0.0f).x;
    DrawIcon(assets.relicArt[static_cast<int>(relic.id)], relicSpot, relicScale, WHITE);
    DrawTextOutlined(assets.font, title.c_str(), {relicTextX + titleWidth / 2.0f, relicSpot.y - relicRow}, titleSize, goldColor);
    DrawTextOutlined(assets.font, text.c_str(), {relicTextX + textWidth / 2.0f, relicSpot.y + relicRow}, textSize, textColor);
}

static void DrawOffer(const RunState &run, int index, bool lit, const Assets &assets)
{
    const SkillOffer &offer = run.rewardChoices[index];
    DeckCard card{offer.card, offer.upgrade};
    Rectangle tile = GetOfferTile(index);
    float left = tile.x + offerTextX;
    float room = tile.width - offerTextX - offerSide;
    std::string owner = GetCharacter(GetRosterHero(run, offer.hero).character).name + ". " + (offer.upgrade ? Tr("Upgrade") : DescribeCost(GetCard(card)));
    UpdateHover(assets, tile);
    DrawHallTile(assets, tile, lit || IsHovered(tile), WHITE);
    DrawSkillPicture(assets, card, {tile.x + pictureSpot.x, tile.y + pictureSpot.y}, pictureScale, WHITE);
    DrawTextLeftFit(assets.font, GetCardName(GetCard(card)).c_str(), {left, tile.y + offerNameDown}, offerNameText, room, lit ? goldColor : textColor);
    DrawTextLeftFit(assets.font, owner.c_str(), {left, tile.y + offerOwnerDown}, offerOwnerText, room, peachColor);
    DrawDiceRow(assets, GetCardChips(GetCard(card)), {left + offerDiceX, tile.y + offerDiceDown}, WHITE);
}

void DrawRewardScreen(const RunState &run, int selected, const Scene &scene, const Assets &assets)
{
    int count = static_cast<int>(run.rewardChoices.size());
    int shown = selected;
    CharacterId speaker = GetSpeaker(run.player);
    DrawHall(assets, "Choose a skill");
    DrawHallScene(assets, scene, {}, assets.heroFaces[static_cast<int>(speaker)], Mood::Happy, "Reward");
    DrawLoot(run, assets);
    if (count == 0)
    {
        DrawTextLinesLeft(assets.font, "Your heroes have nothing left to learn", {hallTextLeft, hallTitleY}, hallText, hallTextWidth, hallLine, textColor);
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
