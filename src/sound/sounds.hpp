#pragma once

#include "sound/cue.hpp"
#include "sound/tune.hpp"

#include <filesystem>
#include <memory>

namespace ce::sound
{

// Opens the audio device and makes the sounds in code; only the cries of the parrot and the
// snake (assets/sounds/animals/) and the ringmaster's and the clown's voices come from files in
// assets/sounds/voice/ (CEL-00128, CEL-00129, CEL-00131, CEL-00138). A missing voice file is
// silent. Without an audio device the game stays silent and plays on.
class Sounds
{
public:
    explicit Sounds(const std::filesystem::path& assets);
    Sounds(const Sounds&) = delete;
    Sounds& operator=(const Sounds&) = delete;
    ~Sounds();

    void play(Cue cue);
    // Every frame: keeps `tune` playing in a loop from its beginning; the one before fades out
    // first. No file in assets/sounds/music/ - no music.
    void play_music(Tune tune, double seconds);

private:
    struct Group;
    void play_one_of(Group& group);
    void hush_voice();
    void start_music(Tune tune);

    struct Bank;
    std::unique_ptr<Bank> bank_;
};

} // namespace ce::sound
