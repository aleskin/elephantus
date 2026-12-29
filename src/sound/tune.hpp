#pragma once

namespace ce::sound
{

// The music, hummed by Polina (CEL-00044): art/music/<name>.txt.
enum class Tune
{
    None,
    Title,  // the main theme, calm: every screen outside the mini-games
    March,  // the main theme as a circus march: the elephant's levels without the clown
    Snake,  // the snake and the parrot
    Clown,  // the fight with the clown
    Street, // the main theme as jazz: the elephant's street (CEL-00027)
};

} // namespace ce::sound
