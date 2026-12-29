#include "render/minigames/chase/scene.hpp"

#include "render/palette.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ce::render::chase
{

namespace
{

using core::chase::Cell;
using core::chase::Direction;
using core::chase::Point;
using core::chase::Walker;
using core::chase::Winner;
using core::chase::World;

constexpr Color floor_colour{240, 196, 124, 255};
constexpr Color hedge_colour{74, 150, 78, 255};
constexpr Color hedge_side{44, 100, 52, 255};
constexpr Color snake_light{134, 196, 92, 255};
constexpr Color snake_dark{92, 156, 66, 255};
constexpr Color heart_colour{235, 60, 90, 255};
constexpr std::array<Color, 3> fruit_colours = {{
    {226, 58, 52, 255},
    {250, 150, 40, 255},
    {170, 80, 190, 255},
}};

constexpr float bar_height = 60.0F; // over and under the maze, for the HUD
constexpr float body_step = 0.14F;  // cells between the balls of the body
constexpr float body_radius = 0.33F;
constexpr float tail_radius = 0.14F;
constexpr float tail_length = 1.2F; // cells over which the tail gets thin
constexpr float head_height = 1.25F;
// The front view of the head (snake/03.png): the face without the neck.
constexpr std::size_t face_picture = 2;
constexpr float face_share = 0.68F;
constexpr std::size_t coil_picture = 3;
constexpr std::size_t open_wings_picture = 1;
constexpr std::size_t sit_pose = 0;
constexpr std::size_t wings_up_pose = 1;
constexpr std::size_t wings_down_pose = 2;
constexpr float parrot_height = 1.15F;
constexpr double flaps = 5.0; // a second

// Where the cells are on the screen.
struct Board
{
    float cell = 1.0F;
    float left = 0.0F;
    float top = 0.0F;

    Vector2 at(double x, double y) const
    {
        return {left + (static_cast<float>(x) + 0.5F) * cell,
                top + (static_cast<float>(y) + 0.5F) * cell};
    }
};

Board board_for(const core::chase::Maze& maze)
{
    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight()) - 2.0F * bar_height;
    Board board;
    board.cell = std::floor(std::min(width / static_cast<float>(maze.width()),
                                     height / static_cast<float>(maze.height())));
    board.left = (width - board.cell * static_cast<float>(maze.width())) / 2.0F;
    board.top = bar_height + (height - board.cell * static_cast<float>(maze.height())) / 2.0F;
    return board;
}

// `source` of the picture with its middle at `middle`, `height` pixels high.
void draw_part(const Texture2D& picture, Rectangle source, Vector2 middle, float height,
               bool mirrored = false, Color tint = WHITE)
{
    const float width = height * source.width / source.height;
    source.width = mirrored ? -source.width : source.width;
    DrawTexturePro(picture, source,
                   {middle.x - width / 2.0F, middle.y - height / 2.0F, width, height}, {0.0F, 0.0F},
                   0.0F, tint);
}

Rectangle whole(const Texture2D& picture)
{
    return {0.0F, 0.0F, static_cast<float>(picture.width), static_cast<float>(picture.height)};
}

void draw_felt(const std::vector<Texture2D>& felt, Rectangle box, Color colour)
{
    if (felt.empty())
    {
        DrawRectangleRec(box, colour);
        return;
    }
    const Texture2D& cloth = felt.front();
    // The cloth goes on from box to box.
    const auto offset = [](float at, int size)
    {
        return std::fmod(at, static_cast<float>(size) / 2.0F);
    };
    DrawTexturePro(cloth,
                   {offset(box.x, cloth.width), offset(box.y, cloth.height), box.width, box.height},
                   box, {0.0F, 0.0F}, 0.0F, colour);
}

void draw_maze(const World& world, const Board& board, const std::vector<Texture2D>& felt)
{
    const core::chase::Maze& maze = world.maze();
    const float cell = board.cell;
    for (int y = 0; y < maze.height(); ++y)
    {
        for (int x = 0; x < maze.width(); ++x)
        {
            const bool hedge = maze.wall({x, y});
            const float left = board.left + static_cast<float>(x) * cell;
            const float top = board.top + static_cast<float>(y) * cell;
            draw_felt(felt, {left, top, cell, cell}, hedge ? hedge_colour : floor_colour);
            if (!hedge)
            {
                continue;
            }
            if (y + 1 < maze.height() && !maze.wall({x, y + 1}))
            {
                DrawRectangleRec({left, top + cell * 0.8F, cell, cell * 0.2F}, hedge_side);
                for (float stitch = 0.1F; stitch < 0.95F; stitch += 0.25F)
                {
                    DrawRectangleRec({left + stitch * cell, top + cell * 0.72F, cell * 0.12F, 2.0F},
                                     Fade(WHITE, 0.7F));
                }
            }
        }
    }
}

void draw_fruits(const World& world, const Board& board)
{
    for (const Cell fruit : world.fruits())
    {
        const Vector2 middle = board.at(fruit.x, fruit.y);
        const float size = board.cell * 0.24F;
        const auto kind = static_cast<std::size_t>(fruit.x + 2 * fruit.y) % fruit_colours.size();
        DrawEllipse(static_cast<int>(middle.x), static_cast<int>(middle.y + size), size,
                    size * 0.4F, Fade(BLACK, 0.18F));
        DrawCircleV(middle, size, fruit_colours[kind]);
        DrawCircleV({middle.x - size * 0.35F, middle.y - size * 0.35F}, size * 0.25F,
                    Fade(WHITE, 0.6F));
        DrawLineEx({middle.x, middle.y - size * 0.8F}, {middle.x + 2.0F, middle.y - size * 1.4F},
                   3.0F, BROWN);
        DrawEllipse(static_cast<int>(middle.x + size * 0.45F),
                    static_cast<int>(middle.y - size * 1.25F), size * 0.4F, size * 0.2F,
                    palette::green);
    }
}

// The walker a little later, for an even picture between two logic steps.
Point later(Walker walker, double cells)
{
    if (!(walker.from == walker.to))
    {
        walker.way += cells;
    }
    return point_of(walker);
}

// The points along the snake from the head to the end of the tail, body_step apart.
std::vector<Point> body_points(const World& world, Point head)
{
    std::vector<Point> corners{head};
    for (std::size_t i = 1; i < world.body().size(); ++i)
    {
        corners.push_back(
            {static_cast<double>(world.body()[i].x), static_cast<double>(world.body()[i].y)});
    }
    // The tail leaves its cell while the head goes to its next one; when she grows, it waits.
    const double cells = static_cast<double>(world.body().size()) - 2.0;
    const double way = std::min(1.0, world.head().way);
    double left = std::max(0.0, world.grew() ? cells - 1.0 + way : cells);
    std::vector<Point> points{head};
    double carried = 0.0;
    for (std::size_t i = 1; i < corners.size(); ++i)
    {
        const Point from = corners[i - 1];
        const Point to = corners[i];
        const double length = std::hypot(to.x - from.x, to.y - from.y);
        double at = body_step - carried;
        for (; at <= length && left >= body_step; at += body_step)
        {
            points.push_back(
                {from.x + (to.x - from.x) * at / length, from.y + (to.y - from.y) * at / length});
            left -= body_step;
        }
        carried = length - (at - body_step);
    }
    return points;
}

void draw_snake(const World& world, const Board& board, Pictures& pictures, double ahead)
{
    const Point head = later(world.head(), world.resting() > 0.0 ? 0.0 : ahead);
    const std::vector<Point> points = body_points(world, head);
    // From the tail, so the head lies on top.
    for (std::size_t i = points.size(); i-- > 0;)
    {
        const float to_tail = static_cast<float>(points.size() - 1 - i) * body_step;
        const float thick = std::min(1.0F, to_tail / tail_length);
        const float radius = (tail_radius + (body_radius - tail_radius) * thick) * board.cell;
        const Vector2 middle = board.at(points[i].x, points[i].y);
        DrawCircleV(middle, radius, snake_dark);
        DrawCircleV({middle.x, middle.y - radius * 0.12F}, radius * 0.82F,
                    i / 4 % 2 == 0 ? snake_light : palette::green);
    }
    const Vector2 middle = board.at(head.x, head.y);
    const std::vector<Texture2D>& views = pictures.snake.textures();
    const Color tint = world.resting() > 0.0 ? Color{190, 200, 255, 255} : WHITE;
    if (views.size() > face_picture)
    {
        const Texture2D& face = views[face_picture];
        Rectangle source = whole(face);
        source.height *= face_share;
        draw_part(face, source, middle, board.cell * head_height, false, tint);
        return;
    }
    DrawCircleV(middle, board.cell * 0.45F, snake_light);
}

void draw_parrot(const World& world, const Board& board, Pictures& pictures, double ahead)
{
    const Walker& parrot = world.parrot();
    const Point place = later(parrot, ahead);
    const bool flies = !(parrot.from == parrot.to);
    const Vector2 middle = board.at(place.x, place.y);
    const std::vector<Texture2D>& poses = pictures.parrot_poses.textures();
    if (poses.size() <= wings_down_pose)
    {
        DrawCircleV(middle, board.cell * 0.4F, RED);
        return;
    }
    const double time = world.tunables().round_time - world.time_left();
    const bool up = std::fmod(time * flaps, 1.0) < 0.5;
    const std::size_t pose = !flies ? sit_pose : up ? wings_up_pose : wings_down_pose;
    // The pictures look to the right.
    draw_part(poses[pose], whole(poses[pose]), middle, board.cell * parrot_height,
              world.parrot_looks_left());
}

void draw_heart(Vector2 middle, float size)
{
    DrawCircleV({middle.x - size * 0.5F, middle.y}, size * 0.55F, heart_colour);
    DrawCircleV({middle.x + size * 0.5F, middle.y}, size * 0.55F, heart_colour);
    DrawTriangle({middle.x - size, middle.y + size * 0.25F}, {middle.x, middle.y + size * 1.4F},
                 {middle.x + size, middle.y + size * 0.25F}, heart_colour);
}

// The hug, big over the maze: the snake curled up beside the parrot, hearts over them.
void draw_hug(const Board& board, Pictures& pictures)
{
    const Vector2 middle{static_cast<float>(GetScreenWidth()) / 2.0F,
                         static_cast<float>(GetScreenHeight()) * 0.62F};
    const float height = board.cell * 5.0F;
    DrawCircleV(middle, height * 0.72F, Fade(palette::white, 0.75F));
    const std::vector<Texture2D>& parrot = pictures.parrot.textures();
    const std::vector<Texture2D>& snake = pictures.snake.textures();
    if (parrot.size() > open_wings_picture)
    {
        const Texture2D& picture = parrot[open_wings_picture];
        draw_part(picture, whole(picture), {middle.x + height * 0.24F, middle.y}, height * 0.9F);
    }
    if (snake.size() > coil_picture)
    {
        const Texture2D& picture = snake[coil_picture];
        draw_part(picture, whole(picture), {middle.x - height * 0.2F, middle.y + height * 0.04F},
                  height * 0.9F);
    }
    for (const Vector2 place :
         {Vector2{-0.05F, -0.58F}, Vector2{0.2F, -0.66F}, Vector2{0.42F, -0.5F}})
    {
        draw_heart({middle.x + place.x * height, middle.y + place.y * height}, height * 0.06F);
    }
}

} // namespace

void draw_scene(const core::chase::ChaseMinigame& game, Pictures& pictures, double alpha)
{
    const World& world = game.world();
    const Board board = board_for(world.maze());
    ClearBackground(hedge_side);
    const std::vector<Texture2D>& felt = pictures.felt.textures();
    draw_maze(world, board, felt);
    draw_fruits(world, board);
    const bool goes_on = world.winner() == Winner::Nobody && game.starts_in() <= 0.0;
    const double ahead = goes_on ? alpha / 120.0 : 0.0;
    draw_snake(world, board, pictures, ahead * world.tunables().snake_speed);
    draw_parrot(world, board, pictures, ahead * world.tunables().parrot_speed);
    if (world.winner() == Winner::Snake)
    {
        draw_hug(board, pictures);
    }
}

} // namespace ce::render::chase
