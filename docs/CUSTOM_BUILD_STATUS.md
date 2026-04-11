# Custom Build Status

Краткая сводка по текущему состоянию кастомного `AI-Drone QGroundControl`.

## Что уже реализовано

### Основа custom build

- `custom/` создан на базе `custom-example`
- кастомный бинарь собирается и запускается
- используется отдельный слой поверх upstream QGC

### Операторский workflow

- login overlay
- роли `User/Admin`
- `Lock Session`
- `Start New Session`
- отдельные operator session folders
- `session.json` + `events.log`

### Operator UI

- страница `Operator / Camera`
- упрощённое settings menu для `User`
- operator panel в `Fly`
- mission/session desk в `Fly`

### Payload / Camera

- `Viewpro / Viewlink` serial bridge
- команды:
  - yaw left/right
  - pitch up/down
  - zoom in/out
  - center
- `Mock Camera` режим

### Видео

- встроенный `QGC` PiP/window flow используется как основа
- добавлены явные operator actions:
  - pop out / dock
  - fullscreen
  - swap map/video
  - recording
- добавлены hotkeys

### Preflight

- кастомный preflight checklist
- checklist заточен под operator/session/payload flow

## Что ещё не завершено

### Безопасность и доступ

- авторизация пока локальная, без backend
- пароли временные и захардкожены

### Payload integration

- нет чтения ответов / ACK от `Viewpro`
- нет полной диагностики link health подвеса
- нет подтверждения на реальном serial-устройстве

### Видео

- нет полевой проверки второго монитора
- нет реального теста с боевым видеопотоком

### Эксплуатация

- нет финальной структуры боевых логов / архивов миссий
- нет production-ready operator handbook

## Практический статус

### Уже можно

- разрабатывать и шлифовать интерфейс
- обучать оператора базовому сценарию
- тестировать workflow без железа
- проверять mock camera и session flow

### Пока рано считать готовым

- реальная работа с `Viewpro`
- полевая эксплуатация
- приёмка под боевую систему

## Следующий реальный этап

Когда появится железо:

1. проверить serial link до `Viewpro`
2. проверить команды yaw/pitch/zoom/center
3. проверить video pop-out на втором мониторе
4. прогнать preflight + operator session + payload flow вживую
