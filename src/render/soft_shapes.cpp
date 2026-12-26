#include "render/soft_shapes.hpp"

#include <rlgl.h>

#include <algorithm>
#include <array>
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

// One picture of felt covers this many metres.
constexpr float cloth_size = 0.7f;
unsigned int cloth_texture = 0; // 0 - none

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

void SoftLight::vertex(Vector3 point, Vector3 normal, Color colour, Vector2 cloth) const
{
    const Vector3 world = unit(add(add(times(normal_x_, normal.x), times(normal_y_, normal.y)),
                                   times(normal_z_, normal.z)));
    const Color shade = lit(colour, world, point);
    rlColor4ub(shade.r, shade.g, shade.b, shade.a);
    rlTexCoord2f(cloth.x / cloth_size, cloth.y / cloth_size);
    rlVertex3f(point.x, point.y, point.z);
}

FeltCloth::FeltCloth(SpriteSet& felt)
{
    const std::vector<Texture2D>& pictures = felt.textures();
    if (!pictures.empty())
    {
        SetTextureWrap(pictures.front(), TEXTURE_WRAP_MIRROR_REPEAT);
        cloth_texture = pictures.front().id;
    }
}

FeltCloth::~FeltCloth()
{
    cloth_texture = 0;
}

SoftTriangles::SoftTriangles(int vertices)
{
    rlCheckRenderBatchLimit(vertices);
    rlSetTexture(cloth_texture != 0 ? cloth_texture : rlGetTextureIdDefault());
    rlBegin(RL_TRIANGLES);
}

SoftTriangles::~SoftTriangles()
{
    rlEnd();
    rlSetTexture(rlGetTextureIdDefault());
}

void soft_sphere(Vector3 centre, float radius, Color colour, int slices)
{
    const int rings = std::max(3, slices / 2);
    slices = std::max(3, slices);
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
    // Laid over the sphere from the front.
    const auto put = [&](Vector3 n)
    {
        light.vertex(add(centre, times(n, radius)), n, colour,
                     Vector2{(n.x + n.z) * radius, n.y * radius});
    };
    const SoftTriangles triangles(rings * slices * 6);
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
    const SoftLight light;
    const auto angle = [&](int slice)
    {
        return 2.0f * std::numbers::pi_v<float> * static_cast<float>(slice) /
               static_cast<float>(slices);
    };
    const float around_cloth = std::max(bottom_radius, top_radius);
    const SoftTriangles triangles(slices * 12);
    for (int slice = 0; slice < slices; ++slice)
    {
        const Vector2 low0{angle(slice) * around_cloth, 0.0f};
        const Vector2 low1{angle(slice + 1) * around_cloth, 0.0f};
        const Vector2 high0{low0.x, length};
        const Vector2 high1{low1.x, length};
        const auto cap = [](Vector3 out, float radius)
        {
            return Vector2{(out.x + out.y) * radius, out.z * radius};
        };
        const Vector3 out0 = around(across, side, angle(slice));
        const Vector3 out1 = around(across, side, angle(slice + 1));
        const Vector3 n0 = unit(add(out0, times(along, slope)));
        const Vector3 n1 = unit(add(out1, times(along, slope)));
        const Vector3 b0 = add(bottom, times(out0, bottom_radius));
        const Vector3 b1 = add(bottom, times(out1, bottom_radius));
        const Vector3 t0 = add(top, times(out0, top_radius));
        const Vector3 t1 = add(top, times(out1, top_radius));
        light.vertex(b0, n0, colour, low0);
        light.vertex(b1, n1, colour, low1);
        light.vertex(t1, n1, colour, high1);
        light.vertex(b0, n0, colour, low0);
        light.vertex(t1, n1, colour, high1);
        light.vertex(t0, n0, colour, high0);
        if (top_radius > 0.0f)
        {
            light.vertex(top, along, colour, Vector2{});
            light.vertex(t0, along, colour, cap(out0, top_radius));
            light.vertex(t1, along, colour, cap(out1, top_radius));
        }
        if (bottom_radius > 0.0f)
        {
            const Vector3 down = times(along, -1.0f);
            light.vertex(bottom, down, colour, Vector2{});
            light.vertex(b1, down, colour, cap(out1, bottom_radius));
            light.vertex(b0, down, colour, cap(out0, bottom_radius));
        }
    }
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
    const SoftLight light;
    const SoftTriangles triangles(36);
    for (const Face& face : faces)
    {
        const Vector3 middle = add(centre, scaled(face.normal));
        const Vector3 s = scaled(face.s);
        const Vector3 t = scaled(face.t);
        const Vector3 c0 = sub(sub(middle, s), t);
        const Vector3 c1 = sub(add(middle, s), t);
        const Vector3 c2 = add(add(middle, s), t);
        const Vector3 c3 = add(sub(middle, s), t);
        const auto put = [&](Vector3 c)
        {
            light.vertex(c, face.normal, colour, Vector2{dot(c, face.s), dot(c, face.t)});
        };
        put(c0);
        put(c1);
        put(c2);
        put(c0);
        put(c2);
        put(c3);
    }
}

