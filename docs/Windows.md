# Windows build and settings

[English](../README.md) · [Tiếng Việt](../README.vi.md) · [Changes](../CHANGELOG.md)

## Build

Use Windows x64, Python 3.13 and [LLVM-MinGW UCRT x86_64 dated 20261215](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215). Put the toolchain's `bin` directory on PATH. Open PowerShell in a clean source checkout.

```powershell
python build.py --test
Get-FileHash -LiteralPath '.\build\Telex++.exe' -Algorithm SHA256
```

The checks run in a separate executable. From a Git checkout, `python package.py` exports the committed source, builds and tests that copy, and writes the executable, matching source ZIP, revision, notices and checksums to `dist/<short-commit>/release`. Keep the [GPL](../LICENSE) and [runtime terms](../THIRD_PARTY_NOTICES.md) with the program. No installer is needed.

## Start and upgrade

Exit any other input utility before starting Telex++. Keep your old directory and a copy of the previous sign-in command until you have tested the replacement. Run **Telex++.exe** from a permanent folder. Choose **System → Start with Windows** to manage the sign-in entry. When moving a previous installation, remove its old startup entry only after checking its exact target. Keep a single active entry.

The application reads the existing per-user input settings, numeric method IDs, macro records, per-app choices and exclusion list. The display language is a separate choice. In the absence of that setting, the default is Vietnamese. Windows supplies standard system dialog buttons in the system language.

The top row of controls sets the method, encoding, shortcut and input language. Leave the key field blank for a modifier-only shortcut. Clear all modifiers and the key to disable it. Press Ctrl+Tab to change tabs. Under **Macros**, open **Edit macros…**. Under **System**, choose the display language or open **Converter and shortcut…**. Escape returns from an editor or hides the settings window.

## Switching windows

Alt+Tab clears the current word so that editing cannot carry into another field. The switcher and its previews do not become the typing destination. Returning to the same window keeps the current mode and encoding. Other windows use the existing per-app choices, so two windows of the same executable share a saved choice.

After Alt is released, the tray can take about 80 ms to reflect a different destination. The first typing key resolves the destination immediately. The checks use synthetic foreground changes, hidden windows and in-memory preferences. They do not operate the desktop switcher.

## App exclusions

Drop one or more local Windows executables or ordinary desktop shortcuts on the **Exclusions** list or the surrounding page. **Add app…** opens the file picker. Select an entry and choose **Remove selected** to resume handling input there. The app saves the list after each change. A saved empty list is respected. A new list starts with `blender.exe`. Exclusion matching uses the filename, so separate copies with the same filename are treated alike.

Telex++ reads a shortcut's stored local path without launching its target. It skips inaccessible or missing files, network paths, redirections, cloud placeholders and shortcuts without a supported local executable target. Up to 256 entries are checked per drop. Windows can prevent dragging from Explorer into an elevated application. Use **Add app…** in that case.

The program normally sends Unicode input directly. Optional paste output replaces the contents of the Windows clipboard. The converter changes clipboard text only on a command or its shortcut.

## Composition

The engine edits a bounded word in memory. Space, punctuation or Enter commits it. Immediately deleting a single separator lets you edit the word again. Longer runs pass through once the editing buffer is full. Changing focus or clicking clears the context.

For full Telex, the spelling fallback checks for two initial d keys followed by one or two distinct consonant initials. One must be B, C, G, H, K, L, M, N, P, T or V. The other can also be R, S or X in a word without a vowel. R/T and X/C pairs in either order are treated as possible adjacent-key slips. Each visible initial must match its key in the current word. Try typing `ddk`, pressing Backspace, then typing `awng` to get **đăng**. The rule has no dictionary, learning service or typing log.

## Verification scope

The local 1.4.3 candidate was built on Windows x64. The tray tests render both letters in color and grey on light and dark backgrounds at 16, 20, 24 and 32 pixels. They check the visible margins, edge transparency and Windows handle counts across 512 icon switches. The suite includes generated mixed-case inputs, ordinary words, edits, all 32 ASCII punctuation marks, English, alternate methods and cancellation. The 360-pattern initials grid kept 183 and restored 177. These counts describe the rule's coverage.

Settings layout checks cover five display scales from 100% to 200% and a small work area. Drop tests use real Windows file-drop messages with generated files and shortcuts in a test folder. They do not operate Explorer or move the pointer.

The Windows tests use synthetic key events, inspect output plans without sending them to other programs, and check real hidden settings controls, menus, diacritics and text fit at the test display scale. Preference writes use isolated memory. `Telex++.exe --check-settings` loads saved options into hidden controls without installing hooks or changing preferences.

These checks do not establish compatibility with every editor, layout, display scale or elevated application. No live typing in another application is part of the test suite.
