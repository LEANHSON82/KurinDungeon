#include "healthBar.h"
#include <algorithm>
#include <cmath>
#include "image.h"
#include "style.h"
#include "text.h"
#include "widget.h"

const float barBorder = uiScale;
const float whiteTime = 0.3f;
const float barSpeed = 5.0f;
const float slowestBar = 8.0f;
const float fighterBarHeight = 36.0f;
const float fighterBarText = 40.0f;

void ResetHealthBar(HealthBar &bar, int hp)
{
    bar.hp = hp;
    bar.shownHp = static_cast<float>(hp);
    bar.waitTime = 0.0f;
}

void UpdateHealthBar(HealthBar &bar, int hp, float deltaTime)
{
    if (bar.hp != hp)
    {
        bar.hp = hp;
        bar.waitTime = whiteTime;
    }
    if (bar.waitTime > 0.0f)
    {
        bar.waitTime -= deltaTime;
        return;
    }
    float distance = std::abs(bar.hp - bar.shownHp);
    bar.shownHp = MoveToward(bar.shownHp, static_cast<float>(bar.hp), (distance * barSpeed + slowestBar) * deltaTime);
}

static void DrawFill(const Assets &assets, const HealthBar &bar, Vector2 center, float width, float height, int maxHp)
{
    Rectangle frame{center.x - width / 2.0f, center.y - height / 2.0f, width, height};
    DrawBox(assets.healthFrame, frame, WHITE);

    Rectangle channel{frame.x + barBorder, frame.y + barBorder, frame.width - barBorder * 2, frame.height - barBorder * 2};
    float hpWidth = channel.width / std::max(1, maxHp);
    float redHp = std::min(bar.shownHp, static_cast<float>(bar.hp));
    float whiteHp = std::max(bar.shownHp, static_cast<float>(bar.hp));
    float red = std::clamp(redHp * hpWidth, 0.0f, channel.width);
    float white = std::clamp(whiteHp * hpWidth, 0.0f, channel.width);
    DrawBox(assets.healthChange, {channel.x + red, channel.y, white - red, channel.height}, WHITE);
    DrawBox(assets.healthFill, {channel.x, channel.y, red, channel.height}, WHITE);
}

void DrawHealthBar(const Assets &assets, const HealthBar &bar, Vector2 center, float width, float height, int maxHp)
{
    DrawFill(assets, bar, center, width, height, maxHp);
    DrawTextOutlined(assets.font, TextFormat("%d/%d", bar.hp, maxHp), center, smallText, textColor);
}

void DrawFighterBar(const Assets &assets, const HealthBar &bar, Vector2 center, float width, int maxHp)
{
    DrawFill(assets, bar, center, width, fighterBarHeight, maxHp);
    DrawTextOutlined(assets.font, TextFormat("%d", bar.hp), center, fighterBarText, textColor);
}
