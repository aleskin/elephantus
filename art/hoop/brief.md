# Обруч на стойке

Главное препятствие слоника и кольцо у змеи с попугаем. Своего рисунка нет — рисуем в
стиле и палитре Полины (`../style.md`), стиль задают правила из `style.md`, без рисунка. Цирк бело-красный
(SPEC «Мир и графика»).

## Source

Рисунки, которые уходят ИИ-художнику (пути от `art/`). Пусто — только текст: с рисунком слона
модель рисует слона и лицо на предмете (пробный прогон 2026-12-13).

## Что делает в игре

- Слоник на двух ногах с сальтухой перепрыгивает обруч и не задевает его.
- Вид у обруча разный, правило одно: «на стойке», «на тумбе» (`drum`), с пёрышком.
- Камера сбоку: кольцо стоит поперёк пути.

## Что нужно от ИИ-художника

1. Вид сбоку (главный), спереди, три четверти.
2. Кольцо, стойка, подставка — отдельными простыми частями.
3. Ровный однотонный фон.

## Prompt (English, for the AI artist)

> A circus hoop on a stand, made of soft felt like a handmade toy. It is an object, not a
> character: no face, no eyes. A hollow open ring, empty in the middle so an elephant can jump
> through it; the ring is thick and round, wrapped in red and white stripes with small yellow
> stars, on a straight post with a round heavy base. Show side view, front view and
> three-quarter view. Plain light background, no text.
