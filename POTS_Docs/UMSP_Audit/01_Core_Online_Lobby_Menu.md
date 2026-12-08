# UMSP: Core, Online, Lobby и Menu

## Обнаружено

- `BP_GameInstance_UMSP`, `SurvivalGamemode`, `BP_PlayerController`, `ThirdPersonCharacter` и связанные core Blueprint.
- `BP_OnlineComponent`, online interfaces и собственный lobby flow.
- Lobby widgets, включая экран настроек и invite-oriented UI.
- В конфигурации UMSP найден отдельный Steam setup c `SteamDevAppId=480`; Advanced Sessions в этом проекте отключен.

## Не использовать как систему

- `BP_GameInstance_UMSP`, GameMode, PlayerController и Character как основу POTS.
- UMSP online/session/lobby runtime и его Steam-конфигурацию.

**Почему:** POTS уже использует Advanced Sessions и подтверждённый Steam invite flow. Замена core-цепочки принесёт другой ownership сессии, риск дублирования конфигурации и конфликт с существующими `BP_FirstPersonGameMode`, `BP_POTS_PlController` и Pawn.

## Потенциально использовать

- Отдельные UMG layout-паттерны lobby/settings и локальные визуальные элементы.
- Не-зависимые тексты, иконки, звуки навигации и анимации кнопок.

**Условие:** виджет не должен требовать `BP_GameInstance_UMSP`, `BP_OnlineComponent` или его controller API. Его публичные действия адаптируются к API POTS: `Host`, `OpenSettings`, `Apply`, `Cancel`, `SteamInvite`.

## Использовать

Ничего из runtime-системы. Это намеренное решение: потенциальная экономия на готовом меню меньше цены миграции другого сетевого фундамента.

## Следующее действие

Когда начнётся этап 1, открыть только UMSP settings/lobby widgets в Editor и отобрать визуальные ассеты без Blueprint-зависимостей. Не мигрировать `GameInstance`, `OnlineComponent` или их Data Assets.
