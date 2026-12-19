# Roadmap to 1.0.0

Milestones are GitHub milestones, used to track how complete a feature is and whether it's ready to ship. There is one milestone per major part of Hearth, then four release stages. Every milestone gets broken into tasks; the grid shows which open decision blocks which piece of work. The milestone layout is agreed (the lead, 2026-12-18, from Claude's proposal and the milestones the lead added). Each later milestone's tasks stay Claude's proposal until it starts. What's built so far: [status](status.md).

## How it works

- **Parts and components** come from the [design doc's component map](design.md#3-component-map). Each part is one milestone. A milestone is done when every component in its part reaches "done" and its "Done when" checks pass.
- **Release stages** (Alpha-1, Beta, 1.0.0, Future releases) aren't parts: they put everything together on real boxes and in front of people.
- **The grid** says how far each component gets in each milestone:
  - **done**: finished for 1.0.0, including its failure screens.
  - **stub**: the least another part needs to build and test against. For example, the OS image milestone logs one fixed user in automatically, because the real login screen comes with Profiles.
  - **+ something**: added to a done component when a later part needs it.
- **Blocked by** names what has to happen before that component's "done" work can start: a decision waiting on the lead (listed under the component in the design doc) or a spike (a short throwaway test). A component with nothing blocking it can start when the lead says so.
- **Tasks** are GitHub issues, each in one milestone. A milestone's first tasks are Claude's first cut; they're reviewed before the milestone starts.

### How we track it (agreed, the lead, 2026-12-19)

A GitHub milestone shows the percentage of its issues that are closed. Under part-by-part milestones, that tells you how far along a part is. It doesn't do everything the lead asked for, so three additions:

1. **Feature labels.** Users see features, and a feature crosses parts. Parental controls, for example, touches the profiles service, the DNS filter, Firefox's website limits and the settings screens. Each issue gets a `feature:` label (`feature: parental-controls`). Filtering by it shows how complete that feature is across milestones. The 15 feature labels: `feature: accessibility`, `feature: appearance`, `feature: apps`, `feature: display-and-sound`, `feature: errors-and-recovery`, `feature: keyboard`, `feature: parental-controls`, `feature: privacy`, `feature: profiles`, `feature: remotes`, `feature: security`, `feature: setup`, `feature: system-menu`, `feature: updates`, `feature: web-apps`. Accessibility work uses `feature: accessibility`; there is no plain `accessibility` label (the lead, 2026-12-19).
2. **A "Done when" issue per milestone.** It holds the milestone's acceptance checks and is closed last. Every issue closed doesn't prove the box works; this issue does.
3. **A `blocked` label** on issues waiting for a decision or spike, naming it, so the board matches the grid.

Kind labels say what sort of work an issue is: `kind: screen`, `kind: service`, `kind: API`, `kind: script`, `kind: config`, `kind: test` (Done when issues use it too), `kind: docs`.

## Order of the milestones (agreed, the lead, 2026-12-18)

| # | Milestone | Why here | You can try at the end |
|---|---|---|---|
| 0 | Ready to code | Every product-code task needs the repo layout, build system and checks first | Nothing new; a build and test run on an empty project |
| 1 | [Shell](https://github.com/inklikeurine/hearth/milestone/13) | Everything with a screen needs its theme and controls; it runs in the dev box, with no OS image | The home screen in a window: launch apps, Menu, volume, the on-screen keyboard, notifications |
| 2 | [OS image and releases](https://github.com/inklikeurine/hearth/milestone/1) | Its good-boot check, installer page and recovery screens need the shell | Install from USB on a VM and the OptiPlex, update, roll back |
| 3 | [Profiles](https://github.com/inklikeurine/hearth/milestone/3) | Needs a real image to create users and run greetd | A family of profiles with PINs and a kid profile with limits |
| 4 | [Hardware](https://github.com/inklikeurine/hearth/milestone/6) | Hardware check and add-ons need profiles' setup flow and the image | Codecs and drivers built on the box, gamepads and CEC, sleep and wake, the Display and Sound pages |
| 5 | [Accessibility options](https://github.com/inklikeurine/hearth/milestone/8) | Most of the 1.0.0 set is built; mono audio and balance need Hardware's Sound page | Every 1.0.0 accessibility option working from the remote |
| 6 | [Installing apps](https://github.com/inklikeurine/hearth/milestone/14) | Who may install depends on Profiles' admin PIN and kid profiles' allowed apps | Find, install, update and remove an app from the sofa |
| 7 | [Menu API](https://github.com/inklikeurine/hearth/milestone/15) | Needs a real Flatpak app and a native app to use it, from Installing apps | A native app's own items in the system menu |
| 8 | [Settings and setup](https://github.com/inklikeurine/hearth/milestone/2) | The first-boot wizard sets up what the earlier parts built | Set up a new box and change everything from the sofa |
| 9 | [Finalize UI](https://github.com/inklikeurine/hearth/milestone/9) | Every screen exists by now, so the real look is designed once and applied everywhere | Hearth with its real look, not the development UI |
| 10 | [Web apps](https://github.com/inklikeurine/hearth/milestone/5) | After the shell and the UI are settled (the lead, 2026-11-24) | Web apps on a real box, with a remote |
| 11 | [Security hardening](https://github.com/inklikeurine/hearth/milestone/10) | Before anyone else runs a box | SELinux enforcing, release builds with no development access, the egress test passing |
| 12 | [Update server](https://github.com/inklikeurine/hearth/milestone/11) | The first release goes out at Alpha-1, so where boxes get updates from has to be settled first | A box updating from where releases will really live |
| — | [Alpha-1: select user testing](https://github.com/inklikeurine/hearth/milestone/4) | Release stage: a mostly working image for chosen testers | A week as the household TV box, no keyboard |
| — | [Beta: public user testing](https://github.com/inklikeurine/hearth/milestone/12) | Release stage: a signed image for anyone, for edge-case bugs | Testers install a signed image and report problems |
| — | [1.0.0](https://github.com/inklikeurine/hearth/milestone/16) | Release stage: docs, reviews, the release | Someone else installs it from the guide |
| — | [Future releases](https://github.com/inklikeurine/hearth/milestone/17) | After 1.0.0. Planned so far: phone features, heavy accessibility and niri (decided for 2.0.0), the Menu API for outside app makers | Not set yet |

Cost of going part by part (raised 2026-11-22 when the lead chose it): users can't use any feature until every part is done. Putting the shell first means there's something to try from milestone 1.

The profile picker and PIN entry are built in the development UI in Profiles, and redrawn in Finalize UI (the lead, 2026-12-18).

## The grid

Each component's work, by milestone. M = milestone number from the table above; A1 = Alpha-1; Beta; 1.0 = 1.0.0; Future = Future releases.

| Part | Component | Work by milestone | Blocked by |
|---|---|---|---|
| OS image | Repo and code checks | M0 done (empty project builds, its checks run; review setup and branch protection) | — |
| Shell | Session setup | M1 done · M2 + started by greetd · M3 + per-profile sessions · Future + niri | Spike: niri (Future) |
| Shell | Theme and controls | M1 done, with Appearance · M9 + final colours, a second everyday theme, day/night, the font setting, theme packs · 1.0 + accessibility pass | Theming leftovers (M9) |
| Shell | Home screen | M1 done · M3 + per-profile order · M6 + a default tile for apps with no art · M9 + celebrations and particles, the final look · M10 + web apps | Celebrations' look; app tile art (M6) |
| Shell | Overlays | M1 done · M3 + profile switcher, the profile's picture · M9 + the volume overlay's design, the final look | — |
| Shell | Key handling | M1 done, with remapping · M4 + gamepads, CEC, other remotes tested · M5 + longer hold times · M10 + bridge | — |
| Shell | System menu | M1 done · M7 + tried with real apps (see Menu API) · M9 + the menu's look · M10 + web-app items · Future + blur over apps | Spike: niri (blur) |
| Shell | On-screen keyboard | M1 done (gamepad wheel: stub; word suggestions: not yet) · M3 + word suggestions · M4 + gamepad wheel · M9 + the text line's look · M10 + `inputmode` | Word-suggestion ranking; the wheel's design |
| Shell | Notifications | M1 done · M9 + the look | Notifications' look (M9) |
| Shell | Failure screens | M1 done (design + shell's own) · M2 + image's · M3 + profiles' · M4 + hardware's · M6 + apps' · M8 + settings', error history · M9 + redrawn · M10 + web apps' · A1 + help pages | — |
| OS image | Image build | M2 done | — |
| OS image | Boot and updates | M2 done, with the Updates page · M12 + the update source settled, the update path tested in CI | — |
| OS image | Installer | M2 done · M9 + redrawn | — |
| OS image | Recovery and diagnostics | M2 done · M9 + redrawn | — |
| OS image | Network and permission rules | M2 done · M3 + group rules · M11 + the network allowlist and egress test | Network allowlist redo (M11) |
| OS image | CI | M2 done (its issue closes at A1) · M12 + update path test | — |
| OS image | Publishing | M2 done, unsigned (its issue closes at A1, the first release) · Beta + signing | Release-signing key custody (M11) |
| Profiles | Login screen | M2 stub (one user, logged in automatically) · M3 done, in the development UI · M9 + redrawn | — |
| Profiles | Profiles service | M1 stub (placeholder name) · M2 stub (one user) · M3 done | — |
| Profiles | DNS filter | M2 stub (one client) · M3 done | — |
| Profiles | Screen-time keeper | M3 done | malcontent or our own |
| Profiles | Parental-control screens | M3 done, inside Settings · M9 + redrawn | — |
| Hardware | Hardware check | M4 done | — |
| Hardware | Hardware add-ons | M4 done | Where the compiler comes from; spike: driver add-ons (needs hardware) |
| Hardware | Gamepads and HDMI-CEC | M4 done | — |
| Hardware | Power and sleep | M4 done | — |
| Accessibility | The 1.0.0 set | M1 text size, high contrast, reduced motion, reduce transparency, key repeat, ignoring double presses · M5 done: mono audio and balance, longer hold times, subtitles if [#67](https://github.com/inklikeurine/hearth/issues/67) says so · 1.0 + accessibility pass · Future + heavy accessibility | Subtitles ([#67](https://github.com/inklikeurine/hearth/issues/67)) |
| Installing apps | App store | M6 done | Which store, or our own |
| Installing apps | Who may install | M6 done | [#66](https://github.com/inklikeurine/hearth/issues/66) |
| Installing apps | Media apps and network shares | M6 done | [#25](https://github.com/inklikeurine/hearth/issues/25)'s open questions |
| Menu API | Menu Contribution API | M1 built · M7 done for Hearth's own use, marked internal · M10 + web apps' side · Future + for outside app makers | Flatpak in the dev box (the lead's OK) |
| Settings | Settings app | M1 frame; Appearance, Accessibility, Remotes, Keyboard · M2 + Updates, Network, Time, Reset, Developer mode · M3 + Profiles · M4 + Display, Sound, Bluetooth, Power · M6 + Apps · M8 done, with About and help, Privacy and network activity · M9 + redrawn | TV colour range |
| Settings | First-boot wizard | M8 done, with an optional remote setup step · M9 + redrawn | — |
| Security | SELinux enforcing | M11 done | — |
| Security | Release builds | M11 done: no development access | — |
| Security | Signing key | M11 custody decided · Beta + signing on | Release-signing key custody |
| Update server | Update source | M12 done | — |
| Docs | Help pages | A1 done | — |
| Docs | Install guide | 1.0 done | — |
| Docs | User and contributor docs | M1 + shell · M2 + build and release · M7 + Menu API (internal) · M10 + web apps · 1.0 done | — |
| Phone | Phone features | Future done | — |

## Milestones

### 0. Ready to code

Done when: the lead has OK'd the repo layout, build system, test framework and code checkers; an empty QML/C++ project builds and its checks run.

Done (2026-12-12). The review setup and branch protection: [design doc, Repo and code checks](design.md#repo-and-code-checks).

### 1. Shell

Done when: in the dev box, labwc in a window, with the air mouse: the home screen shows installed apps in rows; an app opens full screen and Home comes back; Menu opens the system menu over it; volume shows over it; the on-screen keyboard types into Firefox, a GTK4 app, a Qt app and an SDL app; a notification reaches the bell; a failed app launch shows a failure screen; the Appearance, Accessibility and Remotes pages work; the headless test suite passes.

What's built is in [status](status.md). Left: [with Qt 6.12, the on-screen keyboard doesn't open when focus comes back to the same text box](https://github.com/inklikeurine/hearth/issues/23), which fails the session test's Qt app step.

The rest of the shell's work is in later milestones (the lead, 2026-12-18); the grid says which.

### 2. OS image and releases

Done when: a USB-installed box, in a VM and on the OptiPlex, boots into the shell, updates itself, rolls back a broken version and opens the recovery menu; CI builds the image. The shell's real-hardware checks run here: real screen, overlay over playing video.

Tasks (Claude's proposal; the lead said go, 2026-12-07), in the [GitHub milestone](https://github.com/inklikeurine/hearth/milestone/1), in this order:
1. [Image build](https://github.com/inklikeurine/hearth/issues/3)
2. [Boot into Hearth](https://github.com/inklikeurine/hearth/issues/4), one built-in user
3. [Updates](https://github.com/inklikeurine/hearth/issues/5)
4. [Good-boot check and rollback](https://github.com/inklikeurine/hearth/issues/6)
5. [Installer](https://github.com/inklikeurine/hearth/issues/7)
6. [Recovery menu and diagnostics](https://github.com/inklikeurine/hearth/issues/8)
7. [Network and permission rules](https://github.com/inklikeurine/hearth/issues/9)
8. [Settings pages](https://github.com/inklikeurine/hearth/issues/10): Updates, Network, Time and language, Reset, Developer mode
9. [Stubs for later parts](https://github.com/inklikeurine/hearth/issues/11): Firefox, the DNS filter, one user, "No internet"
10. [CI](https://github.com/inklikeurine/hearth/issues/12), closed at Alpha-1
11. [Publishing](https://github.com/inklikeurine/hearth/issues/13), closed at Alpha-1
12. [Failure screens and docs](https://github.com/inklikeurine/hearth/issues/14)

The [Done when issue](https://github.com/inklikeurine/hearth/issues/15) is closed last.

### 3. Profiles

Done when: on an installed box, a family of profiles can be made, switched and deleted; PINs and the admin PIN work; a kid profile stays inside its app, DNS and screen-time limits.

The profile picker and PIN entry are built in the development UI (the lead, 2026-12-18). From the shell: the profile's picture in the status row; the on-screen keyboard's word suggestions, kept per profile, with an off switch (Claude's pick of milestone; how they're ranked waits on the lead).

### 4. Hardware

Done when: the hardware check sorts the test boxes correctly; H.264 is set up on every box and survives an update; a failed add-on falls back with a notice; gamepads and a CEC remote drive the shell; sleep and wake work; TV colour range is set right on a real TV; the Display, Sound, Bluetooth and Power pages work.

From the shell: other air mice and infrared remotes tested (Claude's pick of milestone); the gamepad-wheel keyboard beyond its stub, once its design is done (words are cut off at 150% text size).

### 5. Accessibility options

Done when: every option in the 1.0.0 set ([Heavy accessibility in 2.0.0](decisions/0019-heavy-accessibility-in-2-0.md)) works from the remote, on Hearth's screens and, where it reaches them, in apps.

Already built in the Shell milestone: text size, high contrast, reduced motion, reduce transparency, key-repeat speed, ignoring double presses. Left: mono audio and balance, with Hardware's Sound page; longer hold times; subtitles, if [the subtitles issue](https://github.com/inklikeurine/hearth/issues/67) says they belong in 1.0.0. Anything beyond the 1.0.0 set goes to Future releases (the lead, 2026-12-18).

### 6. Installing apps

Done when: from the remote, a profile allowed to install finds, installs, updates and removes a Flatpak app; a profile that isn't allowed can't; the apps for files, photos, music and video are picked and on the box; network shares reach those apps.

Open: whether Hearth ships an existing Flatpak store for now (the lead named Bazaar as an example, 2026-12-18) or its own; [who may install, for one profile or the whole box](https://github.com/inklikeurine/hearth/issues/66); [the apps for files, photos, music and video](https://github.com/inklikeurine/hearth/issues/25), and whether Hearth mounts network shares for the whole box.

### 7. Menu API

Done when: a real Flatpak app and a native app add items to the system menu and get the person's choices back; the API is tried end to end in the session test; [menu-api.md](menu-api.md) says it is internal and may change.

The API is built for Hearth's own work first, without asking outside app makers to follow something still changing (the lead, 2026-12-18). Its version for outside app makers (a frozen format, public docs, a first outside app) is in Future releases. The web-app side, through `hearth-web-bridge`, comes with Web apps.

### 8. Settings and setup

Done when: a fresh box is set up with the first-boot wizard and only a remote, and every settings page works from the remote.

Also here: About and help, with the error history; the Privacy and network activity page; an optional remote setup step in the wizard (the design calls the "press each button" setup optional); the Settings pages' open bugs.

### 9. Finalize UI

Done when: UI principles and guidelines are written ([UI guide](ui-guide.md)), and everything a person sees outside the apps themselves is rebuilt on them: the home screen, menus, overlays, notifications, the on-screen keyboard, Settings, the login screen, the installer, recovery and failure screens (the lead, 2026-12-18).

Design work gathered here: colours (none is picked yet) and a second everyday theme, which day/night themes and Appearance's font setting need; the theming leftovers in [questions and tasks](questions-and-tasks.md); celebrations and particles (birthdays, holidays, seasons; off by default); the look of notifications and the menu in more detail; the volume overlay (UI review round 3); the line above the keyboard's keys; profile picture crop controls. Pages are thin screens over C++ backends ([design doc, Settings app](design.md#settings-app)), so this rewrites QML, not the logic behind it.

### 10. Web apps

Done when: web apps open from tiles on an installed box and work end to end with a remote, Back behaves on each site, a site's menu items show in the system menu, the keyboard stays closed on pages that bring their own, and a kid profile stays inside its website limits.

Flag for the lead: this is where web-app integration starts to matter, and the lead asked to revisit Firefox against other engines then.

### 11. Security hardening

Done when: SELinux enforces ([#30](https://github.com/inklikeurine/hearth/issues/30)); release builds have no development access ([#52](https://github.com/inklikeurine/hearth/issues/52)); the network allowlist is redone at platform level and the egress test passes in CI; who holds the release-signing key, and its backup, is decided.

Sensible defaults for an average user (the lead's description of the milestone). Signing itself starts at Beta; the security review is at 1.0.0.

### 12. Update server

Done when: where boxes get updates from is decided and tested, with a backup source if the main one fails; CI tests updating from the last release to the new one.

Boxes already update from the latest GitHub release, which is free and worked in testing ([status](status.md)). The question is whether it stays the source.

### Alpha-1: select user testing

A mostly working image for chosen testers: bug hunting, oversights, UI and UX feedback (the lead's description). The first release, a tag the lead pushes (the lead, 2026-12-15).

From the shell: the failure screens' help pages on the wiki ([#64](https://github.com/inklikeurine/hearth/issues/64)).

Done when: a week in a real living room with no keyboard, no SSH and no lost viewing; the RAM budget holds with 4 GB (the OptiPlex limited with `mem=4G` counts) and the ThinkCentre keeps up; every error code leads to a help page; testers have a guide and a way to report problems.

### Beta: public user testing

A signed, installable image for anyone to test. It should work mostly as expected; this stage hunts edge-case bugs (the lead's description).

Done when: signing is on; testers outside the household install it and report problems; beta brings fixes only.

### 1.0.0

Done when: a stranger installs it from the guide and uses it as their TV box; the security review, accessibility pass and lighter-Firefox review are done; the shell's text sizes, margins, motion and keyboard have been tested on a TV.

### Future releases

After 1.0.0. Planned so far: phone features ([design doc, Phone](design.md#11-phone)), heavy accessibility ([Heavy accessibility in 2.0.0](decisions/0019-heavy-accessibility-in-2-0.md)), niri in place of labwc ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)), and the Menu API for outside app makers. Also parked: [design doc, After 1.0.0](design.md#12-after-100).

Tasks:

**Spike: niri** (Claude's proposal; it blocks Session setup's niri work). If it fails, the lead decides again.
- Dev box or VM: re-run the labwc shell spike's checks on niri ([compositor and shell](learnings/compositor-and-shell.md)). Also check:
  - one full-screen app at a time, through niri's window rules;
  - app open is instant with niri's animations off;
  - the blur area follows the menu as it slides in;
  - going home and back: niri has no minimize, so the shell's way doesn't work there (Claude's addition, from niri's source);
  - Back, Home and Menu fire once when held, with the bindings Fedora's niri version has (Claude's addition).
- Real hardware (the OptiPlex, then the 4 GB box): blur behind the keyboard strip over playing 1080p video, with no dropped frames.
- Then each row of the design doc's labwc-ties list (Session setup) gets its niri answer.
