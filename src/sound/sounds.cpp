#include "sound/sounds.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace ce::sound
{

namespace
{

constexpr int sample_rate = 44100;
// Quieter than the voices and the signals: "Alle-op!" must be heard over it.
constexpr float music_volume = 0.4f;
constexpr double music_fade = 0.5; // seconds
constexpr std::size_t cue_count = 18;
static_assert(static_cast<std::size_t>(Cue::ClownHurt) + 1 == cue_count);

enum class Shape
{
    Sine,
    Square,
    Triangle,
    Noise,
};

// One piece of a sound: a tone gliding from one pitch to another.
struct Note
{
    double from_hz;
    double to_hz;
    double seconds;
    Shape shape;
    double volume;
};

double wave(Shape shape, double phase, std::uint32_t& noise)
{
    switch (shape)
    {
    case Shape::Sine:
        return std::sin(2.0 * std::numbers::pi * phase);
    case Shape::Square:
        return phase < 0.5 ? 0.6 : -0.6;
    case Shape::Triangle:
        return 4.0 * std::abs(phase - 0.5) - 1.0;
    case Shape::Noise:
        noise = noise * 1664525U + 1013904223U;
        return static_cast<double>(noise >> 8U) / static_cast<double>(1U << 23U) - 1.0;
    }
    return 0.0;
}

std::vector<short> synthesize(const std::vector<Note>& notes)
{
    std::vector<short> samples;
    std::uint32_t noise = 12345U;
    for (const Note& note : notes)
    {
        const int count = static_cast<int>(note.seconds * sample_rate);
        double phase = 0.0;
        for (int i = 0; i < count; ++i)
        {
            const double t = static_cast<double>(i) / count;
            const double hz = note.from_hz + (note.to_hz - note.from_hz) * t;
            phase += hz / sample_rate;
            phase -= std::floor(phase);
            // A quick start and a soft fade, so the sound does not click.
            const double attack = std::min(1.0, i / (0.004 * sample_rate));
            const double envelope = attack * (1.0 - t) * (1.0 - t);
            const double value = wave(note.shape, phase, noise) * envelope * note.volume;
            samples.push_back(static_cast<short>(value * 32767.0 * 0.8));
        }
    }
    return samples;
}

// Many short noise claps at random moments, louder at first, mixed on top of each other.
std::vector<short> claps(double seconds)
{
    const int count = static_cast<int>(seconds * sample_rate);
    const int clap_length = static_cast<int>(0.025 * sample_rate);
    std::vector<double> mix(static_cast<std::size_t>(count), 0.0);
    std::uint32_t random = 777U;
    std::uint32_t noise = 12345U;
    const int clap_count = static_cast<int>(seconds * 45.0);
    for (int c = 0; c < clap_count; ++c)
    {
        random = random * 1664525U + 1013904223U;
        const double when = static_cast<double>(random >> 8U) / static_cast<double>(1U << 24U);
        const int start = static_cast<int>(when * (count - clap_length));
        const double loudness = 0.35 * (1.0 - 0.7 * when);
        for (int i = 0; i < clap_length; ++i)
        {
            const double t = static_cast<double>(i) / clap_length;
            mix[static_cast<std::size_t>(start + i)] +=
                wave(Shape::Noise, 0.0, noise) * (1.0 - t) * (1.0 - t) * loudness;
        }
    }
    std::vector<short> samples;
    samples.reserve(mix.size());
    for (const double value : mix)
    {
        samples.push_back(static_cast<short>(std::clamp(value, -1.0, 1.0) * 32767.0 * 0.8));
    }
    return samples;
}

std::vector<short> make(Cue cue)
{
    switch (cue)
    {
    case Cue::MenuMove:
        return synthesize({{880, 880, 0.05, Shape::Square, 0.25}});
    case Cue::MenuSelect:
        return synthesize(
            {{660, 660, 0.06, Shape::Square, 0.3}, {990, 990, 0.12, Shape::Square, 0.3}});
    case Cue::MenuBack:
        return synthesize(
            {{550, 550, 0.06, Shape::Square, 0.3}, {370, 370, 0.12, Shape::Square, 0.3}});
    case Cue::Jump:
        return synthesize({{280, 900, 0.22, Shape::Triangle, 0.7}});
    case Cue::Land:
        return synthesize({{140, 50, 0.12, Shape::Sine, 0.9}, {0, 0, 0.05, Shape::Noise, 0.15}});
    case Cue::HoopPassed:
        return synthesize({{1047, 1047, 0.09, Shape::Sine, 0.6},
                           {1319, 1319, 0.09, Shape::Sine, 0.6},
                           {1568, 1568, 0.3, Shape::Sine, 0.6}});
    case Cue::Sad:
        return synthesize({{392, 392, 0.32, Shape::Triangle, 0.8},
                           {370, 370, 0.32, Shape::Triangle, 0.8},
                           {349, 349, 0.32, Shape::Triangle, 0.8},
                           {330, 300, 0.9, Shape::Triangle, 0.8}});
    case Cue::Applause:
    {
        std::vector<short> sound = synthesize({{523, 523, 0.12, Shape::Square, 0.35},
                                               {659, 659, 0.12, Shape::Square, 0.35},
                                               {784, 784, 0.12, Shape::Square, 0.35},
                                               {1047, 1047, 0.5, Shape::Square, 0.35}});
        const std::vector<short> crowd = claps(2.2);
        sound.insert(sound.end(), crowd.begin(), crowd.end());
        return sound;
    }
    case Cue::Squeak:
        return synthesize({{2600, 3400, 0.07, Shape::Sine, 0.45},
                           {0, 0, 0.05, Shape::Sine, 0.0},
                           {2800, 3600, 0.07, Shape::Sine, 0.45},
                           {0, 0, 0.05, Shape::Sine, 0.0},
                           {3000, 3900, 0.09, Shape::Sine, 0.45}});
    case Cue::AlleOp:
    case Cue::Bravo:
    case Cue::Praise:
    case Cue::Sigh:
    case Cue::ParrotCry:
    case Cue::SnakeHiss:
    case Cue::ClownAlleOp:
    case Cue::ClownLaugh:
    case Cue::ClownHurt:
        return {};
    }
    return {};
}

// The voice lines recorded once by scripts/voice.py; nullptr for sounds made in code.
const char* voice_file(Cue cue)
{
    switch (cue)
    {
    case Cue::AlleOp:
        return "alle_op.wav";
    case Cue::Bravo:
        return "bravo.wav";
    case Cue::ClownAlleOp:
        return "clown_alle_op.wav";
    default:
        return nullptr;
    }
}

const char* music_file(Tune tune)
{
    switch (tune)
    {
    case Tune::Title:
        return "title.ogg";
    case Tune::March:
        return "march.ogg";
    case Tune::Snake:
        return "snake.ogg";
    case Tune::Clown:
        return "clown.ogg";
    case Tune::Street:
        return "street.ogg";
    case Tune::None:
        return nullptr;
    }
    return nullptr;
}

// Every <prefix>*.wav of the folder, sorted, so a new cheer, sigh or cry needs no code.
std::vector<std::filesystem::path> voice_files(const std::filesystem::path& voice,
                                               const std::string& prefix)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(voice, error))
    {
        const std::string name = entry.path().filename().string();
        if (entry.is_regular_file() && name.starts_with(prefix) && name.ends_with(".wav"))
        {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

} // namespace

// Voice lines of one kind, one played at a time at random, never the same twice in a row.
struct Sounds::Group
{
    std::vector<Sound> sounds;
    std::size_t last = 0;

    void load(const std::filesystem::path& voice, const std::string& prefix)
    {
        for (const std::filesystem::path& file : voice_files(voice, prefix))
        {
            const Sound sound = LoadSound(file.string().c_str());
            if (IsSoundValid(sound))
            {
                sounds.push_back(sound);
            }
        }
        last = sounds.size();
    }

    bool playing() const
    {
        return last < sounds.size() && IsSoundPlaying(sounds[last]);
    }

    void stop() const
    {
        if (last < sounds.size())
        {
            StopSound(sounds[last]);
        }
    }
};

struct Sounds::Bank
{
    std::array<Sound, cue_count> sounds{};
    Group praises;
    Group sighs;
    Group clown_laughs;
    Group clown_hurts;
    Group parrot_cries;
    Group snake_hisses;
    std::mt19937 random{std::random_device{}()};
    std::filesystem::path music_dir;
    Music music{};
    Tune tune = Tune::None;
    bool fading = false;
    double loudness = 1.0; // falls to 0 while the music fades out
};

Sounds::Sounds(const std::filesystem::path& assets)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())
    {
        return;
    }
    bank_ = std::make_unique<Bank>();
    bank_->music_dir = assets / "sounds" / "music";
    bank_->praises.load(assets / "sounds" / "voice", "praise_");
    bank_->sighs.load(assets / "sounds" / "voice", "sigh_");
    bank_->clown_laughs.load(assets / "sounds" / "voice", "clown_laugh_");
    bank_->clown_hurts.load(assets / "sounds" / "voice", "clown_hurt_");
    bank_->parrot_cries.load(assets / "sounds" / "animals", "parrot_");
    bank_->snake_hisses.load(assets / "sounds" / "animals", "snake_");
    for (std::size_t i = 0; i < cue_count; ++i)
    {
        if (const char* file = voice_file(static_cast<Cue>(i)))
        {
            const std::filesystem::path path = assets / "sounds" / "voice" / file;
            if (std::filesystem::is_regular_file(path))
            {
                bank_->sounds[i] = LoadSound(path.string().c_str());
            }
            continue;
        }
        std::vector<short> samples = make(static_cast<Cue>(i));
        Wave wave{};
        wave.frameCount = static_cast<unsigned int>(samples.size());
        wave.sampleRate = sample_rate;
        wave.sampleSize = 16;
        wave.channels = 1;
        wave.data = samples.data();
        bank_->sounds[i] = LoadSoundFromWave(wave);
    }
}

