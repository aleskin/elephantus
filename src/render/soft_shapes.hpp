#pragma once

#include "render/sprites.hpp"

#include <raylib.h>

namespace ce::render
{

// Soft felt look for the 3D parts (owner, 2026-12-15: «залито слоем краски, как в пейнте»):
// a soft light from above-front, a light sheen at the edges like felt fuzz and small colour
// noise. The noise follows the part, not the world, so it does not flicker when the part
// moves. Drawn inside BeginMode3D; works under rlPushMatrix/rlScalef like raylib's shapes.
class SoftLight
{
public:
    // Takes the current rlgl transform: create it after the rlTranslatef/rlRotatef calls.
    SoftLight();

    // One vertex inside rlBegin(RL_TRIANGLES): `normal` points out of the surface, both in
    // the space of the current transform. Triangles go counter-clockwise seen from outside.
    // `cloth` - where the point is on the felt, in metres.
    void vertex(Vector3 point, Vector3 normal, Color colour, Vector2 cloth) const;

private:
    // Turns a normal to the world: the columns of the inverse transpose, times the determinant.
    Vector3 normal_x_;
    Vector3 normal_y_;
    Vector3 normal_z_;
};

// While this lives the soft shapes are made of the felt of assets/sprites/felt (owner,
// 2026-12-26, CEL-00151); no picture - plain colours.
class FeltCloth
{
public:
    explicit FeltCloth(SpriteSet& felt);
    ~FeltCloth();
    FeltCloth(const FeltCloth&) = delete;
    FeltCloth& operator=(const FeltCloth&) = delete;
};

// Triangles of a soft shape of one's own: SoftLight::vertex between them.
class SoftTriangles
{
public:
    explicit SoftTriangles(int vertices);
    ~SoftTriangles();
    SoftTriangles(const SoftTriangles&) = delete;
    SoftTriangles& operator=(const SoftTriangles&) = delete;
};

void soft_sphere(Vector3 centre, float radius, Color colour, int slices = 18);
// With both caps; a zero radius makes a cone.
void soft_cylinder(Vector3 bottom, Vector3 top, float bottom_radius, float top_radius,
                   Color colour, int slices = 18);
void soft_cube(Vector3 centre, Vector3 size, Color colour);
// A box whose sides bulge out by `bulge`, like a stuffed felt cushion.
void soft_cushion(Vector3 centre, Vector3 size, float bulge, Color colour);
// A line of thread stitches from `from` to `to` on a surface facing `normal`.
void soft_stitches(Vector3 from, Vector3 to, Vector3 normal, Color thread);

// Owner (2026-12-16): no obstacle may cut through a hero. What is drawn while this lives is
// hidden by what is nearer, but writes no depth itself: a hero drawn later is always seen
// in front of it, and the see-through parts of a picture hide nothing.
class NoDepthWrites
{
public:
    NoDepthWrites();
    ~NoDepthWrites();
    NoDepthWrites(const NoDepthWrites&) = delete;
    NoDepthWrites& operator=(const NoDepthWrites&) = delete;
};

} // namespace ce::render
