#pragma once

#include "sound/cue.hpp"

#include <filesystem>
#include <memory>
#include <string>

namespace ce::sound
{

// Opens the audio device and makes the sounds in code, except the files of assets/sounds/:
// voice/ - the ringmaster and the clown (CEL-00128, CEL-00129, CEL-00131, CEL-00138), animals/ -
// the parrot and the snake (CEL-00154), music/ (CEL-00044). A missing file is silent. Without an
// audio device the game stays silent and plays on.
class Sounds
{
public:
    explicit Sounds(const std::filesystem::path& assets);
    Sounds(const Sounds&) = delete;
    Sounds& operator=(const Sounds&) = delete;
    ~Sounds();

    void play(Cue cue);
    // Every frame: keeps assets/sounds/music/<name>.ogg playing in a loop from its beginning;
    // the one before fades out first. No such file or an empty name - no music.
    void play_music(const std::string& name, double seconds);

private:
    struct Group;
    void play_one_of(Group& group);
    void hush_voice();
    void start_music(const std::string& name);

    struct Bank;
    std::unique_ptr<Bank> bank_;
};

} // namespace ce::sound
