# UMSP: урон, NPC и AI

## Обнаружено

- Damage types: melee, projectile, explosion и связанные combat assets.
- Набор AI/animals/zombies Blueprint, Behavior Trees и Blackboard assets.
- NPC-подобные actors, анимации, звуки и effects.

## Не использовать как систему

- AI framework животных/зомби, Behavior Trees и их контроллеры в P0.
- UMSP damage pipeline как authoritative основу игрока/NPC.

**Почему:** P0 нужны два простых `BP_POTS_TestNPC` без AI и единый POTS `DamageRequest`/`DamageResult`. Полноценный AI framework — большая отдельная интеграция с непроверенными связями и не сокращает путь к стенду.

## Потенциально использовать

- Damage type assets как input для будущего отображения damage tags.
- Один подходящий NPC mesh/animation set как видимый dummy поверх POTS health component.
- Hit/death effects и звуки как presentation layer.

## Использовать

- Meshes, animation montages, hit/death VFX и audio для двух test NPC при миграции без gameplay dependencies.
- Простые corpse/loot visual assets, если они не содержат inventory logic.

## Следующее действие

На этапе 7 сначала сделать POTS test NPC как box/mesh и POTS corpse container. Затем разрешается заменить только его визуал UMSP-assets; AI, controllers и BT остаются вне P0.
