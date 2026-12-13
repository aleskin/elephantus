# Арена внутри шатра

Фон обеих мини-игр: арена цирка, вид сбоку из зала. Шатёр бело-красный (SPEC «Мир и
графика»). Своего рисунка нет — стиль и палитра Полины (`../style.md`), стиль задают правила из
`style.md`, без рисунка. Зрители — отдельный объект (`../audience/`).

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`). Пусто — только текст: с рисунком слона
модель рисует слона и лицо на предмете (пробный прогон 2026-12-13).

## Что делает в игре

- Камера сбоку, герой идёт слева направо по арене.
- Сзади — трибуны со зрителями, над ними купол шатра.

## Что нужно от ИИ-художника

1. Широкий вид сбоку: пол арены, бортик, пустые трибуны, купол.
2. Простые крупные формы — фон собирается из частей.
3. Без зрителей и героев.

## Prompt (English, for the AI artist)

> The inside of a circus tent seen from the side, made of soft felt like a
> handmade toy. Only the place: no people, no animals, no faces. Sandy orange arena floor, a low
> red ring curb with yellow stars, empty wooden benches rising behind it, and the tent dome with
> big red and white stripes, little flags and warm spotlights. Wide view, no people, no animals,
> no text.
