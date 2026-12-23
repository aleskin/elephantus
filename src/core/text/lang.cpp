#include "core/text/lang.hpp"

#include "core/text/kv_file.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

#ifdef _WIN32
extern "C" __declspec(dllimport) unsigned short __stdcall GetUserDefaultUILanguage(void);
#endif

namespace ce::core
{

namespace
{

struct Texts
{
    Language chosen;
    Language fallback;
    bool ready = false;
};

Texts& texts()
{
    static Texts instance;
    return instance;
}

std::string from_locale(std::string_view locale)
{
    if (locale.size() >= 2 && locale.substr(0, 2) == "ru")
    {
        return "ru";
    }
    return std::string{base_language};
}

} // namespace

Language::Language(std::string code, std::string_view text)
    : Language(std::move(code), parse_kv(text))
{
}

Language::Language(std::string code, const KvDocument& document)
    : code_(std::move(code))
{
    for (const KvSection& section : document.sections)
    {
        for (const KvEntry& entry : section.entries())
        {
            if (section.name().empty())
            {
                throw KvError(entry.line, "text '" + entry.key + "' is outside a [section]");
            }
            texts_[section.name() + "." + entry.key] = entry.value;
        }
    }
    const std::string* name = find("language.name");
    if (name == nullptr || name->empty())
    {
        throw KvError(0, "no [language] name");
    }
    name_ = *name;
}

const std::string& Language::code() const
{
    return code_;
}

const std::string& Language::name() const
{
    return name_;
}

const std::string* Language::find(std::string_view key) const
{
    const auto found = texts_.find(key);
    return found == texts_.end() ? nullptr : &found->second;
}

std::vector<std::string> Language::keys() const
{
    std::vector<std::string> result;
    result.reserve(texts_.size());
    for (const auto& [key, text] : texts_)
    {
        result.push_back(key);
    }
    return result;
}

Language load_language(const std::filesystem::path& dir, std::string_view code)
{
    const std::filesystem::path path = dir / (std::string{code} + ".txt");
    const KvDocument document = load_kv_file(path);
    try
    {
        return Language{std::string{code}, document};
    }
    catch (const KvError& error)
    {
        throw KvError(error.line(), error.detail(), path.filename().string());
    }
}

std::vector<LanguageInfo> list_languages(const std::filesystem::path& dir)
{
    std::vector<LanguageInfo> result;
    std::error_code error;
    for (const auto& file : std::filesystem::directory_iterator(dir, error))
    {
        if (file.path().extension() != ".txt")
        {
            continue;
        }
        const std::string code = file.path().stem().string();
        try
        {
            result.push_back(LanguageInfo{code, load_language(dir, code).name()});
        }
        catch (const std::exception&)
        {
            continue;
        }
    }
    std::ranges::sort(result,
                      [](const LanguageInfo& a, const LanguageInfo& b)
                      {
                          const bool a_base = a.code == base_language;
                          const bool b_base = b.code == base_language;
                          if (a_base != b_base)
                          {
                              return a_base;
                          }
                          return a.code < b.code;
                      });
    return result;
}

std::string system_language()
{
    for (const char* name : {"LC_ALL", "LC_MESSAGES", "LANG"})
    {
        const char* value = std::getenv(name);
        if (value != nullptr && *value != '\0')
        {
            return from_locale(value);
        }
    }
#ifdef _WIN32
    constexpr unsigned short russian = 0x19;
    if ((GetUserDefaultUILanguage() & 0x3ff) == russian)
    {
        return "ru";
    }
#endif
    return std::string{base_language};
}

void use_language(Language chosen, Language fallback)
{
    Texts& all = texts();
    all.chosen = std::move(chosen);
    all.fallback = std::move(fallback);
    all.ready = true;
}

const std::string& language_code()
{
    return texts().chosen.code();
}

std::string tr(std::string_view key)
{
    const Texts& all = texts();
    if (all.ready)
    {
        if (const std::string* text = all.chosen.find(key))
        {
            return *text;
        }
        if (const std::string* text = all.fallback.find(key))
        {
            return *text;
        }
    }
    return std::string{key};
}

std::string tr(std::string_view key, std::initializer_list<TextArg> args)
{
    return fill_places(tr(key), args);
}

std::string fill_places(std::string_view text, std::initializer_list<TextArg> args)
{
    std::string result;
    result.reserve(text.size());
    while (!text.empty())
    {
        const std::size_t open = text.find('{');
        if (open == std::string_view::npos)
        {
            result += text;
            break;
        }
        result += text.substr(0, open);
        text.remove_prefix(open);
        const std::size_t close = text.find('}');
        if (close == std::string_view::npos)
        {
            result += text;
            break;
        }
        const std::string_view name = text.substr(1, close - 1);
        const auto arg = std::ranges::find(args, name, &TextArg::name);
        if (arg != args.end())
        {
            result += arg->value;
        }
        else
        {
            result += text.substr(0, close + 1);
        }
        text.remove_prefix(close + 1);
    }
    return result;
}

} // namespace ce::core
