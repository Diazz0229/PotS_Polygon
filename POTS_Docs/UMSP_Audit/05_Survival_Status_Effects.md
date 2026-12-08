# UMSP: выживание, статусы и эффекты

## Обнаружено

- `BP_Player_ExperienceComponent`, `BP_PlayerComponent` и связанные player components.
- Environment-зоны температуры, газа и safe zone.
- Системы навыков, миссий и inventory, которые потенциально участвуют в статусах персонажа.

Отдельный универсальный UMSP survival-status component с прозрачным контрактом в inventory ассетов не подтверждён. Его нельзя подразумевать по названиям файлов.

## Не использовать как систему

- Не принимать UMSP player/experience components за основу POTS survival или buff architecture.
- Не переносить формулы, ownership или tick-политику без сравнения с таблицей Саши.

**Почему:** POTS нужно симулировать конкретные параметры и открыто показывать их в info-menu. До P0 геймплейно влияют лишь Health и Vigor. UMSP может содержать другие значения, темпы и связи с прогрессией.

## Потенциально использовать

- Level-authoring паттерны temperature/gas/safe zone как кандидаты для источников эффектов.
- UI presentation для статусов, если он не требует UMSP player component.
- Иконки, VFX и SFX эффектов для черновой observability.

## Использовать

Изолированные status icons, VFX и ambience как контент. Они могут ускорить draft UI и обратную связь, не вмешиваясь в симуляцию значений.

## Следующее действие

Сначала аудировать текущий POTS `BPC_StatusController` в Editor и сопоставить CSV/таблицу Саши с POTS Stat IDs. UMSP рассматривать только после этого, как источник авторинга volumes и presentation-assets.
