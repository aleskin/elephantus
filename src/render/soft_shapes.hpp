#pragma once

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
    void vertex(Vector3 point, Vector3 normal, Color colour) const;

private:
    // Turns a normal to the world: the columns of the inverse transpose, times the determinant.
    Vector3 normal_x_;
    Vector3 normal_y_;
    Vector3 normal_z_;
};

void soft_sphere(Vector3 centre, float radius, Color colour, int slices = 18);
// With both caps; a zero radius makes a cone.
void soft_cylinder(Vector3 bottom, Vector3 top, float bottom_radius, float top_radius,
                   Color colour, int slices = 18);
void soft_cube(Vector3 centre, Vector3 size, Color colour);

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
