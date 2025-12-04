#pragma once
#include <unordered_map>
#include <string>

class LocalizationService
{
public:
    explicit LocalizationService(const char* languageCode);

    /// @brief Returns the localized string for the given key or fallback if missing.
    /// @param key The lookup key (e.g. "displaySettings.title").
    /// @param fallback The fallback string to return when the key is not present.
    /// @return Null-terminated UTF-8 string.
    const char* GetString(const char* key, const char* fallback) const;

private:
    void Load(const char* languageCode);
    bool TryLoadLanguageFile(const char* languageCode);

    std::unordered_map<std::string, std::string> _strings;
};
