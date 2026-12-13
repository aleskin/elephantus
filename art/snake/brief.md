# Змея

Героиня мини-игры «Змея и попугай» вместе с попугаем. Как выглядит — рисунок Полины
`../original/snake_and_parrot.jpg` (описание — `../original/catalog.txt`).
Общий стиль — `../style.md`.

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`):

- `original/snake_and_parrot.jpg`

## Что делает в игре

- На старте свёрнута клубком-пирамидкой; нажали A — вытягивается, попугай садится ей на спину.
- Ползёт слева направо, по спине бежит горбик; «вниз» — прижалась к земле, горбик пропал.
- Попугай поднимает её в воздух — висит под ним.
- Ударилась — своя грусть и досада.

## Что нужно от ИИ-художника

1. Лист персонажа: вид сбоку (главный), сверху, спереди, клубок-пирамидка.
2. Простое длинное тело из нескольких толстых сегментов — так модель гнётся кодом.
3. Ровный однотонный фон, без попугая.

## Prompt (English, for the AI artist)

> A long green snake character sheet based on the snake in the attached child's drawing (ignore the
> parrot and the handwriting). Keep the child's design: grass-green body coloured with pencil
> strokes, one big round black eye, red forked tongue, round head. Show the side view crawling with
> a small hump on the back, a top view, a front view and the snake coiled into a pyramid. Chunky
> round body made of a few thick segments. No parrot, plain light background, no text.
