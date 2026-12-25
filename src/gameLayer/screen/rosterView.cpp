#include "rosterView.h"
#include "characters/characterDatabase.h"
#include "emblemView.h"
#include "typeMark.h"
#include "ui/healthBar.h"
#include "ui/text.h"
#include "ui/widget.h"

const int rosterColumns = 5;
const float rosterLeft = 40.0f;
const float rosterTop = 176.0f;
const float cellPitchX = 284.0f;
const float cellPitchY = 330.0f;
const float cellWidth = 264.0f;
const float cellHeight = 306.0f;
const float faceWidth = 160.0f;
const float faceHeight = 160.0f;
const float nameDown = 186.0f;
const float nameText = 36.0f;
const float barDown = 228.0f;
const float barWidth = 210.0f;
const float barHeight = 42.0f;
const float noteDown = 276.0f;
const float noteText = 34.0f;
const float numberIn = 26.0f;
const float numberOut = 36.0f;
const Color fallenTint{78, 78, 80, 255};

static Rectangle GetRosterCell(CharacterId id)
{
    int index = static_cast<int>(id);
    return {rosterLeft + (index % rosterColumns) * cellPitchX, rosterTop + (index / rosterColumns) * cellPitchY, cellWidth, cellHeight};
}

bool GetClickedHero(CharacterId &id)
{
    for (int i = 0; i < characterCount; i++)
    {
        if (IsClicked(GetRosterCell(static_cast<CharacterId>(i))))
        {
            id = static_cast<CharacterId>(i);
            return true;
        }
    }
    return false;
}

void DrawRosterHero(const Assets &assets, const HeroState &hero, const RosterCell &cell)
{
    Rectangle area = GetRosterCell(hero.character);
    float middle = area.x + area.width / 2.0f;
    Rectangle face{middle - faceWidth / 2.0f, area.y, faceWidth, faceHeight};
    bool hovered = cell.open && IsHovered(area);
    Color tint = hero.hp <= 0 ? fallenTint : (cell.open || cell.number > 0 ? WHITE : unplayableTint);
    Color edge = cell.number > 0 ? goldColor : (hovered ? textColor : edgeColor);
    if (cell.number > 0 || hovered)
    {
        DrawSelection(assets, face);
    }
    DrawFramedEmblem(assets, hero.character, face, tint, edge);
    DrawHeartMark(GetCharacter(hero.character).heart, {face.x - numberOut, face.y + face.height - numberIn}, edgeColor, tint);
    if (cell.number > 0)
    {
        DrawTextOutlined(assets.font, TextFormat("%d", cell.number), {face.x - numberOut, face.y + numberIn}, bigText, goldColor);
    }
    DrawTextFit(assets.font, GetCharacter(hero.character).name.c_str(), {middle, area.y + nameDown}, nameText, area.width, cell.number > 0 ? goldColor : (hero.hp <= 0 ? unplayableTint : textColor));
    HealthBar bar;
    ResetHealthBar(bar, hero.hp);
    DrawHealthBar(assets, bar, {middle, area.y + barDown}, barWidth, barHeight, hero.maxHp);
    DrawTextFit(assets.font, cell.note.c_str(), {middle, area.y + noteDown}, noteText, area.width, cell.noteColor);
}
