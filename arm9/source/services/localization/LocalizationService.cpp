#include "common.h"
#include "core/mini-printf.h"
#include <algorithm>
#include <memory>
#include "json/ArduinoJson.h"
#include "fat/File.h"
#include "LocalizationService.h"

#define LOCALIZATION_JSON_RESERVED_SIZE   2048

LocalizationService::LocalizationService(const char* languageCode)
{
    Load(languageCode);
}

const char* LocalizationService::GetString(const char* key, const char* fallback) const
{
    if (!key)
        return fallback;

    auto it = _strings.find(key);
    if (it != _strings.end())
        return it->second.c_str();

    return fallback;
}

void LocalizationService::Load(const char* languageCode)
{
    if (!TryLoadLanguageFile(languageCode))
    {
        // Fallback to english when the requested language file is missing or invalid.
        if (!TryLoadLanguageFile("english"))
        {
            LOG_ERROR("Failed to load localization files. Using built-in strings.\n");
        }
    }
}

bool LocalizationService::TryLoadLanguageFile(const char* languageCode)
{
    if (!languageCode || languageCode[0] == 0)
        return false;

    char path[64];
    mini_snprintf(path, sizeof(path), "/_pico/lang/%s.json", languageCode);

    const auto file = std::make_unique<File>();
    if (file->Open(path, FA_READ | FA_OPEN_EXISTING) != FR_OK)
    {
        LOG_DEBUG("Localization file '%s' not found.\n", path);
        return false;
    }

    u32 fileSize = file->GetSize();
    if (fileSize == 0)
        return false;

    std::unique_ptr<char[]> fileData(new(cache_align) char[fileSize + 1]);
    u32 bytesRead = 0;
    if (file->Read(fileData.get(), fileSize, bytesRead) != FR_OK || bytesRead != fileSize)
        return false;
    fileData[fileSize] = 0;

    DynamicJsonDocument json(std::max<u32>(LOCALIZATION_JSON_RESERVED_SIZE, fileSize * 2));
    if (deserializeJson(json, fileData.get(), fileSize) != DeserializationError::Ok)
        return false;

    auto jsonObject = json.as<JsonObjectConst>();
    if (jsonObject.isNull())
        return false;

    for (auto kv : jsonObject)
    {
        auto key = kv.key().c_str();
        auto value = kv.value().as<const char*>();
        if (key && value)
            _strings[key] = value;
    }

    LOG_DEBUG("Loaded localization file '%s'\n", path);
    return true;
}
