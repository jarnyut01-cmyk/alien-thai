#include "LocalizationService.h"

#include <filesystem>
#include <fstream>
#include <string>

#include <Base/Resources.h>

namespace
{
    std::string unescape(std::string const& input)
    {
        std::string result;
        result.reserve(input.size());
        for (size_t i = 0; i < input.size(); ++i) {
            if (input[i] == '\\' && i + 1 < input.size()) {
                char next = input[i + 1];
                if (next == 'n') {
                    result.push_back('\n');
                    ++i;
                    continue;
                }
                if (next == 't') {
                    result.push_back('\t');
                    ++i;
                    continue;
                }
                if (next == '\\') {
                    result.push_back('\\');
                    ++i;
                    continue;
                }
            }
            result.push_back(input[i]);
        }
        return result;
    }

    // Detects leading FontAwesome / Private Use Area UTF-8 icon (U+E000..U+F8FF: 0xEE..0xEF 3-byte sequences)
    // followed by spaces, so icon prefixes stay intact when translating labels like ICON_FA_PLAY " Run".
    size_t findIconPrefixEnd(std::string const& text)
    {
        size_t pos = 0;
        while (pos + 2 < text.size()) {
            auto b0 = static_cast<unsigned char>(text[pos]);
            if (b0 == 0xEE || b0 == 0xEF) {
                pos += 3;
                while (pos < text.size() && text[pos] == ' ') {
                    ++pos;
                }
            } else {
                break;
            }
        }
        return pos;
    }
}

void LocalizationService::setup()
{
    _translations.clear();
    _cache.clear();
    _idCache.clear();

    auto const langFile = Const::ProgramPath / Const::ResourcePath / "lang" / "th.tsv";
    if (!std::filesystem::exists(langFile)) {
        return;
    }

    std::ifstream file(langFile, std::ios::binary);
    if (!file.is_open()) {
        return;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // Strip UTF-8 BOM if present on the first line
        if (firstLine && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF && static_cast<unsigned char>(line[1]) == 0xBB
            && static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        firstLine = false;

        if (line.empty() || line[0] == '#') {
            continue;
        }
        auto const tabPos = line.find('\t');
        if (tabPos == std::string::npos || tabPos == 0) {
            continue;
        }
        auto key = unescape(line.substr(0, tabPos));
        auto value = unescape(line.substr(tabPos + 1));
        if (!key.empty() && !value.empty()) {
            _translations[std::move(key)] = std::move(value);
        }
    }
}

std::string LocalizationService::lookupText(std::string const& text) const
{
    if (text.empty()) {
        return text;
    }
    auto it = _translations.find(text);
    if (it != _translations.end()) {
        return it->second;
    }

    // Try stripping leading icon prefix (e.g. ICON_FA_PLAY " Run")
    auto const prefixEnd = findIconPrefixEnd(text);
    if (prefixEnd > 0 && prefixEnd < text.size()) {
        auto rest = text.substr(prefixEnd);
        auto itRest = _translations.find(rest);
        if (itRest != _translations.end()) {
            return text.substr(0, prefixEnd) + itRest->second;
        }
    }

    // Try stripping trailing colon (e.g. "Energy:" -> "พลังงาน:")
    if (text.size() > 1 && text.back() == ':') {
        auto withoutColon = text.substr(0, text.size() - 1);
        auto itNoColon = _translations.find(withoutColon);
        if (itNoColon != _translations.end()) {
            return itNoColon->second + ":";
        }
    }

    return text;
}

std::string LocalizationService::translate(std::string const& text) const
{
    if (_translations.empty() || text.empty()) {
        return text;
    }
    auto const hashPos = text.find("##");
    if (hashPos == 0) {
        return text;
    }
    if (hashPos != std::string::npos) {
        auto visible = text.substr(0, hashPos);
        auto suffix = text.substr(hashPos);
        return lookupText(visible) + suffix;
    }
    return lookupText(text);
}

std::string LocalizationService::translateWithId(std::string const& text) const
{
    if (_translations.empty() || text.empty()) {
        return text;
    }
    if (text.find("##") != std::string::npos) {
        return translate(text);
    }
    auto translated = lookupText(text);
    if (translated == text) {
        return text;
    }
    return translated + "###" + text;
}

std::vector<std::string> LocalizationService::translateVector(std::vector<std::string> const& items) const
{
    if (_translations.empty()) {
        return items;
    }
    std::vector<std::string> result;
    result.reserve(items.size());
    for (auto const& item : items) {
        result.emplace_back(translate(item));
    }
    return result;
}

char const* LocalizationService::trC(char const* text) const
{
    if (text == nullptr || text[0] == '\0' || _translations.empty()) {
        return text;
    }
    std::string key(text);
    auto it = _cache.find(key);
    if (it != _cache.end()) {
        return it->second.c_str();
    }
    auto inserted = _cache.emplace(std::move(key), translate(text)).first;
    return inserted->second.c_str();
}

char const* LocalizationService::trIdC(char const* text) const
{
    if (text == nullptr || text[0] == '\0' || _translations.empty()) {
        return text;
    }
    std::string key(text);
    auto it = _idCache.find(key);
    if (it != _idCache.end()) {
        return it->second.c_str();
    }
    auto inserted = _idCache.emplace(std::move(key), translateWithId(text)).first;
    return inserted->second.c_str();
}
