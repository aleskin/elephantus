# Еда на улице

Улица слоника (CEL-00027): бананы, фрукты и бургеры лежат на дорожках и висят над ними, слоник их ест.
Своего рисунка нет — рисуем в стиле и палитре Полины (`../style.md`).

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`). Пусто — только текст.

## Что нужно от ИИ-художника

1. Банан, яблоко и бургер в ряд, не касаются друг друга.
2. Узнаются с первого взгляда, когда на экране они маленькие.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> Three separate toy foods in a row with wide gaps between them, made of soft felt like handmade
> toys: a bunch of two yellow bananas, a round red apple with a green leaf, a big round burger with a bun,
> green salad, cheese and a patty. They are objects, not characters: no faces, no eyes. Simple
> chunky shapes. Plain light background, no text.

## Вырезать

`make art-cut OBJ=food ARGS="--height 256 --tolerance 60 --step 5 --floor 0.6 --shadow 75 --climb 0"`. По
порядку: банан, яблоко, бургер.
