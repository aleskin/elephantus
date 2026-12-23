#pragma once

#include "core/text/kv_file.hpp"

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core
{

// The language every game text comes from (SPEC.md, "Языки"). English is the language of the
// code; Russian and others are translations.
inline constexpr std::string_view base_language = "en";

// One language file, assets/lang/<code>.txt, in the kv format:
//
//   [language]
//   name = Русский
//
//   [menu]
//   minigames = Мини-игры
//
// The text "menu.minigames" is the key "minigames" of the section [menu]. A text may carry
// places for values: "Попытка {n} / {count}".
class Language
{
public:
    Language() = default;
    // Throws KvError when the text is not a kv file or has no [language] name.
    Language(std::string code, std::string_view text);
    Language(std::string code, const KvDocument& document);

    const std::string& code() const;
    // How the language calls itself, for the settings: "Русский", "English".
    const std::string& name() const;
    // nullptr when the language has no such text.
    const std::string* find(std::string_view key) const;
    // All the keys, sorted.
    std::vector<std::string> keys() const;

private:
    std::string code_;
    std::string name_;
    std::map<std::string, std::string, std::less<>> texts_;
};

// Throws KvError (with the file name) when the file is broken or missing.
Language load_language(const std::filesystem::path& dir, std::string_view code);

struct LanguageInfo
{
    std::string code;
    std::string name;
};

// The languages in `dir` (every <code>.txt that loads), English first, then by code.
std::vector<LanguageInfo> list_languages(const std::filesystem::path& dir);

// The language of the computer: "ru" for a Russian system, otherwise "en". Linux and macOS: the
// LC_ALL, LC_MESSAGES and LANG variables; Windows: the language of its menus.
std::string system_language();

// The game texts: `chosen` first, `fallback` (English) for the texts it lacks. Before the first
// call every text is its own key.
void use_language(Language chosen, Language fallback);
// The code of the language in use; empty before use_language.
const std::string& language_code();

struct TextArg
{
    std::string_view name;
    std::string value;
};

// The text of `key` in the language in use; the key itself when no language has it, so a
// missing text is seen on the screen and not hidden.
std::string tr(std::string_view key);
// The same with the places filled: tr("hud.attempt", {{"n", "2"}, {"count", "3"}}).
std::string tr(std::string_view key, std::initializer_list<TextArg> args);
// Fills "{name}" places of `text`; an unknown place stays as it is.
std::string fill_places(std::string_view text, std::initializer_list<TextArg> args);

} // namespace ce::core
