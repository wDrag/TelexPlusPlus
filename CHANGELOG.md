<a href="CHANGELOG.vi.md"><kbd>Tiếng Việt</kbd></a>  <strong><kbd>English</kbd> ✓</strong>

# Telex++ for Windows · Changelog

[Back to the guide](README.md)

## 1.4.3 · 22 December 2026 · [#1](https://github.com/wDrag/TelexPlusPlus/issues/1)

Cong Vinh Hoang fixed a mode change during Alt+Tab. Cancelling the switch or returning to the same window keeps E or V and the current encoding. When you select another window, Telex++ still uses the per-app settings you enabled. A shortcut change stays with the app where you pressed it.

## 1.4.2 · 20 December 2026

Cong Vinh Hoang rebuilt the settings window with five native tabs. Typing controls and the input shortcut stay visible. Choose the interface language or open the converter under **System**. The **Exclusions** tab accepts local apps and shortcuts from Explorer and reports additions, duplicates and unsupported files.

## 1.4.1 · 20 December 2026

Cong Vinh Hoang centered the white **E** and **V** in the Windows tray and softened the corners. English uses blue and Vietnamese uses orange-red. The optional grey mode stays available. Typing and shortcuts are unchanged.

## 1.4.0 · 19 December 2026

This comparison uses [OpenKey at 89c2fd3](https://github.com/tuyenvm/OpenKey/tree/89c2fd3bf258562f2349f89b49d81e2f140c3fc3). Mai Vũ Tuyên and the OpenKey contributors wrote the original engine. Cong Vinh Hoang wrote the Windows application and the editing changes described below.

### Spelling and editing

- OpenKey can restore the keys behind a spelling failure. Telex++ checks for deliberate short initials first. An initial stroke produced by two d keys can survive with one or two distinct consonant initials, including mixed case. A vowel, longer ending or internal double d takes the normal spelling path.
- Adjacent strokes and circumflexes can be composed and undone even after an unusual prefix. A third matching key leaves two literal letters. Repeated tones and cancelled modifiers stay cancelled at word boundaries.
- Space, punctuation and Enter finish the word consistently. Brackets remain literal. Shifted symbols are independent of Caps Lock.
- Backspace can reopen the immediately preceding word after one separator. Editing tracks the keys consumed by each visible letter. A change of focus clears composition.

### Windows integration

- The settings panel, tray, shortcuts, macro editor, exclusions, converter and information page switch between Vietnamese and English without changing the input language. The choice persists.
- Exclusions match application filenames without regard to case. Both keyboard conversion and shortcut handling are bypassed. Input and encoding preferences can still follow other apps.
- A held shortcut fires once. A modifier-only shortcut waits for release and ignores chords that included a regular key.
- The Chromium selection workaround covers more executable names, including Vivaldi and Opera, and matches case-insensitively. Output is computed from the changed suffix of the word.
- The Windows application, startup entry and desktop shortcut use **Telex++**. Settings can be read from the previous per-user store. Updates are manual. The application has no built-in updater.

### Origin and verification

Telex, VNI, Simple Telex, spelling, alternate encodings, macros, per-app memory and text conversion already existed in OpenKey. See the [source credits](ORIGIN.md) and [Windows test scope](docs/Windows.md). The short-form rule can mistake a typo for initials or restore an unfamiliar abbreviation.
