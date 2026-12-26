#pragma once

#include <raylib.h>

// Colours used in more than one place. A colour of one thing only stays next to that thing.
namespace ce::render::palette
{

// Polina's felt circus (art/style.md).
inline constexpr Color red{226, 50, 43, 255};
inline constexpr Color white{251, 248, 240, 255};
inline constexpr Color yellow{244, 210, 60, 255};
inline constexpr Color star{250, 214, 60, 255};
inline constexpr Color green{109, 190, 69, 255};
inline constexpr Color blue{63, 167, 214, 255};
inline constexpr Color pink{242, 160, 180, 255};
inline constexpr Color tear{120, 190, 255, 255};
// Above the tent wall: the dark top of the tent.
inline constexpr Color tent_top{70, 24, 30, 255};

// Screens around the mini-games.
inline constexpr Color gold{250, 204, 80, 255};
inline constexpr Color gold_shadow{120, 40, 40, 255};
inline constexpr Color dark_text{20, 20, 30, 255};
inline constexpr Color text{230, 230, 240, 255};
inline constexpr Color bright_text{240, 240, 250, 255};
inline constexpr Color item{200, 200, 215, 255};
inline constexpr Color hint{150, 150, 170, 255};
inline constexpr Color menu_top{30, 34, 60, 255};
inline constexpr Color menu_bottom{12, 12, 24, 255};
inline constexpr Color show_top{40, 30, 70, 255};
inline constexpr Color show_bottom{10, 8, 20, 255};

} // namespace ce::render::palette
