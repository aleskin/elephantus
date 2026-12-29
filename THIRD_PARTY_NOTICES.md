# Third-party notices

Elephantus itself is under the MIT license (`LICENSE`). The game is built with the code and the
font below; their licenses allow use, change and redistribution, including in this game.

## Linked into the game

### raylib 6.2 — zlib/libpng license

Copyright (c) 2013-2026 Ramon Santamaria (@raysan5). https://github.com/raysan5/raylib

> This software is provided "as-is", without any express or implied warranty. In no event will the
> authors be held liable for any damages arising from the use of this software.
>
> Permission is granted to anyone to use this software for any purpose, including commercial
> applications, and to alter it and redistribute it freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not claim that you wrote the
>    original software. If you use this software in a product, an acknowledgment in the product
>    documentation would be appreciated but is not required.
> 2. Altered source versions must be plainly marked as such, and must not be misrepresented as
>    being the original software.
> 3. This notice may not be removed or altered from any source distribution.

raylib comes with these libraries (in `src/external/` of raylib):

| Library | License | Copyright |
|---|---|---|
| GLFW | zlib/libpng | (c) 2002-2006 Marcus Geelnard, (c) 2006-2019 Camilla Löwy |
| RGFW, rprand, rltexgpu | zlib/libpng | see the files |
| miniaudio, dr_wav, dr_mp3, dr_flac | public domain or MIT-0 | David Reid |
| stb_image, stb_image_write, stb_image_resize2, stb_truetype, stb_rect_pack, stb_perlin, stb_vorbis | public domain or MIT | Sean Barrett |
| sdefl, sinfl | public domain or MIT | Micha Mettke |
| jar_mod, jar_xm | public domain / WTFPL | Joshua Reisenauer, libxm authors |
| cgltf | MIT | (c) 2018-2021 Johannes Kuhlmann |
| par_shapes | MIT | (c) 2019 Philip Rideout |
| m3d | MIT | (c) 2020 bzt (bztsrc@gitlab) |
| tinyobj_loader_c | MIT | (c) 2016-2019 Syoyo Fujita and many contributors |
| vox_loader | MIT | (c) 2021 Johann Nadalutti |
| qoi | MIT | (c) 2021 Dominic Szablewski |
| qoa | MIT | (c) 2023 Dominic Szablewski |
| rlsw | MIT | (c) 2025-2026 Le Juez Victor (@Bigfoot71) |
| glad | MIT-style (Khronos) | (c) 2008-2018 The Khronos Group Inc. |

The MIT license of the libraries above (each with its own copyright line):

> Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
> associated documentation files (the "Software"), to deal in the Software without restriction,
> including without limitation the rights to use, copy, modify, merge, publish, distribute,
> sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
> furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all copies or
> substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
> NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
> NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
> DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT
> OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## Font

`assets/fonts/Nunito-ExtraBold.ttf` — Copyright 2014 The Nunito Project Authors
(https://github.com/googlefonts/nunito), SIL Open Font License 1.1, full text in
`assets/fonts/OFL.txt`.

## Music

`title`, `march`, `snake`, `clown` and `street` in `assets/sounds/music/` are played with the samples of the Fluid (R3) General MIDI SoundFont,
Copyright (c) 2000-2002, 2008 Frank Wen, MIT license. The sound font itself is not in the game.

`milk_happy`, `friend_happy`, `primakov_jazz`, `spring_calm`, `worker_mystery`, `cannibal_dance` and
`jester_punk` in the same folder are songs of the band Mando. All rights stay with their authors; the
songs are here to be played in this game and are **not** under the MIT license.

## Tests only (not in the game)

GoogleTest — BSD 3-Clause, Copyright 2008 Google Inc. https://github.com/google/googletest
