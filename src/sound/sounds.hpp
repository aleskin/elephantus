#pragma once

#include "sound/cue.hpp"

#include <filesystem>
#include <memory>

namespace ce::sound
{

// Opens the audio device and makes the sounds in code; only the ringmaster's voice comes from
// files in assets/sounds/voice/ (CEL-00128, CEL-00129, CEL-00131). A missing voice file is
// silent. Without an audio device the game stays silent and plays on.
class Sounds
{
public:
    explicit Sounds(const std::filesystem::path& assets);
    Sounds(const Sounds&) = delete;
    Sounds& operator=(const Sounds&) = delete;
    ~Sounds();

    void play(Cue cue);

private:
    struct Group;
    void play_one_of(Group& group);
    void hush_voice();

    struct Bank;
    std::unique_ptr<Bank> bank_;
};

} // namespace ce::sound
