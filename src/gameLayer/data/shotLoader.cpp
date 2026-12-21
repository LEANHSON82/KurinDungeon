#include "shotLoader.h"
#include "enumNames.h"
#include "jsonReader.h"

const std::string shotPictureFolder = "images/effects/";
const std::set<std::string> shotFields{"id", "picture", "path", "hitFrame"};

static Shot ReadShot(const Json &data)
{
    CheckFields(data, shotFields);

    Shot shot;
    shot.id = ReadName(data, "id", shotIdNames);
    shot.name = data.at("id").get<std::string>();
    shot.picture = shotPictureFolder + data.at("picture").get<std::string>();
    shot.path = ReadName(data, "path", shotPathNames);
    shot.hitFrame = ReadPositiveNumber(data, "hitFrame");
    return shot;
}

std::vector<Shot> ReadShots(const std::string &path)
{
    return SortById(ReadTable(path, ReadShot), shotIdNames);
}
