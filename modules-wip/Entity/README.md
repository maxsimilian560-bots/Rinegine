# Entity (WIP)

Интегратор Graphics + Sound: сущность мира объединяет подсистемы через
компоненты. Порт концептов 0.2.2 (`entity`/`material`/`player`/`world`)
в новый стиль (CamelCase + namespaces, без std, LogPost).

## Состав

- `Transform`/`Bounds`/`Aabb` — преобразование и AABB-коллизии
  (`Penetration` — выталкивание по оси минимального проникновения).
- `Component` — базовый интерфейс (`Update`/`Sync`); `GraphicsComponent`
  (оборачивает `Graphics::Object`), `SoundComponent` (`Sound::SoundEntity`).
  Расширяемо: ИИ/физика/логика — новые наследники.
- `Entity` — сущность: transform + характеристики + коллизии + компоненты
  (владеет компонентами; объекты подсистем принадлежат сценам World).
- `World` — мир: владеет сущностями, `Graphics::Scene` и `Sound::AudioScene`
  владеют объектами подсистем. `Add`/`Remove`/`Update`/`Draw`,
  `Move`/`SetPos` с разрешением коллизий.
- `Material` — свойства поверхности (шейдер Graphics + tint/металлик/
  шероховатость), порт `RG_Material`.
- `Player` — контроллер: тело + камера `Graphics::Scene`, движение через
  World с коллизиями, синхронизация камеры (+ высота глаз).

## Сборка

```
rgctl -f linux-wkernel.rgset
rgctl -f linux-wgraphics.rgset
rgctl -f linux-wsound.rgset
rgctl -f linux-wentity.rgset
```

## Тесты и пример

```
tests/modules-wip/Entity/build.sh
tests/modules-wip/Entity/run_tests.sh     # 27 кейсов, headless
rgctl -f entity_world.rgset && ./entity_world
```

## Зависимости

WIP Graphics + WIP Sound + WIP Kernel. Entity — header-only модуль;
`Entity.cpp` — unity-TU библиотеки (Kernel подключается первым с
`RinegineLib`, затем Graphics/Sound в header-only режиме — без дублей
реализаций stb).