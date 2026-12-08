# UMSP: предметы, инвентарь и UI

## Обнаружено

- `BP_MasterInventoryComponent`, `BP_PlayerInventoryComponent`, `BP_ChestInventoryComponent`.
- `BP_InventoryItem`, `BP_ItemSpawner`, inventory interfaces, item structs и DataTables.
- Виджеты `W_Inventory`, `W_Hotbar`, `W_ItemSlot`, `W_DragItem`, `W_Interaction`.
- Holdable hierarchy и item-oriented контент.

## Не использовать как систему

- UMSP inventory components и их replication/transaction flow.
- UMSP item runtime как источник правды для POTS inventory.

**Почему:** POTS уже имеет `FPOTSItemDefinition`, `FPOTSItemStack`, `UPOTSInventoryComponent`, `APOTSItemPickup`, `APOTSPlayerController` и P0-правила предсказания с `RequestId`. Миграция чужого inventory framework создаст две конкурирующие модели ownership и сетевых результатов.

## Потенциально использовать

- Структуру экранов и visual hierarchy `W_Inventory`, `W_Hotbar`, `W_ItemSlot`, `W_DragItem` как UX-референс.
- Иконки, world meshes и presentation-виджеты предметов.
- Форму UMSP DataTables как источник идей для авторинга определений, но не сами структуры без явного маппинга в POTS definitions.
- `BP_ItemSpawner` только как прототипный level-tool после замены типа предмета на POTS definition и удаления UMSP component-зависимостей.

## Использовать

- Автономные icons, meshes, material instances, звуки и UI-декорации, если их ссылки не тянут UMSP inventory Blueprint.
- Концептуальный wireframe inventory/hotbar как быстрый draft для Ани. Он не является готовым контрактом drag-and-drop.

## Следующее действие

На этапе 8 сначала собрать POTS API контейнеров, затем открыть UMSP `W_ItemSlot` и `W_DragItem`. Их можно адаптировать только как presentation layer поверх POTS inventory events, не наоборот.
