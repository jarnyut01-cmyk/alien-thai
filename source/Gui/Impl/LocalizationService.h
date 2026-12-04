#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <Base/Singleton.h>

class LocalizationService
{
    MAKE_SINGLETON(LocalizationService);

public:
    void setup();

    std::string translate(std::string const& text) const;
    std::string translateWithId(std::string const& text) const;
    std::vector<std::string> translateVector(std::vector<std::string> const& items) const;

    char const* trC(char const* text) const;
    char const* trIdC(char const* text) const;

private:
    std::string lookupText(std::string const& text) const;

    std::unordered_map<std::string, std::string> _translations;
    mutable std::unordered_map<std::string, std::string> _cache;
    mutable std::unordered_map<std::string, std::string> _idCache;
};

inline std::string tr(std::string const& text)
{
    return LocalizationService::get().translate(text);
}

inline std::string trWithId(std::string const& text)
{
    return LocalizationService::get().translateWithId(text);
}

inline char const* trC(char const* text)
{
    return LocalizationService::get().trC(text);
}

inline char const* trIdC(char const* text)
{
    return LocalizationService::get().trIdC(text);
}
