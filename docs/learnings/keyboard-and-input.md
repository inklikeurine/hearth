# Keyboard and input

The Wayland protocols an on-screen keyboard uses, which apps speak them, keyboards to borrow from, how TV platforms lay out their keyboards, and what remotes send. Tags: [C] primary source read, [T] tested, [S] secondary source, [M] memory. Read 2026-11-20 to 11-26.

## What we know

### Keyboard protocols
- **input-method v2** (in wlroots): the keyboard program is told when a text box is focused and sends text back; one object per seat; it can grab the real keyboard [C] ([spec](https://wayland.app/protocols/input-method-unstable-v2)). v1 does the same job with a panel for keyboard windows; only KWin offers it [C] ([v1](https://wayland.app/protocols/input-method-unstable-v1)).
- **text-input v3**: the app's side [C] ([spec](https://wayland.app/protocols/text-input-unstable-v3)).
  - The app answers the compositor's `enter` with `enable` for the focused box, again each time focus moves between boxes, then `commit`; `disable` when no box has focus.
  - `set_content_type(hint, purpose)`: purpose `password` (8) or `pin` (9), with hint `sensitive_data` (0x80, don't store what's typed); hint `hidden_text` (0x40) hides characters.
- **virtual-keyboard v1** (in wlroots): a program acts as a physical keyboard, for keys with no text (Enter, arrows, Backspace); compositors should refuse untrusted clients [C] ([spec](https://wayland.app/protocols/virtual-keyboard-unstable-v1)).
- One typed letter: the app enables text input; the compositor activates the keyboard with the surrounding text and content type; the keyboard sends `commit_string("a")` and `commit(serial)`; the compositor passes the text to the app [C] for each event, [M] for the compositor's relay.
- labwc offers all three: [compositor and shell](compositor-and-shell.md).

### Which apps speak text-input v3 [C]

| Toolkit | v1 / v2 / v3 | Since | Source |
|---|---|---|---|
| Qt 6 | Yes / Yes / Yes | v3: 6.7.0. Prefers its own protocol, then v2, then v3; `QT_WAYLAND_TEXT_INPUT_PROTOCOL` overrides | [qwaylanddisplay.cpp](https://code.qt.io/cgit/qt/qtbase.git/tree/src/plugins/platforms/wayland/qwaylanddisplay.cpp) |
| GTK4 | No / No / Yes | 4.0.0; GTK 3.24 too | [gtkimcontextwayland.c](https://gitlab.gnome.org/GNOME/gtk/-/blob/main/gtk/gtkimcontextwayland.c) |
| SDL3 | No / No / Yes | 3.2.0; SDL2 since 2.0.16 | [SDL_waylandevents.c](https://github.com/libsdl-org/SDL/blob/main/src/video/wayland/SDL_waylandevents.c) |
| Firefox | Through GTK only | Depends on GTK | [IMContextWrapper.cpp](https://github.com/mozilla-firefox/firefox/blob/main/widget/gtk/IMContextWrapper.cpp) |

v3 is the one all four speak. Firefox doesn't pass a page's `inputmode="none"` on through text-input v3 [T]. Qt apps switch text input on with no text box focused [T].

### Which apps send the box's text
text-input v3's `set_surrounding_text` carries the box's text with the cursor and selection, counted in UTF-8 bytes; labwc 0.20.2 passes it to the keyboard as input-method v2's `surrounding_text` [C] ([text-input v3](https://wayland.app/protocols/text-input-unstable-v3), [input-method v2](https://wayland.app/protocols/input-method-unstable-v2)). Watched in the session test with `WAYLAND_DEBUG` [T]:

| App | Sends its text |
|---|---|
| GTK4 | On every change |
| Firefox | Always |
| Hearth's own Qt boxes | On every key |
| Qt test app | Only when the box takes focus |
| SDL3 | Never |

So the line above the keys shows exactly what an app sends, and adds what the on-screen keyboard types at once, before the app's word arrives. In SDL apps it shows only what the on-screen keyboard typed since the box took focus: letters from a real keyboard don't show.

### Keyboards to borrow from [C]

| Keyboard | Licence | What it offers | Limits |
|---|---|---|---|
| [plasma-keyboard](https://github.com/KDE/plasma-keyboard) (KDE, Qt 6 QML, v6.8.3) | Mostly GPL-2.0-only OR GPL-3.0-only; 56 files Qt's GPL-3.0-only | Layouts for dozens of languages, D-pad navigation (`keyboardNavigationEnabled`, which Bigscreen turns on), word candidates, composers for complex scripts | Speaks input-method v1, so KWin only; layouts are QML packages tied to its own key items |
| [Stevia](https://gitlab.gnome.org/World/Phosh/stevia) (Phosh, GTK, v0.59.0) | GPL-3.0-or-later | Drives input-method v2, virtual-keyboard and layer-shell on wlroots; completion (presage) and correction (hunspell) | Touch-first; needs phoc's private protocol, so it doesn't run on labwc. Fedora 45 ships 0.57.0 on GTK3 |
| [Qt Virtual Keyboard](https://github.com/qt/qtvirtualkeyboard) (v6.12.0) | GPL-3.0-only or commercial | QML layouts and styles, arrow-key navigation, prediction plug-ins | Runs inside one Qt app |
| [wvkbd](https://github.com/jjsullivan5196/wvkbd) (C, v0.21) | GPL-3.0 | Smallest example of the same protocols | Pointer and touch only |
| [Squeekboard](https://gitlab.gnome.org/World/Phosh/squeekboard) | GPL-3.0 [S] | Same protocols plus text-input v3 | Unmaintained |
| [Maliit](https://github.com/maliit/keyboard) (Qt 5, 2022) | LGPL | QML keyboard | No navigation code found |
| [Kodi's layouts](https://github.com/xbmc/xbmc/tree/master/system/keyboardlayouts) | GPL | 31 remote-friendly layout files, one per language | Data only |
| [gamepad-osk](https://github.com/0x90shell/gamepad-osk) (Go, SDL3) | MIT | A controller-driven keyboard | Small, new [S] |

No maintained open-source gamepad wheel (Steam's old Daisywheel) was found. GPL-2.0-only code doesn't mix with GPL-3.0 code.

### TV keyboard layouts
- No maker states its key arrangement in text; Google, Roku, Apple, Microsoft, Sony and Valve all NOT FOUND [C] ([Android](https://developer.android.com/training/tv/get-started/onscreen-keyboard), [Roku](https://developer.roku.com/dev/docs/dynamic-keyboard-base), [Apple HIG](https://developer.apple.com/design/human-interface-guidelines/virtual-keyboards)).
- Apple TV: a single-row keyboard with the Siri Remote, a grid with other devices; Play/Pause cycles lowercase, uppercase, numbers, symbols; hold a key for accents [C] ([enter text](https://support.apple.com/guide/tv/enter-text-atvb2ae48ba6/tvos)).
- Gboard on Google TV picks a layout per kind of field: text, email, password, number [C].
- Gamepad shortcuts that recur: X deletes, Y types a space (Windows' gamepad keyboard, Google's old ADT-1 kit) [C].
- Amazon Fire TV says to keep typing to a minimum [C] ([Amazon](https://developer.amazon.com/public/solutions/devices/fire-tv/docs/design-and-user-experience-guidelines)).

### Single row: a moving highlight or a scrolling row
- No maker documents a scrolling row; Apple doesn't say which tvOS does [C] ([Apple guide](https://developer.apple.com/library/archive/documentation/General/Conceptual/AppleTV_PG/CreatingaGreatTextInputExperience.html)).
- No study compares the two. Cursor-style TV typing runs about 8 words a minute [S] ([arXiv 2025](https://arxiv.org/html/2503.02133v1)); one study timed about 0.5 s per press [C] ([Google 2010](https://research.google.com/pubs/archive/36239.pdf)).
- Patents cover a moving highlight ([US 11,755,199](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/11755199)) and a looping carousel ([US 9,134,881](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/9134881)) [C]; claims not checked.
- A scrolling row needs its own reduced-motion mode; a moving highlight doesn't (WCAG 2.3.3 [C]). In Qt, centring is `highlightRangeMode` and wrapping `keyNavigationWraps` [C] ([ListView](https://doc.qt.io/qt-6/qml-qtquick-listview.html)).
- 26 letters fit one row at 1080p inside the safe margins at 52 px keys (round 2 mockup).

### Remotes
- The kernel decodes common infrared remote protocols itself. NEC remotes can't tell a held button from repeated presses, so "hold to do X" is unreliable on them. CEC over DisplayPort works only with specific active adapters. [C, kernel docs]
- The lead's WeChip W1 air mouse is one USB receiver (`248a:8367`, "Telink Wireless Receiver") showing up as four devices [T, `/sys/class/input`]: a mouse, "Consumer Control" (Back, Home, Menu, Select, arrows, volume, play/pause), "System Control" (power, sleep, wake) and a keyboard (letters, space, Backspace, arrows). So a remote can't be told from a keyboard by the keys it declares.
- Its power and mouse-mode buttons send nothing the box sees: power is infrared only, and it can learn the TV's power code ([hardware](hardware.md)).
- In Firefox, an air mouse's Back arrives as `BrowserBack` (some remotes send Escape), Home as `BrowserHome`, Menu as `ContextMenu`; a page can't cancel Firefox's history-back; game controllers reach Firefox only through the Gamepad API ([Firefox and web apps](firefox-and-web-apps.md)).
- labwc repeats a held bound key 25 times a second [T].
- Reading input devices needs the `input` group or a permission rule.

### Bigscreen's input handler [C, its `inputhandler` source]
- A background service reads game controllers (SDL3) and HDMI-CEC remotes (libcec), turns each button into a fake keyboard key and types it into the window in front through KWin's RemoteDesktop portal.
- Keyboard-like remotes pass straight through. Its tables disagree: CEC Back becomes Esc, the controller's Back becomes the Back key, B becomes Cancel plus Esc, so each app reads them its own way.
- "Auto-suppress" stops translating when a game wants the controller.
- Claude's proposal for Hearth's later gamepad and CEC program: keep Bigscreen's SDL3 and libcec code, its device watcher and its permission rules for the kernel's uinput device; deliver Hearth actions, not fake keys; a pass-through mode for games and game streaming that keeps only Home. No network access; logs nothing typed.

## What we chose
- Key handling and held keys: [design doc, Key handling](../design.md#key-handling).
- The keyboard's makeup, layouts and field kinds: [design doc, On-screen keyboard](../design.md#on-screen-keyboard).
- Gamepads and CEC later, in their own program: [design doc, Gamepads and HDMI-CEC](../design.md#gamepads-and-hdmi-cec).

## Still to test
Held-key repeat on a real infrared remote; other air mice; whether tvOS's row moves or scrolls. Open choices: [questions and tasks](../questions-and-tasks.md).
