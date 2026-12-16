# The shell, for contributors

The shell is the program that draws Hearth: the home screen, the menu, the overlays and Settings. This page says where its parts are and how to work on them. What it should do is in the [design doc](design.md#4-shell); what's left is in the [roadmap](roadmap.md).

## Running it

| What | How |
|---|---|
| Every check | `tools/dev/check` (`--fix` reformats) |
| A whole session in a window | `tools/dev/session`, after a build |
| Just the shell, as a window | `build/src/shell/hearth-shell` in the dev box (no app switching: there's no labwc around it) |
| Every control, in both themes | `build/tests/gallery/hearth-gallery [high-contrast]` |
| The session test, with pictures | `tests/session/run.sh build PICTURE_FOLDER` |

In the dev box nothing the shell does reaches your desktop: it uses no message bus, so power buttons, notifications and media keys do nothing there. `src/shell/system/buses.cpp` decides that. A test can start a private session bus and name it in `HEARTH_TEST_BUS`, as the session test does for notifications and requests to keep the screen on; there's never a system bus.

In a dev session, `hearth-send test-screensaver-quick` makes the screensaver over apps start after two seconds instead of minutes, for the session test; `hearth-send test-screensaver-normal` undoes it. A normal session ignores both.

## How a session fits together

1. greetd runs `hearth-session` for a profile ([src/session](../src/session)).
2. That writes the profile's labwc settings (`hearth-shell --write-labwc`), then starts labwc.
3. Inside labwc it starts the on-screen keyboard and the shell, and starts the shell again if it crashes. After three crashes in a row it shows a failure screen on its own (`hearth-shell --failure HEARTH-SESSION-001`), and OK starts the shell again.
4. labwc catches Back, Home, Menu, Esc, Backspace and the volume keys from every device and runs `hearth-send`, which passes them to the shell over a socket only this user can open.
5. The shell's `KeyRouter` decides what the key means now; `AppSwitcher` keeps one app in front, through labwc's window-switching protocol.

Settings pages are QML files in `src/settings/`, compiled into the shell as the `Hearth.Settings` module and drawn in the shell's own window, which is why the menu can blur over them. Their values go through `ShellSettings` (`src/shell/apps/shellsettings.cpp`) into `~/.config/hearth/shell.ini` and `keyboard.ini`; the keyboard watches those files and re-reads them when they change. The box-wide pages (Network, Time and language, Updates, Developer mode, Reset) go through `NetworkSettings`, `TimeAndLanguage` and `BoxSettings` in `src/shell/system`. A change that needs root starts `hearth-settings@CHANGE.service`, which runs the image's settings helper (`src/image/mkosi.extra/usr/lib/hearth/settings`); in the dev box they say they're not on a Hearth box. The pages are a development UI, to be redesigned once the features behind them are learned.

## Where things are

| Folder | QML module | What's in it |
|---|---|---|
| `src/shell/theme` | `Hearth.Theme` | Theme tokens and the built-in themes |
| `src/shell/controls` | `Hearth.Controls` | Hearth's own controls: buttons, tiles, list rows, toggles, sliders, text boxes, dialogs, icons |
| `src/shell/apps` | `Hearth.Apps` | The installed apps, starting them, the profile's settings file |
| `src/shell/session` | `Hearth.Session` | Windows, app switching, keys from labwc, the menu API, labwc's settings |
| `src/shell/system` | `Hearth.System` | Power, network state, volume, notifications, media players, idle time, apps asking to keep the screen on, updates (restart at a quiet moment, the good-boot report, rollback news), the installer's client, the recovery menu's choices |
| `src/shell/failures` | `Hearth.Failures` | Failure screens, [error codes](error-codes.md), QR codes |
| `src/shell/overlays` | `Hearth.Overlays` | Windows above apps (layer shell) |
| `src/shell/panels` | `Hearth.Panels` | The status bar, the system menu, notifications, volume, the screensaver |
| `src/settings` | `Hearth.Settings` | Settings and its pages |
| `src/shell` | `Hearth.Shell` | `Main.qml`, which ties them together, and the home screen; `Installer.qml`, shown instead on the USB stick (`hearth.installer` on the kernel command line); `Recovery.qml`, shown instead when the image's recovery helper opens the menu (`/run/hearth-recovery`); `SessionFailure.qml`, after three crashes in a row |
| `src/keyboard` | — | `hearth-keyboard`, the on-screen keyboard: its layouts, the kinds of text box, its settings, and its link to labwc through input-method v2 and virtual-keyboard v1. The two protocol files in `protocol/` are Stevia's, unchanged; the build fails if their checksums don't match |
| `src/profiles` | — | Who may do what, and whose PIN is asked for when. Only the rules: what touches the box goes through `ProfileBox`, which only the tests have a version of so far |
| `src/send` | — | `hearth-send` |
| `src/session` | — | `hearth-session`, labwc's settings, the systemd target, the portal file |

## Rules that aren't obvious from the code

- Every colour, size and duration comes from the theme: `Theme.tokens.…`.
- Focus never follows the pointer; everything works with arrows, Select and Back.
- Every control gets an accessible name and role.
- Every string goes through KI18n: `KI18n.i18n("…")` in QML.
- Every failure gets a screen and an error code, listed in [error-codes.md](error-codes.md); a test compares the two.
- Each feature ships with its settings page and its failure screens.
- Tests wait for things to happen, never for a fixed time: the dev box shares its processor.
- Fedora's Qt drops `console.log`; use `console.warn`. On a box, warnings are in the journal: `journalctl -t hearth-shell`.
- Read sysfs files whole, with `readAll()`: they say they're 4096 bytes long, so `atEnd()` never comes.
- In an overlay window, it's the window that shows, so an item's own `visible` never changes. Act when the window shows, and don't count on its size then: it has none yet.
- A session-test picture is taken as soon as the test sees a panel open, which can be while it's still sliding in. A half-drawn panel in a picture is timing, not a bug.
- In a test, a one-off `gdbus call` leaves the bus straight away, which ends anything it asked for that lasts while it's connected, such as a screensaver inhibit. Keep a program on the bus instead.
