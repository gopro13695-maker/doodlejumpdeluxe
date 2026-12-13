# Графическая интеграция — Doodle Jump Deluxe

Эта версия разделяет игровую геометрию и дальнее окружение. Исходные Fab-файлы не копируются в публичный GitHub-репозиторий.

## Персонаж Manzanito

- Skeletal Mesh: /Game/Manzanito/SkeletalMeshes/SKM_Manzanito
- Physics Asset: /Game/Manzanito/Physics/PH_Manzanito
- Idle: /Game/Manzanito/Animations/AS_Idle
- Jump: /Game/Manzanito/Animations/AS_Jump
- Fall loop: /Game/Manzanito/Animations/AS_Fall_Loop
- Land: /Game/Manzanito/Animations/AS_Land
- Run: /Game/Manzanito/Animations/AS_Run_Fwd
- Walk: /Game/Manzanito/Animations/AS_Walk_Fwd
- Walk in place: /Game/Manzanito/Animations/AS_Walk_InPlace

Персонаж использует Animation Sequence в режиме Animation Single Node. Отдельный Animation Blueprint для этой схемы не требуется. Последовательности должны быть совместимы со скелетом модели Manzanito.

## Игровые платформы — отдельно

- Игровая плитка снова использует исходный /Engine/BasicShapes/Cube.
- PlatformBase сохраняет старую тонкую верхнюю overlap-зону.
- Визуальный куб не блокирует движение.
- Камни и GrassMat не назначаются игровым плиткам.
- Пружинная площадка использует исходную высоту пружины, рассчитанную относительно старого куба.

## Дальнее окружение — отдельный актор

ASkyIslandBackdrop создаётся один раз из WorldGenerator, а не один раз на каждую платформу.

Используемые ассеты Iceland Environment:

- Верхушки больших декоративных островов: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Plateus_01
- Скальные основания: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain
- Дальний горный слой: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Mountain_02

Материал GrassMat используется только на больших декоративных верхушках:

- /Game/GrassMat/Materials/IM_GrassMat_Inst1

Декоративные острова используют Hierarchical Instanced Static Mesh, не имеют коллизии и следуют за вертикальным прогрессом игрока для эффекта дальнего параллакса. Они не влияют на приземление и генерацию игровых платформ.

## Небо и атмосфера

Если соответствующих акторов ещё нет на уровне, код создаёт:

- Sky Atmosphere;
- Directional Light с Atmosphere Sun Light;
- Volumetric Cloud с engine-материалом /Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst;
- Sky Light с real-time capture;
- Exponential Height Fog для дальней дымки.

Уже размещённые на карте sky/light/fog actors не заменяются. При наличии существующего Directional Light ему включается роль Atmosphere Sun Light только в том случае, если на уровне ещё нет такого источника.

## Проверка после получения изменений

1. Закрой Unreal Editor.
2. В Visual Studio выбери feature/github-release-auto-updater, затем выполни Git → Получить и Git → Извлечь.
3. Собери проект в конфигурации Development / Win64 и открой редактор через F5.
4. Запусти игровую карту.
5. Убедись, что маленькие платформы остались простыми плитками, а большие острова находятся отдельно, на дальнем плане.
6. Проверь, что видны небо, облачный слой и атмосферная дымка.
7. Проверь, что механика прохождения снизу, приземления сверху и отскока осталась прежней.
8. Проверь масштаб Manzanito и переходы Idle → Jump → Fall → Land.

## Важно о Fab и GitHub

В репозитории есть C++-код и документация, но нет бинарных исходных пакетов Fab и локальной карты Content. Ассеты должны быть установлены через Fab в проекте по указанным путям. Не добавляй marketplace .uasset, .uexp и .ubulk в публичный репозиторий, если лицензия прямо не разрешает их распространение.

Кодовая интеграция ещё должна пройти локальную компиляцию и визуальную проверку внутри Unreal Engine 5.9; GitHub сам по себе не подтверждает результат рендеринга в редакторе.
