# Графическая интеграция — Doodle Jump Deluxe

Эта ветка подключает уже установленные в проекте ассеты. Сами marketplace-файлы не копируются в публичный GitHub-репозиторий.

## Ожидаемые пути в Content

### Manzanito

- Skeletal Mesh: /Game/Manzanito/SkeletalMeshes/SKM_Manzanito
- Physics Asset: /Game/Manzanito/Physics/PH_Manzanito
- Idle: /Game/Manzanito/Animations/AS_Idle
- Jump: /Game/Manzanito/Animations/AS_Jump
- Fall loop: /Game/Manzanito/Animations/AS_Fall_Loop
- Land: /Game/Manzanito/Animations/AS_Land
- Run: /Game/Manzanito/Animations/AS_Run_Fwd
- Walk: /Game/Manzanito/Animations/AS_Walk_Fwd
- Walk in place: /Game/Manzanito/Animations/AS_Walk_InPlace

Персонаж использует C++-переключение Animation Sequence в режиме Animation Single Node. Для первого прохода отдельный Animation Blueprint не требуется. Все последовательности должны быть связаны со скелетом модели Manzanito.

### Iceland Environment

- Верх платформы: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Plateus_01
- Скальное основание: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain

### GrassMat

- Экземпляр материала: /Game/GrassMat/Materials/IM_GrassMat_Inst1

## Что делает код

- Скорость по горизонтали ограничена 850 uu/s; ускорение управления увеличено, воздушное торможение сохранено.
- Manzanito подключается как Skeletal Mesh с предоставленными анимациями.
- Если Manzanito отсутствует, отображается простая сфера-заглушка.
- Платформа использует Iceland Plateau как верхнюю визуальную модель и Eroded Mountain как нижнюю скальную часть.
- GrassMat назначается первому слоту верхней модели, если материал найден.
- Тонкий overlap-триггер остаётся отдельным от визуальных мешей и расположен на верхней поверхности платформы.
- Если Iceland/GrassMat отсутствуют, код использует куб-заглушку и исходный материал меша.

## Проверка после Pull

1. Закрой Unreal Editor.
2. В Visual Studio выбери ветку feature/github-release-auto-updater и выполни Git → Получить, затем Git → Извлечь.
3. Пересобери проект и открой карту.
4. Проверь масштаб Manzanito: модель должна помещаться в капсулу и не проваливаться сквозь платформу.
5. Проверь последовательность Idle → Jump → Fall → Land.
6. Проверь приземление на верх площадки, прохождение снизу и отсутствие бокового отскока.
7. Проверь, что у платформы видна трава сверху и скальное основание снизу.

## Важно о Fab и GitHub

Файлы Fab остаются установленными локально и должны получаться каждым разработчиком через Fab в соответствии с лицензией набора. Не добавляй исходные marketplace .uasset, .uexp или .ubulk в публичный репозиторий, если лицензия прямо не разрешает их распространение.
