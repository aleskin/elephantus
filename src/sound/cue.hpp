#pragma once

namespace ce::sound
{

// The sounds of the game. Menus and mini-games say which one to play; how it sounds is
// decided in sound/sounds.cpp.
// TODO(CEL-00044): Polina chooses or sings the real sounds.
enum class Cue
{
    MenuMove,
    MenuSelect,
    MenuBack,
    Jump,
    Land,
    HoopPassed,
    Sad,      // a fall: a sad melody
    Applause, // on the podium: a fanfare and the circus claps
    AlleOp,   // the ringmaster's voice: "now the trick!" (assets/sounds/voice/alle_op.wav)
    Bravo,    // the ringmaster's voice on the podium (assets/sounds/voice/bravo.wav)
    Praise,   // a quick cheer for a trick of the hero's own: one of the praise_*.wav at random
    Sigh,     // a fall or a bump: the ringmaster's sad "aww" - one of the sigh_*.wav at random
    Squeak,   // mice set off after the elephant: "pee-pee-pee" (CEL-00057)
};

} // namespace ce::sound
