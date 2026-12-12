# Compositor and shell

What each candidate compositor offers, what Fedora 45's labwc offers, and what the shell spike found running Hearth on labwc. Tags: [C] primary source read, [T] tested in the dev box (headless labwc unless noted), [S] secondary source, [M] memory. Compositor sources read 2026-11-20 (KWin `6145dc6`, labwc `aabfaf1`), niri's on 2026-11-25 and 2026-12-10 (`7aa0d0e`); spike 2026-11-22.

## What we know

### What Hearth needs from a compositor
One full-screen app at a time; Hearth's overlays drawn on top of it (wlr-layer-shell, the protocol that lets a program draw panels above other windows); switching apps and going home (wlr-foreign-toplevel); the on-screen keyboard typing into every app (input-method v2, text-input v3, virtual-keyboard v1: [keyboard and input](keyboard-and-input.md)).

### The candidates

| Compositor | Overlays and switching | Keyboard protocols | Accessibility, HDR | Weight, upkeep |
|---|---|---|---|---|
| **labwc** | Layer-shell; "overlay" draws above full-screen windows, "top" panels hide under them; foreign-toplevel activate un-minimizes, focuses and raises; full-screen requests handled [C] ([stacking](https://github.com/labwc/labwc/blob/aabfaf1/src/server.c#L615-L640), [foreign-toplevel](https://github.com/labwc/labwc/blob/aabfaf1/src/foreign-toplevel/wlr-foreign.c#L44-L52)) | input-method v2, text-input v3 (since 0.7.2), virtual-keyboard v1 (since 0.6.0) [C]. No RemoteDesktop portal: xdg-desktop-portal-wlr has Screenshot and ScreenCast only [S] | No screen-reader support (no AT-SPI or `KeyboardMonitor`); magnifier since 0.7.3; no colour filters; HDR10 since 0.20.0, off by default, needs the Vulkan renderer [C] ([config](https://github.com/labwc/labwc/blob/aabfaf1/docs/labwc-config.5.scd#L245-L249)) | Built on wlroots; stacks overlapping windows, after Openbox; turns down animations on principle [C] ([README](https://github.com/labwc/labwc/blob/82813b6/README.md)). Fedora 45: `labwc` 0.20.2, no Qt or GTK [C] ([Fedora](https://packages.fedoraproject.org/pkgs/labwc/labwc/fedora-45.html)). About 76 MB resident, weak evidence [S]. 50 authors and 355 commits in the year to 2026-11-20; lead maintainer Johan Malm; "conservative with new features" since early 2026 [C]. Refuses AI-generated contributions, issues included [C] ([CONTRIBUTING](https://github.com/labwc/labwc/blob/aabfaf1/CONTRIBUTING.md)) |
| **niri** | Layer-shell and wlr foreign-toplevel listed for 26.04 [S] ([wayland.app](https://wayland.app/protocols/wlr-layer-shell-unstable-v1)). Ignores foreign-toplevel's minimize and never reports a window minimized [C] ([foreign_toplevel.rs](https://github.com/niri-wm/niri/blob/7aa0d0e/src/protocols/foreign_toplevel.rs)). Blur behind layer-shell surfaces since 26.04, asked for through `ext-background-effect-v1` or set by a config rule; the default kind shows only the wallpaper, and blur of an app underneath is "experimental", recomputed whenever what's underneath changes [C] ([Window Effects](https://github.com/niri-wm/niri/wiki/Window-Effects)). Every animation can be turned off [C] ([Animations](https://github.com/niri-wm/niri/wiki/Configuration:-Animations)) | input-method v2, text-input v3, virtual-keyboard v1 listed for 26.04 [S] (wayland.app; the input-method and text-input rows came from cut-off pages). Key bindings that fire on release are newer than 26.04 [C] ([Key Bindings](https://github.com/niri-wm/niri/wiki/Configuration:-Key-Bindings)) | Basic Orca support since 25.08; with no screen it gives no window focus [C] ([Accessibility](https://github.com/niri-wm/niri/wiki/Accessibility)). HDR: not checked | Written in Rust on Smithay, not wlroots [C] ([Cargo.toml](https://github.com/niri-wm/niri/blob/7aa0d0e/Cargo.toml)). Lays windows in columns on a strip that scrolls sideways [C] ([README](https://github.com/niri-wm/niri/blob/7aa0d0e/README.md)). Fedora 45: `niri` 26.04-2.fc45 [C] (`dnf -C info niri` on the dev box). Its headless backend is for its own tests, with no command-line switch [C] ([headless.rs](https://github.com/niri-wm/niri/blob/7aa0d0e/src/backend/headless.rs)). Refuses LLM-made contributions, issues and comments included [C] ([CONTRIBUTING](https://github.com/niri-wm/niri/blob/7aa0d0e/CONTRIBUTING.md)) |
| **KWin** alone | Layer-shell "overlay" above full-screen windows; no foreign-toplevel; switching through KWin scripts or KDE's own window-management protocol [C] ([layer map](https://github.com/KDE/kwin/blob/6145dc6/src/layershellv1window.cpp#L216-L230)). `WindowThumbnail` gives a live window view in QML, inside KWin effects only [C] | input-method v1 only, for the one program KWin starts; text-input v2 and v3; no virtual-keyboard, but KDE's `fake_input`; libei as a plugin [C] | Orca keyboard support since Plasma 6.4; zoom; colour-blindness filter; HDR since Plasma 6.0 [C] ([a11y](https://github.com/KDE/kwin/blob/6145dc6/src/a11ymanager.cpp)) | Fedora 45 pulls Qt 6, about 22 KDE Frameworks and Plasma libraries [C] ([kwin](https://packages.fedoraproject.org/pkgs/kwin/kwin/fedora-45.html)). 158 authors, 2,218 commits in the year [C]. KDE has no adopted AI policy [S] |
| **Qt Wayland Compositor** (Hearth as its own compositor) | No layer-shell, so the home screen must be the compositor [C] ([CMakeLists](https://github.com/qt/qtwayland/blob/v6.11.3/src/compositor/CMakeLists.txt)) | text-input v2 and v3; no input-method or virtual-keyboard [C] | No accessibility, fractional scale or colour management found in its code [C] | Meant for eglfs; used inside Qt Application Manager and LG's webOS OSE [C] ([webOS OSE](https://www.webosose.org/docs/guides/core-topics/graphics-input/)) |
| **Weston** (kiosk-shell) | Only background, normal and hidden layers: no overlay; a custom shell is C code inside the compositor [C] ([kiosk-shell.c](https://gitlab.freedesktop.org/wayland/weston/-/blob/main/kiosk-shell/kiosk-shell.c)) | text-input v1 and input-method v1 only; v3 has sat in an open merge request for years [C] ([protocols](https://gitlab.freedesktop.org/wayland/weston/-/blob/main/protocol/meson.build)) | HDR colour management | Light; Fedora 45 has 15.0.1 |
| **cage** | One app, no layer-shell [C] | No input-method or text-input [C] | — | — |
| **gamescope** | — | — | — | Needs Vulkan, which many floor-level graphics lack or half-support [M] |

labwc and niri lay out windows differently, but Hearth shows one full-screen app at a time, so the layout style barely matters (Claude's reading). What carries the shell from one to the other is the standard protocols it uses, not wlroots: niri isn't built on wlroots. The parts that are wlroots' own, such as the `WLR_*` settings the headless session tests start labwc with, don't carry over.

Plasma Bigscreen runs on KWin with plasmashell (`kwin_wayland "plasmashell -p org.kde.plasma.bigscreen"`) [C] ([repo](https://github.com/KDE/plasma-bigscreen)). KDE says it isn't a daily driver yet [S]. Couch, a GTK4 Jellyfin 10-foot UI, runs under cage [S] ([repo](https://codeberg.org/robland/couch)).

### What Fedora 45's labwc offers [C]
labwc 0.20.2-2.fc45, listed with `wayland-info` (`WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 labwc -S wayland-info`):

| Need | Protocol (version) |
|---|---|
| Overlays over an app | `zwlr_layer_shell_v1` (4) |
| On-screen keyboard | `zwp_input_method_manager_v2` (1), `zwp_text_input_manager_v3` (1), `zwp_virtual_keyboard_manager_v1` (1) |
| Listing apps, bringing one forward | `zwlr_foreign_toplevel_manager_v1` (3), `ext_foreign_toplevel_list_v1` (1) |
| Display settings | `zwlr_output_manager_v1` (4); no colour-range setting in it [M] |
| Screen off and on | `zwlr_output_power_manager_v1` (1) |
| Screensaver, keeping the screen on | `ext_idle_notifier_v1` (2), `zwp_idle_inhibit_manager_v1` (1) |
| Limits for sandboxed apps | `wp_security_context_manager_v1` (1) |
| Screenshots | `zwlr_screencopy_manager_v1` |
| HDR | `wp_color_management_v1` only with HDR on and the Vulkan renderer |

All 53 interfaces also include fractional scale, viewporter, presentation time, session lock, data control, virtual pointer and the xdg exporters. Blur (`ext-background-effect-v1`) isn't offered [C] ([protocol](https://wayland.app/protocols/ext-background-effect-v1)).

### Running Hearth on labwc [T]
- A layer-shell overlay over full-screen Firefox takes the keys while open and gives them back.
- labwc's key bindings catch Back, Home, Menu, Esc and Backspace from every device before apps and the keyboard grab, including keys from Hearth's own virtual keyboard: a Backspace sent that way loops back to the shell. Deleting goes through input-method v2's "delete text before the cursor" instead.
- labwc repeats a bound key while it's held, 25 times a second after 600 ms (its defaults [C]); `onRelease="yes"` makes a binding fire once on release.
- Each binding starts a program: Qt took about 30 ms to start and pass a command, against a 40 ms gap between repeats; a few lines of C (`hearth-send`) take about 3 ms.
- labwc's full-screen window rule can only toggle, so it undoes full screen for apps that start that way; `Maximize` did nothing. The shell asks through foreign-toplevel instead.
- Going home by minimizing the app and bringing it back un-minimized keeps it running.
- labwc runs its `-S` command without a shell: `VAR=value command` fails, `env VAR=value command` works.
- Stevia can't run on labwc: it waits for `zphoc_device_state_v1`, Phosh's private protocol, before showing a keyboard [C] (`src/pos-wayland.c`).
- Qt 6.11 switches text input on whenever one of its windows gets the keyboard, even with no text box focused; labwc passes it on [T, Wayland message log]. A keyboard that opens for that covers the app.
- What Firefox 160 says each web field is (text-input v3 purpose): password fields ask for hidden text and sensitive data (`0xc0`); email, number, tel and url have their own purposes; `inputmode="numeric"` asks for digits; `inputmode="none"` isn't passed on.
- A keyboard grab sends key codes plus the keymap of whichever keyboard pressed them; libxkbcommon reads the names.
- Fedora 45's `qt6-qtwayland-devel` lacks `qt6waylandclient_metatypes.json`, which Qt's build asks for when a QML program links the Wayland client library directly; linking it through a small library of its own avoids it.
- The Back round trip, shell to extension to page and back, took 7–8 ms at worst.
- On the OptiPlex's UHD 630, labwc 0.20.2 starts with the Vulkan renderer (`WLR_RENDERER=vulkan`, Mesa 26.2.8) and with OpenGL (`gles2`, driver `iris`), headless on the real GPU, and apps connect to both [T, 2026-12-05]. labwc logs the Vulkan renderer as "only experimental and not expected to be ready for daily use".

### Where the session's messages go [T]
On the image in a VM, 2026-12-10, nothing the session prints reaches the journal: not the shell's QML warnings, not `hearth-session`'s own lines, not labwc's. greetd's own lines are there, so the output is lost somewhere between greetd and the journal; where, not checked. Developer mode's "More logs" (labwc's debug messages) is lost with it, as are warnings the diagnostics bundle should carry. Fedora 45's Qt can write to the journal itself (`libQt6Core` calls `sd_journal_send`) [C], but that would cover only Qt programs.

### Keeping the screensaver off over a film
- Apps ask in one of two ways. Over Wayland (`idle-inhibit`): SDL apps and mpv do [M], and labwc honours it [C]. Over the session message bus: `org.freedesktop.ScreenSaver` at `/org/freedesktop/ScreenSaver`, `Inhibit(application_name, reason) → cookie` and `UnInhibit(cookie)`, no signals; an inhibit also ends when the app leaves the bus; older KDE apps call it at `/ScreenSaver` [C] ([idle-inhibit spec](https://specifications.freedesktop.org/idle-inhibit/latest)).
- Flatpak apps use the desktop portal's `org.freedesktop.portal.Inhibit` instead, which hands the request to a backend. Firefox prefers the portal over the Wayland way when the portal is there [S] ([niri issue 660](https://github.com/YaLTeR/niri/issues/660)). Hearth's portal file sends Inhibit to xdg-desktop-portal-gtk (1.15.3 in Fedora 45). It decides once, at its start, whether GNOME's session manager is there; when it isn't, as in Hearth, it calls `Inhibit(app ID, reason)` on `org.freedesktop.ScreenSaver` for "idle" requests and refuses the other kinds; `UnInhibit` when the app's request closes; and asks `GetActive` once and listens for `ActiveChanged`. It doesn't need the name to be on the bus at its start [C] ([inhibit.c](https://github.com/flatpak/xdg-desktop-portal-gtk/blob/1.15.3/src/inhibit.c)). The request is held by the portal's own bus connection, not the app's; whether the portal closes it when a Flatpak app quits without letting go is unconfirmed [M].
- labwc doesn't read logind's idle inhibits [M, its `src/idle.c` reads only Wayland's], so a bridge to logind ([inhibit-bridge](https://github.com/bdwalton/inhibit-bridge), Go) wouldn't be enough on its own. [wayland-pipewire-idle-inhibit](https://github.com/rafaelrc7/wayland-pipewire-idle-inhibit) holds idle off whenever sound plays, which would also stop the screensaver over music with a still picture [S].
- Built (the lead agreed 2026-12-07): `ScreenSaverInhibits` in `src/shell/system` answers `Inhibit`, `UnInhibit` and `GetActive` at both paths and sends `ActiveChanged`, on `Buses::session()`. While anything holds a request, the screensaver over apps doesn't start; on Hearth's own screens it still does. The session test's `j-keepon` app holds a request: no screensaver while it's open, and the screensaver returns once it's closed. Not tried with a real Flatpak app through the portal: not now (the lead, 2026-12-07).

## What we chose
- [labwc for 1.0.0](../decisions/0015-labwc-for-1-0.md), [niri before 2.0.0](../decisions/0020-niri-before-2-0.md), [Borrow from Bigscreen, write the shell fresh](../decisions/0012-borrow-from-bigscreen-write-shell-fresh.md).
- What ties Hearth to labwc, and what niri needs instead: [design doc, Session setup](../design.md#session-setup).
- How the shell is built: [shell.md](../shell.md).

## Still to test
On real hardware: labwc drawing straight to the screen with its default renderer on floor graphics; an overlay over playing video dropping no frames (both in milestone 2); RAM with one web app playing, on the ThinkCentre and on the OptiPlex limited to 4 GB (`mem=4G`) (before alpha); TV colour range (with the Display page). Not now (the lead, 2026-12-07): HDR, and with it the Vulkan renderer on a screen. Whether Orca can read apps on labwc without key grabs.
