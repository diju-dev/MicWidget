# <img src="docs/widget-s1-on.png" width="48" align="center" alt=""> MicWidget

A tiny always-on-top widget for Windows 10/11 that shows whether your microphone is on or muted — and toggles it with a click.

Маленький виджет для Windows 10/11 поверх всех окон: показывает, включён ли микрофон, и переключает его кликом. [Описание на русском ниже](#русский).

![MicWidget states on dark and light backgrounds](docs/widget-states.png)

## Features

- Shows the state of the default recording device in real time (Core Audio notifications, no polling lag)
- Left-click toggles mute (when position is locked), drag to move (when unlocked)
- Two icon styles, 4 sizes, opacity 30–100 %
- Survives Win+D, stays on top, remembers its position, handles multiple monitors and per-monitor DPI
- Follows the light/dark Windows theme in its menu
- Optional start with Windows
- UI in 8 languages: English, 简体中文, Español, Deutsch, Français, Português (Brasil), Русский, 日本語
- Single ~200 KB exe, pure WinAPI, no dependencies, no admin rights

All settings live in the right-click menu:

<img src="docs/menu-en.png" width="257" alt="MicWidget context menu">

## Install

Download `mic_widget.exe` from [Releases](../../releases) and run it. Right-click the widget for settings.

Settings are stored in `HKCU\Software\MicWidget`; autostart uses `HKCU\...\Run`. To uninstall: turn off “Start with Windows” in the menu, choose Exit, delete the exe.

## Build from source

Requires [WinLibs](https://winlibs.com/) (MinGW-w64 GCC):

```powershell
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e
.\build.ps1          # -> build\mic_widget.exe
.\build.ps1 -Run     # build and restart the widget
```

## Русский

**MicWidget** — круглый индикатор микрофона поверх всех окон.

- Сразу показывает, включён ли микрофон по умолчанию
- Если положение закреплено, левый клик включает и выключает микрофон, если нет — виджет можно перетаскивать
- Два вида иконки, 4 размера, прозрачность от 30 до 100 %
- Не прячется по Win+D, запоминает положение, корректно работает с несколькими мониторами и разным масштабом
- Может запускаться вместе с Windows
- Все настройки открываются правой кнопкой мыши

<img src="docs/menu-ru.png" width="298" alt="Контекстное меню MicWidget">

Сборка: `.\build.ps1` (нужен WinLibs, см. выше).

## License

[MIT](LICENSE)
