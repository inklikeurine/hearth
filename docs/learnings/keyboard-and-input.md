# Keyboard and input

The Wayland protocols an on-screen keyboard uses, which apps speak them, keyboards to borrow from, how TV platforms lay out their keyboards, and what remotes send. Tags: [C] primary source read, [T] tested, [S] secondary source, [M] memory. Read 2026-11-20 to 11-26; Qt Virtual Keyboard 2026-12-10.

## What we know

### Keyboard protocols
- **input-method v2** (in wlroots): the keyboard program is told when a text box is focused and sends text back; one object per seat; it can grab the real keyboard [C] ([spec](https://wayland.app/protocols/input-method-unstable-v2)). v1 does the same job with a panel for keyboard windows; only KWin offers it [C] ([v1](https://wayland.app/protocols/input-method-unstable-v1)).
- **text-input v3**: the app's side [C] ([spec](https://wayland.app/protocols/text-input-unstable-v3)).
  - The app answers the compositor's `enter` with `enable` for the focused box, again each time focus moves between boxes, then `commit`; `disable` when no box has focus.
  - `set_content_type(hint, purpose)`: purpose `password` (8) or `pin` (9), with hint `sensitive_data` (0x80, don't store what's typed); hint `hidden_text` (0x40) hides characters.
- **virtual-keyboard v1** (in wlroots): a program acts as a physical keyboard, for keys with no text (Enter, arrows, Backspace); compositors should refuse untrusted clients [C] ([spec](https://wayland.app/protocols/virtual-keyboard-unstable-v1)).
- One typed letter: the app enables text input; the compositor activates the keyboard with the surrounding text and content type; the keyboard sends `commit_string("a")` and `commit(serial)`; the compositor passes the text to the app [C] for each event, [M] for the compositor's relay.
- labwc offers all three: [compositor and shell](compositor-and-shell.md).
- labwc passes on an app's later text and box kind only when the app sent them in the same commit that switched text input on [T]; that this is wlroots' rule is [M]. Watched with `WAYLAND_DEBUG` in the session test, 2026-12-13:
  - Qt 6.11.2 switches text input on when its window takes focus, before any box has it, and sends a box's kind later in a commit of its own. The keyboard gets only the box's cursor, never its kind or text, so it can't tell a password box from any other [T] ([6.11.2's input context](https://github.com/qt/qtbase/blob/v6.11.2/src/plugins/platforms/wayland/qwaylandinputcontext.cpp)).
  - Qt 6.12.1 switches off and on again for each box and sends its kind in that commit, so the keyboard gets it [T] ([6.12.1's input context](https://github.com/qt/qtbase/blob/v6.12.1/src/plugins/platforms/wayland/qwaylandinputcontext.cpp)).
  - Both send a password box as hint `sensitive_data` (128) with purpose `normal` (0), and send its real text as the surrounding text [T].
  - Qt 6.12.1, coming back to the box it just left, sends `enable` with only what changed since (cursor rectangle, surrounding text, content type), and commits only if the cursor rectangle or content type changed; nothing changed, so there's no commit and labwc never sees the `enable` ([#23](https://github.com/inklikeurine/hearth/issues/23)) [C] ([6.12.1's text input](https://github.com/qt/qtbase/blob/v6.12.1/src/plugins/platforms/wayland/qwaylandtextinputv3.cpp)). Still the same on Qt's 6.12 and dev branches on 2026-12-18 [C]. Hearth's own text box works around it: while it doesn't have focus, its "Latin" hint is flipped and its cursor sits at the other end, so all three have changed when focus comes back; then both go back as they were. That it works is read from the same source, not yet run.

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

- Firefox ignores the input method's request to delete text (`delete_surrounding_text`) when all of a box's text is selected, as it is when its address bar opens; a Backspace key press through virtual-keyboard v1 deletes the selection [T, 2026-12-16]. labwc's binding for a plain Backspace catches that press too, unless a modifier it doesn't bind, such as Num Lock's, is held [T].

### SDL apps without a text area
- SDL 3.2 on Wayland: starting text input enables text-input v3 and sends the box's kind; it sends a cursor rectangle only once the app has set a text area (`SDL_SetTextInputArea`) [C] ([SDL_waylandkeyboard.c](https://github.com/libsdl-org/SDL/blob/release-3.2.x/src/video/wayland/SDL_waylandkeyboard.c)).
- Without one, Hearth's keyboard sees no text box and doesn't open: the session test's SDL app with its text area taken out [T, 2026-12-12]. With one, it opens and types, as the session test checks.
- Steam Link (Flathub `com.valvesoftware.SteamLink`, version 1.4.5.326) is Qt 6 Widgets and SDL3 [C] ([Flathub recipe](https://github.com/flathub/com.valvesoftware.SteamLink/blob/master/com.valvesoftware.SteamLink.yml); the program's linked libraries). It starts SDL text input and never sets a text area [C, the SDL functions its program uses], so its text box gets no keyboard. What the box is for: not known.
- RetroArch (Flathub `org.libretro.RetroArch`) draws through its own Wayland code, which has no text-input support [C, a search of its source], and has its own keyboard in its menus [M]. Its optional SDL3 mode starts text input when its window opens [C] ([sdl3_common.c](https://github.com/libretro/RetroArch/blob/master/gfx/common/sdl3_common.c)); with no text area, Hearth's keyboard stays shut over the game.

### Keyboards to borrow from [C]

| Keyboard | Licence | What it offers | Limits |
|---|---|---|---|
| [plasma-keyboard](https://github.com/KDE/plasma-keyboard) (KDE, Qt 6 QML, v6.8.3) | Mostly GPL-2.0-only OR GPL-3.0-only; 56 files Qt's GPL-3.0-only | Layouts for dozens of languages, D-pad navigation (`keyboardNavigationEnabled`, which Bigscreen turns on), word candidates, composers for complex scripts | Speaks input-method v1, so KWin only; layouts are QML packages tied to its own key items |
| [Stevia](https://gitlab.gnome.org/World/Phosh/stevia) (Phosh, GTK, v0.59.0) | GPL-3.0-or-later | Drives input-method v2, virtual-keyboard and layer-shell on wlroots; completion (presage) and correction (hunspell) | Touch-first; needs phoc's private protocol, so it doesn't run on labwc. Fedora 45 ships 0.57.0 on GTK3 |
| [Qt Virtual Keyboard](https://github.com/qt/qtvirtualkeyboard) (v6.12.1; Fedora 45: 6.11.2) | GPL-3.0-only or commercial | QML layouts and styles, arrow-key navigation, prediction plug-ins | Runs inside one Qt app; [read closely below](#qt-virtual-keyboard-read-closely) |
| [wvkbd](https://github.com/jjsullivan5196/wvkbd) (C, v0.21) | GPL-3.0 | Smallest example of the same protocols | Pointer and touch only |
| [Squeekboard](https://gitlab.gnome.org/World/Phosh/squeekboard) | GPL-3.0 [S] | Same protocols plus text-input v3 | Unmaintained |
| [Maliit](https://github.com/maliit/keyboard) (Qt 5, 2022) | LGPL | QML keyboard | No navigation code found |
| [Kodi's layouts](https://github.com/xbmc/xbmc/tree/master/system/keyboardlayouts) | GPL | 31 remote-friendly layout files, one per language | Data only |
| [gamepad-osk](https://github.com/0x90shell/gamepad-osk) (Go, SDL3) | MIT | A controller-driven keyboard | Small, new [S] |

No maintained open-source gamepad wheel (Steam's old Daisywheel) was found. GPL-2.0-only code doesn't mix with GPL-3.0 code.

### Qt Virtual Keyboard, read closely
Source: tag v6.12.1 of the GitHub mirror. Links go to that tag.
- **How text reaches an app.** It's a Qt input-method plug-in, loaded with `QT_IM_MODULE=qtvirtualkeyboard`. It types into the focused box in its own process, and has no Wayland code at all [C] ([platforminputcontext.cpp](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/virtualkeyboard/platforminputcontext.cpp)). Typing into other apps would take a hidden stand-in box in `hearth-keyboard` and a translation into input-method v2 calls.
- **The catch.** It hides itself when its program has no focused box [C]. Hearth's layer-shell strip never takes focus (taking it would make the app switch text input off), so the stand-in would have to be forced in through Qt's platform-plugin layer, which isn't stable public API [M]. Backspace and Enter go to the focus window, or to the program's first window with `QT_VIRTUALKEYBOARD_FORCE_EVENTS_WITHOUT_FOCUS` set [C] ([qvirtualkeyboardinputcontext.cpp](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/virtualkeyboard/qvirtualkeyboardinputcontext.cpp)).
- **Arrow keys.** Built in, and switchable while running since Qt 6.11 (`VirtualKeyboardSettings.arrowKeyNavigationEnabled`) [C]. It reads only the arrows and Return, and moves a point across the keys, picking the key under it [C] ([Keyboard.qml](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/components/Keyboard.qml), `navigateToNextKey`).
- **Layouts.** Rows of keys in QML, with extra folders through `QT_VIRTUALKEYBOARD_LAYOUT_PATH`; rows don't scroll; nothing like a gamepad wheel [C]. A layout per kind of field comes from the box's Qt hints (`dialpad`, `digits`, `numbers`, `symbols`) [C]. 45 language folders plus Chinese, Japanese, Korean and Thai input methods; the files use its own key items, so they can't be lifted as they are [C].
- **Shift.** One press shifts the next letter, two presses within the double-click time lock it, one more turns it off [C] ([shifthandler.cpp](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/virtualkeyboard/shifthandler.cpp)). Digits don't turn into symbols on Shift unless a layout does it [C].
- **Suggestion list and typed line.** The list sits above the keys, set in `Keyboard.qml`; a style can't move it [C]. Its public model (`QVirtualKeyboardSelectionListModel`) lets a program draw its own list [C]. "Full screen mode" shows the box's text in the panel, and nothing for a password box [C].
- **Styles.** One QML file of components (key, Enter, Shift, suggestion row, highlight) [C] ([KeyboardStyle.qml](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/styles/KeyboardStyle.qml)).
- **The hunspell plug-in.** Completes and corrects the word being typed, which it holds as unfinished preedit text until Space or a pick [C] ([hunspellinputmethod.cpp](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/plugins/hunspell/module/hunspellinputmethod.cpp)). A word hunspell doesn't know goes into a user list of up to 100 words, ranked first and saved at once in `~/.config/qtvirtualkeyboard/hunspell/userdictionary-<language>.txt`. It learns nothing in sensitive or hidden boxes and suggests nothing in hidden or no-prediction boxes [C] ([hunspellinputmethod_p.cpp](https://github.com/qt/qtvirtualkeyboard/blob/v6.12.1/src/plugins/hunspell/module/hunspellinputmethod_p.cpp)). It doesn't rank by how often a word is typed [C]. Fedora 45's package links the system hunspell [T, `dnf repoquery` in the dev box].
- **Licence.** The code is `LicenseRef-Qt-Commercial OR GPL-3.0-only`. It mixes with Hearth's GPL-3.0-or-later, and the program as shipped would be GPL-3.0-only [C].
- **What it would have replaced.** The layouts, the key grid's arrow movement, the key screens and Shift: about 900 of `hearth-keyboard`'s 3,000 lines. The Wayland link, text-box tracking, key rules, typed line and wheel would have stayed Hearth's own. Everything needed is reachable from outside (settings, layout and style folders, public models), so neither a fork nor a patched package would have been needed.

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
- Hearth's own engine, borrowing from Qt Virtual Keyboard rather than built on it: [design doc, On-screen keyboard](../design.md#on-screen-keyboard).
- Gamepads and CEC later, in their own program: [design doc, Gamepads and HDMI-CEC](../design.md#gamepads-and-hdmi-cec).

## Still to test
Held-key repeat on a real infrared remote, once the receiver is bought. Other air mice come with testers. Open choices: [questions and tasks](../questions-and-tasks.md).
