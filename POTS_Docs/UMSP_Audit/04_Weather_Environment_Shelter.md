# UMSP: погода, окружение и укрытия

## Обнаружено

- `BP_MultiplayerDynamicWeatherManager`, `BI_MultiplayerDynamicWeatherSystem`, `DT_Weather`.
- Weather structs: Sky, Fog, Sun, Wind, Weather и связанные definition-ассеты.
- `MPC_DynamicWeatherSystem`, материалы, rain/toxic rain/thunder particles и ambience content.
- `BP_TemperatureZone`, `BP_GasSource`, `BP_SafeZone`.

## Не использовать как систему

- `BP_MultiplayerDynamicWeatherManager` как authoritative manager погоды POTS.
- Готовую UMSP логику temperature/gas/safe zones как источник расчётов P0.

**Почему:** P0 требует цепочку прогноза, вероятностный weather shift, host/dev cheat-menu и data-driven переходы. Глобальный manager UMSP владеет другим world state и не доказывает совместимость с этим контрактом.

## Потенциально использовать

- `DT_Weather` и weather structs как референс для полей presentation-настроек (sky, fog, sun, wind, audio, VFX).
- `BP_TemperatureZone`, `BP_GasSource`, `BP_SafeZone` как образцы level authoring после полного аудита зависимостей.
- Материалы и material parameter collection через POTS adapter, который получает только текущую `WeatherDefinition` и normalized transition alpha.

## Использовать

- Weather presentation content: rain/thunder/toxic-rain particles, ambience sounds, sky/fog materials, `MPC_DynamicWeatherSystem` при условии, что POTS единолично записывает его параметры.
- Изолированные environment meshes/decals для стенда.

Это самый перспективный источник визуальной экономии времени: POTS сохраняет свою simulation/forecast логику, а UMSP даёт готовую presentation-библиотеку.

## Следующее действие

На этапе 5 мигрировать сначала один rain ambience+VFX набор и подключить его к тестовой POTS weather definition. Затем отдельно проверить `DT_Weather` и `BP_TemperatureZone`; не переносить manager до проверки графов и ownership.
