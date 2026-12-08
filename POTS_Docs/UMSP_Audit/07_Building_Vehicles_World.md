# UMSP: строительство, транспорт и world systems

## Обнаружено

- Система building/ghost placement/construction.
- Vehicles, включая Chaos Vehicles зависимости в проекте UMSP.
- Различные world interaction и environmental assets.

## Не использовать как систему

- Строительство, placement ghosts, construction runtime и vehicle framework в P0.
- Их input, inventory и session dependencies.

**Почему:** ни строительство, ни транспорт не требуются для первого стенда. Их сетевые действия попадают под P0-политику, но реализация должна быть спроектирована позже вокруг POTS transaction API, а не импортирована как зависимый framework.

## Потенциально использовать

- Изолированные статические меши, пропсы, FX и материалы для комнат/зон стенда.
- Отдельные строительные preview materials как визуальный референс для будущего placement feedback.

## Использовать

- Environment content, который не требует UMSP Blueprints: static meshes, material instances, decals, audio и particles. Это напрямую ускоряет сборку читаемых тестовых зон.

## Следующее действие

Не импортировать gameplay Blueprints. Когда Дима строит стенд, отбирать нужный environment content по одному набору и проверять миграционные зависимости до переноса.
