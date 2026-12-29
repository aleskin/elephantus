# Пьедестал с кубком

Финиш: в конце уровня змея с попугаем запрыгивают на тумбу-пьедестал, слоник получает кубок
за суперпрыжок. Своего рисунка нет — рисуем в стиле и палитре Полины (`../style.md`), рисунок
слона — образец стиля.

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`). Пусто — только текст: с рисунком слона
модель рисует слона и лицо на предмете (пробный прогон 2026-12-13).

## Что делает в игре

- Конец уровня: пьедестал, на него надо запрыгнуть.
- Кубок — награда за самый эффектный прыжок.

## Что нужно от ИИ-художника

1. Пьедестал сбоку и спереди; отдельно кубок.
2. Простые формы: ступени, кубок из шара и ручек.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> A circus winner podium and a trophy cup, made of soft felt like a handmade toy.
> It is an object, not a character: no face, no eyes. A tall round podium with red and
> white stripes, gold top and a big yellow star on the front; next to it a shiny golden trophy cup
> with two round handles and a red ribbon. Show side view and front view of the podium and the cup
> on its own. Plain light background, no text.

## Кубки за рекорды

`assets/sprites/cup/` — золотой, серебряный и бронзовый (CEL-00169): это кубок `out/podium.jpg`,
перекрашенный программой, без ИИ; красный бант остался прежним. Левая ручка — зеркальная правая: на картинке
она касается подставки.
