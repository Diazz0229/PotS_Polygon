# UMSP: персонаж, интеракции и combat

## Обнаружено

- Core Character/Controller Blueprint и `BP_TargetComponent`.
- Иерархия holdable actors: родительские, melee, ranged и throwable классы.
- Damage types для melee, projectile и explosion.
- Interaction UI и связанные presentation-ассеты.

## Не использовать как систему

- UMSP Character, Controller и их input/interaction runtime.
- Полную иерархию оружия как обязательную базу P0.

**Почему:** у POTS уже есть собственный Character и controller. P0 требует локальное предсказание и `RequestId`; чужая interaction/combat цепочка может владеть RPC и проверками иначе.

## Потенциально использовать

- Меш, анимации, звуки и эффекты удара для `Fists` и `Club`.
- Отдельные holdable meshes/attachments как референс для visual presentation оружия.
- `BP_TargetComponent` только после проверки: он может дать готовый target highlight, если не зависит от UMSP Character/Controller.
- Непривязанные damage type assets как контентные метки, если POTS damage tags сохраняются первичными.

## Использовать

Готовые анимационные, аудио- и VFX-ассеты, которые мигрируются без gameplay Blueprint-зависимостей. Это сокращает время на черновой feedback, но не заменяет POTS combat contract.

## Следующее действие

Для этапа 2 проверить в Editor один melee asset и `BP_TargetComponent`: parent class, referenced Blueprints, interfaces и input. При зависимости от core UMSP взять только mesh/montage/VFX.
