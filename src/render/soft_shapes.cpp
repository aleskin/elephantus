#include "render/soft_shapes.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace ce::render
{

namespace
{

Vector3 add(Vector3 a, Vector3 b)
{
    return Vector3{a.x + b.x, a.y + b.y, a.z + b.z};
}

Vector3 sub(Vector3 a, Vector3 b)
{
    return Vector3{a.x - b.x, a.y - b.y, a.z - b.z};
}

Vector3 times(Vector3 a, float k)
{
    return Vector3{a.x * k, a.y * k, a.z * k};
}

float dot(Vector3 a, Vector3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 cross(Vector3 a, Vector3 b)
{
    return Vector3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vector3 unit(Vector3 a)
{
    const float length = std::sqrt(dot(a, a));
    return length > 1e-6f ? times(a, 1.0f / length) : Vector3{0.0f, 1.0f, 0.0f};
}

const Vector3 light_from = unit(Vector3{-0.35f, 0.85f, 0.55f});
const Vector3 camera_from = unit(Vector3{0.0f, 0.2f, 1.0f});

// -0.5..0.5, the same for the same point of a part.
float fuzz(Vector3 point)
{
    const auto cell = [](float v) { return static_cast<std::uint32_t>(std::lround(v * 23.0f)); };
    std::uint32_t h = cell(point.x) * 73856093u ^ cell(point.y) * 19349663u ^
                      cell(point.z) * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return static_cast<float>(h % 1000u) / 1000.0f - 0.5f;
}

unsigned char channel(float value)
{
    return static_cast<unsigned char>(std::clamp(value, 0.0f, 255.0f));
}

Color lit(Color colour, Vector3 normal, Vector3 point)
{
    const float half_lambert = dot(normal, light_from) * 0.5f + 0.5f;
    const float light = 0.6f + 0.5f * half_lambert + 0.08f * fuzz(point);
    const float edge = 1.0f - std::fabs(dot(normal, camera_from));
    const float sheen = 0.2f * edge * edge;
    const auto mix = [&](unsigned char c)
    { return channel(c * light * (1.0f - sheen) + 255.0f * sheen); };
    return Color{mix(colour.r), mix(colour.g), mix(colour.b), colour.a};
}

// A point on a circle around `axis`, `angle` radians from `across`.
Vector3 around(Vector3 across, Vector3 side, float angle)
{
    return add(times(across, std::cos(angle)), times(side, std::sin(angle)));
}

} // namespace

SoftLight::SoftLight()
{
    const Matrix m = rlGetMatrixTransform();
    const Vector3 a0{m.m0, m.m1, m.m2};
    const Vector3 a1{m.m4, m.m5, m.m6};
    const Vector3 a2{m.m8, m.m9, m.m10};
    const float sign = dot(a0, cross(a1, a2)) < 0.0f ? -1.0f : 1.0f;
    normal_x_ = times(cross(a1, a2), sign);
    normal_y_ = times(cross(a2, a0), sign);
    normal_z_ = times(cross(a0, a1), sign);
}

void SoftLight::vertex(Vector3 point, Vector3 normal, Color colour) const
{
    const Vector3 world = unit(add(add(times(normal_x_, normal.x), times(normal_y_, normal.y)),
                                   times(normal_z_, normal.z)));
    const Color shade = lit(colour, world, point);
    rlColor4ub(shade.r, shade.g, shade.b, shade.a);
    rlVertex3f(point.x, point.y, point.z);
}

void soft_sphere(Vector3 centre, float radius, Color colour, int slices)
{
    const int rings = std::max(3, slices / 2);
    slices = std::max(3, slices);
    rlCheckRenderBatchLimit(rings * slices * 6);
    const SoftLight light;
    const auto normal = [&](int ring, int slice)
    {
        const float down = std::numbers::pi_v<float> * static_cast<float>(ring) /
                           static_cast<float>(rings);
        const float turn = 2.0f * std::numbers::pi_v<float> * static_cast<float>(slice) /
                           static_cast<float>(slices);
        return Vector3{std::sin(down) * std::sin(turn), std::cos(down),
                       std::sin(down) * std::cos(turn)};
    };
    const auto put = [&](Vector3 n) { light.vertex(add(centre, times(n, radius)), n, colour); };
    rlBegin(RL_TRIANGLES);
    for (int ring = 0; ring < rings; ++ring)
    {
        for (int slice = 0; slice < slices; ++slice)
        {
            const Vector3 up0 = normal(ring, slice);
            const Vector3 up1 = normal(ring, slice + 1);
            const Vector3 low0 = normal(ring + 1, slice);
            const Vector3 low1 = normal(ring + 1, slice + 1);
            put(low0);
            put(low1);
            put(up1);
            put(low0);
            put(up1);
            put(up0);
        }
    }
    rlEnd();
}

void soft_cylinder(Vector3 bottom, Vector3 top, float bottom_radius, float top_radius,
                   Color colour, int slices)
{
    slices = std::max(3, slices);
    const Vector3 axis = sub(top, bottom);
    const Vector3 along = unit(axis);
    const Vector3 helper =
        std::fabs(along.y) < 0.9f ? Vector3{0.0f, 1.0f, 0.0f} : Vector3{0.0f, 0.0f, 1.0f};
    const Vector3 across = unit(cross(helper, along));
    const Vector3 side = cross(along, across);
    const float length = std::sqrt(dot(axis, axis));
    const float slope = length > 1e-6f ? (bottom_radius - top_radius) / length : 0.0f;
    rlCheckRenderBatchLimit(slices * 12);
    const SoftLight light;
    const auto angle = [&](int slice)
    {
        return 2.0f * std::numbers::pi_v<float> * static_cast<float>(slice) /
               static_cast<float>(slices);
    };
    rlBegin(RL_TRIANGLES);
    for (int slice = 0; slice < slices; ++slice)
    {
        const Vector3 out0 = around(across, side, angle(slice));
        const Vector3 out1 = around(across, side, angle(slice + 1));
        const Vector3 n0 = unit(add(out0, times(along, slope)));
        const Vector3 n1 = unit(add(out1, times(along, slope)));
        const Vector3 b0 = add(bottom, times(out0, bottom_radius));
        const Vector3 b1 = add(bottom, times(out1, bottom_radius));
        const Vector3 t0 = add(top, times(out0, top_radius));
        const Vector3 t1 = add(top, times(out1, top_radius));
        light.vertex(b0, n0, colour);
        light.vertex(b1, n1, colour);
        light.vertex(t1, n1, colour);
        light.vertex(b0, n0, colour);
        light.vertex(t1, n1, colour);
        light.vertex(t0, n0, colour);
        if (top_radius > 0.0f)
        {
            light.vertex(top, along, colour);
            light.vertex(t0, along, colour);
            light.vertex(t1, along, colour);
        }
        if (bottom_radius > 0.0f)
        {
            const Vector3 down = times(along, -1.0f);
            light.vertex(bottom, down, colour);
            light.vertex(b1, down, colour);
            light.vertex(b0, down, colour);
        }
    }
    rlEnd();
}

void soft_cube(Vector3 centre, Vector3 size, Color colour)
{
    struct Face
    {
        Vector3 normal;
        Vector3 s;
        Vector3 t;
    };
    const Vector3 x{1.0f, 0.0f, 0.0f};
    const Vector3 y{0.0f, 1.0f, 0.0f};
    const Vector3 z{0.0f, 0.0f, 1.0f};
    const Face faces[] = {{x, y, z},
                          {times(x, -1.0f), z, y},
                          {y, z, x},
                          {times(y, -1.0f), x, z},
                          {z, x, y},
                          {times(z, -1.0f), y, x}};
    const Vector3 half = times(size, 0.5f);
    const auto scaled = [&](Vector3 v)
    { return Vector3{v.x * half.x, v.y * half.y, v.z * half.z}; };
    rlCheckRenderBatchLimit(36);
    const SoftLight light;
    rlBegin(RL_TRIANGLES);
    for (const Face& face : faces)
    {
        const Vector3 middle = add(centre, scaled(face.normal));
        const Vector3 s = scaled(face.s);
        const Vector3 t = scaled(face.t);
        const Vector3 c0 = sub(sub(middle, s), t);
        const Vector3 c1 = sub(add(middle, s), t);
        const Vector3 c2 = add(add(middle, s), t);
        const Vector3 c3 = add(sub(middle, s), t);
        light.vertex(c0, face.normal, colour);
        light.vertex(c1, face.normal, colour);
        light.vertex(c2, face.normal, colour);
        light.vertex(c0, face.normal, colour);
        light.vertex(c2, face.normal, colour);
        light.vertex(c3, face.normal, colour);
    }
    rlEnd();
}

NoDepthWrites::NoDepthWrites()
{
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
}

NoDepthWrites::~NoDepthWrites()
{
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}

} // namespace ce::render
