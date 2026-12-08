# UMSP: переиспользуемые content assets

## Обнаружено

В UMSP inventory видны крупные библиотеки готового контента: иконки, demo static meshes, audio, particles, weather materials, meshes оружия/предметов и UI assets.

## Использовать

- **Weather presentation:** rain, thunder, toxic-rain particles; ambience sounds; sky/fog materials; material parameter collection через POTS adapter.
- **Пиктограммы и UI:** item/status icons, рамки, временные slot decorations, если их можно использовать по лицензии.
- **Стенд:** static meshes, props, decals, particles, sound cues для читаемых зон `Lvl_SurvTesting`.
- **Предметы и NPC:** world meshes, montages, hit/death effects и audio, не содержащие gameplay Blueprint dependencies.

Это единственная категория, которую разумно мигрировать рано: она экономит художeственное/техническое время и не меняет POTS ownership данных.

## Потенциально использовать

- Widget Blueprints, если после открытия в Editor у них нет ссылок на UMSP controller/components.
- Blueprint actors, которые окажутся чистой presentation-оболочкой без RPC, inventory, AI или custom GameInstance.

## Не использовать как систему

- Любой content asset, который при миграции тянет UMSP runtime framework как обязательную зависимость. В таком случае вручную перенести только mesh, material, texture, sound или animation asset.

## Проверка перед переносом

1. Подтвердить, что лицензия UMSP и используемый Marketplace/EULA допускают использование ассета в POTS.
2. В Migration Report проверить весь dependency tree.
3. При переносе Blueprint открыть его и проверить parent, interfaces, components, event graphs и ссылки на core UMSP.
4. Указать источник UMSP в комментарии/реестре POTS для будущих обновлений и авторских атрибуций, если они нужны.
