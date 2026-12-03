# Keeping the screensaver off over a film: the message-bus way

Claude's scope, 2026-12-01, at the lead's ask. Nothing here is decided.

## The gap

The screensaver over apps is held off when an app asks through Wayland (`idle-inhibit`): SDL apps and mpv do [M], and labwc honours it [C]. Other apps ask over the session message bus instead, and nothing in Hearth answers there yet, so the screensaver could cover their film:

- **`org.freedesktop.ScreenSaver`**: `Inhibit(app, reason)` gives back a number (a "cookie"); `UnInhibit(cookie)` lets go. Served at `/org/freedesktop/ScreenSaver` on the session bus ([freedesktop idle-inhibit spec](https://specifications.freedesktop.org/idle-inhibit/latest)) [C]. Used by unsandboxed apps.
- **The desktop portal's Inhibit** (`org.freedesktop.portal.Inhibit`): what Flatpak apps use, since the plain interface isn't reachable from their sandbox ([KDE bug 486506](https://bugs.kde.org/show_bug.cgi?id=486506), [Godot's patch](https://remotebranch.eu/Stowage/godot/commit/1a3a254e2604971b86e72331056299d9a7894803.patch)) [S]. The portal passes the request to a backend; which backends do Inhibit, and what they call in turn, isn't confirmed ([Arch wiki](https://wiki.archlinux.org/title/XDG_Desktop_Portal)) [S]. Firefox prefers the portal over the Wayland way when the portal is there ([niri issue 660](https://github.com/YaLTeR/niri/issues/660)) [S].

## Options

1. **Build it into the shell (Claude's pick).** The shell already owns `org.freedesktop.Notifications` on the session bus (`src/shell/system/notifications.cpp`), so it's the same pattern: own `org.freedesktop.ScreenSaver`, hand out cookies, drop an app's cookies when it leaves the bus, and hold `AppIdleWatcher` off while any cookie is out. Roughly 150 lines and a session-test step that calls it with `gdbus`. The interface is copied from the spec, not from code.
2. **Copy a bridge.** [inhibit-bridge](https://github.com/bdwalton/inhibit-bridge) (Go) turns `org.freedesktop.ScreenSaver` calls into logind idle inhibits [S]. labwc doesn't read logind's inhibits [M, its `src/idle.c` only reads Wayland's], so it would still need a piece of ours. Licence not checked. A second program to ship for a small job.
3. **Hold off while sound plays.** [wayland-pipewire-idle-inhibit](https://github.com/rafaelrc7/wayland-pipewire-idle-inhibit) holds idle off whenever audio plays, over `idle-inhibit` [S]. It catches apps that never ask, but music with a still picture would never get the screensaver, which is what burn-in protection is for. Worth keeping in mind, not as the main answer.

Hard to undo: little. Owning a bus name can be dropped later.

## Option 1 in detail: built into the shell

The lead asked for this one to be scoped (2026-12-01). Still Claude's proposal; nothing is decided.

### What it answers

From the [idle-inhibit spec](https://specifications.freedesktop.org/idle-inhibit/latest) ("Idle Inhibition Service 0.1 DRAFT") [C]:

- Bus name and interface `org.freedesktop.ScreenSaver`, object `/org/freedesktop/ScreenSaver`, on the session bus.
- `Inhibit(application_name: s, reason_for_inhibit: s) → cookie: u` and `UnInhibit(cookie: u)`. No signals.
- An inhibit also ends when the app leaves the bus, "which usually happens upon exit". So a player that crashes mid-film doesn't keep the screensaver off for ever.
- Older KDE apps call the same interface at `/ScreenSaver` (the spec's design notes) [C]. Answering there too costs one more line.

Left out: the extra methods KDE and GNOME add (`GetActive`, `Lock`, `SimulateUserActivity` and others). Nothing in Hearth locks the screen. Only worth adding if an app turns out to need one.

### How it fits what's there

- **A new `ScreenSaverInhibits` class in `src/shell/system`**, next to `notifications.cpp`, which already owns `org.freedesktop.Notifications` the same way: a Qt D-Bus adaptor, registered on `Buses::session()`. So in the dev box it's on the test bus only, never your desktop's.
- **It keeps a list of cookies, each with the caller's bus name, app name and reason.** A `QDBusServiceWatcher` on each caller drops that caller's cookies when it leaves the bus. One property for QML: `inhibited` (any cookie held).
- **Unknown cookies are ignored.** A second `Inhibit` from the same app gets its own cookie. An app may hold only a handful at once (say 10), as notifications are capped at ten in ten seconds, so a broken app can't grow the list.
- **`Main.qml`:** `AppIdleWatcher.running` becomes `!switcher.homeInFront && !failureOverlay.shown && !inhibits.inhibited`. Stopping the watcher already clears its idle state, so the screensaver also goes away if an app asks while it's showing.
- **The home screen's screensaver ignores these inhibits.** A film doesn't play behind the home screen, and a stuck app shouldn't keep the screensaver off there. Open question for the lead if that's wrong.
- **Logs:** each inhibit and its release goes to the log with the app name and reason, so "why didn't the screensaver start" can be answered from the log.

### The portal side

Flatpak apps call `org.freedesktop.portal.Inhibit`, and the portal hands that to a backend. Whether Hearth's backend forwards to `org.freedesktop.ScreenSaver` decides whether option 1 alone covers Flatpak apps. One source check, before building. If it doesn't forward, two ways on: point Inhibit at a backend that does (a `hearth-portals.conf` line), or have the shell also answer the backend interface (`org.freedesktop.impl.portal.Inhibit`). That's larger, because it uses portal request objects and sessions.

### Tests

- **Unit test (no bus needed, as `tst_system` does):** a cookie is given and taken back; a second app's cookie doesn't end the first's; a caller leaving the bus drops its cookies; unknown cookies change nothing; the per-app limit holds.
- **Session test, on the private test bus:** the session's test app gets an option to call `Inhibit` and stay on the bus. (A one-off `gdbus call` leaves the bus straight after, which by the spec ends its inhibit at once.) Open it, wait past the 2-second test screensaver: no screensaver. It calls `UnInhibit`: the screensaver comes. It's killed without letting go: the screensaver comes. No real hardware needed.

### Size and cost

About 150 lines of C++, a small `Main.qml` change, a unit test, an option in the test app, and one session part. No new packages: Qt D-Bus is already used. One evening's work, plus the portal source check.

### What it doesn't cover

Apps that never ask at all. For those, the screensaver covers the film after the delay, the same as on any desktop. Option 3 (hold off while sound plays) is the backstop if that turns out to matter.

## Before building

- Which portal backend Hearth ships for Inhibit (`src/session/hearth-portals.conf` names the wlr portal for screenshots only), and whether that backend calls `org.freedesktop.ScreenSaver`. One check of the backend's source.
- Which of the planned apps ask which way: Firefox, the Jellyfin client, Kodi, Moonlight. Can be tested in the dev box with `dbus-monitor` on the test bus; no real hardware needed.

When: any time after the screensaver over apps (done 2026-12-01). Not blocking anything else.
