#include "core/party/cast.hpp"

#include <algorithm>
#include <utility>

namespace ce::core
{

namespace
{

constexpr std::string_view section_name = "character";

} // namespace

const Character* Cast::find(std::string_view id) const
{
    const auto found = std::find_if(characters.begin(), characters.end(),
                                    [id](const Character& one) { return one.id == id; });
    return found == characters.end() ? nullptr : &*found;
}

Cast parse_cast(const KvDocument& document)
{
    Cast cast;
    for (const KvSection& section : document.sections)
    {
        if (section.name() != section_name)
        {
            if (section.entries().empty())
            {
                continue;
            }
            const int line = section.name().empty() ? section.entries().front().line
                                                    : section.line();
            throw KvError(line, "put keys under [character]");
        }
        Character character;
        character.id = section.require_text("id");
        if (cast.find(character.id) != nullptr)
        {
            throw KvError(section.find("id")->line, "the id " + character.id + " is taken");
        }
        character.pictures = section.require_text("pictures");
        character.home = section.text("home", "");
        character.seat = section.text("seat", "");
        cast.characters.push_back(std::move(character));
    }
    return cast;
}

Cast load_cast(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
    {
        return {};
    }
    return parse_cast(load_kv_file(path));
}

std::vector<Character> hall_guests(const Cast& cast, std::string_view here,
                                   const Progress& progress)
{
    std::vector<Character> guests;
    for (const Character& character : cast.characters)
    {
        const bool open = character.home.empty() || progress.is_unlocked(character.home);
        if (!character.seat.empty() && character.home != here && open)
        {
            guests.push_back(character);
        }
    }
    return guests;
}

} // namespace ce::core
