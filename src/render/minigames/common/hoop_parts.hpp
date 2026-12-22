#pragma once

namespace ce::render
{

// The circus hoop from the picture Polina chose (CEL-00115), inside BeginMode3D. The elephant
// saltos through it, the parrot carries the snake through it.

// The ring across the path (in the y-z plane): centre at height `cy`, radius `r`, at `x`.
void draw_circus_ring(float x, float cy, float r);
// The green pole behind the ring that holds it, on a grey felt stone.
void draw_ring_pole(float x, float cy, float r);
// The ring on its pole on the stage line, with its shadow (CEL-00133).
void draw_ring_on_stand(float x, float cy, float r);

} // namespace ce::render
