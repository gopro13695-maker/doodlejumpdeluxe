# Doodle Jump Deluxe — графика по референсу

Целевой стиль: Premium Stylized Realism. Вдохновение: парящие острова с густой травой, округлой многослойной каменной основой, высокими руинами, облачным морем и тёплым боковым солнцем.

## Игровые островки

Каждая игровая платформа создаётся как процедурная модель из трёх material sections:

1. **Rock body** — округлая, слегка асимметричная каменная основа с несколькими слоями профиля, UV-развёрткой и текстурой камня из Iceland Environment.
2. **Turf cap** — неровная верхняя поверхность отдельной секцией, материал /Game/GrassMat/Materials/IM_GrassMat_Inst1.
3. **Grass blades** — отдельная геометрия травинок, а не только зелёный материал на плоскости.

Габариты игровой платформы — примерно 252 × 160 см по внешнему контуру. Декоративная геометрия не имеет коллизии.

LandingTrigger — отдельная тонкая overlap-зона возле верхней поверхности. Она игнорирует все каналы кроме Pawn и срабатывает только при движении персонажа вниз. Это сохраняет прохождение снизу вверх и отскок при посадке.

## Пружина и монеты

- Пружина имеет процедурную спиральную геометрию, отдельную верхнюю площадку и собственную высоту триггера.
- Монета сохраняет вращение, получает лицевой рельеф и ищет подходящий материал Gold/Coin/Bronze/Brass/Metal среди установленных ресурсов. При отсутствии gold-материала используется metal fallback.

## Фоновая сцена

ASkyIslandBackdrop создаётся один раз при старте игры.

- Шесть крупных декоративных островов с тем же трёхслойным мешем, но увеличенными размерами.
- Дальние каменные башни с поясами, разрушенными зубцами и несколькими силуэтами ветряков.
- Все декорации не участвуют в коллизиях и не влияют на игровые прыжки.
- Фон движется по вертикали медленнее игрока, чтобы создать параллакс.

Атмосферный слой использует Sky Atmosphere, Volumetric Clouds, Sky Light, Directional Light и Exponential Height Fog. Уже размещённые на карте акторы не заменяются.

## Пути установленных ресурсов

- Grass Material: /Game/GrassMat/Materials/IM_GrassMat_Inst1
- Rock Mesh/Material fallback: /Game/Iceland_Environment/Static_Meshes/SM_Iceland_Eroded_Mountain
- Material search root: /Game/Iceland_Environment/Materials
- Manzanito Mesh: /Game/Manzanito/SkeletalMeshes/SKM_Manzanito
- Manzanito Physics Asset: /Game/Manzanito/Physics/PH_Manzanito
- Manzanito animations: /Game/Manzanito/Animations/AS_Idle, AS_Jump, AS_Fall_Loop, AS_Land, AS_Run_Fwd, AS_Walk_Fwd, AS_Walk_InPlace

Материал камня автоматически выбирается по именам stone, rock, eroded, moss, mountain, cliff и dirt внутри Iceland Environment Materials. Если поиск не находит материал, используется первый материал меша SM_Iceland_Eroded_Mountain.

## Установка и проверка

1. Закрой Unreal Engine.
2. В Visual Studio выбери feature/github-release-auto-updater.
3. Выполни Git → Получить, затем Git → Извлечь.
4. Убедись, что ProceduralMeshComponent включён (он прописан в .uproject).
5. Если Visual Studio использует старые метаданные проекта, закрой её, в Проводнике нажми правой кнопкой на .uproject и выбери Generate Visual Studio project files.
6. Собери DoodleJumpDeluxeEditor / Development / Win64 и запусти через F5.
7. Проверь обычный остров, пружину, монету, дальние башни и облака.
8. Проверь, что персонаж проходит сквозь остров снизу, а при падении приземляется сверху.

## Что пока не заявляется как завершённое

Код генерирует mesh sections в рантайме; геометрия ещё не запечена в Static Mesh .uasset. Итоговый рендер, качество найденных текстур и масштаб нужно проверить на локальной сборке Unreal Engine 5.9. До такой проверки интеграция считается готовой к тестированию, но не финально утверждённой.