Sounds::~Sounds()
{
    if (bank_)
    {
        if (IsMusicValid(bank_->music))
        {
            UnloadMusicStream(bank_->music);
        }
        for (const Sound& sound : bank_->sounds)
        {
            if (IsSoundValid(sound))
            {
                UnloadSound(sound);
            }
        }
        for (const Group* group : {&bank_->praises, &bank_->sighs, &bank_->clown_laughs,
                                   &bank_->clown_hurts, &bank_->parrot_cries, &bank_->snake_hisses})
        {
            for (const Sound& sound : group->sounds)
            {
                UnloadSound(sound);
            }
        }
        bank_.reset();
    }
    if (IsAudioDeviceReady())
    {
        CloseAudioDevice();
    }
}

void Sounds::play(Cue cue)
{
    if (!bank_)
    {
        return;
    }
    if (cue == Cue::Praise)
    {
        const auto calling = [this](Cue call)
        {
            const Sound& sound = bank_->sounds[static_cast<std::size_t>(call)];
            return IsSoundValid(sound) && IsSoundPlaying(sound);
        };
        if (!calling(Cue::AlleOp) && !calling(Cue::ClownAlleOp))
        {
            play_one_of(bank_->praises);
        }
        return;
    }
    if (cue == Cue::Sigh)
    {
        hush_voice();
        play_one_of(bank_->sighs);
        return;
    }
    if (cue == Cue::ClownLaugh || cue == Cue::ClownHurt)
    {
        hush_voice();
        play_one_of(cue == Cue::ClownLaugh ? bank_->clown_laughs : bank_->clown_hurts);
        return;
    }
    if (cue == Cue::ParrotCry || cue == Cue::SnakeHiss)
    {
        play_one_of(cue == Cue::ParrotCry ? bank_->parrot_cries : bank_->snake_hisses);
        return;
    }
    if (cue == Cue::AlleOp || cue == Cue::ClownAlleOp)
    {
        // Owner (2026-12-21): the voices must not pile up - "Alle-op!" is the one that matters.
        hush_voice();
    }
    if (IsSoundValid(bank_->sounds[static_cast<std::size_t>(cue)]))
    {
        PlaySound(bank_->sounds[static_cast<std::size_t>(cue)]);
    }
}

