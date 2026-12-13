# Установка и первый запуск Doodle Jump Deluxe (Unreal Engine 5.9)

## 1. Что установить

1. **Unreal Engine 5.9** через Epic Games Launcher.
2. **Visual Studio 2022** с workload **Game development with C++** (Разработка игр на C++).
3. В компонентах Visual Studio оставьте установку MSVC toolset и Windows SDK.

Проект использует C++, поэтому одной установки Unreal Editor недостаточно: нужен C++ toolchain для сборки модуля.

## 2. Скачать проект

Скачайте ветку с картой «Острова облаков»:

- ZIP: https://github.com/gopro13695-maker/doodlejumpdeluxe/archive/refs/heads/feature/sky-islands-map-01.zip
- Репозиторий: https://github.com/gopro13695-maker/doodlejumpdeluxe

Распакуйте ZIP в папку без кириллицы и слишком длинного пути, например C:\UnrealProjects\DoodleJumpDeluxe.

Альтернатива через Git:

```bash
git clone --branch feature/sky-islands-map-01 https://github.com/gopro13695-maker/doodlejumpdeluxe.git
```

## 3. Сгенерировать файлы проекта и собрать C++

1. Откройте папку проекта.
2. Нажмите правой кнопкой на DoodleJumpDeluxe.uproject.
3. Выберите **Generate Visual Studio project files**.
4. Откройте созданный .sln в Visual Studio.
5. Выберите конфигурацию **Development Editor** и платформу **Win64**.
6. В обозревателе решений выберите цель/проект DoodleJumpDeluxeEditor и выполните **Build**.
7. После успешной сборки откройте DoodleJumpDeluxe.uproject.

При первом открытии Unreal может предложить пересобрать или перекомпилировать модули. Соглашайтесь только после того, как Visual Studio установлена корректно.

## 4. Создать тестовую карту в редакторе

В репозитории пока нет готового файла уровня .umap, поэтому карту нужно один раз создать в Unreal Editor:

1. В Content Browser создайте папку Maps (если её нет).
2. Выберите **File → New Level**, затем **Basic**.
3. Сохраните уровень как /Game/Maps/Map_SkyIslands_01.
4. Откройте **Place Actors**, найдите **Player Start** и поставьте его в координаты **X=0, Y=0, Z=180**.
5. В Content Browser откройте **C++ Classes → DoodleJumpDeluxe → WorldGeneration**, перетащите WorldGenerator в уровень и задайте ему координаты **X=0, Y=0, Z=0**.
6. В **World Settings → GameMode Override** выберите DoodleGameMode, если он не выбран автоматически.
7. Нажмите **Compile**, затем **Save All**.

Генератор автоматически создаст стартовый маршрут при запуске уровня. Не нужно вручную расставлять 18 платформ.

## 5. Запустить игру

Нажмите **Play** в Unreal Editor:

- **A / ←** — движение влево.
- **D / →** — движение вправо.
- Прыжок выполняется автоматически при приземлении на платформу.
- Пружины дают более сильный отскок.
- Монеты добавляют очки.

Чтобы этот уровень открывался как игровой по умолчанию, зайдите в **Edit → Project Settings → Maps & Modes** и задайте Map_SkyIslands_01 в поле **Game Default Map**. Также можно выбрать её как **Editor Startup Map**.

## 6. Если возникла ошибка

- **Unreal предлагает rebuild modules:** закройте Editor, откройте solution в Visual Studio и соберите DoodleJumpDeluxeEditor в конфигурации Development Editor / Win64.
- **Не найден компилятор:** проверьте workload Game development with C++ и наличие MSVC + Windows SDK.
- **Персонаж не появляется:** проверьте, что PlayerStart находится над первой платформой, а GameMode — DoodleGameMode.
- **Платформы не появляются:** убедитесь, что в уровне есть ровно один актор WorldGenerator, а его Platform Class не очищен.
- **Изменения карты не видны:** пересоберите C++, перезапустите Editor и сохраните уровень.

## Важно

Кодовая карта и инструкции подготовлены под Unreal Engine 5.9, но в этой среде нет запущенного Unreal Editor/компилятора UE. Поэтому сборка и игровой тест здесь не выполнялись. Первый запуск следует считать проверкой интеграции и физического баланса; если появится ошибка компиляции или поведения, пришлите её текст или лог.
