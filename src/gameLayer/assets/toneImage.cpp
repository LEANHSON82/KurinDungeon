#include "toneImage.h"
#include <algorithm>
#include <cmath>
#include <vector>

const int toneSteps = 6;
const int outlierPart = 50;
const float brighten = 0.72f;
const int brightStep = 4;
const Color frameBase{84, 76, 86, 255};
const float framePart = 0.42f;

const Color toneColors[skillToneCount][toneSteps] = {
    {{36, 21, 39, 255}, {65, 29, 49, 255}, {117, 36, 56, 255}, {165, 48, 48, 255}, {207, 87, 60, 255}, {231, 213, 179, 255}},
    {{52, 28, 39, 255}, {96, 44, 44, 255}, {136, 75, 43, 255}, {190, 119, 43, 255}, {232, 162, 60, 255}, {250, 226, 160, 255}},
    {{25, 51, 45, 255}, {37, 86, 46, 255}, {70, 130, 50, 255}, {96, 150, 56, 255}, {117, 167, 67, 255}, {208, 218, 145, 255}},
    {{30, 29, 57, 255}, {64, 39, 81, 255}, {90, 46, 104, 255}, {122, 54, 123, 255}, {198, 81, 151, 255}, {240, 180, 205, 255}},
    {{16, 20, 31, 255}, {23, 32, 56, 255}, {37, 58, 94, 255}, {60, 94, 139, 255}, {79, 143, 186, 255}, {164, 221, 219, 255}},
};

static float GetLight(Color color)
{
    return color.r * 0.3f + color.g * 0.59f + color.b * 0.11f;
}

static void PaintSteps(Image &image, const Color *steps)
{
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Color *pixels = static_cast<Color *>(image.data);
    int count = image.width * image.height;
    std::vector<float> lights;
    for (int i = 0; i < count; i++)
    {
        if (pixels[i].a > 0)
        {
            lights.push_back(GetLight(pixels[i]));
        }
    }
    if (lights.empty())
    {
        return;
    }
    std::sort(lights.begin(), lights.end());
    int last = static_cast<int>(lights.size()) - 1;
    int skipped = last / outlierPart;
    float darkest = lights[skipped];
    float room = std::max(1.0f, lights[last - skipped] - darkest);
    for (int i = 0; i < count; i++)
    {
        float part = std::clamp((GetLight(pixels[i]) - darkest) / room, 0.0f, 1.0f);
        part = std::pow(part, brighten);
        Color color = steps[static_cast<int>(part * (toneSteps - 1) + 0.5f)];
        color.a = pixels[i].a;
        pixels[i] = color;
    }
}

void PaintInTone(Image &image, SkillTone tone)
{
    PaintSteps(image, toneColors[static_cast<int>(tone)]);
}

Color GetToneColor(SkillTone tone)
{
    return toneColors[static_cast<int>(tone)][brightStep];
}

static unsigned char MixFrame(unsigned char base, unsigned char color)
{
    return static_cast<unsigned char>(base + (color - base) * framePart);
}

Color GetFrameColor(SkillTone tone)
{
    Color color = GetToneColor(tone);
    return {MixFrame(frameBase.r, color.r), MixFrame(frameBase.g, color.g), MixFrame(frameBase.b, color.b), 255};
}
