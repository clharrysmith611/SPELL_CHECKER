# Contributing to Spell-Checker

Thanks for your interest in improving Spell-Checker! Bug reports, feature ideas and pull requests
are all welcome.

## Reporting bugs and requesting features

- Search the [existing issues](https://github.com/clharrysmith611/SPELL_CHECKER/issues) first.
- Use the **Bug report** or **Feature request** template when opening a new issue.
- For bugs, include your Windows version (`winver`), the Spell-Checker version (*Help → About*),
  your Windows display/spelling language, and clear steps to reproduce.

## Development setup

1. Install **Visual Studio 2026** with the **Desktop development with C++** workload.
2. Fork and clone the repository, then open `Spell-Checker.sln`.
3. Build the **Debug | x64** configuration and run with `F5`.

> Spell-Checker allows only one running instance. Exit any copy that is already running in the
> tray before debugging, otherwise the new process will just activate the old one and exit.

## Guidelines

- **Keep it small.** The goal is a tiny, fast, dependency-free tool. Avoid adding third-party
  libraries, frameworks or runtimes.
- **Native Win32 + C++20.** Follow the style of the surrounding code (RAII, `Microsoft::WRL::ComPtr`
  for COM objects, wide-character `W` APIs).
- **Respect privacy.** No network access, telemetry or writing user text to disk.
- **Stay DPI- and theme-aware.** Scale sizes with the window DPI and use the colors in `DarkTheme.h`.
- Build both **x64** and **x86** in **Release** with no new warnings before opening a pull request.
- Update [README.md](README.md) and [CHANGELOG.md](CHANGELOG.md) (under *Unreleased*) when behavior
  changes.

## Pull requests

1. Create a branch from `main`.
2. Make focused commits with clear messages.
3. Open a pull request describing **what** changed and **why**; screenshots help for UI changes.
4. The GitHub Actions build must pass.

By contributing, you agree that your contributions are licensed under the [MIT License](LICENSE).
