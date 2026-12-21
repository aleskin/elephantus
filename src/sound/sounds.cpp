#include "sound/sounds.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <numbers>
#include <random>
#include <string>
#include <vector>

namespace ce::sound
{

namespace
{

constexpr int sample_rate = 44100;
constexpr std::size_t cue_count = 11;
static_assert(static_cast<std::size_t>(Cue::Praise) + 1 == cue_count);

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
    case Cue::AlleOp:
    case Cue::Bravo:
    case Cue::Praise:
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
    default:
        return nullptr;
    }
}

// Every assets/sounds/voice/praise_*.wav, sorted, so a new cheer needs no code.
std::vector<std::filesystem::path> praise_files(const std::filesystem::path& voice)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(voice, error))
    {
        const std::string name = entry.path().filename().string();
        if (entry.is_regular_file() && name.starts_with("praise_") && name.ends_with(".wav"))
        {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

} // namespace

struct Sounds::Bank
{
    std::array<Sound, cue_count> sounds{};
    std::vector<Sound> praises;
    std::size_t last_praise = 0;
    std::mt19937 random{std::random_device{}()};
};

Sounds::Sounds(const std::filesystem::path& assets)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())
    {
        return;
    }
    bank_ = std::make_unique<Bank>();
    for (const std::filesystem::path& file : praise_files(assets / "sounds" / "voice"))
    {
        const Sound sound = LoadSound(file.string().c_str());
        if (IsSoundValid(sound))
        {
            bank_->praises.push_back(sound);
        }
    }
    bank_->last_praise = bank_->praises.size();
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
        for (const Sound& sound : bank_->sounds)
        {
            if (IsSoundValid(sound))
            {
                UnloadSound(sound);
            }
        }
        for (const Sound& sound : bank_->praises)
        {
            UnloadSound(sound);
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
    if (cue == Cue::Praise)
    {
        praise();
        return;
    }
    if (bank_ && IsSoundValid(bank_->sounds[static_cast<std::size_t>(cue)]))
    {
        PlaySound(bank_->sounds[static_cast<std::size_t>(cue)]);
    }
}

// A cheer different from the last one; none while a cheer is still being shouted, so quick
// tricks one after another do not pile the voices up.
void Sounds::praise()
{
    if (!bank_ || bank_->praises.empty())
    {
        return;
    }
    const std::vector<Sound>& praises = bank_->praises;
    if (bank_->last_praise < praises.size() && IsSoundPlaying(praises[bank_->last_praise]))
    {
        return;
    }
    std::size_t next = 0;
    if (praises.size() > 1)
    {
        std::uniform_int_distribution<std::size_t> pick(0, praises.size() - 2);
        next = pick(bank_->random);
        if (bank_->last_praise < praises.size() && next >= bank_->last_praise)
        {
            ++next;
        }
    }
    bank_->last_praise = next;
    PlaySound(praises[next]);
}

} // namespace ce::sound
