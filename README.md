<a href="README.vi.md"><kbd>Tiếng Việt</kbd></a>  <strong><kbd>English</kbd> ✓</strong>

# Telex++

Type Vietnamese on Windows. Finish a short form like **đk** with Space and the stroke stays where you put it. Finish a likely typing mistake and spelling recovery can bring back the original keys.

| Type | See | Try it when you want to… |
| :--- | :--- | :--- |
| `ddawng` | đăng | Write a Vietnamese word |
| `ddk` · `ddt` · `ddc` · `ddvt` | đk · đt · đc · đvt | Keep initials intact |
| `ddd` · `dddc` · `addd` | dd · ddc · add | Cancel a stroke with one more d |

## Get started

1. [Download the portable Windows x64 ZIP](https://github.com/wDrag/TelexPlusPlus/releases/tag/v1.4.3) or [build from source](docs/Windows.md). Back up your current folder and exit your input utility. Extract the entire ZIP to a permanent folder and open **Telex++.exe**.
2. Right-click the tray icon and choose **Cài đặt Telex++…**. In **Điều khiển**, select **Tiếng Việt**, **Telex++** and **Unicode**. Under **Gõ tắt**, leave **Gõ nhanh** off for the examples above.
3. Try `ddvt` followed by Space, a punctuation mark or Enter. Use your input shortcut or click the tray icon to switch between Vietnamese and English.

Under **Hệ thống → Giao diện** (**System → Display language**), choose **Tiếng Việt** or **English**. The choice is saved separately from your input language and typing method. The interface starts in Vietnamese on an upgrade without a saved display choice.

On **Exclusions**, drop local `.exe` files or their `.lnk` shortcuts. You can also use **Add app…**. Telex++ saves just the executable name and skips typing and shortcuts in matching apps.

## What changed since OpenKey

- **Keep short initials.** The offline spelling check uses the keys in the active word. A short typo can still look like initials, and a longer abbreviation may be restored.
- **Edit a conversion.** Undo doubled letters and repeated tones, then carry on typing. Punctuation stays literal.
- **Set the rules per app.** Exclusions let an app receive its original keys and shortcuts. The bilingual Windows panel keeps input language, typing method and display language separate.

[Full Windows changelog compared with OpenKey](CHANGELOG.md) · [Build, settings and test scope](docs/Windows.md)

**Telex++ 1.4.3 for Windows x64** · [Cong Vinh Hoang (wDrag)](https://github.com/wDrag), 22 December 2026. This repository distributes source. The Windows application was built and checked using synthetic input and hidden native controls.

## License and credits

The original work is [OpenKey](https://github.com/tuyenvm/OpenKey), an open-source Vietnamese input method by **Mai Vũ Tuyên**. The earlier prototype grew out of [LibreKey by viethoavnm](https://github.com/viethoavnm/LibreKey/tree/b92b6b22332aa0d9c47b321dbad14687fe58d796). Cong Vinh Hoang wrote this Windows application around the [original OpenKey engine](ORIGIN.md). OpenKey asks redistributors to name the original work. Attribution does not imply endorsement.

Thank you to Mai Vũ Tuyên for sharing the Vietnamese composition engine, keyboard handling and character encodings. You can [support Mai Vũ Tuyên directly](https://tuyenvm.github.io/donate.html).

[maivutuyen.91@gmail.com](mailto:maivutuyen.91@gmail.com) · [Source](https://github.com/tuyenvm/OpenKey) · [Homepage](https://open-key.org/) · [Facebook](https://www.facebook.com/OpenKeyVN)

### Redistribution

OpenKey and Telex++ are distributed under the [GNU General Public License, version 3](LICENSE), without warranty. See §§4–6 for the full conditions.

- Keep copyright, license and no-warranty notices, include the license and retain applicable interactive legal notices.
- Mark changes prominently with their dates. License the covered work as a whole under GPLv3.
- For binaries, provide complete Corresponding Source using an applicable §6 method. For downloads, one option is equivalent access to the matching source at the same place at no further charge. Separate files are fine. Private changes alone carry no publication requirement.

[Third-party notices](THIRD_PARTY_NOTICES.md) · [License texts](LICENSES/) · [Citation](CITATION.cff)
