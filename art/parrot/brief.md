# Попугай

Герой мини-игры «Змея и попугай» вместе со змеёй. Как выглядит — рисунок Полины
`../original/snake_and_parrot.jpg` (описание — `../original/catalog.txt`).
Общий стиль — `../style.md`.

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`):

- `original/snake_and_parrot.jpg`

## Что делает в игре

- На старте сидит на жёрдочке; нажали A — слетает змее на спину.
- «Вверх» — расправил крылья, ещё «вверх» — взлетел и поднял змею; «вниз» — присел.
- Ударился — своя грусть и досада; отпустили A — падает со змеи.

## Что нужно от ИИ-художника

1. Лист персонажа: вид сбоку сидя (главный), сбоку с расправленными крыльями, спереди, сзади.
2. Крылья, клюв, хвост и лапы — отдельными простыми частями (их двигает код).
3. Ровный однотонный фон, без змеи.

## Prompt (English, for the AI artist)

> A parrot character sheet based on the parrot in the attached child's drawing (ignore the snake and
> the handwriting). Keep the child's design: pinkish-red body, yellow hooked beak, round black eye,
> a blue spot on the wing, long pink tail. Show side view sitting, side view with wings spread wide,
> front view and back view. Wings, beak, tail and feet are simple separate parts. No snake, plain
> light background, no text.
