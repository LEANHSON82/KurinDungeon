#include "saveFolder.h"
#include <raylib.h>

std::string GetSaveFolder()
{
    return std::string(GetApplicationDirectory()) + "saves/";
}
