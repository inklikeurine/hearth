# Hearth design
The spec, current state only. What's built is in [status](status.md); facts and sources are in [docs/learnings/](learnings/).

How to read it:
- **Decided**: the lead's, with a decision record, linked.
- **Agreed**: the lead's, with no record yet. Lines with no label are the lead's too.
- **Provisional**: the lead's for now, to be confirmed or tested (the line says which).
- **Waiting on the lead**: Claude's proposals, nothing decided. The [roadmap](roadmap.md) grid shows which piece of work each one blocks; [questions and tasks](questions-and-tasks.md) has the questions.
- **Claude's pick**: a technical call Claude made and built; the lead can overturn it. The built ones are listed in [status](status.md).
- **Claude's proposal** or **Claude's note**: Claude's, not decided.

## 1. Goals (the lead's)
1. Easy to install and keep running. Like a basic fridge: it works, and updates happen without the user noticing.
2. Replaces a smart TV. TV remotes as first-class input with sensible defaults, every app usable with a remote or controller, all settings reachable from the remote.
3. Local only. No telemetry, no collecting user data. Users can configure their box however they like.
4. Secure. AI makes attacks faster and cheaper, so security is a priority from day one.
5. Well documented. Easy-to-follow code, easier docs.
6. A plan for thorough agentic review that fits a solo developer working with AI (how it's done now: [Repo and code checks](#repo-and-code-checks)).
7. Anything the co-designer spots.

### Nice to haves
The following features are classified as "nice to have".
1. Phone pairing (as a remote and as a connected device), in 2.0.0
2. web apps as first-class apps (in 1.0.0; work starts near the end, after the shell and most of the UI are settled)

## 2. Rules for every part

### How we work
- **Features and their screens together:** each feature is built with the settings page that controls it and its failure screens (the lead, 2026-11-24).
- **Design doc and roadmap**: this doc is a component map with a short spec per component; facts live in the [learnings](learnings/) docs, linked. Milestones are GitHub milestones, used to track how complete a feature is and whether it's ready to ship. Milestones go part by part. Every milestone gets broken into tasks, not necessarily now.
- **Product code**: the roadmap grid shows which open decision blocks which piece of work. A piece of work can start once nothing in the grid blocks it, and only when the lead asks.
- **Development:** In a Fedora 45 distrobox on the lead's machine ([dev environment](dev-environment.md)). Spike code lives on a local-only `spikes` branch that is never pushed.
- **The repo:** uses GitHub's free features: milestones, labels, Actions, Projects, security and code-quality tools, bots.
- **Parked**: the lighter-Firefox review closer to 1.0; a boot-time target, later.

### Which apps
- The plan doesn't name specific apps or web services. Native apps are developed in their own repos, later; which apps to include isn't decided now (the lead, 2026-11-24).
- Agreed (the lead, 2026-12-12; may be revisited): gaming on the box's own hardware is out of scope; game streaming (Moonlight, Steam Link) is in. Emulators such as RetroArch can be installed like any app, but Hearth doesn't test or tune for them.

### Licence, borrowing, upstreams

- **Licence:** GPL-3.0-or-later. GPL-2.0-only code, such as Bigscreen's link redirector, stays a separate program or is rewritten.
- **Borrowing:** borrow freely from open-source projects, with credit.
- **Upstream etiquette:** Before contributing anything to upstream (code, a bug report, an issue), look for an AI policy. Follow it if there is one; if there isn't, assume they don't want AI-assisted input and keep our changes in our own repo. This only needs to be looked into if we are going to submit something upstream. Not beforehand.
- **No Chromium:** our development doesn't build on or ship Chromium or Electron. Users may install Chromium-based apps.

### Local only
> Hearth doesn't phone home or send back any personal data. We neither need or want it. Every kind of connection is named, listed and switchable in Settings → Privacy and network activity.

- **Network defaults:** AdGuard Home keeps its own defaults, upstream DNS included. Time source: the base image's default.
- **Wi-Fi login pages and "No internet":** NetworkManager's connectivity check is on: it fetches a small page from fedoraproject.org every 5 minutes, and gives the status row its "No internet" (the lead, 2026-12-13). Firefox's own Wi-Fi login page check is off (policy `CaptivePortal: false`) (the lead, 2026-12-12).
- **Apps the user installs** may connect, limited by Flatpak's own network permission (the lead, 2026-11-22). Per-app audits are not the goal.

### Security

- Updates are the main defense: signed images, every Firefox security release triggers an image, urgent fixes get an out-of-cycle image.
- Fedora's stock kernel, all CPU security mitigations on. Kernel lockdown off. Secure Boot off by default.
- Supply chain: pin versions for everything pulled from outside, with a checksum for files from outside Fedora (the lead, 2026-11-24); a new version reaches boxes only through a release the lead approves. That covers apps Hearth preinstalls, not apps a user installs ([Apps](#apps)).

### Hardware
- **Floor:** 4 GB RAM, x86-64: Intel 7th gen (Kaby Lake) or newer, AMD Raven Ridge-class APUs (2018) or newer, NVIDIA Turing (GTX 16 / RTX 20) or newer. NVIDIA Pascal (GTX 10) is legacy, its support ending October 2028. Raspberry Pi 4 is a design goal only.
- **Firmware:** UEFI only; boxes in legacy (BIOS) mode are switched to UEFI first, and the install guide says how ([UEFI only](decisions/0014-uefi-only.md)).
- **Optional hardware:** on-board Wi-Fi, Bluetooth, USB infrared receivers, gamepads and HDMI-CEC are recommended and supported by default, never assumed present. Every core path (install, setup, recovery, settings, updates) works without them ([Optional hardware](decisions/0008-optional-hardware-supported-never-assumed.md)). Agreed (the lead, 2026-12-05, Claude's pick): a feature or setting the box can't use is shown greyed out, with one line saying why.
- **RAM budget** on a 4 GB box: system and DNS filter 300–400 MB, compositor 80–150 MB, shell 150–250 MB, one Firefox web app 600 MB–1.2 GB, native video playback 150–300 MB. One web app open at a time; going home closes it after a short grace period; zram on.
- Test boxes: a Dell OptiPlex 3080 Micro and a Lenovo ThinkCentre M910q Tiny (at the floor) ([hardware](learnings/hardware.md)).

### When things break
- Solo projects forget the broken state, so Hearth designs it first. Every failure has a screen: one sentence, what to do next, an error code and a QR code.
- Every error code is human readable (`HEARTH-UPDATE-012`), and help pages live on the project's GitHub wiki.
- The QR code carries the error code and what the box is: the Hearth version, the image build, the graphics chips and the memory (the lead, 2026-12-01: "the failure info should go into the QR code if it can"). Never an app's name. The box sends nothing.
- Process rule: every piece of work has a "what it looks like when it breaks" part and isn't done until its failure screens exist.

### Accessibility
Decided ([Heavy accessibility in 2.0.0](decisions/0019-heavy-accessibility-in-2-0.md)):
- 2.0.0: screen reader (with "hold Back for 5 seconds" at first boot), colour filters, dialogue boost. Zoom and a separate simple layout are dropped.
- 1.0.0: text size, high-contrast themes, reduced motion; mono audio and balance; slower key repeat, ignoring accidental double presses, longer hold times; never colour as the only signal, no more than three flashes a second.
- Captions are left to each app. Open: whether Hearth adds its own subtitle setting ([#67](https://github.com/inklikeurine/hearth/issues/67)).

Agreed (the lead), also in 1.0.0: fewer rows and bigger tiles; reduce transparency (2026-11-25).

- Every new screen is checked with the high-contrast theme before it's done.
- Every control gets an accessible name and role (Qt's `Accessible.name`, `Accessible.role`), so the 2.0.0 screen reader doesn't reopen every screen.

### Languages

English only until 1.0.0, scoped so 1.0.0 doesn't block other languages. Hearth's text goes through KDE's translation system (KI18n). The image ships every system language (`glibc-all-langpacks`), the Chinese, Japanese and Korean fonts and Firefox's language packs: easy translations and little work matter more than disk space (the lead, 2026-11-22; [languages](learnings/languages.md)).

## 3. Component map

Each major part has its own milestone in the [roadmap](roadmap.md) (the lead, 2026-12-18). Finalize UI redraws every screen the user sees outside apps, so it has no components of its own here.

| Part | Components | Runs as |
|---|---|---|
| Shell | Session setup · Theme and controls · Home screen · Overlays · Key handling · System menu · On-screen keyboard · Notifications · Failure screens | The logged-in profile's Unix user |
| Web apps | Web-app definitions · Firefox setup · `hearth-web-bridge` | The profile's user |
| OS image and releases | Repo and code checks · Image build · Boot and updates · Installer · Recovery and diagnostics · Network and permission rules · CI · Publishing | Build: GitHub Actions or the lead's machine. Box: system |
| Profiles | Login screen · Profiles service · DNS filter · Screen-time keeper · Parental-control screens | System services, the `greeter` user, screens in the session |
| Hardware | Hardware check · Hardware add-ons · Gamepads and HDMI-CEC · Power and sleep | System |
| Accessibility options | The 1.0.0 accessibility set, across every screen | Screens in the session |
| Installing apps | App store · Who may install · Media apps and network shares | Screens in the session, Flatpak's system service |
| Menu API | Menu Contribution API, version 1 (internal) | The shell, on the session bus |
| Settings and setup | Settings app · First-boot wizard | Screens in the session |
| Security hardening | SELinux enforcing · Release builds · Signing key | Build and system |
| Update server | Update source | A server the lead runs |
| Docs and help | Help pages · Install guide · User and contributor docs | — |
| Phone (2.0.0, in Future releases) | Phone features | The profile's user |

How the parts talk:

```
greetd ──starts──▶ Login screen ──picks a profile──▶ greetd starts the session
                                                      │
Session (profile's user):  labwc ── Shell ── On-screen keyboard
                              │       │  ▲
                 apps (Flatpak, Firefox web apps)   │ D-Bus
                              │                     │
          hearth-web-bridge ◀─native messaging─▶ Shell
                                                    │
System: Profiles service · DNS filter · Updates (sysupdate) · Hardware check · Add-ons
         (privileged actions checked by polkit rules)
```

## 4. Shell

Hearth writes its own shell in Qt 6 QML, with no plasmashell and no desktop session underneath. It borrows parts from Plasma Bigscreen with credit: the input handler, the link redirector, design ideas ([Borrow from Bigscreen](decisions/0012-borrow-from-bigscreen-write-shell-fresh.md)). The shell spike proved the core loop in the dev box ([compositor and shell](learnings/compositor-and-shell.md)).

### Session setup

Does: starts labwc, the shell and the keyboard for a profile; key bindings; window rules that force apps full screen.
Talks to: labwc, greetd's session.

Decided:
- labwc is the compositor for 1.0.0 ([labwc for 1.0.0](decisions/0015-labwc-for-1-0.md)).
- niri replaces labwc before 2.0.0 ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).
- `wlr-protocols-devel` is approved as a dependency, for the window-switching protocol.

What ties Hearth to labwc: Claude's list, asked for by the lead so the move to niri before 2.0.0 stays cheap. Keep it current: a change that adds a tie adds a row. Sources for the niri column are in [niri before 2.0.0](decisions/0020-niri-before-2-0.md) and [niri's wiki](https://github.com/niri-wm/niri/wiki).

| Tie | Files | What niri needs instead |
|---|---|---|
| Back, Home, Menu, Esc, Backspace, F2 and the volume keys bound to `hearth-send`. All but Backspace and volume fire on release, so a held key fires once | `src/session/labwc/rc.xml` | A `binds` block in niri's `config.kdl`, with `spawn "hearth-send" "back"` and so on [C]. Release bindings are marked "Since: next release", so they may not be in 26.04 [C]; `repeat=false` fires once on press [C]. Whether niri's bindings take keys before the keyboard's input-method grab, as labwc's do: not checked |
| Each profile's extra buttons and key-repeat speed (the Remotes page), written into a copy of labwc's settings; labwc is told to reload with a signal to `LABWC_PID` | `src/shell/session/labwcconfig.cpp`, `labwcconfig.h`, `keycatcher.cpp`; `src/shell/main.cpp` (`--write-labwc`); `src/shell/Main.qml` | The same values in niri's file format (KDL): `input { keyboard { repeat-delay 600; repeat-rate 25 } }` [C]. niri reloads its config by itself when the file changes, or with `niri msg action load-config-file` [C]. The writer is rewritten for the new format |
| The session start: `labwc -C <settings> -S "hearth-session --inside"`; the session ends when the shell does | `src/session/hearth-session` | `niri -c <config> -- <command>` runs a command at startup [C]. Whether niri ends when that command ends: not checked |
| The crashed-shell restart | `src/session/hearth-session` (`keep_running`) | Not labwc-specific: it runs inside the startup command and only checks that the compositor's Wayland socket is still there. It moves with the row above (Claude's reading of the code) |
| Window rules: no title bars, apps left out of labwc's own window switcher | `src/session/labwc/rc.xml` | niri draws no title bars; `prefer-no-csd` asks apps to drop their own [C]. Switching off niri's focus ring and borders: not checked |
| Full screen: the shell asks for it through wlr foreign-toplevel, not a labwc rule | `src/shell/session/appswitcher.cpp`, `waylandwindows.cpp` | niri carries out foreign-toplevel's full-screen request [C, niri's source]. An `open-fullscreen true` window rule for every window is also available [C]. One app at a time in niri's scrolling layout: spike check |
| Going home: the shell minimizes the app and brings home forward; bringing the app back un-minimizes it | `src/shell/session/appswitcher.cpp`, `waylandwindows.cpp`, `toplevels.cpp` | niri has no minimize: it ignores the request and never reports a window as minimized [C, niri's source]. Another way to put the app behind home: not checked. Spike check |
| The keyboard's text-box rule counts on the compositor saying whether the app shows a cursor after each update; labwc takes Back, Esc and Backspace before the keyboard does | `src/keyboard/compositorlink.h`, `waylandlink.cpp`, `keyrules.cpp` | Not checked |
| The screenshot and screen-sharing portals point at the wlr portal | `src/session/hearth-portals.conf` | niri's docs name `xdg-desktop-portal-gnome` for screen sharing [C]. Whether the wlr portal works on niri: not checked |
| Headless session tests: labwc with no screen through wlroots' `WLR_BACKENDS=headless`; wlrctl for windows and the pointer, wlr-randr for the screen size, wtype for keys, grim for pictures; one check looks for a minimized app | `tests/session/run.sh`, `tests/session/CMakeLists.txt`, `tests/session/parts/10-windows.sh` (minimized), `30-settings.sh` (reads labwc's settings), `50-keyboard.sh` (wlrctl pointer) | niri isn't built on wlroots, so the `WLR_` settings don't apply [M]. Its headless backend is for niri's own tests, with no switch to start it [C], and without a screen niri gives no window focus [C]. grim works: niri has wlr-screencopy [C]. wtype needs virtual-keyboard v1, which niri is listed with [S]. wlrctl's pointer and wlr-randr: not checked |
| Unit tests built on labwc's behaviour | `tests/cpp/tst_buttons.cpp` (labwc's settings), `tests/cpp/tst_switcher.cpp` (windows as labwc reports them, minimized included) | Rewritten with the settings writer and going home |
| The dev box installs labwc | `tools/dev/distrobox.ini`, [dev environment](dev-environment.md) | Fedora 45 has niri 26.04-2.fc45 [C, the dev box's package cache]. Installing it needs the lead |

Not ties: layer-shell (overlays and the keyboard strip, through layer-shell-qt), wlr foreign-toplevel, input-method v2, virtual-keyboard v1 and text-input v3 are standard protocols that niri 26.04 is listed with [S, wayland.app]. Planned but not built: the Display page on labwc's output settings (Settings app table).

Detail: why labwc and not KWin, Weston, cage or our own compositor, and Fedora 45's labwc protocols: [compositor and shell](learnings/compositor-and-shell.md).

### Theme and controls

Does: every colour, size, font and timing in one place (theme tokens); Hearth's own TV controls (tile, button, list, grid, slider, toggle, text box, dialog) and focus ring.
Talks to: every screen; web apps take the focus highlight and overlay colours from it.

Decided: theming is high priority, built in from the start. Hearth's own controls and theme tokens; preview-first Appearance; day/night toggle (off by default, fixed times); no fonts in theme packs ([Theming](decisions/0016-theming-own-tokens-no-kirigami.md)).

- Fonts: Atkinson Hyperlegible Next by default, Noto Sans for wider coverage; a settings page to change fonts, designed with the settings app.
- Theme packs are data only (tokens, wallpapers, icons, sounds), never code. Layout skins are QML, so developer mode only, after 1.0.0.

Provisional (the lead, 2026-11-24), tested on a TV before 1.0.0 ships:
- Text sizes: smallest text 24 px at 1080p, body around 32–36 px, checked from a sofa ([TV design](learnings/tv-design.md)).
- TV-safe margins: 54–60 px top and bottom, 80–96 px at the sides at 1920×1080 ([TV design](learnings/tv-design.md)).
- Motion: about 200 ms with Material 3's standard easing as the starting point; reduced motion swaps slides and zooms for fades ([TV design](learnings/tv-design.md)).
- Focus never follows the pointer, on every screen (a drifting air mouse must not move the selection).
- Ship the "variable" font packages (one file for all weights): Noto Sans as `google-noto-sans-vf-fonts` (the lead, 2026-12-05). Fedora 45's Atkinson Hyperlegible Next is one file per weight.
- An automatic test checks every built-in theme against WCAG AA contrast.

Agreed (the lead, 2026-11-25):
- Blur only behind Hearth's menu and keyboard, never the whole screen. Over the home screen Qt draws it. Over apps it needs the compositor to blur; labwc can't, so it's a solid tint there until niri comes ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).
- No window open or close animations: apps open instantly. The menu and the keyboard move and scroll with animations. Qt draws those inside Hearth's own overlays, so they don't depend on the compositor ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).
- The lead's likes and dislikes from 11 reference screenshots, and the round 1 mockups: [TV design](learnings/tv-design.md).

Design principles from the UI reviews, and the looks a theme may choose: [UI guide](ui-guide.md), Claude's draft; its rules marked "the lead" are decided. It has rules for every screen, for Settings pages only and for the menu only (the lead, 2026-12-12). One for Settings pages: OK enters, selects, toggles or confirms and never cycles; a setting with several values opens a list (the lead, 2026-12-01).

Agreed (the lead, 2026-11-26):
- No colour is fixed yet: every colour in the mockups is a development placeholder.
- App tiles are frosted glass tinted with the app's own colour by default. Colourless frosted tiles and the other tile styles tried are good options for themes.

Detail: [theming](learnings/theming.md), [TV design](learnings/tv-design.md).

### Home screen

Does: the desktop the apps sit on: installed apps in rows, launching and going home, the background, celebrations and particles.
Talks to: the app list (desktop files, Flatpaks, web-app definitions), labwc's window switching.

- One full-screen app at a time. The installed apps in rows the user arranges, not sorted into categories; one row shows at a time with a little of the next row peeking in; a rows-and-columns setting; slick animations; a user-set background; celebrations and particle effects on the home screen only (the lead's wants, 2026-11-22).
- The home screen is a desktop the apps sit on, not an overlay (the lead: "rebuild as a desktop", 2026-11-22).
- Arrange apps with Menu → Move, arrows, Select (long-press "jiggle" isn't reliable on NEC infrared remotes).
- Each profile keeps its own app order; new apps go at the end; a kid profile shows only its allowed apps.
- Still images only as backgrounds in 1.0.0.
- Opening an app asks the running one to close first. One still open 5 seconds later is ended without asking (the lead, 2026-12-12; see Failure screens).
- Particles: no more than three flashes a second ([TV design](learnings/tv-design.md)).
- Theme packs can supply art for app tiles (the lead, 2026-11-25). Tile art as a whole needs scoping, including whether art is ever fetched online (undecided) and the lead's "default tile" idea: the app's icon, a name the user can change, and a background colour picked automatically ([TV design](learnings/tv-design.md)).

Agreed (the lead, 2026-11-26):
- Status sits in one row at the top right: the status icons and the profile's picture, then the clock and date at the far right. The profile shows as its picture only, never its name.

Agreed (the lead):
- The next row's sliver is cut to 30% (2026-12-01).
- Rows sit 25% closer together: half a gap under each tile (2026-12-02).

Agreed (the lead, 2026-12-12): celebrations for birthdays, holidays and seasons; off by default. What they and the particles look like waits for the Finalize UI milestone (the lead, 2026-12-18). Not built.

### Overlays

Does: the status overlay (clock, battery if any, profile, notification bell, network state, profile switcher and power) and the volume overlay; burn-in protection; the screensaver.
Talks to: PipeWire (volume), NetworkManager, the notification service, the profiles service.

Decided:
- The clock and other fixed elements get burn-in protection: they dim or shift a few pixels over time, and a screensaver starts when the screen sits idle.
- Internet status shows the network state (wired, Wi-Fi, none), and "No internet" when NetworkManager's connectivity check finds no internet beyond the network (the lead, 2026-12-13). The DNS filter's answers can't tell the shell: AdGuard Home leaves failed lookups out of its query log ([OS image](learnings/os-image.md#adguard-home-in-the-image-c)).
- Screensaver delay is user settable with a 2 minute default ([TV design](learnings/tv-design.md)).

Agreed (the lead, 2026-12-01): the screensaver covers apps too. An app that asks for the screen to stay on holds it off.

Agreed (the lead, 2026-12-07): the shell itself answers apps that ask over D-Bus to keep the screen on (`org.freedesktop.ScreenSaver`). How it works: [compositor and shell](learnings/compositor-and-shell.md#keeping-the-screensaver-off-over-a-film).

### Key handling

Does: turns Back, Home, Menu, Esc and Backspace from every device into what they mean right now; passes typing through.
Talks to: labwc key bindings, the on-screen keyboard, `hearth-web-bridge`.

- Air-mouse, infrared and Bluetooth remotes are first-class and all ship with default key maps; HDMI-CEC is a bonus. None is assumed present. The "press each button" learning wizard is optional for the end user.
- One global key map: a button means the same thing in every app; making every app obey it is Hearth's job.
- Keys are handled by what they are, not by which device sent them. labwc's key bindings catch Back, Home, Menu, Esc and Backspace from every device and the shell decides what each means. Esc is Back. Backspace deletes in a text box and is Back anywhere else. Arrows and Select drive the on-screen keyboard while it's shown. Anything that types goes into the text box (2026-11-22).
- Held keys: Back, Esc, Home and Menu fire once, on release; only Backspace in a text box and arrows in the on-screen keyboard repeat (2026-11-22).
- Back in native apps (app adapters): later.

Detail: Bigscreen's input handler compared, what the air mouse sends ([keyboard and input](learnings/keyboard-and-input.md)).

### System menu

Does: the overlay the Menu button opens: a system section always, an app section when the app in front has contributed items. The Menu Contribution API is how apps add items. It isn't Settings (below).
Talks to: apps over D-Bus, web apps through `hearth-web-bridge`, MPRIS for media controls.

- Hearth owns the menu. Apps add items through a Menu Contribution API, built in the Menu API milestone and used by Hearth's own screens and by web apps. Version 1 is internal and may change. The version for outside app makers, with a public SDK, is in the Future releases milestone (the lead, 2026-12-18).
- The lead's design notes: apps send structured data only; name and icon come from the installed manifest; Hearth enforces limits and owns presentation; the app reports state and requests changes; no toolkit or compositor dependency ([Menu Contribution API](menu-api.md)).

Agreed for now (the lead, 2026-11-24):
- Borrow MPRIS so every media app gets play and pause; GTK's exported actions for request-versus-confirmed state; Qt Application Manager for ideas only.
- Web pages never talk to the menu; the bridge contributes items per site.

Agreed (the lead, 2026-11-25):
- The menu slides in from the left edge, docked full height; a setting moves it to the right edge.
- Over the home screen it's drawn inside the home screen's own window, so Qt can blur what's behind it; over apps it's an overlay.
- Over apps, the menu and the keyboard ask the compositor for blur through the standard protocol (ext-background-effect-v1). When the compositor doesn't offer it, they fall back to a solid tint. labwc doesn't offer it, so 1.0.0 gets the tint. The tint also serves "Reduce transparency". On niri, blur appears with no shell change ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).

Agreed (the lead, 2026-12-01): the notifications list opens on the side opposite the menu.

Agreed (the lead, 2026-12-12), the Menu Contribution API's rules; the message format is Claude's draft ([Menu Contribution API](menu-api.md)):
- The menu and Settings are separate. The menu is a quick overlay for what's on screen now: control the app and its media, go home, close the app, notifications, power, and a way into Settings. Settings is the page for changing how the box is set up. The menu changes no settings: network shows as state that opens the Network page, and accessibility goes through Settings.
- Hearth is a platform: it doesn't decide how apps behave.
- Every app gets media items from MPRIS without the API: Play/Pause, back and forward 10 seconds, next and previous. What an app can't do is left out; an app reporting no media gets no media items. No shuffle, repeat or playlists from Hearth, and no Play/Pause for apps that don't report media over MPRIS.
- Menu opens over the on-screen keyboard, which goes and comes back with its text when Back closes the menu; Home closes both. The menu never asks for typing.
- Menu opens over a web app's full-screen video like anywhere else, and Hearth never pauses anything when it opens.
- Item types: action, toggle, choice, and one level of submenu. Choosing a submenu or a choice replaces the menu's contents with its items or options; Back returns. Actions close the menu; toggles and choices keep it open.
- At most 8 items on any page (the top and each submenu); labels up to 30 characters.
- Every app Hearth starts may reach the menu: Hearth grants the Flatpak permission at launch.

### On-screen keyboard

Does: types into every app, driven by remote, gamepad or keyboard.
Talks to: labwc through input-method v2 and virtual-keyboard v1; apps through text-input v3.

- Decided: four layouts (QWERTY grid, alphabet grid, single row, gamepad wheel), themeable, typing into every app; Shift's one press and double-press lock; the grids' shared key size and panel; the typed text in the panel with suggestions below the keys; word suggestions per profile with an off switch; a layout per kind of field, with no suggestions in password fields ([The on-screen keyboard's makeup](decisions/0023-on-screen-keyboard-makeup.md)).
- The word-suggestion engine is left to Claude; Claude's pick is in [status](status.md).

Agreed (the lead, 2026-12-12): a profile that hasn't typed anything yet gets the default ranking of the tool the suggestions borrow from, Qt Virtual Keyboard's hunspell plug-in.

Agreed (the lead, 2026-12-07):
- After Back closes the keyboard, it comes back by leaving the box and returning, as today. Select on the box keeps doing what the app wants.
- What's typed shows on a line above the keys; in a password box as one dot per character.
- No password note: the dots say enough.

Agreed (the lead, 2026-12-10):
- Keep Hearth's own keyboard engine rather than building it on Qt Virtual Keyboard. Borrow from Qt Virtual Keyboard instead: its hunspell plug-in's approach for word suggestions, and its layouts as the reference for other languages ([keyboard and input](learnings/keyboard-and-input.md#qt-virtual-keyboard-read-closely)).

Provisional (the lead, 2026-11-24), tested on a TV before 1.0.0 ships:
- A Qt QML keyboard talking input-method v2 the way Stevia does; the protocol files come from Stevia. Claude's pick: the layouts and navigation are written fresh, not taken from plasma-keyboard, whose layouts are QML packages tied to its own key items and input-method v1; navigation is in C++ so every layout is tested without a screen. Bringing in plasma-keyboard's layout data later, for other languages, is the lead's call.
- Honour a web page's `inputmode="none"` through the bridge, since Firefox doesn't pass it on.

On hold (Claude's pick, taken by the lead 2026-12-05): the single-row layout. These lines (the lead, 2026-11-25 and 11-26) are the starting point when it's reviewed:
- It's the tvOS style.
- The highlight moves along a fixed row (not a scrolling row), is round, and wraps from the last key to the first; a held arrow repeats one key at a time. The keys sit at the bottom of the screen, word suggestions above them, the abc / ABC / 123 / #+= buttons below ([keyboard and input](learnings/keyboard-and-input.md)).

Detail: protocols, toolkits, keyboards to borrow from and TV layouts: [keyboard and input](learnings/keyboard-and-input.md).

### Notifications

Does: Hearth's own notification service (apps can freeze without one), the bell, short pop-ups. The list opens on the side opposite the menu (System menu).

### Failure screens

Does: one failure-screen design, the list of error codes, a QR code to each code's wiki page. See "When things break" above, and the [error codes](error-codes.md).

Agreed (the lead, 2026-11-26, from UI review round 2):
- Each failure screen tells the user what happened, what still works and what to do. The error code stays, small, for support.
- The bottom line shows the Hearth version, build and platform details (such as graphics chip and memory).
- Review the QR code's privacy wording at alpha and at each release candidate: it depends on how much diagnostic data the code ends up carrying.

Claude's note: for apps, "what happened" can only be what Hearth sees from outside: the app stopped answering, crashed, was closed for running out of memory, or quit with an error.

Agreed (the lead, 2026-12-13, Claude's picks): a session that ends, such as labwc failing to start, restarts the box, and the start counts as one that didn't reach the home screen, so three in a row open the recovery menu; it has no failure screen of its own. Update checks that keep failing get no failure screen: after a week without a check that worked, a notification with `HEARTH-UPDATE-002`.

Agreed (the lead, 2026-12-12): an app that won't close. Five seconds after Hearth asks an app to close, an app that still has a window is ended, with no question and no notice; the next app or the home screen appears. The box isn't built for office apps or on-device games, so such an app is almost always frozen.

## 5. Web apps

### Web-app definitions

Does: a small file per web app: name, icon, address, user agent, extensions, adapter (normally the bridge), which profiles may use it. Which ones ship is decided later.

- Definitions stay engine-neutral (only the extension list assumes Firefox).
- Settings → Apps → "Add a web app" builds one with the remote; advanced users can add any signed extension from a URL, with a warning.

### Firefox setup

Does: builds each web app's Firefox profile: kiosk mode, prefs, `policies.json`, copy protection, language, hardware decoding.

- Firefox is the web-app engine, probably for good; may be revisited once the work is deeper in. Claude flags it when web-app integrations become important.
- Firefox ships in the OS image, pinned and tested with our extension, `policies.json` and kiosk mode; latest release only; updates and rolls back with the OS ([Firefox in the OS image](decisions/0011-firefox-in-the-os-image.md)).
- Paid streaming: Firefox's copy protection is on and fetches Widevine on first use.
- Telemetry and studies off (see Local only).
- Agreed (the lead, 2026-12-12): Safe Browsing off (it sends lookups to Google).
- Each web app's Firefox language set from Hearth's setting through `RequestedLocales` ([Firefox and web apps](learnings/firefox-and-web-apps.md)).
- Turn off pop-ups a remote can't close in every profile: password saving, notification requests, first-run pages.
- One Firefox profile per web app; uBlock Origin only where it's worth its RAM. Decided in the lighter-Firefox review (parked to near 1.0.0; starting point in [Firefox and web apps](learnings/firefox-and-web-apps.md)).

Detail: shaping Firefox from outside, Leanback's findings and engines compared: [Firefox and web apps](learnings/firefox-and-web-apps.md).

### `hearth-web-bridge`

Does: a small Mozilla-signed Firefox extension: Back on each site (close menu, go back, leave), page reports, `inputmode="none"`, a site's own menu items. Plus its native-messaging host, installed system-wide.

Decided:
- The lead and Claude develop it together, signed by Mozilla as unlisted.
- Named `hearth-web-bridge` (Claude's pick from the lead's two names: it carries Back and page reports as well as menu items).

Agreed (the lead, 2026-12-12), from Claude's proposal:
- Plain, unminified JavaScript with no build step; it passes Hearth's actions and page reports only, never page content or user data; force-installed through `policies.json` in the image.

Detail: signing and shipping the extension: [Firefox and web apps](learnings/firefox-and-web-apps.md).

## 6. OS image and releases

### Repo and code checks

Does: product code layout, build system, test framework, code checkers, code review, branch protection.

- Repo layout, build system, test framework, code checkers and five packages, as proposed and tested ([how we build](learnings/how-we-build.md)) (the lead, 2026-11-24).

Agreed (the lead, 2026-12-12), from Claude's options; the research is in [how we build](learnings/how-we-build.md#code-review):
- No hosted code reviewer and no added AI review step. The checks, tests written to fail first, mutation testing and the written results on each issue are the review.
- GitHub's free scanners: secret scanning with push protection (GitHub refuses a push holding a known kind of token), and CodeQL on the C++ and the workflow files, from a workflow of our own that runs only when those files change, plus once a week.
- Where checks run: the quick checks on every commit (the pre-commit hook); the full `tools/dev/check` once before each push, skipped when the push changes only docs and `.md` files; CI on GitHub after the push ([CI](#ci)).
- Branch protection: a ruleset on `main` refuses force pushes and deleting `main`. Direct pushes to `main` stay allowed; no pull request or passing check is required.

### Image build

Does: the mkosi configuration: Fedora 45 and its updates, with a list of every package in each build, read-only `/usr`, writable `/etc`, `/var` and `/home`, every system language, the fonts, labwc, greetd, oo7, Firefox; AdGuard Home fetched and checked.

Decided:
- mkosi builds the image on Fedora 45 ([OS image](learnings/os-image.md) has the reasons).
- Read-only system: yes.
- AdGuard Home: pulled from AdGuard's own releases and pinned. Version and checksum pinned in the repo; the build fails on a mismatch. ([OS image](learnings/os-image.md)).
- The image blocks drivers for hardware an HTPC never has (FireWire, ISDN, old filesystems).
- Each Hearth release keeps the source archive of the AdGuard Home version it ships (GPL-3.0).
- Agreed (the lead, 2026-12-12): no frozen Fedora snapshot (mkosi 26 allows one only for rawhide). Each build's list of every package and its version counts as the pin.
- Agreed (the lead, 2026-12-13): a local copy of the packages, so builds don't download them again or load Fedora's mirrors: mkosi's package cache (`build/image/packages`), holding the packages the builds in use need. Nothing is stored per release.
- Development builds are incremental and run in VMs through `mkosi vm`, at 4 cores and low priority (the lead, 2026-11-25; how: [dev environment](dev-environment.md#image-builds-for-development)).

### Boot and updates

Does: systemd-boot with boot counting, sysupdate's transfer files, the good-boot check, update timing, the rollback message.

- systemd-sysupdate updates the image: A/B, the new version installs beside the old; automatic rollback if it fails to boot.
- "Healthy" means the home screen works: a Hearth unit before `boot-complete.target` holds the good mark until the shell reports in ([OS image](learnings/os-image.md)).
- Never restart for an update during viewing.
- "Viewing" means an idle inhibitor is held or an audio stream is running and not paused; recheck every 30 minutes; notification after 3 hours.
- Pin the systemd version per release and test the update path in CI. systemd 262 marks sysupdate experimental again and removes its D-Bus interface in 263 ([OS image](learnings/os-image.md)).
- Update timers catch up after a wake.
- The boot file is `Mode=0644`, or rollback never happens ([OS image](learnings/os-image.md)).
- Hearth's own settings live in `/usr`, which each version replaces; `/etc` is copied from the image once, on first boot, and belongs to the box (Claude's pick, taken by the lead 2026-11-24). What that leaves out of updates: [#28](https://github.com/inklikeurine/hearth/issues/28), for later.
- Agreed (the lead, 2026-12-13): `/etc/selinux` is a link to the image's copy, so each update brings its own SELinux policy and a rollback the one before.
- Agreed (the lead, 2026-12-17): a version that doesn't reach the home screen gets 2 tries, not 3, before the box goes back to the one before; each try waits 2 or 3 minutes for the home screen (3 today; [#63](https://github.com/inklikeurine/hearth/issues/63)).

### Installer

Does: the "Installer" boot profile running `systemd-sysinstall`, and the Hearth page that drives it.

- No flasher of our own. The box installs from an "Installer" boot profile running `systemd-sysinstall`, driven by a Hearth page ([Installer](decisions/0005-installer-boot-profile-sysinstall.md)).
- The default profile is made in the install flow.
- systemd 262, in Fedora 45, gives sysinstall an API with a drive list and progress; the Hearth page can use it, with a polkit rule for the installer page only ([OS image](learnings/os-image.md)). Claude's proposal.
- Agreed (the lead, 2026-12-17): when the install is done, the page asks for the USB stick to be taken out, and the box restarts by itself once it's gone; a Turn off button stays as the fallback. If restarting by itself can't be made to work, the page asks for the stick and then a Restart that works once it's out, rather than Turn off alone ([#55](https://github.com/inklikeurine/hearth/issues/55)).

### Recovery and diagnostics

Does: the recovery menu (after three failed boots, or a held button at power-on): previous version, safe mode, reset settings, factory reset, diagnostics. The diagnostics bundle: cleaned-up logs to USB.

Decided: recovery mode, yes.

Agreed (the lead, 2026-12-09), from Claude's proposal:
- Opening it on purpose: hold a key on a USB keyboard or USB remote at power-on for the boot menu's Recovery entry; with no such keyboard, turn the box off during startup three times in a row, which counts as three failed boots. Infrared and Bluetooth remotes can't open it, since the firmware can't see them.
- Safe mode starts Hearth once with default settings and basic (software) graphics, and starts no apps on its own. Nothing is deleted; the next normal start is as usual.
- The diagnostics bundle: the system log from this boot and the last failed boot, versions, the hardware list and the error history. Wi-Fi network names, IP and MAC addresses, user names and serial numbers are replaced before anything is written.

### Network and permission rules

Agreed (the lead, 2026-12-07), from Claude's proposal: a firewall that keeps home-network services on the home network; polkit rules for privileged actions; mDNS on, home network only; SSH off unless Developer mode turns it on, keys only; the DNS filter for this box only (sharing it with the home network is opt-in); Bluetooth discoverable only while the pairing page is open.

Agreed (the lead, 2026-12-17): development and CI images come with SSH on and the lead's public keys as the only logins, so a box installed from a development stick can be reached ([#51](https://github.com/inklikeurine/hearth/issues/51)); release builds leave both out ([#52](https://github.com/inklikeurine/hearth/issues/52)). Why: there are no other contributors and no installed boxes yet. The keys are two (the lead, 2026-12-19): one from the lead's Linux Mint dev station and one from the OptiPlex's install, which builds VMs and reaches Hearth boxes over SSH ([dev environment](dev-environment.md#the-hardware-box-the-optiplex)). Turned down: the installer copying signed add-ons from the stick, and copying an add-on by hand after each install.

### CI

Does: runs the checks and builds the image after a change, and builds the image for every Firefox security release; boots it headless in a VM.

Decided: automated image builds are required for 1.0.0 (from Firefox in the image).

Agreed (the lead, 2026-12-11): CI runs on GitHub's own machines, not the OptiPlex; each build's image is kept for 7 days as a download; a daily check rebuilds when Fedora ships a new Firefox.

Agreed (the lead, 2026-12-12): a change to docs and `.md` files only starts no CI run. The image is built and booted only when a change touches something that goes into it (`src/`, the wallpapers, the top `CMakeLists.txt`, `tools/dev/image`, the dev box's package list or the CI workflow); other changes run only the checks.

### Publishing

Does: release files and signing.

Decided: a raw disk image in a `.xz` plus a signed checksum; signing (GPG key and GitHub attestation) starts after alpha testing ([Release files](decisions/0006-release-files-raw-image-signed-checksum.md)). Hosting: any static host (GitHub Releases or the user's own mirror).

Agreed (the lead, 2026-12-13): the source of Fedora's packages in the image is given as a link to Fedora's own, not copied.

## 7. Profiles

Parental controls and profiles are a primary consideration.

### Login screen

Does: the profile picker, run by greetd as its own `greeter` user before anyone logs in; PIN entry.

Decided: boot shows the profile picker unless there is exactly one profile and it has no PIN enabled ([Boot shows the profile picker](decisions/0004-boot-shows-profile-picker.md)).

### Profiles service

Does: creates and deletes profiles (Unix users), the groups that grant or take away permissions, checks PINs, the admin PIN, sets up each keyring, ends one profile's session when another logs in.

Decided:
- One Unix user per profile; one active session at a time, and a new login ends the old session ([One Unix user per profile](decisions/0002-one-unix-user-per-profile.md)).
- PINs: every profile picks one when it's created, kept off until turned on; turning parental controls on switches every adult PIN on, and it can't be switched off while they're on. Users manage their own; profiles with parental controls on can't. Admins can set any profile's PIN to a new one. A kid profile needs the admin PIN to leave. Hearth checks every PIN itself ([Profile PINs](decisions/0021-profile-pins-made-at-creation.md)).
- The admin PIN is one box-wide PIN for the family's parents, asked for once parental controls are first used. It can guard settings, adding apps, and creating and deleting profiles, each a switch, all on by default. A forgotten admin PIN means a factory reset.
- Permissions come from Unix groups: a profile outside a group that grants a permission doesn't have it, and groups can also take permissions away (2026-11-22).
- Secret store: oo7, daemon and Flatpak portal; KWallet isn't used ([Secret store: oo7](decisions/0001-keyring-oo7.md)). Each profile's keyring unlocks from a random password sealed with `systemd-creds`, made at profile creation.
- When a keyring can't be opened: a fresh, empty keyring and one notice to sign in to apps again; no "Saved logins" page in 1.0.0 (2026-11-22).
- Plain `useradd` for 1.0.0, not systemd-homed (an encrypted home needs the user's password, which clashes with the no-prompt boot).
- Hearth ends a profile's session with `loginctl terminate-user`, since a logout alone can leave programs running on Fedora 45 ([profiles and sessions](learnings/profiles-and-sessions.md)). Before deleting a user, Hearth ends every program it runs; Hearth checks for itself that the keyring opened.

### Guest profile

Decided: a Unix profile the admin turns on or off, with its own Guest PIN; it can open apps, change accessibility settings and join a network, but can't forget saved networks or see saved Wi-Fi passwords; parental controls apply; leaving asks "Clear saved logins?", and no answer clears them ([Guest profile](decisions/0024-guest-profile.md)). The rest needs more thought later (the lead).

Claude's note: with the guest turned on there are always two profiles, so boot always shows the profile picker ([Boot shows the profile picker](decisions/0004-boot-shows-profile-picker.md)).

### Profile pictures

Agreed (the lead, 2026-11-26):
- Pictures are shared by every profile on the box.
- A "Featured" row shows only the pictures that come with Hearth, and can be switched off in Settings › Profiles and parental controls.
- Imported pictures go in one shared folder on the box's writable data area, saved already cropped to a circle at a fixed size (about 512 × 512); the original isn't kept (Claude's proposal, agreed).
- Bulk import from a USB stick: pick several, step through them with a centred crop, arrows to nudge or zoom, Select to accept, "Accept all" for the rest (Claude's proposal, agreed).
- To consider: only the admin can import pictures.
- Later: a mock-up and flow for the crop controls.

Claude's proposal (not decided): each category the user made ends with an "Add from USB" circle; a "New category" button under the last row; "Edit category" renames, reorders or deletes.

### DNS filter

Does: AdGuard Home as the box's ad and tracker blocker, with each profile as its own client; safe search and restricted mode for kid profiles; Hearth's settings drive it.

- AdGuard Home (one program, about 60–80 MB of RAM, safe search and restricted mode built in); its own web page off or bound to the box.
- Per-profile clients through the firewall (nftables), by Unix user, Flatpak apps included ([profiles and sessions](learnings/profiles-and-sessions.md)).
- It runs as its own system user with only the port-53 right and `--no-check-update` ([OS image](learnings/os-image.md)). Claude's pick, as built ([status](status.md#claudes-picks-still-standing)): no systemd-resolved; the box asks AdGuard Home directly through `/etc/resolv.conf`, as resolved would make every lookup its own and hide which profile asked.
- Agreed (the lead, 2026-12-13): AdGuard Home keeps no query log and no statistics, on disk or in memory.

### Screen-time keeper

Does: counts each kid profile's time, warns ahead (user selectable time), ends the session; the admin PIN extends it.

Waiting on the lead: build on malcontent's screen-time service or write our own ([parental controls](learnings/parental-controls.md)).

### Parental-control screens

Does: allowed apps, screen time and bedtime, website limits (Firefox's policy, per profile), what the admin PIN guards, the activity summary (on the box only, opened with the admin PIN), PIN screens.

## 8. Hardware

### Hardware check

Does: a first-boot step, checked again for changes on every later boot ([Optional hardware](decisions/0008-optional-hardware-supported-never-assumed.md)), that finds the hardware tier, optional hardware present, video decode (by playing a sample), the NVIDIA generation, firmware, display mode, and whether suspend and wake work.

- Hardware flags set automatically where possible. Test codecs by playing them; show codec status in Settings → About.
- Hardware tiers: supported (the floor and newer) and legacy (anything below that still boots), with a "Legacy hardware: fewer security guarantees" notice and a support end date in Settings → About.
- H.264 is set up on every box so it's available (the lead, 2026-11-24). Not forced: each site picks what it plays.

Detail: [hardware](learnings/hardware.md).

### Hardware add-ons

Does: codecs and outside drivers (NVIDIA, Broadcom Wi-Fi) built or fetched on the box for the hardware found, rebuilt after updates, falling back with a notice.

- Add-ons are fetched during first-boot setup, not shipped in the image, so Hearth never redistributes them: full FFmpeg on every box (the lead, 2026-12-12), drivers only for the hardware found. A failed add-on never blocks an update.
- Each add-on is a system extension built on the box from RPM Fusion (codecs) or NVIDIA, tied to Hearth's image version; the old slot's extension stays for rollback.
- Setup accepts NVIDIA's licence automatically when it fetches the driver (the lead, 2026-11-24).

Waiting on the lead:
- Where the compiler comes from: in every image, or fetched only on boxes that need it.

Detail: outside drivers, system extensions, NVIDIA's support and licence, and codecs: [hardware](learnings/hardware.md).

### Gamepads and HDMI-CEC

Does: the input program for devices that don't arrive as keys: gamepad buttons (SDL3) and CEC remotes (libcec) turned into Hearth actions; pass-through mode for games and game streaming.

Decided: one comes later for gamepads and HDMI-CEC; no separate input program for keyboards and remotes (2026-11-22).

### Power and sleep

Decided: real suspend by default, tested on first run; screen-off if the test fails.

## 9. Settings and setup

### Settings app

Does: the settings screens, all reachable from the remote. The frame comes with the shell; each page ships with the feature it controls. Settings for hardware the box doesn't have are greyed out, with one line saying why. Built on system interfaces and KDE libraries that don't need Plasma.

How Settings is built: Agreed for now (Claude's pick, taken by the lead on 2026-12-02 and kept on 2026-12-12; other apps adding their own Settings pages isn't needed). Where the pages live today: [shell.md](shell.md).
- **Native, in the shell.** The pages stay inside the shell's window, as now; there is no separate Settings program. Why: it opens instantly on a 4 GB box, Appearance can preview over Home live, it shares the theme and controls, and the remote never has to switch windows. A crash in a page takes the shell down, but the session already restarts it.
- **Thin screens.** A page only shows values and passes on what the user picked. The work sits in one C++ class per backend (as `ShellSettings` is for Appearance), which the page talks to. Replacing the development UI then means rewriting QML only; the backends, the settings writers and their tests carry over.
- **Two kinds of setting.** Per profile: stored in the profile's home folder, changed without admin rights (Appearance, Accessibility, Remotes, Keyboard). Box-wide: belong to the system and are shared by every profile (Network, Display, Updates, Time, Power and the rest). The table says which each page is.
- **Per-profile settings: one store with change notices**, so the shell, the keyboard and the session see a change at once. Today that's the ini files above and a file watch.
- **Box-wide settings go through the system's own services over D-Bus** (the message bus programs use to call each other) where one exists. Where none does, one small Hearth helper per job runs as a system service and the page calls it. Every privileged change is checked by polkit (the system service that decides who may do what), with Hearth's rules deciding by Unix group, as profiles' permissions already do ([profiles and sessions](learnings/profiles-and-sessions.md)).
- **What's hard to undo:** moving Settings into its own program later means adding messaging between programs. Pulling the logic out of the QML is cheap either way.
- Turned down for now: a separate Settings program (starts slower, loads the theme twice, and live preview over Home would need messaging between two programs; Plasma's System Settings works this way [M]), and pages as plug-ins each feature installs (only pays off if outside add-ons need pages; it can be added later).

Pages, with what each talks to. Interface names are from memory [M] unless marked; the Settings system-interfaces research task in [questions and tasks](questions-and-tasks.md) checks them.

| Page | What's on it | Whose | Talks to | Privileged? |
|---|---|---|---|---|
| Network | Ethernet, Wi-Fi if present, password entry, box name. A guest can join a network but can't forget one or see saved passwords (Guest profile) | Box | NetworkManager over D-Bus, with Qt's own D-Bus classes; the box name through systemd's hostnamed [C] | Yes: Hearth's rule lets the `hearth-admin` group change connections the whole box uses and the box name ([what the built-in user may do](learnings/network-and-privacy.md#what-the-built-in-user-may-do-t)) |
| Bluetooth | Remotes, controllers, headphones; discoverable only while the page is open. Greyed out, with the reason, on boxes without Bluetooth | Box | BlueZ over D-Bus, through KDE's BluezQt (Fedora 45: `kf6-bluez-qt` 6.32 [C, the dev box's package cache]) | BlueZ's own rules; not checked |
| Display | Resolution, refresh rate, screen fit, TV colour range, HDR where possible. Options a box can't use are greyed out with a one-line reason (the lead, 2026-11-26). A new mode undoes itself unless kept (UI guide) | Box | labwc's output-management protocol, which labwc 0.20.2 offers [C] ([compositor and shell](learnings/compositor-and-shell.md)). Changes made that way last only for the session, so Hearth keeps the choice and applies it at each session start (Claude's proposal). Colour range: a helper of our own, since the protocol has no colour-range setting | Colour range only (its helper) |
| Sound | Outputs with the TV's own name; volume limit, mono, balance | Outputs: box. Volume limit, mono, balance: profile | PipeWire's session manager, WirePlumber, which runs in each profile's session [M]; the shell already sets volume through its `wpctl` tool [C]. No D-Bus. The rule that puts the TV first is box-wide, in the image | No |
| Remotes | "Press the button you want for Back", reset to defaults, key-repeat speed | Profile | `ShellSettings`, written into labwc's settings for the session [C] | No |
| Keyboard | The on-screen keyboard's layout | Profile | `keyboard.ini`, watched by the keyboard [C] | No |
| Apps | Installed apps, add a web app; which apps a profile may open is on the parental-control screens | Box | Flatpak's library, libflatpak [M]; web-app definitions | Yes: Flatpak's polkit actions for system-wide installs [M]; the admin PIN can guard adding apps |
| Profiles and parental controls | See Profiles | Box | Hearth's Profiles service, on the system bus | Yes: the admin PIN |
| Appearance | Presets and sliders with live preview, day/night, fonts, rows and columns, background, menu side, theme packs from USB | Profile | Theme tokens, `ShellSettings` [C] | No |
| Accessibility | The 1.0.0 set | Profile | `ShellSettings` [C]; mono and balance through WirePlumber, as on the Sound page | No |
| Privacy and network activity | Every kind of connection, named, with its switch | Box | A Hearth helper over the firewall (nftables) and each service's switch | Yes |
| Updates | Status, check now, pause for a week or a month or turn off, another update server, go back a version | Box | Hearth's settings helper, which keeps the choices for Hearth's updater in front of systemd-sysupdate, so only the helper changes when systemd does; not sysupdate's D-Bus interface, which goes away in systemd 263 [C] ([OS image](learnings/os-image.md)); the helper tested in a VM [T] | Yes: `hearth-admin` may start the helper's services |
| Time and language | Time zone, region, language | Box | systemd's timedated and localed over D-Bus [C] | Yes: their own polkit actions, which Hearth's rule gives the `hearth-admin` group |
| Power | Sleep timer, wake on remote, the power-cut setting explained (a firmware setting the page can only explain) | Box | logind over D-Bus [C] ([profiles and sessions](learnings/profiles-and-sessions.md)) for sleep; the sleep timer is the shell's own; wake on remote needs a helper [M] | Wake on remote only |
| Developer mode | SSH on or off, its keys from a USB stick, more logs | Box | Hearth's settings helper, which turns the SSH service on and off and reads keys from the stick [T] | Yes: `hearth-admin` may start the helper's services |
| About and help | Version, hardware tier, codec status, error history | Box | Read only: os-release, the hardware check's results, the failure screens' history | No |
| Reset | Reset this profile's settings, or full factory reset | Profile settings: profile. Factory reset: box | Profile settings: deletes its own files. Factory reset: Hearth's settings helper, asking systemd as the recovery menu does | Factory reset only |

Agreed (the lead, 2026-12-10):
- Developer mode's SSH keys come from a USB stick. The page reads the stick's `.pub` and `authorized_keys` files and shows each key's fingerprint before letting it in.
- Updates can be paused for a week or a month, and start again by themselves, or turned off until turned back on, with a warning that the box gets no security fixes meanwhile.

- Overscan is handled inside Hearth, not by the TV or the kernel.
- Sound goes to the TV first and stays there when the screen sleeps; a WirePlumber rule in the image puts the TV's detected video output (HDMI or DisplayPort) first ([hardware](learnings/hardware.md#sound-to-the-tv-b)).
- HDR is supported in 1.0.0: everything it needs is on every box, since storage and image size aren't major concerns (the lead, 2026-11-24). UI white at 203 nits in HDR.

Claude's notes, open for when the box-wide pages are built:
- How the admin PIN, which Hearth checks itself, meets polkit, which decides by user and group: for example, the Profiles service could grant a short-lived right once the PIN is entered. Not designed yet.
- Whether one helper per job or one Hearth settings service for every box-wide change is less code to keep secure.

Waiting on the lead:
- TV colour range: Auto / Full / Limited ([TV design](learnings/tv-design.md)); how to set it under labwc is the spike's real-hardware check.

### First-boot wizard

Does: network, TV fit and colour range, the default profile, building add-ons, offering apps.

Decided: a first-boot wizard.

### Apps

Does: install, update and remove Flatpaks from Flathub; launch them full screen. Built in the Installing apps milestone, with the Settings app's Apps page.

- Flatpak is fully supported for every app that isn't Hearth's own.
- Agreed (the lead, 2026-12-12): an app is installed once for the whole box; each profile keeps its own app data and logins.
- Agreed (the lead, 2026-12-12): apps Hearth preinstalls move to a new version only through a release the lead approves; apps a user installs update straight from Flathub.

- Open: who may install apps, and whether only an admin installs for the whole box ([#66](https://github.com/inklikeurine/hearth/issues/66)).
- Open: which store app does the installing. The lead is looking at a Flatpak store such as Bazaar for now (2026-12-18).

Detail: preinstalling, offline installs and Fedora's Flatpak defaults: [OS image](learnings/os-image.md#apps-beyond-firefox-t).

## 10. Docs and help

- Help pages: one per error code grouping, on the GitHub wiki.
- USB install guide: four flasher apps, written at 1.0.0 ([USB install guide](decisions/0007-usb-install-guide-apps.md)). It covers switching the firmware to UEFI, setting the power-loss option (AC Recovery) to Power On, and a firmware password.
- User and contributor docs kept apart, organised with Diátaxis (tutorials, how-tos, reference, explanation).

## 11. Phone

All phone features come in 2.0.0 (the lead, 2026-11-24): typing and voice typing, private listening, photos and files, casting a link, screen mirroring.

- Decided: private listening is a WebRTC phone page first, then Bluetooth; an option the box can't use is shown greyed with the reason ([Private listening](decisions/0022-private-listening-shows-what-it-cant-do.md)).
- What the other features are built on is decided when phone work starts. What's known so far: [phone](learnings/phone.md).

## 12. After 1.0.0

Decided: casting (AirPlay, DLNA), screen mirroring, Tested with Hearth ([process](tested-with-hearth.md)) (2026-11-22). Also parked: app adapters for native apps' Back, a public SDK for the Menu Contribution API, Secure Boot and kernel lockdown, heavy accessibility (2.0.0), other languages.

Ideas, not scheduled: a Hearth API for web apps; native browse screens from service APIs; TV control over the home network for TVs without HDMI-CEC ([Firefox and web apps](learnings/firefox-and-web-apps.md), [hardware](learnings/hardware.md#controlling-a-tv-without-hdmi-cec)).
