# Реестр систем POTS

## Назначение

**Аудитория:** Дима, Саша, Аня и Codex.  
**Владелец технической интеграции:** Дима.  
**Назначение:** один источник правды о публичных точках подключения, владении состоянием и степени готовности систем конструктора первого опыта.

Этот реестр не заменяет P0-политику или производственный план:

- сетевой контракт — `00_Priority_Component_Development_Policy.md`;
- порядок работ и результат P0 — `01_First_Experience_Constructor_Plan.md`.

## Как читать статусы

| Статус | Значение |
|---|---|
| **Работает как основа** | Есть используемая в проекте точка входа; расширять её можно после проверки нужного Blueprint-графа. |
| **Частичный срез** | Существует ограниченная часть будущей системы, но она не покрывает требования P0. |
| **Запланировано** | Система пока не создана; это не означает, что в проекте отсутствуют одноимённые старые ассеты. |
| **Требует Editor-аудита** | Файловая структура подтверждена, но внутренний Blueprint-граф не читался. |

## Текущая карта систем

| Система | Статус | Владелец runtime-состояния | Текущие публичные точки | Где находится | Следующий договорённый результат |
|---|---|---|---|---|---|
| Меню и host flow | Работает как основа | `BP_GameInstanceWithSettings` / menu widgets | Start Server, Exit; Steam invite flow уже подтверждён Димой | `Content/Blueprints/Core`, `Content/UI/MainMenu` | Добавить host setup и локальные настройки без server browser |
| Игровая карта | Работает как основа | Уровень/host сессии | `Lvl_SurvTesting` | `Content/Levels/Emelyanov/Lvl_SurvTesting` | Разметить стенд систем и добавить developer entry point |
| Игрок | Работает как основа | Pawn + `BP_POTS_PlController` | Базовое движение и прыжок работают по подтверждению Димы | `Content/Blueprints/Core/BP_POTS_Character_BASE`, `BP_POTS_PlController` | Добавить sprint/crouch/actions/state machine |
| Predicted pickup | Частичный срез | Server сериализует pickup; owner-only inventory на Pawn | `APOTSPlayerController::RequestPickup`, `APOTSItemPickup`, `UPOTSInventoryComponent` | `Source/POTS_Polygon/{Interaction,Inventory}` | Встроить в полный container/slot API этапа 8 |
| Инвентарь | Частичный срез | `UPOTSInventoryComponent` на Pawn | `AddPredictedItem`, `ResolvePredictedItem`, `GetDisplayQuantity` | `Source/POTS_Polygon/Inventory` | 5 hotbar, 10 backpack, 3 equipment slots, stack/weight/drag-drop |
| Выживание | Требует Editor-аудита | Не зафиксировано | Не зафиксировано | `Content/Blueprints/Components/SurvivalSystem` | Проверить существующие компоненты и собрать POTS runtime API/данные |
| Баффы/дебаффы | Запланировано | Будущий POTS status/effect component | Будущий `ApplyEffect`/`RemoveEffect` | Нет POTS API | Data-driven runtime instances и info-menu |
| Погода и время | Запланировано | Будущий world-state owner на host | Будущий weather/time Blueprint API | Нет POTS API | Прогноз, transition graph, cheat-menu и presentation hooks |
| Укрытия | Запланировано | Character shelter state + level volumes | Будущий query shelter profile | Нет POTS API | Матрица protection profile × threat type |
| Урон, Downed, Death | Запланировано | Server-сериализованное health/state | Будущий `DamageRequest`/state API | Нет POTS API | Friendly fire, NPC-box, revive, respawn и corpse container |
| UI основы | Работает как основа / требует Editor-аудита | Локальный клиент | `WB_StartMenu`, `WB_NetworkDebug` | `Content/UI` | Набор draft-виджетов с заменяемым визуалом |
| Input | Работает как основа | Local Player / Enhanced Input | `IA_Move`, `IA_Look`, `IA_Jump` | `Content/Input` | Actions для sprint/crouch/interact/emote/melee и rebind |

## Подтверждённые конфигурационные точки

Ниже перечислены факты, прочитанные из `Config/DefaultEngine.ini` и исходного кода, а не предполагаемые по именам ассетов.

- Editor Startup Map и Server Default Map: `/Game/Levels/Emelyanov/Lvl_SurvTesting`.
- Game Default Map: `/Game/Levels/L_MainMenu`.
- Project GameInstance: `BP_GameInstanceWithSettings`.
- Глобальный GameMode в конфиге: `BP_FirstPersonGameMode`. Дима сообщил, что `Lvl_SurvTesting` использует `BP_FirstPersonGameMode`, `BP_POTS_PlController`, `BP_GameStateBase` и `BP_PlState`; map override следует подтверждать только открытием World Settings в Editor.
- `APOTSItemPickup` реплицирует `ItemId`, `Quantity` и consumed state. `UPOTSInventoryComponent` реплицирует authoritative item list только владельцу. `APOTSPlayerController` создаёт `RequestId`, скрывает pickup локально, отправляет RPC и откатывает presentation при отказе.

## Важная граница текущего инвентарного среза

Текущая реализация pickup **не является системой инвентаря P0**. В ней ещё отсутствуют definitions с equipment tags, ограничения stack size, containers/slots, carry weight, drag-and-drop, use actions, corpse/loot containers и обработка всех операций перемещения. Не подключать к ней новый UI как к финальному API до завершения этапа 8.

## Правило обновления

При создании или изменении системы обновить одну строку в реестре: статус, owner runtime-state, публичные Blueprint/C++ точки, данные и ближайший результат. Если система возникла вне плана, добавить её до того, как другая система начнёт от неё зависеть.
