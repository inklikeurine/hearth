# Theming and fonts

How TV interfaces let people change their look, how design tokens work in QML, what makes theme packs risky, and the open-source fonts Hearth can ship. Tags: [C] primary source read, [T] tested (Qt 6.12 through PySide6, headless, 2026-11-19), [S] secondary source, [M] memory.

## What we know

### How others do it
- **Kodi (Estuary):** a colour theme is an XML file of named colours; screens use names like `button_focus`, never hex; `defaults.xml` fills in any name a theme leaves out [C] ([colour themes](https://kodi.wiki/view/Colour_themes), [defaults.xml](https://github.com/xbmc/xbmc/blob/master/addons/skin.estuary/colors/defaults.xml)). Theme, colours, fonts and zoom (−30% to +30%) under Settings → Interface → Skin [C] ([skin settings](https://kodi.wiki/view/Settings/Interface/Skin)). Code GPL-2.0, art CC-BY-SA-4.0.
- **Projectivy Launcher (Android TV):** theme import and export, global font and size, icon packs, wallpaper sources, focus glow, tinting; Google Fonts downloads and wallpaper plugins (code) [C] ([releases](https://github.com/spocky/miproja1/releases)). No licence found.
- **Steam Big Picture:** Valve offers a layout toggle and file drops for screensavers [S]. Rich community themes (Decky CSS Loader) inject CSS into Steam's interface; their options are dropdowns, sliders, toggles, colour and image pickers [C] ([CSS Loader](https://docs.deckthemes.com/CSSLoader/Features/)).
- **Apple tvOS:** Light, Dark or Automatic; item size Default or Large (5 icons a row, not 6); contrast, motion and text size as everyday settings; no third-party themes [C] ([appearance](https://support.apple.com/en-us/guide/tv/atvb46af4f11/tvos)).
- **LG webOS:** layout, not looks: long-press OK on an app to move it, Back leaves edit mode [C] ([intelligent edit](https://www.lg.com/us/simroom/tvs/user-guide/2024/use-intelligent-edit)).
- More platforms' settings: [TV design](tv-design.md).

### Design tokens in QML
A design token is one named setting for the look, such as `accent = #4F8CFF` or `focusIn = 150 ms`. Screens ask the theme for a value by name and never hold a raw colour, size or time.
- A demo restyled a small QML home screen from one JSON file; a hostile file ran nothing, out-of-range values were clamped and a 1.01:1 colour pair was refused [T].
- Three bugs it caught, each now a rule [T]:
  - Text spilled out of tiles at large sizes: every text needs a width and `elide`, and the loader caps text size.
  - A button vanished in high contrast (its fill matched the background): an outline token, and a check for control colours close to the background.
  - A missing font was swapped silently (Qt used Inter for "Noto Sans"): the loader checks the family exists.
- Setting a colour from JavaScript (`color = …`) breaks its link to the theme; bindings only [T].
- A `Repeater` delegate with a `required property` loses `modelData` unless it declares that too [T].
- A property named `onAccent` works in Qt 6.12 [T].
- QML's `XMLHttpRequest` reads local files only with `QML_XHR_ALLOW_FILE_READ=1`, which Qt says is for trusted code only; C++ reads theme files [C] ([Qt docs](https://doc.qt.io/qt-6/qml-qtqml-xmlhttprequest.html)).

### What Bigscreen does that makes theming hard
Counts from `plasma-bigscreen` at commit `5c3b801` (110 QML files) [C]:
- Hard-coded colours: 2 hex, 12 named (`"white"` three times in the clock), 21 `Qt.rgba`.
- Colours worked out in code: `DelegateBackground.qml` guesses a light theme from background lightness and builds borders and shadows with maths.
- Focus drawn in 9 files with different sizes and scales.
- Text sizes and 28 animation durations written as literals.
- Its look comes from Plasma's global settings (`ColorScheme=BreezeDark`); without Plasma, Kirigami falls back to its built-in palette [C] (Kirigami `platformtheme.cpp`).
- Its look-and-feel package ships `Splash.qml`, which is code.
- Sounds and about 44 icons are fixed paths, outside any theme.

### Apps following the box's look
The freedesktop Settings portal gives apps, Flatpaks included, four appearance keys: `color-scheme`, `accent-color`, `contrast`, `reduced-motion` [C] ([portal spec](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Settings.html)).

### Theme-pack risks
- **Zip path traversal:** names like `../../x` write outside the target; check each resolved path stays inside [C] ([Android guide](https://developer.android.com/privacy-and-security/risks/zip-path-traversal)).
- **SVG:** Qt SVG has no script engine [C][T], but `<image href>` loads a local file by path, so an icon can pull a picture from elsewhere on the box [C] (`qsvghandler.cpp`). Qt 6.7+ has `Tiny12FeaturesOnly` [C].
- **Fonts:** CVE-2025-27363, a FreeType bug in variable-font parsing that can run code, reported exploited [S] ([The Hacker News](https://thehackernews.com/2025/03/meta-warns-of-freetype-vulnerability.html)).
- **Precedent:** a Firefox static theme is a manifest plus images and can't carry extension code [C] ([Extension Workshop](https://extensionworkshop.com/documentation/themes/static-themes/)).

### Open-source fonts
Makers' own legibility claims; none cite independent tests.

| Font | Licence | Scripts | Fedora package | Claim |
|---|---|---|---|---|
| Atkinson Hyperlegible Next | OFL 1.1 | Latin | `atkinson-hyperlegible-next-fonts`, 592 KiB, one file per weight | "Developed specifically to increase legibility for readers with low vision" ([repo](https://github.com/googlefonts/atkinson-hyperlegible-next)) |
| Noto Sans | OFL 1.1 | Latin, Greek, Cyrillic | `google-noto-sans-vf-fonts`, 1.4 MiB (per-weight `google-noto-sans-fonts`: 43.1 MiB) | None ([repo](https://github.com/notofonts/latin-greek-cyrillic)) |
| Inter | OFL 1.1 | Latin, Cyrillic, Greek, Vietnamese | `rsms-inter-fonts` | "Tall x-height", for screens |
| Source Sans 3 | OFL 1.1 | Latin, Cyrillic, Greek, Vietnamese | `adobe-source-sans-pro-fonts` | For UI |
| Red Hat Text | OFL 1.1 | Latin | `redhat-text-fonts` | Smaller x-height, narrower, for legibility |
| IBM Plex Sans | OFL 1.1 | Many in the repo | `ibm-plex-sans-fonts` | For UI |
| Fira Sans | OFL 1.1 | Latin, Cyrillic, Greek, Vietnamese | `mozilla-fira-sans-fonts` | None; repo archived |
| Lexend | OFL 1.1 | Latin, Arabic | None (only `texlive-lexend`) | Aids reading; no study cited |
| Open Sans, Roboto, Public Sans, Clear Sans | OFL 1.1 / Apache 2.0 | Latin and more | Packaged | Clear Sans archived 2023; Public Sans unmaintained |

Sizes come from Fedora 45's repository metadata [C] ([repodata](https://dl.fedoraproject.org/pub/fedora/linux/releases/45/Everything/x86_64/os/repodata/)). Variable ("vf") packages hold every weight in one file:

| Script | Package | Installed size (per-weight package) |
|---|---|---|
| Arabic | `google-noto-sans-arabic-vf-fonts` | 236 KiB (8.3 MiB) |
| Hebrew | `google-noto-sans-hebrew-vf-fonts` | 27 KiB (962 KiB) |
| Devanagari | `google-noto-sans-devanagari-vf-fonts` | 280 KiB (8.3 MiB) |
| Thai | `google-noto-sans-thai-vf-fonts` | 33 KiB (1.3 MiB) |
| Chinese, Japanese, Korean | `google-noto-sans-cjk-vf-fonts` | 31.2 MiB (124.6 MiB) |

Fedora's `default-fonts` metapackages (since Fedora 39) pull in these vf packages per language; all of `default-fonts` is 146.3 MiB [C] ([change page](https://fedoraproject.org/wiki/Changes/ImproveDefaultFontHandling)).

### Claude's proposals, waiting on the lead
- **Appearance page:** the controls stay in the applied look while a preview box shows the candidate; Apply, Undo, and Apply / Discard / Stay when Back leaves unapplied changes; about eight curated accents, each 3:1 against background and tiles, instead of a colour picker; every row a short list of named steps, not a slider; "Preset (changed)" with Reset always reachable; a live contrast readout against the WCAG floors; a 15-second "Keep this theme?" after applying an imported theme; hold Back 5 seconds anywhere for a built-in safe theme.
- **Theme packs:** a zip holding `theme.json` (64 KB at most), `preview.png` (640×360), `LICENSE.txt`, and optional wallpaper, sounds (2 s each at most) and icons from a fixed list; files named only through fixed slots, no URLs; a light and a dark mode allowed, one marked default.
- **Importer:** a locked-down helper unpacks, not the UI; the whole pack is refused for absolute paths, `..`, symlinks, duplicates, nested archives, more than about 64 files or 20 MB; files go only into known slots, typed by content; every image and sound re-encoded by Hearth and SVGs turned into PNGs; `theme.json` through the token checker; installed in a writable themes folder, never on a QML import path; USB only in 1.0.0.
- **Apps follow along:** publish dark/light, accent, contrast and reduced motion through the Settings portal.

## What we chose
- [Theming](../decisions/0016-theming-own-tokens-no-kirigami.md): Hearth's own tokens and controls, preview first, day/night toggle, no fonts in theme packs, Atkinson Hyperlegible Next with Noto Sans.
- Fonts, packages and theme packs: [design doc, Theme and controls](../design.md#theme-and-controls).

## Still to test
Theme-switch speed on a 4 GB box; whether apps follow the portal settings; whether the vf packages hold every glyph of the per-weight ones (`fc-list` on a real image); font RAM use. The proposals above: [questions and tasks](../questions-and-tasks.md).
