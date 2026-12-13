# Задание: цирковой слоник

Главный герой мини-игры «Цирковой слоник». Как он выглядит — решает рисунок Полины
`../original/elephant.jpg` (описание — `../original/catalog.txt`). Общий стиль — `../style.md`.

## Что делает в игре (из SPEC.md)

- Стоит на арене; идёт на **двух задних ногах** (это цирк — так он впечатляет зрителей).
- Прыгает и крутит **сальтуху** вперёд и назад.
- Падает на четыре ноги, если ошибся.
- Камера сбоку, слоник идёт слева направо.

## Что нужно от ИИ-художника

1. **Лист персонажа** (turnaround): вид сбоку, спереди, сзади, три четверти — в стиле рисунка.
2. Поза для 3D: стоит на четырёх ногах, ноги и хобот отдельно от тела (так модель проще
   двигать кодом).
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> A circus elephant character sheet based on the attached child's drawing. Keep the child's
> design exactly: shapes, colours, proportions, face. Turn it into a friendly 3D toy-like
> character. Show side view, front view, back view and three-quarter view, standing on four
> legs, legs and trunk clearly separated from the body. Plain light background, no text.

_(Уточняется по рисунку: цвета, костюм, что у него на голове и т.п.)_

## Готовая модель

`assets/models/elephant.glb`, размеры и поворот — `assets/models/elephant.txt` (CEL-00067-02).
