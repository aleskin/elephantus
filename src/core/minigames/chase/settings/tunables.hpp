#pragma once

namespace ce::core::chase
{

// The numbers of the chase, chosen so that bots of equal skill win about equally often as the
// snake and as the parrot, not yet tried by people - TODO(CEL-00172): see
// tests/core/minigames/chase/test_balance.cpp.
struct Tunables
{
    // Owner (2026-12-29): a round is a minute at most, the snake has three lives.
    double round_time = 60.0; // seconds
    double lives = 3.0;
    double start_delay = 2.0; // seconds to look around before the round starts

    double snake_speed = 3.0;  // cells per second
    double parrot_speed = 3.9; // cells per second
    double start_length = 3.0; // cells, the head counted in
    double max_length = 14.0;  // cells
    double growth = 2.0;       // cells for a fruit
    double fruit_every = 5.0;  // seconds between the fruits the parrot drops
    double max_fruits = 4.0;   // lying in the maze at the same time
    double bump_grace = 1.0;   // seconds to turn away from a hedge before it hurts
    double rest_time = 1.5;    // seconds the snake lies still after a bump
    double hug_reach = 0.6;    // cells between the head and the parrot

    double openings = 0.3; // the share of the hedges inside the maze taken away
    int width = 19;        // cells, odd
    int height = 11;       // cells, odd
};

} // namespace ce::core::chase