void Sounds::play_music(Tune tune, double seconds)
{
    if (!bank_)
    {
        return;
    }
    bank_->fading = bank_->fading || tune != bank_->tune;
    if (bank_->fading)
    {
        bank_->loudness -= seconds / music_fade;
        if (!IsMusicValid(bank_->music) || bank_->loudness <= 0.0)
        {
            start_music(tune);
        }
    }
    if (IsMusicValid(bank_->music))
    {
        SetMusicVolume(bank_->music, music_volume * static_cast<float>(bank_->loudness));
        UpdateMusicStream(bank_->music);
    }
}

void Sounds::start_music(Tune tune)
{
    if (IsMusicValid(bank_->music))
    {
        UnloadMusicStream(bank_->music);
    }
    bank_->music = Music{};
    bank_->tune = tune;
    bank_->fading = false;
    bank_->loudness = 1.0;
    const char* file = music_file(tune);
    if (file == nullptr || !std::filesystem::is_regular_file(bank_->music_dir / file))
    {
        return;
    }
    bank_->music = LoadMusicStream((bank_->music_dir / file).string().c_str());
    if (IsMusicValid(bank_->music))
    {
        PlayMusicStream(bank_->music);
    }
}

// Whatever the ringmaster is still saying stops.
void Sounds::hush_voice()
{
    bank_->praises.stop();
    bank_->sighs.stop();
    bank_->clown_laughs.stop();
    bank_->clown_hurts.stop();
    for (const Cue cue : {Cue::AlleOp, Cue::Bravo, Cue::ClownAlleOp})
    {
        const Sound& sound = bank_->sounds[static_cast<std::size_t>(cue)];
        if (IsSoundValid(sound))
        {
            StopSound(sound);
        }
    }
}

// One line different from the last one; none while the last is still being said, so quick
// tricks one after another do not pile the voices up.
void Sounds::play_one_of(Group& group)
{
    if (group.sounds.empty() || group.playing())
    {
        return;
    }
    std::size_t next = 0;
    if (group.sounds.size() > 1)
    {
        std::uniform_int_distribution<std::size_t> pick(0, group.sounds.size() - 2);
        next = pick(bank_->random);
        if (group.last < group.sounds.size() && next >= group.last)
        {
            ++next;
        }
    }
    group.last = next;
    PlaySound(group.sounds[next]);
}

} // namespace ce::sound
