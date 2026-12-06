# <img src="docs/widget-s1-on.png" width="48" align="center" alt=""> MicWidget

**Never talk into a muted mic again — or forget to mute it.**
A tiny always-on-top button for Windows 10/11 that shows whether your microphone is on and mutes it with one click.

[Русская версия](README.ru.md)

<p align="center">
  <img src="docs/demo-en.png" width="480" alt="Clicking the widget mutes and unmutes the microphone">
</p>

<p align="center">
  <a href="https://github.com/diju-dev/MicWidget/releases/latest/download/mic_widget.exe"><b>⬇ Download mic_widget.exe</b></a>
  <br>
  <sub>Windows 10/11 x64 · ~200 KB · no installation · <a href="../../releases">all releases</a></sub>
</p>

## Why MicWidget

- **Works with every app at once** — Zoom, Teams, Discord, Google Meet, OBS and the rest. It mutes the microphone in Windows itself, so every program hears silence.
- **Always in sight** — a small round button on top of all windows, so you always know if you're live.
- **Private** — it never records or listens to audio and never connects to the internet. It only reads and flips the Windows mute switch.
- **Tiny** — one ~200 KB file. No installer, no admin rights, no background services.

## Quick start

1. [Download](https://github.com/diju-dev/MicWidget/releases/latest/download/mic_widget.exe) and run `mic_widget.exe`.
2. Drag the widget wherever you like.
3. Click it to mute or unmute — or set a hotkey. Right-click for settings.

> [!NOTE]
> **“Windows protected your PC”?** The program isn't code-signed (a certificate costs hundreds of dollars a year for a free project), so SmartScreen warns about it the first time. Click **More info → Run anyway**. You can compare the file with the SHA-256 hash in the [release notes](../../releases) or [build it yourself](#build-from-source).

## Features

- Shows the live state of your default microphone — including mutes made elsewhere (Windows settings, other apps)
- Switches automatically when the default microphone in Windows changes
- Click to toggle, drag to move; lock the position to avoid accidental moves
- Global hotkey that works in any app: pick Scroll Lock, Pause or Ctrl+Alt+M, or press your own combination. Scroll Lock keeps its keyboard light off
- 2 icon styles, 4 sizes, opacity from 30 to 100 %
- Stays on top, survives Win+D, remembers its position, works with multiple monitors and display scaling
- Menu follows the Windows light/dark theme
- 8 languages: English, 简体中文, Español, Deutsch, Français, Português (Brasil), Русский, 日本語
- Optional start with Windows — off by default, turn it on in the menu

![Both icon styles, on and muted, on dark and light backgrounds](docs/widget-states.png)

All settings live in the right-click menu:

<img src="docs/menu-en.png" width="257" alt="MicWidget context menu">

## FAQ

**Does it mute only one app?**
No. It mutes the default recording device in Windows, so all apps are muted at once. Apps with their own mute button (Discord, Zoom) won't show it as their own mute, but they receive no sound.

**Is there a keyboard shortcut?**
Yes. Right-click → Hotkey, then pick one from the list or choose “Press a key…” and press any key or combination. If another program already uses it, MicWidget tells you so.

**How do I uninstall it?**
Right-click → turn off “Start with Windows” → Exit, then delete the exe. Settings are kept in the registry under `HKCU\Software\MicWidget`; delete that key to remove them too.

## Build from source

For developers. Requires [WinLibs](https://winlibs.com/) (MinGW-w64 GCC):

```powershell
winget install --id BrechtSanders.WinLibs.POSIX.UCRT -e
.\build.ps1          # -> build\mic_widget.exe
.\build.ps1 -Run     # build and restart the widget
```

Pure WinAPI + Core Audio in a single C++ file ([mic_widget.cpp](mic_widget.cpp)), no third-party libraries. The state is updated by Core Audio notifications, with a slow poll as a safety net.

## License

[MIT](LICENSE)
