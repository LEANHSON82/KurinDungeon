#pragma once

enum class Language
{
    Vietnamese,
    English,
    Count,
};

const int languageCount = static_cast<int>(Language::Count);

void SetLanguage(Language language);
const char *GetLanguageName(Language language);
const char *Tr(const char *english);
