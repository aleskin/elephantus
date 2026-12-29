#include "core/game_info.hpp"
#include "core/minigames/chase/chase.hpp"
#include "core/minigames/circus/circus.hpp"
#include "core/minigames/snake/snake.hpp"
#include "core/minigames/street/street.hpp"
#include "core/text/kv_file.hpp"
#include "core/text/lang.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using ce::core::Language;
using ce::core::tr;

namespace
{

const fs::path lang_dir{CE_ASSETS_DIR "/lang"};

// The tests of the menus and notes read the Russian texts, as the game showed them before the
// language files; every test of the binary starts with Russian over English.
class RussianTexts : public ::testing::Environment
{
public:
    void SetUp() override
    {
        ce::core::use_language(ce::core::load_language(lang_dir, "ru"),
                               ce::core::load_language(lang_dir, "en"));
    }
};

const auto* const russian_texts = ::testing::AddGlobalTestEnvironment(new RussianTexts);

class LanguageInUse : public ::testing::Test
{
protected:
    void TearDown() override
    {
        RussianTexts{}.SetUp();
    }
};

} // namespace

TEST(Language, KeysAreSectionDotKey)
{
    const Language language{"xx", "[language]\nname = Test\n\n[menu]\nquit = Bye\n"};
    EXPECT_EQ(language.code(), "xx");
    EXPECT_EQ(language.name(), "Test");
    ASSERT_NE(language.find("menu.quit"), nullptr);
    EXPECT_EQ(*language.find("menu.quit"), "Bye");
    EXPECT_EQ(language.find("menu.play"), nullptr);
    EXPECT_EQ(language.keys(), (std::vector<std::string>{"language.name", "menu.quit"}));
}

TEST(Language, NeedsItsName)
{
    EXPECT_THROW(Language("xx", "[menu]\nquit = Bye\n"), ce::core::KvError);
    EXPECT_THROW(Language("xx", "quit = Bye\n[language]\nname = Test\n"), ce::core::KvError);
}

TEST(Language, FillPlaces)
{
    EXPECT_EQ(ce::core::fill_places("Try {n} / {count}", {{"n", "2"}, {"count", "3"}}),
              "Try 2 / 3");
    EXPECT_EQ(ce::core::fill_places("{who} wins", {{"n", "2"}}), "{who} wins");
    EXPECT_EQ(ce::core::fill_places("open {brace", {}), "open {brace");
}

TEST_F(LanguageInUse, ChosenThenFallbackThenKey)
{
    ce::core::use_language(Language{"xx", "[language]\nname = X\n[menu]\nquit = Bye\n"},
                           Language{"en", "[language]\nname = E\n[menu]\nquit = Quit\n"
                                          "records = Records\n"});
    EXPECT_EQ(ce::core::language_code(), "xx");
    EXPECT_EQ(tr("menu.quit"), "Bye");
    EXPECT_EQ(tr("menu.records"), "Records");
    EXPECT_EQ(tr("menu.nothing"), "menu.nothing");
}

TEST(Language, ListFindsEnglishFirst)
{
    const auto languages = ce::core::list_languages(lang_dir);
    ASSERT_GE(languages.size(), 2U);
    EXPECT_EQ(languages[0].code, "en");
    EXPECT_EQ(languages[0].name, "English");
    bool russian = false;
    for (const auto& language : languages)
    {
        russian = russian || (language.code == "ru" && language.name == "Русский");
    }
    EXPECT_TRUE(russian);
}

TEST(Language, ListSkipsBrokenFiles)
{
    const fs::path dir = fs::temp_directory_path() / "elephantus_lang_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream{dir / "en.txt"} << "[language]\nname = English\n";
    std::ofstream{dir / "de.txt"} << "[menu]\nquit = Ende\n";
    std::ofstream{dir / "notes.md"} << "not a language\n";
    const auto languages = ce::core::list_languages(dir);
    fs::remove_all(dir);
    ASSERT_EQ(languages.size(), 1U);
    EXPECT_EQ(languages[0].code, "en");
}

TEST(Language, EveryFileHasTheKeysOfEnglish)
{
    const Language english = ce::core::load_language(lang_dir, "en");
    for (const auto& info : ce::core::list_languages(lang_dir))
    {
        const Language language = ce::core::load_language(lang_dir, info.code);
        EXPECT_EQ(language.keys(), english.keys()) << info.code;
    }
}

TEST(Language, GameNamesHaveTexts)
{
    const Language english = ce::core::load_language(lang_dir, "en");
    for (const std::string_view id : {ce::core::circus::info.id, ce::core::street::info.id,
                                      ce::core::snake::info.id, ce::core::chase::info.id})
    {
        EXPECT_NE(english.find("minigame." + std::string{id}), nullptr) << id;
    }
    for (const auto& line : ce::core::game_credits())
    {
        EXPECT_NE(english.find(line.text), nullptr) << line.text;
    }
}

TEST(Language, RussianIsInUseInTests)
{
    EXPECT_EQ(ce::core::language_code(), "ru");
    EXPECT_EQ(tr("menu.quit"), "Выход");
    EXPECT_EQ(tr("hud.level", {{"n", "1"}, {"count", "3"}}), "Уровень 1 / 3");
}
