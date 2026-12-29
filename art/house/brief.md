# Дома на улице

Улица слоника (CEL-00027): за дорожками стоят дома, в половине из окон улыбаются зрители. Своего
рисунка дома у Полины пока нет (есть дерево-дом, `../tree_house/brief.md`) — рисуем в её стиле и
палитре (`../style.md`). Нарисует дом — он станет источником здесь.

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`). Пусто — только текст.

## Что нужно от ИИ-художника

1. Три разных дома в ряд, строго спереди, не касаются друг друга.
2. Большие пустые окна с ровным светлым стеклом: лица зрителей ставит игра.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> Three different little town houses standing in a row with wide gaps between them, made of soft felt
> like handmade toys, seen strictly from the front, flat, no perspective. They are objects, not
> characters: no faces, no eyes, no people. The first is warm red with a sunny yellow roof, the second
> sky blue with an orange roof, the third pink with a purple roof. Every house has a round-topped door
> at the bottom and exactly two very big square windows side by side above the door, with thick white
> frames and plain empty pale yellow glass without any bars. Plain light background, no text.

## Вырезать

`make art-cut OBJ=house ARGS="--height 640 --tolerance 60 --step 5 --floor 0.6 --shadow 40 --climb 0"`. Где
на картинках стёкла окон — `house_windows` в `render/minigames/circus/locations/street.cpp`; новые
картинки — новые числа.
