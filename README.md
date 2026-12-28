# Spell-Checker

**An ultra-lightweight, pop-up spell checker for Windows — for all those apps that don't have one.**

[![Build](https://github.com/clharrysmith611/SPELL_CHECKER/actions/workflows/build.yml/badge.svg)](https://github.com/clharrysmith611/SPELL_CHECKER/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/clharrysmith611/SPELL_CHECKER?sort=semver)](https://github.com/clharrysmith611/SPELL_CHECKER/releases/latest)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
![Platform: Windows 10 | 11](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-0078D6)
![Language: C++20](https://img.shields.io/badge/language-C%2B%2B20-00599C)

Spell-Checker sits quietly in the Windows notification area (system tray). Whenever you are typing
somewhere that has no spell checking — a terminal, a web form, a game chat, an old desktop app, a
remote session — press **`Ctrl` + `Alt` + `Shift` + `S`**, type or paste your text, fix the
underlined mistakes with a right-click, then **Copy All** and paste it back where it belongs.

It is a single ~150 KB native executable with no installer, no runtime, no dictionaries to download,
no telemetry, and no network access. It uses the spell checker that is already built into Windows.

---

## Table of contents

- [Features](#features)
- [Download and install](#download-and-install)
- [Quick start](#quick-start)
- [Keyboard shortcuts](#keyboard-shortcuts)
- [Using the right-click menu](#using-the-right-click-menu)
- [Start automatically with Windows](#start-automatically-with-windows)
- [System requirements](#system-requirements)
- [Languages and dictionaries](#languages-and-dictionaries)
- [Privacy](#privacy)
- [Resource usage](#resource-usage)
- [Troubleshooting](#troubleshooting)
- [Building from source](#building-from-source)
- [How it works](#how-it-works)
- [Project structure](#project-structure)
- [Releasing a new version](#releasing-a-new-version)
- [Contributing](#contributing)
- [License](#license)

---

## Features

- **Global hot key** — `Ctrl` + `Alt` + `Shift` + `S` opens the editor from anywhere.
- **Lives in the notification area** — left-click the tray icon to open it, right-click for
  *Open* / *Exit*. Closing, minimizing or pressing `Esc` just hides it again.
- **Check as you type** — misspelled words get a red wavy underline a moment after you stop typing.
- **Right-click to fix** — up to eight suggestions per word, plus *Add to dictionary*,
  *Ignore until exit* and *Delete repeated word* (e.g. "the the").
- **One-click copy back** — *Copy All* (`Ctrl` + `Shift` + `C`) puts the corrected text on the
  clipboard with Windows line endings, ready to paste.
- **Plain text only** — pasted formatting is stripped, so what you copy out is clean text.
- **Live status line** — shows how many possible mistakes remain.
- **Dark theme** — dark title bar, menu bar, context menus, buttons and editor.
- **Sharp on any display** — per-monitor DPI aware (v2), so it scales correctly on 4K screens and
  when dragged between monitors.
- **Single instance** — launching it again simply brings up the window that is already running.
- **Resilient tray icon** — the icon is restored automatically if Windows Explorer restarts.
- **Tiny and dependency-free** — pure Win32 / C++20; only components that ship with Windows are used.
- **Private by design** — nothing is saved to disk by the app and nothing is sent over the network.

## Download and install

1. Go to the [**latest release**](https://github.com/clharrysmith611/SPELL_CHECKER/releases/latest).
2. Download the zip for your system:
   - `Spell-Checker-<version>-win-x64.zip` — almost every modern PC (64-bit Windows).
   - `Spell-Checker-<version>-win-x86.zip` — 32-bit Windows only.
3. Extract the zip to a folder you like, for example `%LOCALAPPDATA%\Programs\Spell-Checker`.
4. Double-click **`Spell-Checker.exe`**.

There is no installer and nothing is written to the registry. To uninstall, choose **Exit** from the
tray icon and delete the folder.

> **Windows SmartScreen:** the release binaries are not code-signed, so the first time you run the
> app Windows may show *"Windows protected your PC"*. Click **More info → Run anyway**. You can
> verify your download against the `SHA256SUMS.txt` file attached to every release, or
> [build it yourself](#building-from-source).

## Quick start

1. Run `Spell-Checker.exe`. A notification appears: *"Spell-Checker is running — Press
   Ctrl+Alt+Shift+S to open it."* The app now waits in the notification area (you may need to click
   the `^` arrow on the taskbar to see its icon).
2. In any application, press **`Ctrl` + `Alt` + `Shift` + `S`**.
3. Type or paste (`Ctrl` + `V`) your text into the editor.
4. Right-click any word with a red wavy underline and choose a correction.
5. Click **Copy All** (or press `Ctrl` + `Shift` + `C`).
6. Press **`Esc`** to hide the window, switch back to your app and paste.

To quit completely, use **File → Exit** or right-click the tray icon and choose **Exit**.

## Keyboard shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl` + `Alt` + `Shift` + `S` | Open Spell-Checker from anywhere (global) |
| `Esc` | Hide the window (the app keeps running in the tray) |
| `Ctrl` + `Shift` + `C` | Copy all text to the clipboard |
| `Shift` + `F10` or the `Menu` key | Open the correction menu at the cursor |
| `Ctrl` + `Z` | Undo (multi-level) |
| `Ctrl` + `X` / `Ctrl` + `C` / `Ctrl` + `V` | Cut / Copy / Paste |
| `Ctrl` + `A` | Select all |
| `Alt` + `C` / `Alt` + `L` / `Alt` + `D` | *Copy All* / *Clear* / *Hide* buttons |
| `Alt` + `?` | About |

## Using the right-click menu

Right-click a word (or press `Shift` + `F10`) to open the context menu:

| Menu item | What it does |
| --- | --- |
| *Suggestions* | Replaces the word with the chosen spelling (up to 8 are shown). |
| **Add to dictionary** | Adds the word to your Windows user dictionary for that language. It is remembered permanently and is shared with other apps that use the Windows spell checker. |
| **Ignore until exit** | Stops flagging this word until Spell-Checker is closed. |
| **Delete repeated word** | Shown for doubled words such as "the the"; removes the duplicate and its leading space. |
| Undo / Cut / Copy / Paste / Select all | Standard editing commands. |

## Start automatically with Windows

1. Press `Win` + `R`, type `shell:startup` and press `Enter`.
2. Right-click inside the folder that opens → **New → Shortcut**.
3. Browse to `Spell-Checker.exe`, then click **Next** and **Finish**.

Spell-Checker will now start hidden in the notification area every time you sign in.

## System requirements

| | |
| --- | --- |
| Operating system | Windows 10 version 1703 or later, or Windows 11 (64-bit or 32-bit) |
| Dark title bar | Windows 10 version 20H1 or later / Windows 11 |
| Spell checking | A Windows language with the *spell checking* feature installed (included with most display languages) |
| Runtime dependencies | None — no .NET, no Visual C++ Redistributable needed beyond what ships with Windows |

## Languages and dictionaries

Spell-Checker uses the [Windows Spell Checking API](https://learn.microsoft.com/windows/win32/intl/spell-checker-api),
the same engine used by Windows' built-in apps. At start-up it picks:

1. your **Windows user locale** (for example `en-GB`, `fr-FR`, `de-DE`), and if that language has no
   spell checker installed,
2. **English (United States)** as a fallback.

To add or change a spell-checking language, open **Settings → Time & language → Language & region**,
add the language (or open *Language options* for an existing one) and make sure the
**Spell checking / Basic typing** feature is installed. Then restart Spell-Checker.

If no spell checker is available, the status line says
*"No Windows spell checker is installed for your language."* — the editor still works, it just
can't underline mistakes.

Words added with **Add to dictionary** are stored by Windows in your per-user dictionary
(`%APPDATA%\Microsoft\Spelling\<language>\default.dic`), which you can edit with any text editor.

## Privacy

- Text you type exists **only in memory** and is discarded when you clear the editor or exit.
- The app makes **no network connections** and contains **no telemetry or analytics**.
- Spell checking is done **locally** by Windows.
- The only thing that persists is a word you explicitly choose to *Add to dictionary*, which Windows
  stores in your user dictionary file.

## Resource usage

Spell-Checker is designed to be left running all day:

- **~150 KB** executable.
- **~3 MB** of private memory while running in the background (measured on Windows 11, x64).
- **Zero CPU** while idle — it is a classic event-driven Win32 app with no polling; spell checks run
  only 350 ms after you stop typing.
- Up to 1,000,000 characters of text per session.

## Troubleshooting

<details>
<summary><b>"Ctrl+Alt+Shift+S is already used by another program."</b></summary>

Another application has registered the same global hot key. Spell-Checker keeps running and you
can still open it by clicking its tray icon. Close the other program (or change its shortcut) and
restart Spell-Checker to get the hot key back.
</details>

<details>
<summary><b>Nothing is underlined</b></summary>

- Check the status line at the bottom of the window. If it says no spell checker is installed,
  see [Languages and dictionaries](#languages-and-dictionaries).
- Underlines appear about a third of a second after you stop typing. Right-clicking forces an
  immediate check.
- A word you previously added to the dictionary or chose to ignore will not be flagged.
</details>

<details>
<summary><b>I can't find the tray icon</b></summary>

Click the `^` (*Show hidden icons*) arrow next to the clock. You can drag the Spell-Checker icon
onto the taskbar to keep it visible, or turn it on under **Settings → Personalization → Taskbar →
Other system tray icons**.
</details>

<details>
<summary><b>Launching the exe again doesn't open a second window</b></summary>

That is intentional — only one copy runs at a time. Starting it again brings the existing window
to the front.
</details>

<details>
<summary><b>How do I remove a word I added to the dictionary by mistake?</b></summary>

Open `%APPDATA%\Microsoft\Spelling\<language>\default.dic` in Notepad, delete the line, save, and
restart Spell-Checker.
</details>

## Building from source

### Prerequisites

- **Visual Studio 2026** (Community edition is fine) with the
  **Desktop development with C++** workload. This provides the MSVC v145 toolset and a Windows 10/11 SDK.

### Visual Studio

1. Clone the repository:
   ```powershell
   git clone https://github.com/clharrysmith611/SPELL_CHECKER.git
   cd SPELL_CHECKER
   ```
2. Open `Spell-Checker.sln`.
3. Select the **Release** configuration and the **x64** (or **x86**) platform.
4. **Build → Build Solution** (`Ctrl` + `Shift` + `B`).

### Command line

From a *Developer PowerShell for VS 2026*:

```powershell
msbuild Spell-Checker.sln /m /p:Configuration=Release /p:Platform=x64
```

| Platform | Output |
| --- | --- |
| x64 | `x64\Release\Spell-Checker.exe` |
| x86 | `Release\Spell-Checker.exe` |

> If the build fails with `LNK1104: cannot open file ...Spell-Checker.exe`, the app is still running
> from that folder. Exit it from the tray icon and build again.

### Continuous integration

Every push and pull request is built for x64 and x86 by
[GitHub Actions](.github/workflows/build.yml), and the binaries are attached to the workflow run as
artifacts.

## How it works

| Piece | Implementation |
| --- | --- |
| Editor | A RichEdit 5.0 control (`msftedit.dll`) in plain-text mode with multi-level undo. |
| Spell checking | `ISpellCheckerFactory` / `ISpellChecker` from the Windows Spell Checking API (`spellcheck.h`). |
| Underlines | Drawn on top of the control after each paint, using the Text Object Model (`ITextDocument` / `ITextRange`) to locate each word's baseline; long words that wrap get one underline per line. |
| Responsiveness | Edits shift existing underlines immediately; a full re-check is debounced by a 350 ms timer. |
| Hot key | `RegisterHotKey` with `MOD_NOREPEAT`. |
| Tray icon | `Shell_NotifyIcon`, re-added on the `TaskbarCreated` broadcast after an Explorer restart. |
| Single instance | A named mutex (`Local\SpellChecker.SingleInstance`); a second launch posts a message to the running window and exits. |
| Dark mode | `DWMWA_USE_IMMERSIVE_DARK_MODE` for the title bar, the `DarkMode_Explorer` visual style for controls, custom-drawn menu bar and owner-drawn context menus. |
| High DPI | Per-monitor-aware v2; fonts and layout are recalculated on `WM_DPICHANGED`. |

## Project structure

```text
SPELL_CHECKER/
├── Spell-Checker.sln               Visual Studio solution
├── Spell-Checker/
│   ├── Spell-Checker.cpp           Entry point, main window, tray icon, hot key, layout
│   ├── SpellEditor.h / .cpp        Spell-checking editor control (underlines, suggestions, clipboard)
│   ├── DarkTheme.h / .cpp          Dark-mode colors, menu bar and popup-menu drawing
│   ├── Spell-Checker.rc            Menus, accelerators, About box, icons, version info
│   ├── Resource.h                  Resource and command IDs
│   ├── framework.h / targetver.h   Windows headers and target platform
│   ├── Spell-Checker.ico, small.ico
│   └── Spell-Checker.vcxproj       C++ project (C++20, v145 toolset)
├── .github/                        CI workflow, issue templates, Dependabot
├── CHANGELOG.md
├── CONTRIBUTING.md
├── SECURITY.md
└── LICENSE                         MIT
```

## Releasing a new version

1. Update the version in `Spell-Checker/Spell-Checker.rc` (`FILEVERSION`, `PRODUCTVERSION`, the
   `FileVersion`/`ProductVersion` strings and the About box text) and add an entry to
   [`CHANGELOG.md`](CHANGELOG.md).
2. Commit and push to `main`.
3. Tag and push:
   ```powershell
   git tag -a v1.2.3 -m "Spell-Checker v1.2.3"
   git push origin v1.2.3
   ```
4. The [build workflow](.github/workflows/build.yml) compiles both platforms, zips them with the
   README and LICENSE, generates `SHA256SUMS.txt` and publishes a GitHub Release automatically.

## Contributing

Bug reports, ideas and pull requests are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md)
first. For security issues, see [SECURITY.md](SECURITY.md).

## License

Spell-Checker is released under the [MIT License](LICENSE). Copyright © 2026 Harry Smith.

---

<sub>Keywords: spell checker for Windows, spellcheck any app, pop-up spell checker, system tray spell
checker, global hotkey spell check, lightweight proofreading tool, Win32 C++ spell checker, offline
spell checker, Windows Spell Checking API.</sub>
