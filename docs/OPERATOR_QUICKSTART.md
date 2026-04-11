# Operator Quickstart

Короткая инструкция для оператора и для демонстрации системы без реального железа.

## 1. Запуск

```bash
cd qgroundcontrol-upstream
./build-custom-pyvenv/Release/Custom-QGroundControl
```

## 2. Вход

После запуска появляется экран входа.

Режимы:

- `User` — рабочий режим оператора
- `Admin` — режим настройки и расширенных действий

Текущие временные пароли:

- `User`: `operator123`
- `Admin`: `admin123`

## 3. Начать смену

После входа:

1. Открой `Operator / Camera`
2. Нажми `Start New Session`
3. При необходимости открой папку смены через `Open Session Folder`

Для каждой смены создаются:

- `session.json`
- `events.log`

## 4. Работа без железа

Если подвес и камера ещё не подключены:

1. В `Operator / Camera` выбери `Mock Camera`
2. Нажми `Connect`
3. Используй кнопки камеры и hotkeys как в реальном режиме

Это позволяет отрабатывать сценарий оператора без реального `Viewpro`.

## 5. Preflight checklist

В `Fly` экране есть кнопка `Checklist`.

Чек-лист проверяет:

- вход оператора
- наличие сессии
- понимание video layout
- режим payload
- mission / safety / final go-no-go

## 6. Видео

В `Fly` экране доступны:

- `Pop Out / Dock`
- `Full Screen`
- `Swap Map/Video`
- `Record`

## 7. Hotkeys

### Видео

- `Ctrl+Shift+V` — вынести видео / вернуть назад
- `Ctrl+Shift+F` — fullscreen
- `Ctrl+Shift+S` — поменять карту и видео местами
- `Ctrl+Shift+R` — запись

### Камера

- `Alt+Left / Right` — yaw
- `Alt+Up / Down` — pitch
- `Alt+= / Alt+-` — zoom
- `Alt+C` — центр

## 8. Что уже можно проверять без железа

- login flow
- роли `User/Admin`
- session management
- mock camera workflow
- checklist flow
- video/PiP/pop-out flow
- hotkeys
- UX `Fly` экрана

## 9. Что нельзя подтвердить без железа

- реальные команды `Viewpro`
- ответы / ACK подвеса
- живой видеопоток
- реальную работу со вторым монитором в полевом сценарии
