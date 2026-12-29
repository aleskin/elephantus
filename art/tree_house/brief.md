# Дерево-дом

С рисунка Полины `original/girl_and_squirrel.jpg`: огромное дерево с окошками в кроне. На улице слоника
(CEL-00027) оно стоит между домами, из окон тоже выглядывают зрители.

## Source

- original/girl_and_squirrel.jpg

## Что нужно от ИИ-художника

1. Только дерево, строго спереди: толстый коричневый ствол с дуплом, круглая оранжевая крона.
2. Пустые окна с ровным светлым стеклом: лица зрителей ставит игра.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> Only the tree house from the left side of the child's drawing: a thick brown trunk with an oval hollow
> and a huge round orange and red crown with little windows in it. Do not draw the girl, the
> squirrel, the flower, the stars, the sky, the ground or the black round thing. One whole tree seen strictly
> from the front, flat, no perspective. It is an object: no face, no eyes, no people. In the crown exactly
> three big square windows with thick brown frames and plain empty pale yellow glass without any bars.
> Plain light background, no text.

## Вырезать

`make art-cut OBJ=tree_house ARGS="--height 800"`. Стёкла окон — `tree_windows` в
`render/minigames/circus/locations/street.cpp`.
