# AI-Drone QGroundControl

Кастомный `QGroundControl` для проекта `AI-Drone-01`, заточенный под операторскую наземную станцию:

- роли `User / Admin`
- экран входа
- операторские сессии и логи
- собственный preflight checklist
- `Mock Camera` режим без железа
- `Viewpro / Viewlink` serial bridge
- улучшенный `Fly` экран
- `video + PiP + pop-out + hotkeys`

Этот репозиторий основан на upstream `mavlink/QGroundControl`, но уже содержит собственный слой кастомизации в папке [`custom/`](./custom).

## Что уже готово

- Кастомный бинарь собирается и запускается
- При старте показывается экран входа
- Есть режимы `User` и `Admin`
- Для оператора создаются отдельные сессии с логами
- Есть собственная страница `Operator / Camera`
- Есть `Mock Camera`, чтобы прогонять сценарии без подвеса
- Есть встроенные команды для `Viewpro`:
  - `yaw left / right`
  - `pitch up / down`
  - `zoom in / out`
  - `center`
- Есть video actions:
  - `Pop Out / Dock`
  - `Full Screen`
  - `Swap Map / Video`
  - `Record`

## Что ещё не готово

- Настоящая production-аутентификация
- Проверка `Viewpro` на реальном железе
- Подтверждение работы на втором мониторе в живом стенде
- Реальные ответы / ACK от подвеса
- Полевая валидация полного operator flow

## Быстрый старт

### 1. Подготовить Python tools

```bash
cd qgroundcontrol-upstream
python3 tools/setup/install_python.py qt
```

### 2. Поставить Qt 6.10.2

```bash
cd qgroundcontrol-upstream
source .venv/bin/activate
QT_MODULES=$(python3 tools/setup/read_config.py --get qt_modules)
python3 tools/setup/install_qt.py install \
  --version 6.10.2 \
  --host linux \
  --target desktop \
  --arch linux_gcc_64 \
  --outdir .qt/Qt \
  --modules "$QT_MODULES"
```

### 3. Собрать проект

```bash
cd qgroundcontrol-upstream
cmake -S . -B build-custom-pyvenv \
  -G Ninja \
  -DQGC_BUILD_TESTING=OFF \
  -DCMAKE_PREFIX_PATH=$PWD/.qt/Qt/6.10.2/gcc_64 \
  -DPython_EXECUTABLE=$PWD/.venv/bin/python \
  -DPython3_EXECUTABLE=$PWD/.venv/bin/python \
  -DPython_ROOT_DIR=$PWD/.venv

cmake --build build-custom-pyvenv --parallel 4
```

### 4. Запустить

```bash
cd qgroundcontrol-upstream
./build-custom-pyvenv/Release/Custom-QGroundControl
```

## Временные логины

Текущая авторизация локальная и временная:

- `User`: пароль `operator123`
- `Admin`: пароль `admin123`

Имя оператора можно вводить любое.

Перед реальной эксплуатацией эти пароли нужно заменить.

## Как работать без железа

Самый полезный режим для разработки и теста интерфейса:

1. Запустить QGC
2. Войти как `User` или `Admin`
3. Открыть `Operator / Camera`
4. Выбрать `Mock Camera`
5. Нажать `Connect`
6. Гонять:
   - hotkeys
   - video controls
   - preflight checklist
   - session logs
   - operator workflow

## Hotkeys

### Видео

- `Ctrl+Shift+V` — pop out / dock video
- `Ctrl+Shift+F` — fullscreen video
- `Ctrl+Shift+S` — swap map / video
- `Ctrl+Shift+R` — start / stop recording

### Камера

- `Alt+Left` — yaw left
- `Alt+Right` — yaw right
- `Alt+Up` — pitch up
- `Alt+Down` — pitch down
- `Alt+=` — zoom in
- `Alt+-` — zoom out
- `Alt+C` — center gimbal

## Где что находится

- [`custom/`](./custom) — весь проектный слой кастомизации
- [`custom/src/CustomPlugin.cc`](./custom/src/CustomPlugin.cc) — основная логика custom build
- [`custom/src/ViewproSerialBridge.cc`](./custom/src/ViewproSerialBridge.cc) — serial bridge к подвесу
- [`custom/src/CustomLoginOverlay.qml`](./custom/src/CustomLoginOverlay.qml) — экран входа
- [`custom/src/FlyViewCustomLayer.qml`](./custom/src/FlyViewCustomLayer.qml) — операторский overlay поверх `Fly View`
- [`custom/src/FlyViewVideoControls.qml`](./custom/src/FlyViewVideoControls.qml) — видео действия и hotkeys
- [`custom/src/OperatorSettings.qml`](./custom/src/OperatorSettings.qml) — настройки оператора и камеры
- [`custom/src/CustomPreFlightCheckList.qml`](./custom/src/CustomPreFlightCheckList.qml) — собственный preflight checklist

## Документация

- [Operator Quickstart](./docs/OPERATOR_QUICKSTART.md)
- [Custom Build Status](./docs/CUSTOM_BUILD_STATUS.md)

## Текущее состояние проекта

Если коротко:

- как кастомная наземка без железа — проект уже в хорошем состоянии
- как боевой продукт под реальную платформу — нужен следующий этап с железом

Самый ценный следующий шаг:

1. подключить реальный `Viewpro`
2. проверить video pop-out на втором мониторе
3. прогнать полный операторский сценарий вживую
