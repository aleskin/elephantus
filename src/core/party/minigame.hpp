#pragma once

#include "core/input/input_frame.hpp"
#include "core/party/cast.hpp"
#include "core/text/kv_file.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ce::core
{

// Elephantus is a party game: a collection of mini-games for up to four players.
inline constexpr int max_players = 4;

// How a mini-game is played by several people (SPEC.md, "Рамка игры").
enum class PlayStyle
{
    Turns,    // one player per run; everybody has a go, then the points are compared
    Together, // two or more players at the same time
};

// Who takes part in one run of a mini-game.
struct MinigameSetup
{
    int players = 1;
    // The best points ever in this mini-game, from the records file; for the screen.
    int record = 0;
    // Who holds that record: the name from the records table; empty when there is none.
    std::string record_holder{};
    // The level to begin with, 0 is the first (--level, the dev build).
    int start_level = 0;
    // Heroes of the other mini-games who sit now and then among the spectators (CEL-00109).
    std::vector<Character> guests{};
    // For the chances of a mini-game: another number - another maze; the scripts keep this one.
    std::uint64_t seed = 1;
};

// How many play one run now. TODO(CEL-00046): players join with their own controllers.
int players_of(PlayStyle style);
// Turns: exactly one player. Together: from two to max_players.
bool fits(PlayStyle style, MinigameSetup setup);

enum class MinigameOutcome
{
    Playing,
    Won,
    Lost,
};

// What the menu and the game config know about a mini-game.
struct MinigameInfo
{
    // Folder name (src/core/minigames/<id>/, assets/minigames/<id>/) and the prefix of its
    // sections in the game config: [<id>.something]. The name in the menu is the text
    // "minigame.<id>" of the language files.
    std::string_view id;
    PlayStyle style = PlayStyle::Turns;
    // Reads this mini-game's sections of the game config and throws KvError when they are
    // wrong, so a typo is shown before anything changes.
    void (*check_config)(const KvDocument& config) = nullptr;
    // It gives points, so it has a page on the records screen.
    bool has_points = true;
};

// One run of a mini-game: the same steps for every mini-game, its own rules inside.
class Minigame
{
public:
    Minigame() = default;
    Minigame(const Minigame&) = delete;
    Minigame& operator=(const Minigame&) = delete;
    virtual ~Minigame() = default;

    virtual const MinigameInfo& info() const = 0;
    // One logic step. players[i] is the buttons of the i-th player of this run; there are
    // as many as MinigameSetup::players.
    virtual void step(std::span<const InputFrame> players, double dt) = 0;
    virtual MinigameOutcome outcome() const = 0;
    // Points of the i-th player of this run so far; a new record when above
    // MinigameSetup::record.
    virtual int points(int player) const = 0;
    // The game config was changed while the game runs; it has passed check_config.
    virtual void apply_config(const KvDocument& config) = 0;

    // Levels, for the dev build (level warp). A mini-game without levels has one.
    virtual int level_count() const;
    virtual int level() const;
    // Starts this level at once; the points stay. Throws std::out_of_range.
    virtual void go_to_level(int index);
};

} // namespace ce::core
