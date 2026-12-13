# Зрители в цирке

Зал полон зрителей (SPEC «Мир и графика», CEL-00107): семьи в стиле Полины и среди них её
персонажи. Образцы лиц и героев — её рисунки ниже. В игре зрители — плоские картонки на
трибунах, дальний мелкий фон. Общий стиль — `../style.md`.

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`):

- `original/faces.jpg`
- `original/rabbit_family.jpg`
- `original/girl_and_squirrel.jpg`
- `original/witch_girl_and_cat.jpg`

## Что делает в игре

- Сидят на трибунах за ареной, видно по пояс, смотрят на арену, хлопают.
- Видно, что это семья: дети, мамы, папы, бабушки, дедушки, братья.
- Вперемешку: рыжие с веснушками, блондины, брюнеты, азиаты, темнокожие.
- То тут, то там — её персонажи: девочка с белкой, девочка-ведьма с котом, кролики.

## Что нужно от ИИ-художника

1. Ряд семей, вид спереди по пояс — из такой картинки нарезаются картонки.
2. Каждый персонаж отдельно, не перекрывают друг друга.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> A row of happy circus spectators seen from the front, waist-up, sitting side by side, in the style
> of the attached child's drawings: round faces, big shiny eyes, rosy cheeks, simple hair. Several
> families, each clearly together: a red-haired freckled family, a blond family, a dark-haired
> family, an Asian family, a Black family; children with a dad, children with grandma and grandpa,
> brothers and sisters. Among them a few of the child's characters from the drawings: the girl with
> the squirrel, the little witch girl with her black cat and a rabbit. Everyone smiling or
> clapping, nobody overlapping, plain light background, no text.
