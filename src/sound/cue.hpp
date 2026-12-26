#pragma once

namespace ce::sound
{

// The sounds of the game. Menus and mini-games say which one to play; how it sounds is
// decided in sound/sounds.cpp.
// TODO(CEL-00160): Polina chooses or sings the real sounds.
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
    // Owner (2026-12-26): one of assets/sounds/animals/{parrot,snake}_*.wav at random.
    ParrotCry, // the parrot takes off
    SnakeHiss, // the snake presses itself to the floor
    // The angry clown in the fight (CEL-00138) shouts himself instead of the ringmaster.
    ClownAlleOp, // he throws: "Alley-oop!" (assets/sounds/voice/clown_alle_op.wav)
    ClownLaugh,  // the elephant got it wrong: one of the clown_laugh_*.wav at random
    ClownHurt,   // the mice hit his leg: one of the clown_hurt_*.wav at random
};

} // namespace ce::sound
