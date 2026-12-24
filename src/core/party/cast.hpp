#pragma once

#include "core/party/progress.hpp"
#include "core/text/kv_file.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core
{

// One of Polina's characters (CEL-00109, SPEC «Мир и графика»): the hero of its own mini-game,
// a spectator or a thing on the stage in the others.
struct Character
{
    std::string id;
    // The folder of its pictures: assets/sprites/<pictures>/.
    std::string pictures;
    // The mini-game where it is the hero; empty - none yet.
    std::string home;
    // The picture (file name without .png) it sits in the hall with; empty - it does not.
    std::string seat;

    bool operator==(const Character&) const = default;
};

// Everybody of Elephantus, assets/cast.txt: one [character] per character. A new character =
// a new block there, no code.
struct Cast
{
    std::vector<Character> characters;

    // nullptr if there is nobody with this id.
    const Character* find(std::string_view id) const;
};

// Throws KvError: no id, the same id twice, no pictures.
Cast parse_cast(const KvDocument& document);
// No file - nobody.
Cast load_cast(const std::filesystem::path& path);

// Who sits now and then in the hall of the mini-game `here`: those with a seat picture, not
// at home here, whose own mini-game is already open (or who have none). In cast order.
std::vector<Character> hall_guests(const Cast& cast, std::string_view here,
                                   const Progress& progress);

} // namespace ce::core
