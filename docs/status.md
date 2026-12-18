# Status

*Update this page in the same commit as the work it describes. It says what's built and what's in flight; the plan is in the [roadmap](roadmap.md), the spec in the [design doc](design.md), and what waits on the lead in [questions and tasks](questions-and-tasks.md).*

## Built

### Milestone 0: Ready to code (done)
- Done: the repo layout, build system, test framework, code checkers and five packages, as proposed and tested ([how we build](learnings/how-we-build.md)) (the lead, 2026-11-24). `tools/dev/check` runs the build and every check.
- Done 2026-12-12: the review setup and branch protection, as the lead chose ([design doc, Repo and code checks](design.md#repo-and-code-checks)): secret scanning with push protection, CodeQL from `.github/workflows/codeql.yml`, and a ruleset on `main` refusing force pushes and deletion ([dev environment](dev-environment.md#on-github)).

### Milestone 1: Shell (in progress)
Runs in the dev box: labwc in a window, with the air mouse.

| Component | Done | Left |
|---|---|---|
| Session setup | Start script with a restart after a crash, labwc key bindings, apps made full screen by the shell, `hearth-session.target`, portal file | A real greetd session: OS image milestone |
| Theme and controls | Theme tokens and loader; dark and high-contrast themes with their contrast check; glass tokens and the panel background that blurs or falls back to a solid tint; fonts; focus ring, tile, tile grid, button, dialog, list rows, toggle, slider, choice, text box, icons; every string through KI18n; an accessible name and role on each | — (the lead checked every screen in high contrast by eye, 2026-12-07: fine) |
| Home screen | App list with each profile's order; rows of tiles with a sliver of the next row; starting an app; rows and columns from config; background picture, Hearth's wallpaper by default; window switching (Home, back to a running app, one app at a time; an app still open 5 seconds after it was asked to close is ended without asking); Move mode from the menu | Celebrations and particles: Finalize UI milestone, after their look is designed |
| Overlays | Status row at the top right (network state with "No internet" when NetworkManager's check finds none, bell, power, the profile's picture, then clock and date); burn-in protection; screensaver over Hearth's screens and over apps, held off by apps that ask through Wayland or the session bus; volume through WirePlumber's `wpctl` | The profile's picture: Profiles milestone. The volume overlay's design: Finalize UI milestone |
| Key handling | Key router, held-key rules, the default key map from the lead's air mouse, extra buttons for Back, Home and Menu from the Remotes page, key-repeat speed, ignoring double presses on Hearth's screens | Other air mice and infrared remotes: untested, Hardware milestone |
| System menu | System section; media controls through MPRIS (play and pause, back and forward 10 seconds, next and previous, each only when the player says it can); the [Menu Contribution API](menu-api.md) and its D-Bus interface, with submenus: a submenu or a choice takes the menu's place and Back returns to its row; actions close the menu, toggles and choices keep it open, and focus stays put when the app sends its next menu; Flatpak apps started with leave to reach it; drawn in the shell's window over Home and Settings (blurred), as an overlay over apps (solid on labwc); docked left, sliding or fading in, with a setting for the right edge; notifications open on the side opposite the menu | Not tried with a real Flatpak app: whether `--talk-name` lets it through, and whether the "started by Hearth" check finds it through Flatpak's bus filter (the dev box has no Flatpak; installing it needs the lead): Menu API milestone. The API isn't tried end to end in the session test either: its bus is off there: Menu API milestone. No native app uses the API yet: Menu API milestone, once the apps for files, photos, music and video are picked in Installing apps. Compositor blur over apps: the niri spike, Future releases |
| On-screen keyboard | `hearth-keyboard`: input-method v2, virtual-keyboard v1, a layer-shell strip; QWERTY grid, alphabet grid, single row; a layout per kind of field; a real keyboard's keys pass through; held arrows repeat; key names through libxkbcommon; Shift (two presses within 0.4 s lock it); a line above the keys with the box's text and cursor, or a dot per character in a password box; follows the theme, text size, reduced motion and reduce transparency; blurs where the compositor offers it; restarted if it crashes. Types into the test app, a Hearth text box, Firefox, foot, GTK4 and SDL3, in the session test | [A Hearth password box shows as plain text on the line](https://github.com/inklikeurine/hearth/issues/20). [With Qt 6.12, coming back to the same text box doesn't open it](https://github.com/inklikeurine/hearth/issues/23) (two session steps are marked as known failures). The line's look: Finalize UI milestone. In SDL apps the line shows only what the on-screen keyboard typed: SDL never sends its text. Won't fix: SDL apps on the box are games and game streaming (the lead, 2026-12-12). An SDL app that switches typing on without saying where its text box is gets no keyboard, as Steam Link does; what its text box is for: to check on a box with Steam Link installed Gamepad wheel is a stub (words cut off at 150% text size); the rest: Hardware milestone. Word suggestions: not built, Profiles milestone; ranking waits on the lead. Its Settings page offers QWERTY, A to Z and one row; the wheel isn't offered until it's designed |
| Settings | The frame; Appearance, Accessibility (with Reduce transparency), Remotes and Keyboard pages | Appearance: the font setting and day/night themes, which need a second everyday theme: Finalize UI milestone. Mono audio and balance: Accessibility options milestone, after Hardware's Sound page |
| Notifications | The service, the bell's list, short pop-ups below the status row; a real app's `notify-send` reaches them in the session test | The look: Finalize UI milestone |
| Failure screens | The screen, the [error code list](error-codes.md), QR codes; what happened, what still works, what to do, with the code small; a bottom line with Hearth's version, the image build, each graphics chip (maker, driver, PCI ID) and the memory; shown when an app can't start, ends early or crashes, and when the shell crashes three times in a row | The wiki pages: Alpha-1 ([#64](https://github.com/inklikeurine/hearth/issues/64)). Error history in Settings: Settings and setup milestone. Redrawn: Finalize UI milestone |
| Tests and docs | Headless session suite in `tests/session`, run by `tools/dev/check`; [shell.md](shell.md) | Each feature adds its part |

### Milestone 2: OS image and releases (started)
Tasks: [roadmap](roadmap.md#2-os-image-and-releases).

| Component | Done | Left |
|---|---|---|
| Image build | The recipe in `src/image`, written from the test image: two `/usr` slots, the data partition made on first boot, Hearth compiled in, AdGuard Home pinned by checksum; `tools/dev/image`. Version 0.1.0 built on the OptiPlex (about 7 minutes) and booted in a VM. SELinux: a new data partition is labelled on its first start, before journald; Hearth's additions to Fedora's policy (`hearth.cil`) let updates, the good-boot mark and a factory reset work; `/etc/selinux` links to the image's copy. In a VM with SELinux enforcing, 2026-12-13: first start, an update, the restart into it, deleting the oldest version and a factory reset, with nothing failed and no denials beyond two harmless ones | Signing: Beta. Turning SELinux enforcing on: Security hardening milestone |
| Session setup | greetd starts the session for one built-in user at boot; if it ends (labwc can't run, or not even the shell's failure screen can show), the box restarts, and the start counts as one that didn't reach the home screen, so three in a row open the recovery menu; a shell that keeps crashing gets a failure screen first. In the VM the home screen shows about 13 seconds after power-on | |
| Updates | sysupdate's transfer files for `/usr`, its verity data and the boot file (`Mode=0644`); `/usr/lib/hearth/update` in front of sysupdate, every six hours, catching up after sleep or power-off; the shell restarts at a quiet moment, never during viewing, and posts a notification after three hours of waiting; a notification (`HEARTH-UPDATE-002`) once no check has worked for a week, not while updates are paused or off; the running version from `/usr/lib/os-release`. `tools/dev/image update-test`, run by hand on the OptiPlex, starts the build before the last in a VM, updates it to the last from another update server, restarts and checks the result. 0.7.5 to 0.8.0 on 2026-12-13: installed in 84 seconds, the home screen 33 seconds after the restart, marked good, and the next check found nothing new. On the OptiPlex, 2026-12-17, from the lead's PC: 0.0.34 to 0.0.37 installed in 2 min 9 s and was marked good after the restart; a broken 0.0.40 failed three starts and the box went back to 0.0.37 by itself in about 11 minutes, showing `HEARTH-UPDATE-001` | Signature checks: Beta. Where updates come from for good: Update server milestone. The Updates page shows nothing while it checks and downloads ([#62](https://github.com/inklikeurine/hearth/issues/62)) |
| Good-boot check and rollback | systemd-boot gives a new version three tries; `hearth-boot-check.service` holds the good mark until the shell's first picture; a version that ran out of tries is remembered and never installed again, and the shell says so (`HEARTH-UPDATE-001`) | |
| Installer | The image is also the USB stick: the stick has a second boot file, "Install Hearth", which is its default. The box gets only Hearth's own boot file, so its boot menu shows Hearth and Recovery. It runs from memory and shows the install page instead of the home screen: pick a drive, say yes to erasing it, wait about 40 seconds, turn the box off, take the stick out. Arrows and OK do everything; a failed install shows `HEARTH-INSTALL-001`. In a VM, 2026-12-09: installed with two presses, the installed disk reached the home screen and fetched 0.2.0. On the OptiPlex, 2026-12-17: installed from a stick of CI's 0.0.34 with the remote, and the first start reached the home screen 51 s after power-on with no failed service | A one-command install test (by hand in a scratch VM for now) |
| Recovery menu and diagnostics | Opens after three starts in a row that never reach the home screen (turning the box off during startup counts), or from the boot menu's Recovery entry, which shows when a key is held at power-on. Go back to the version before (skipped from then on), safe mode for one start, reset Hearth's settings, factory reset (systemd erases the data partition at the next start), and cleaned-up logs saved to a USB stick. Runs with software graphics and default settings; `HEARTH-RECOVERY-001` when a choice fails. In a VM, 2026-12-10: each choice worked, reached with remote keys only. On the OptiPlex, 2026-12-17: a held button on a USB remote opened the boot menu, and safe mode worked | Saving logs finds no stick that has partitions, which is nearly every stick ([#60](https://github.com/inklikeurine/hearth/issues/60)) |
| Network and permission rules | A firewall that lets in only answers to the box and, from the home network, the ports of services that are running; mDNS on, as `hearth.local`; SSH off, and keys only when started; a polkit rule that leaves updates to Hearth's updater; what the built-in user may do, checked action by action ([network and privacy](learnings/network-and-privacy.md#the-firewall-t)). In a VM, 2026-12-10: only SSH (started for the test) and mDNS answered, and only from a home address | Bluetooth's discoverable window: with the Bluetooth settings page. Phone pairing's ports: 2.0.0 |
| Stubs for later parts | The DNS filter for one client: AdGuard Home starts at boot as its own user with only the port-53 right, answers the box only, and every lookup on the box goes through it; it keeps no query log and no statistics. Firefox's policies: telemetry, studies, the Wi-Fi login page check, Safe Browsing, saving passwords, notification requests, first-run pages and DNS over HTTPS off. NetworkManager's connectivity check, for the status row's "No internet". chrony sets the clock. In a VM, 2026-12-13: ad servers got `0.0.0.0`, other names their addresses; Firefox listed every policy as active and opened a page; no query log or statistics; about 85 MB of memory; with the internet beyond the network cut, NetworkManager said "limited" at once and the status row "No internet", which went when it came back; started two years ahead, the clock was set right within about 90 seconds | |
| Box-wide Settings pages | Network: cable and Wi-Fi status, Wi-Fi networks to join (with a password when one is needed) or forget, the box's name. Time and language: time zone by area and place, language, region. Updates: the version, when it last checked, check now, pause for a week or a month or turn off, another update server, go back a version. Developer mode: SSH on or off, keys from a USB stick shown by fingerprint before they're let in, more logs. Reset: Hearth's settings or a factory reset, each asks first, with the button that keeps things focused. In a VM, 2026-12-10 and 2026-12-11, by remote keys: each page changed the box, including a factory reset; simulated Wi-Fi radios with an address server for joining, and the list filled in by itself when a scan ended | A join on a network that gives no address waits on NetworkManager. Wi-Fi on real hardware. Who may change box-wide settings once profiles and the admin PIN exist |
| CI | On every change to `main` and every pull request, except changes to docs and `.md` files only, GitHub runs `tools/dev/check` in a Fedora 45 container and builds the image in another with the dev box's mkosi, then starts it in a VM until the home screen shows (`tools/dev/image boot-test`); the image is built only when the change touches something that goes into it; the image is kept 7 days. Once a day it asks Fedora for its newest Firefox and builds again if no build has had that one (each build on `main` leaves a cache entry named after its Firefox). The boot test passes on a good build and fails on a `--broken` one (on the OptiPlex); on GitHub the build and boot test take about 10 minutes, the home screen showing 22 seconds after start | Pinning the systemd version per release and testing the update path in CI |
| Publishing | `tools/dev/image pack` makes the release files: the whole disk as `.raw.xz` for USB sticks, the update files (`/usr` and its verity data as `.xz`), the package list, `SHA256SUMS`. A `v*` tag runs `.github/workflows/release.yml`: build, boot test, pack, and the tag's GitHub release; run by hand, a draft. On the OptiPlex, 2026-12-13: 0.8.1 updated to 0.8.2 from packed files behind a redirect like GitHub's, in 57 seconds, and was marked good; packing took about 8 minutes. On GitHub, 2026-12-13, a draft release by hand: all six files published, about 20 minutes from start | The first release, at Alpha-1 (the lead, 2026-12-15: no release before then), a tag the lead pushes; installing from a downloaded image; signing: Beta |

### Milestones 3 to 12 and the release stages
Not started.

## Claude's picks still standing

These are Claude's technical calls, built and in use. The lead can overturn any of them.

**Session setup**
- The shell makes apps full screen, not a labwc window rule: labwc's rule can only toggle, so it undid full screen for apps that start that way. An app's own dialogs stay windows.
- A crashed shell starts again, up to three times in a row; the app that was open stays open. After the third, a failure screen with OK (start the shell again) and "Restart the box", instead of the session ending. Its wording is Claude's placeholder.

**Overlays**
- The status bar moves a few pixels each minute and dims after a minute with no press. The screensaver is a black screen with a dim clock that moves every 30 seconds; any press ends it and does nothing else.
- On Hearth's own screens, pointer movement doesn't count as a press, and apps' requests to keep the screen on don't apply.
- Over apps, the screensaver goes by labwc's idle protocol (`ext-idle-notify-v1`), where pointer movement does count. An app holding `idle-inhibit` (as SDL apps do) holds it off: labwc 0.20.2 marks its idle notifier inhibited while any app holds that ([labwc src/idle.c](https://github.com/labwc/labwc/blob/0.20.2/src/idle.c)) [C].
- Apps that ask over the session bus (`org.freedesktop.ScreenSaver`) are answered by the shell. A request lasts until the app lets go or leaves the bus; each app may hold ten at once; each request and its end are logged with the app's name and reason.
- Power asks logind with no password prompt. In the dev box, power buttons only show a failure screen, so a test can't switch the computer off.

**Key handling**
- Remotes page: up to eight extra buttons each for Back, Home and Menu. Buttons that type, move or select can't be given a meaning, so a remote can't lock its owner out. "Forget the buttons added here" goes back to the usual ones, which always work.
- Key-repeat speed (slow, normal, fast) is labwc's own setting, so it reaches apps too. "Ignore double presses" covers Hearth's screens and the buttons labwc catches, not keys inside apps.

**System menu**
- Each theme has a `glass` group: how solid panels are (at least 60%, so text stays readable) and how far the blur reaches. Dark: 72% solid, 48 px. High contrast: solid. "Reduce transparency" makes every panel solid.
- One panel background serves the menu, the notifications list and the keyboard. Over Home and Settings, Qt blurs them. Over apps the panel asks the compositor through KDE's KWindowSystem (ext-background-effect-v1); labwc doesn't blur, so the panel is solid. With Qt's software renderer the panel is solid too.
- The keyboard is a program of its own, so Qt can't see Home behind it: it's solid over Home on labwc too, and blurs only where the compositor does.
- Closing the menu is instant: it doesn't slide out.
- A submenu's row carries an arrow and the current option a tick, until the menu's look is designed. Hearth's own media rows are actions, so each closes the menu, as the lead's rule for actions has it.

**On-screen keyboard**
- When a box counts as a text box: once it has shown a cursor, the keyboard follows the cursor; before that, the box's own text counts; its kind alone counts only when the compositor says nothing about cursors. Risk: an app that gives neither a cursor nor its text gets no keyboard.
- A real keyboard's keys reach the app as key presses, not typed text: Firefox dropped letters the other way.
- Delete presses a real Backspace in the app, so the app deletes what's selected, or one character. Asking the app to delete text didn't work in Firefox: it refuses when all of a box's text is selected, as it is when its address bar opens. The press has Num Lock held down, so labwc, which catches Backspace, lets it through. Terminals get Backspace as text.
- Two keys, Left and Right, move the text box's cursor one character, beside Space in the grids. The remote's own arrows move the highlight.
- Firefox doesn't say what's selected, so the line above the keys then shows the cursor at the front. Typing replaces the text, Delete clears it, and Right goes to its end.
- The box's text is kept in memory only while the box has focus, for the line above the keys, and never logged. A password box's text isn't kept at all: only how many characters it has, for the dots. A long password shows as many dots as fit. A box that never says what it is gets the same, as it might be a password box: Qt 6.11 and older say it only when their window takes focus, and labwc passes on nothing after that ([#20](https://github.com/inklikeurine/hearth/issues/20)). In such an app the dots count only what the on-screen keyboard typed, and don't start again when focus moves to another box.
- With the line, the strip may take up to half the screen's height at the usual text size (it was 40%): 508 of 1080 pixels now.
- Nothing typed reaches the shell or the session log.
- Key labels are words ("Delete", "Enter", "?123"), since the font may lack the symbols.
- Each box starts on q (QWERTY), a (alphabet) or 1 (number pad).
- Hiding waits 50 ms, so moving between boxes doesn't flash the strip.
- The word-suggestion engine: a small one of our own that completes the word being typed and ranks by what the profile has typed before, with spelling fixes and the word list from hunspell. presage isn't in Fedora 45; Fedora's Stevia uses hunspell only (checked in the dev box). Not built.
- The Keyboard settings page offers the layout only; the wheel isn't offered until it's designed.

**Notifications**
- Text only: apps' pictures, sounds, buttons and markup are left out. Up to 50 kept, newest first, in memory only.
- An app can replace or close only its own notifications. More than ten in ten seconds from one app are refused.
- "Transient" ones (such as "now playing") pop up and aren't kept.

**OS image**
- Fedora isn't pinned to a snapshot: mkosi 26 allows that only for rawhide. Each build saves a list of every package it installed.
- Until the login screen, the built-in user is called `hearth`, number 1000. If its session ends, greetd shows a text login.
- SELinux only logs (`enforcing=0`) until the Security hardening milestone turns enforcing on, before Alpha-1 (the lead, 2026-12-15; [issue #30](https://github.com/inklikeurine/hearth/issues/30)). Enforcing passed in a VM, 2026-12-13.
- Updates are checked every six hours, at a random point within half an hour, and 15 minutes after boot.
- "Quiet" for an update's restart adds one thing to the agreed meaning of viewing: nobody has pressed anything for ten minutes. Without it the box could restart while someone browses the home screen. Sound counts as playing while a sound card's playback device is running (`/proc/asound`), so no new package is needed.
- A boot on trial gets three minutes to show the home screen. A boot that isn't on trial (a fresh install, or one already marked good) never restarts for a missing home screen: there's nothing to go back to, so it would restart forever.
- The stick starts the installer by default; running Hearth from the stick itself isn't offered, since first boot would add partitions to the stick.
- The install boot file is a file of its own, made in the image's last build step from the boot file updates bring (same kernel, initrd and command line, plus the installer's options), and only the stick has it. As a profile of the update boot file it showed in every installed box's boot menu. The install page tells systemd's installer to copy the update boot file, not the one the stick started from.
- The installer runs from memory (`root=tmpfs`): nothing is written to the stick, and `systemd-repart` is masked in both boot stages.
- The install page may use the installer without a password only on the stick: the polkit rule is put in place in installer mode, and an installed box doesn't have it.
- After installing, the page says to turn the box off, not restart: some firmware boots the stick again (QEMU's did), and taking the stick out while Hearth runs from it stops the page.
- The installed box's first boot tidies after the installer: its boot file moves to `EFI/Linux`, where updates go, and the installer's boot entries and `default hearth-*` line are removed, so updates are booted.
- Recovery and safe mode get software graphics and Hearth's default settings by reading settings from an empty folder for that session; nothing is deleted, and safe mode's notice says so.
- The count of failed starts lives on the data partition (`/var/lib/hearth/failed-starts`), written before the session starts and cleared once the home screen or the recovery menu shows. A start on trial after an update isn't counted: systemd-boot goes back a version by itself.
- The recovery menu's choices that need root are a systemd service each (`hearth-recovery@CHOICE.service`). A polkit rule lets the menu start them, put in place only on a recovery start and removed at every other start, and the helper refuses them outside the menu too.
- A recovery start never marks a version good: the good-boot check and the good mark are masked for it, so a version on trial still uses up a try.
- "Go back" leaves the current version with no tries (`hearth_V+0.efi`) and on the skip list. The `+0` form, unlike a failed version's `+0-3`, never shows the "couldn't start" screen, even after a factory reset empties the list.
- Factory reset asks systemd for it (`systemd-factory-reset-request.service`) without clearing the TPM: Hearth doesn't use it, and clearing makes many PCs' firmware ask for a key press a remote can't give.
- Diagnostics also replace the machine ID, which works like a serial number. A USB stick is found by its connection (`usb`), not as removable: QEMU's sticks, and some real ones, don't count as hotplug. The bundle: versions, a hardware list read from `/sys` (no new package), this start's log and the last start that failed.
- The journal is kept across starts (`/var/log/journal`) and written to disk within 5 seconds (`SyncIntervalSec=5s`), so the diagnostics have the failed start's log up to when the box was switched off.
- The firewall's home network is any private or link-local address. A hotel's other guests count as home; a home device on a public IPv6 address doesn't.
- A service's port is open only while the service runs: its unit's drop-in opens and closes it. Nothing else answers, ping included.
- If the firewall can't load, the network still comes up without it, so a fixed update can still arrive. The failure is in the journal.
- AdGuard Home's settings are the file a fresh v1.0.0 install writes, with these changes: it answers the box only, its control page is on the box only with no login, and there's no limit on lookups a second (AdGuard Home's 20 a second is for the whole box, since every lookup comes from the box itself). The file is copied to `/var/lib/adguardhome` on first start; AdGuard Home keeps it up to date from then on, so an update doesn't change an existing box's settings.
- AdGuard Home's program goes in `/usr/libexec/adguardhome`, its folder in `/var/lib/adguardhome`, its service is `adguardhome.service`, and its control page is at `127.0.0.1:3000`. The firewall lets only root reach the control page, which has no login, so no app can turn filtering off.
- Time servers' names (`pool.ntp.org`) are looked up over plain DNS to Cloudflare, AdGuard Home's own bootstrap servers: over HTTPS, a clock far off would stop the lookup that sets the clock.
- `/etc/resolv.conf` is a link to `/usr/lib/hearth/resolv.conf`, remade at every start, and NetworkManager doesn't touch it: the router's DNS is never used directly.
- Fonts for text in any script: Fedora's default sans font for each language (`default-fonts-other-sans`) and the emoji font (`default-fonts-core-emoji`), next to the Chinese, Japanese and Korean fonts the lead agreed; no serif or monospace fonts beyond Latin, Greek and Cyrillic, so pages asking for those get sans.
- Firefox's policies go in its `distribution` folder in `/usr`, so they update with the OS. A `/etc/firefox/policies/policies.json` would replace them; Fedora ships none.
- Firefox's DNS over HTTPS is off and locked, so its lookups go through the DNS filter too.
- mDNS is Avahi: systemd-resolved, the other choice, isn't in the image (it hides each profile's lookups from the DNS filter).
- The box is called `hearth` until someone names it (`DEFAULT_HOSTNAME` in os-release), so `/etc` gets no name file.
- SSH's keys-only options are on sshd's command line in a drop-in in `/usr`, so a file in `/etc/ssh` can't turn passwords back on. Kerberos logins are off too.
- Nobody but root may use systemd's update service (`40-hearth-updates.rules`): it would let anyone at the box install the newest version, skipping Hearth's list of versions that failed.
- An image built by hand looks for updates at `http://10.0.2.2:8008/`, which is the machine running the VM (`tools/dev/image serve`). A release looks in the latest GitHub release (`https://github.com/inklikeurine/hearth/releases/latest/download/`), which sends each file on from `release-assets.githubusercontent.com`: `tools/dev/image build` takes the address as `HEARTH_UPDATE_URL`.
- A release's `/usr` and verity files are `.xz`, as GitHub takes files under 2 GiB only and `/usr` is 5 GB unpacked; the updater unpacks them. The transfer files take both `.raw.xz` and `.raw`, so test VMs' servers still offer them as built. A version whose transfer files take only `.raw` (before 0.8.1) finds nothing in a release.

- Box-wide settings may be changed by the `hearth-admin` group, which the built-in user is in. Once profiles and the admin PIN exist, they decide who reaches the pages.
- The changes that need root are a systemd service each (`hearth-settings@CHANGE.service`, running `/usr/lib/hearth/settings`), as the recovery menu's are; `hearth-admin` may start only those and the updater.
- The Network page talks to NetworkManager with Qt's own D-Bus classes, not KDE's NetworkManagerQt: no new package, and it's tested against a pretend NetworkManager as the network icon is.
- A network joined from Settings belongs to the whole box. One that fails to join is deleted, so a wrong password isn't kept.
- SSH keys let in go to root's `authorized_keys`; the page lists them by comment and fingerprint.
- On a box, the session's programs write to the journal under their own names: `labwc`, `hearth-shell`, `hearth-keyboard`, and `hearth-session` for the session script's own lines (`journalctl -t hearth-shell`). Error output goes in as warnings. In the dev box it stays in the terminal.
- "More logs" starts labwc with its debug messages, from the next start, in the journal under `labwc`.
- Another update server: the updater writes copies of the image's transfer files with the address swapped, in `/run/hearth/sysupdate.d`, and points sysupdate at them.
- The Updates page shows a pause with more than 8 days left as a month's.
- Resetting settings or a factory reset from Settings restarts the box at once.
- Each box-wide page reads the box afresh when it opens.
- A new box name restarts Avahi (`hearth-box-name.path` watches `/etc/hostname`), since Avahi reads the name only when it starts.
- The updater fails when the update server can't be reached, so the page says the check didn't work and "Last checked" stays as it was.
- The time-zone list keeps only tzdata's continents and oceans, and `UTC`.
- The Network page opens on the box-name row; its text box opens only when asked, so the keyboard doesn't come up with the page.

**CI**
- The image is built in a Fedora 45 container with the mkosi version the dev box pins, not with mkosi's GitHub action on Ubuntu, so CI builds with the same tools as the lead's machines.
- The boot test starts Hearth, not the installer: the built disk is also the USB stick, and testing the install path needs key presses and a second disk. The install path in CI can come later.
- Each action is pinned to a commit, with its version in a comment, so a changed tag can't change what runs.

**Failure screens**
- The bottom line names graphics chips by maker, driver and PCI ID: no chip-name database, so no new package.

## Open threads

Listed so they aren't lost. Nothing is done with them until the lead says.
- **Skills proposal:** on branch `docs/skills-proposal`, not merged; its revision hasn't started.
- **Two old design branches**, `design/fresh-shell-menu-a11y` and `design/research-fold-and-repo-safety` (also on GitHub): they hold only decision records that newer ones replaced.
