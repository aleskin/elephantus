#include "bots.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace ce::core::chase::bots
{

namespace
{

// Enough to notice a broken balance in every test run; for choosing the numbers -
// CE_CHASE_ROUNDS=800.
int rounds()
{
    const char* text = std::getenv("CE_CHASE_ROUNDS");
    return text == nullptr ? 100 : std::stoi(text);
}

void expect_fair(const char* name, Skill skill)
{
    const Tally tally = play(Tunables{}, skill, skill, rounds());
    std::cout << name << ": the snake wins " << tally.snake_share() * 100.0 << " %, a round takes "
              << tally.mean_seconds() << " s\n";
    // 100 rounds of a fair game are off by up to 15 % now and then.
    EXPECT_GT(tally.snake_share(), 0.35);
    EXPECT_LT(tally.snake_share(), 0.65);
    EXPECT_GT(tally.mean_seconds(), 15.0);
}

} // namespace

// Owner (2026-12-29): the snake and the parrot win equally often.
TEST(ChaseBalance, BeginnersWinEquallyOften)
{
    expect_fair("beginners", beginner);
}

TEST(ChaseBalance, AveragePlayersWinEquallyOften)
{
    expect_fair("average", average);
}

TEST(ChaseBalance, ExpertsWinEquallyOften)
{
    expect_fair("experts", expert);
}

} // namespace ce::core::chase::bots