void soft_cushion(Vector3 centre, Vector3 size, float bulge, Color colour)
{
    constexpr int rows = 6;
    struct Side
    {
        Vector3 out;
        Vector3 along; // to the right, seen from outside
    };
    constexpr std::array<Side, 4> sides{{{{0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}},
                                         {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}},
                                         {{0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}},
                                         {{-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}}};
    const SoftLight light;
    const auto point = [&](const Side& side, float end, float row)
    {
        const float out = bulge * std::cos(row * std::numbers::pi_v<float> / 2.0f);
        const float reach =
            std::fabs(side.out.x) * size.x / 2.0f + std::fabs(side.out.z) * size.z / 2.0f + out;
        const float wide =
            std::fabs(side.along.x) * size.x / 2.0f + std::fabs(side.along.z) * size.z / 2.0f + out;
        return add(add(centre, Vector3{0.0f, row * size.y / 2.0f, 0.0f}),
                   add(times(side.out, reach), times(side.along, end * wide)));
    };
    const SoftTriangles triangles((4 * rows + 2) * 6);
    for (const Side& side : sides)
    {
        const auto put = [&](float end, float row)
        {
            const float lean = row * 1.1f;
            const Vector3 normal =
                unit(add(times(side.out, std::cos(lean)), Vector3{0.0f, std::sin(lean), 0.0f}));
            const Vector3 p = point(side, end, row);
            light.vertex(p, normal, colour, Vector2{dot(p, side.along), p.y});
        };
        for (int i = 0; i < rows; ++i)
        {
            const float low = 2.0f * static_cast<float>(i) / rows - 1.0f;
            const float high = 2.0f * static_cast<float>(i + 1) / rows - 1.0f;
            put(-1.0f, low);
            put(1.0f, low);
            put(1.0f, high);
            put(-1.0f, low);
            put(1.0f, high);
            put(-1.0f, high);
        }
    }
    for (const float up : {1.0f, -1.0f})
    {
        const auto put = [&](float x, float z)
        {
            const Vector3 p{centre.x + x * size.x / 2.0f, centre.y + up * size.y / 2.0f,
                            centre.z + z * size.z / 2.0f};
            light.vertex(p, Vector3{0.0f, up, 0.0f}, colour, Vector2{p.x, p.z});
        };
        put(-1.0f, up);
        put(1.0f, up);
        put(1.0f, -up);
        put(-1.0f, up);
        put(1.0f, -up);
        put(-1.0f, -up);
    }
}

void soft_stitches(Vector3 from, Vector3 to, Vector3 normal, Color thread)
{
    constexpr float stitch = 0.075f;
    constexpr float step = 0.13f;
    constexpr float thick = 0.022f;
    constexpr float above = 0.006f;
    const Vector3 way = sub(to, from);
    const float length = std::sqrt(dot(way, way));
    const int count = std::max(1, static_cast<int>(length / step));
    const Vector3 along = unit(way);
    const Vector3 half = times(along, stitch / 2.0f);
    const Vector3 side = times(unit(cross(normal, along)), thick / 2.0f);
    const SoftLight light;
    const SoftTriangles triangles(count * 6);
    for (int i = 0; i < count; ++i)
    {
        const float at = length * (static_cast<float>(i) + 0.5f) / static_cast<float>(count);
        const Vector3 middle = add(add(from, times(along, at)), times(normal, above));
        const auto put = [&](float a, float b)
        {
            light.vertex(add(middle, add(times(half, a), times(side, b))), normal, thread, {});
        };
        put(-1.0f, -1.0f);
        put(1.0f, -1.0f);
        put(1.0f, 1.0f);
        put(-1.0f, -1.0f);
        put(1.0f, 1.0f);
        put(-1.0f, 1.0f);
    }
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
