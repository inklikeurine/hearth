# Roadmap to 1.0.0

Milestones are GitHub milestones, used to track how complete a feature is and whether it's ready to ship; milestones go part by part; every milestone gets broken into tasks; the grid shows which open decision blocks which piece of work. The order of the parts and the grid are agreed (Claude's proposal, taken by the lead 2026-12-05). Each later milestone's tasks stay Claude's proposal until it starts. What's built so far: [status](status.md).

## How it works

- **Parts and components** come from the [design doc's component map](design.md#3-component-map). Each part is one milestone. A milestone is done when every component in its part reaches "done" and its "Done when" checks pass.
- **Grid cells** say how far a component gets in each milestone:
  - **done**: finished for 1.0.0, including its failure screens.
  - **stub**: the least another part needs to build and test against. For example, the OS image milestone logs one fixed user in automatically, because the real login screen comes with Profiles.
  - **+ something**: added to a done component when a later part needs it.
  - Empty: no work in that milestone.
- **Blocked by** names what has to happen before that component's "done" cell can start: a decision waiting on the lead (listed under the component in the design doc) or a spike (a short throwaway test). A component with nothing blocking it can start when the lead says so.
- **Tasks** are GitHub issues, each in one milestone. Milestone 1's tasks are listed below. The other milestones get theirs before they start.

### How we track it (Claude's proposal)

A GitHub milestone shows the percentage of its issues that are closed. Under part-by-part milestones, that tells you how far along a part is. It doesn't do everything the lead asked for, so three additions:

1. **Feature labels.** Users see features, and a feature crosses parts. Parental controls, for example, touches the profiles service, the DNS filter, Firefox's website limits and the settings screens. Each issue gets a `feature:` label (`feature: parental-controls`). Filtering by it shows how complete that feature is across milestones.
2. **A "Done when" issue per milestone.** It holds the milestone's acceptance checks and is closed last. Every issue closed doesn't prove the box works; this issue does.
3. **A `blocked` label** on issues waiting for a decision or spike, naming it, so the board matches the grid.

Other labels: `kind:` screen, service, API, script, config, test, docs.

## Order of the parts (Claude's proposal, agreed; web apps near the end is the lead's)

| # | Milestone | Why here | You can try at the end |
|---|---|---|---|
| 0 | Ready to code | Every product-code task needs the repo layout, build system and checks first | Nothing new; a build and test run on an empty project |
| 1 | Shell | Everything with a screen needs its theme and controls; it runs in the dev box today, with no OS image | The home screen in a window: launch apps, Menu, volume, the on-screen keyboard, notifications |
| 2 | OS image and releases | Its good-boot check, installer page and recovery screens need the shell | Install from USB on a VM and the OptiPlex, update, roll back |
| 3 | Profiles | Needs a real image to create users and run greetd | A family of profiles with PINs and a kid profile with limits |
| 4 | Hardware | Hardware check and add-ons need profiles' setup flow and the image | Codecs and drivers built on the box, gamepads and CEC, sleep and wake |
| 5 | Settings and setup | First-boot wizard, app management and the pages left over; the other pages ship with their features | Set up a new box and change everything from the sofa |
| 6 | Web apps | After the shell and most of the UI are settled (the lead, 2026-11-24) | Web apps on a real box, with a remote |
| 7 | Alpha | Release stage, not a part: everything together on real boxes | A week as the household TV box, no keyboard |
| 8 | 1.0.0 | Release stage: signing, docs, reviews, beta | Someone else installs it from the guide |
| — | 2.0.0 | After 1.0.0. Planned so far: phone features, heavy accessibility, niri in place of labwc | Not set yet |

Cost of going part by part (raised 2026-11-22 when the lead chose it): Hearth first runs as a whole on a real box at milestone 2, and users can't use any feature until every part is done. Putting the shell first means there's something to try from milestone 1.

## The grid

M0 Ready to code · M1 Shell · M2 OS image · M3 Profiles · M4 Hardware · M5 Settings · M6 Web apps · M7 Alpha · M8 1.0.0 · 2.0.0 (after 1.0.0; only what's planned so far)

| Part | Component | M0 | M1 | M2 | M3 | M4 | M5 | M6 | M7 | M8 | 2.0.0 | Blocked by |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| OS image | Repo and code checks | done (empty project builds, its checks run; review setup and branch protection) | | | | | | | | | | — |
| Shell | Session setup | | done | + started by greetd | + per-profile sessions | | | | | | + niri | Spike: niri (for the 2.0.0 cell) |
| Shell | Theme and controls | | done, with Appearance | | | | | | | + accessibility pass | | — |
| Shell | Home screen | | done | | + per-profile order | | + celebrations and particles | + web apps | | | | Celebrations' look (UI work) |
| Shell | Overlays | | done | | + profile switcher, the profile's picture | | + volume overlay's design | | | | | — |
| Shell | Key handling | | done, with remapping | | | + gamepads, CEC, other remotes tested | | + bridge | | | | — |
| Shell | System menu | | done | | | | + a real Flatpak app, a native app | + web-app items | | | + blur over apps | Flatpak in the dev box (the lead's OK); spike: niri (blur) |
| Shell | On-screen keyboard | | done (gamepad wheel: stub; word suggestions: not yet) | | + word suggestions | + gamepad wheel | + the text line's look | + `inputmode` | | | | Word-suggestion ranking; the wheel's design (UI work) |
| Shell | Notifications | | done | | | | + the look | | | | | Notifications' look (UI work) |
| Shell | Failure screens | | done (design + shell's own) | + image's | + profiles' | + hardware's | + settings', error history | + web apps' | + help pages | | | |
| Web apps | Web-app definitions | | | | | | | done, with allowed profiles and "add a web app" | | | | — |
| Web apps | Firefox setup | | | stub (in the image) | | | | done, with website limits and hardware decode | | + lighter Firefox | | uBlock Origin (lighter-Firefox review, parked) |
| Web apps | `hearth-web-bridge` | | | | | | | done (signed, installed by policy) | | | | Bridge rules (plain JavaScript, actions only); the lead's addons.mozilla.org account |
| OS image | Image build | | | done | | | | | | | | — |
| OS image | Boot and updates | | | done, with the Updates page | | | | | | | | — |
| OS image | Installer | | | done | | | | | | | | — |
| OS image | Recovery and diagnostics | | | done | | | | | | | | — |
| OS image | Network and permission rules | | | done | + group rules | | | | | | | — |
| OS image | CI | | | done | | | | | | | | — |
| OS image | Publishing | | | done (unsigned) | | | | | | + signing | | — |
| Profiles | Login screen | | | stub (one user, logged in automatically) | done | | | | | | | — |
| Profiles | Profiles service | | stub (placeholder name) | stub (one user) | done | | | | | | | — |
| Profiles | DNS filter | | | stub (one client) | done | | | | | | | — |
| Profiles | Screen-time keeper | | | | done | | | | | | | malcontent or our own |
| Profiles | Parental-control screens | | | | done, inside Settings | | | | | | | — |
| Hardware | Hardware check | | | | | done | | | | | | — |
| Hardware | Hardware add-ons | | | | | done | | | | | | Where the compiler comes from; spike: driver add-ons (needs hardware) |
| Hardware | Gamepads and HDMI-CEC | | | | | done | | | | | | — |
| Hardware | Power and sleep | | | | | done | | | | | | — |
| Settings | Settings app | | frame; Appearance, Accessibility, Remotes, Keyboard | + Updates, Network, Time, Reset, Developer mode | + Profiles | + Display, Sound, Bluetooth, Power | done, with Appearance's fonts and day/night | | | | | TV colour range |
| Settings | First-boot wizard | | | | | | done | | | | | — |
| Settings | Apps | | stub (launch only) | | | | done | | | | | — |
| Docs | Help pages | | | | | | | | done | | | — |
| Docs | Install guide | | | | | | | | | done | | — |
| Docs | User and contributor docs | | + shell | + build and release | | | | + web apps | | done | | — |
| Phone | Phone features | | | | | | | | | | done | — |

## Milestones

### 0. Ready to code

Done when: the lead has OK'd the repo layout, build system, test framework and code checkers; an empty QML/C++ project builds and its checks run.

Done (2026-12-12). The review setup and branch protection: [design doc, Repo and code checks](design.md#repo-and-code-checks).

### 1. Shell

Done when: in the dev box, labwc in a window, with the air mouse: the home screen shows installed apps in rows; an app opens full screen and Home comes back; Menu opens the system menu over it; volume shows over it; the on-screen keyboard types into Firefox, a GTK4 app, a Qt app and an SDL app; a notification reaches the bell; a failed app launch shows a failure screen; the Appearance, Accessibility and Remotes pages work; the headless test suite passes.

What's built is in [status](status.md). Left: [with Qt 6.12, the on-screen keyboard doesn't open when focus comes back to the same text box](https://github.com/inklikeurine/hearth/issues/23), which fails the session test's Qt app step.

The rest of the shell's work is in later milestones (the lead, 2026-12-18). Where the docs didn't already name a milestone, the choice is Claude's: the UI design work goes in Settings and setup, because web apps come after the UI is settled.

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
10. [CI](https://github.com/inklikeurine/hearth/issues/12)
11. [Publishing](https://github.com/inklikeurine/hearth/issues/13)
12. [Failure screens and docs](https://github.com/inklikeurine/hearth/issues/14)

The [Done when issue](https://github.com/inklikeurine/hearth/issues/15) is closed last.

### 3. Profiles

Done when: on an installed box, a family of profiles can be made, switched and deleted; PINs and the admin PIN work; a kid profile stays inside its app, DNS and screen-time limits.

From the shell: the profile's picture in the status row; the on-screen keyboard's word suggestions, kept per profile, with an off switch (Claude's pick of milestone; how they're ranked waits on the lead).

### 4. Hardware

Done when: the hardware check sorts the test boxes correctly; H.264 is set up on every box and survives an update; a failed add-on falls back with a notice; gamepads and a CEC remote drive the shell; sleep and wake work; TV colour range is set right on a real TV.

From the shell: other air mice and infrared remotes tested (Claude's pick of milestone); the gamepad-wheel keyboard beyond its stub, once its design is done (words are cut off at 150% text size); mono audio and balance, with the Sound page.

### 5. Settings and setup

Done when: a fresh box is set up with the first-boot wizard and only a remote, and every settings page works from the remote.

From the shell (Claude's pick of milestone for each):
- UI design work the lead put in a later milestone (2026-12-12): the look of celebrations and particles, then building them (birthdays, holidays, seasons; off by default); the look of notifications and the menu in more detail; the volume overlay (UI review round 3); the look of the line above the keyboard's keys.
- Appearance's font setting and day/night themes, which need a second everyday theme first.
- Error history in Settings (About and help).
- The system menu tried with a real Flatpak app, which needs Flatpak in the dev box (the lead's OK), and by a native app for real, once one is picked ([apps for files, photos, music and video](https://github.com/inklikeurine/hearth/issues/25)).

### 6. Web apps

Done when: web apps open from tiles on an installed box and work end to end with a remote, Back behaves on each site, a site's menu items show in the system menu, the keyboard stays closed on pages that bring their own, and a kid profile stays inside its website limits.

Flag for the lead: this is where web-app integration starts to matter, and the lead asked to revisit Firefox against other engines then.

### 7. Alpha

From the shell: the failure screens' help pages on the wiki ([#64](https://github.com/inklikeurine/hearth/issues/64)).

Done when: a week in a real living room with no keyboard, no SSH and no lost viewing; the RAM budget holds with 4 GB (the OptiPlex limited with `mem=4G` counts) and the ThinkCentre keeps up; SELinux enforces; the egress test passes in CI; every error code leads to a help page; testers have a guide and a way to report problems.

### 8. 1.0.0

Done when: signing is on; a stranger installs it from the guide and uses it as their TV box; the security review, accessibility pass and lighter-Firefox review are done; beta brought fixes only; the shell's text sizes, margins, motion and keyboard have been tested on a TV.

### 2.0.0

After 1.0.0. Done when: not set yet. Planned so far: phone features ([design doc, Phone](design.md#11-phone)), heavy accessibility ([Heavy accessibility in 2.0.0](decisions/0019-heavy-accessibility-in-2-0.md)), and niri in place of labwc ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).

Tasks:

**Spike: niri** (Claude's proposal; it blocks Session setup's 2.0.0 cell). If it fails, the lead decides again.
- Dev box or VM: re-run the labwc shell spike's checks on niri ([compositor and shell](learnings/compositor-and-shell.md)). Also check:
  - one full-screen app at a time, through niri's window rules;
  - app open is instant with niri's animations off;
  - the blur area follows the menu as it slides in;
  - going home and back: niri has no minimize, so the shell's way doesn't work there (Claude's addition, from niri's source);
  - Back, Home and Menu fire once when held, with the bindings Fedora's niri version has (Claude's addition).
- Real hardware (the OptiPlex, then the 4 GB box): blur behind the keyboard strip over playing 1080p video, with no dropped frames.
- Then each row of the design doc's labwc-ties list (Session setup) gets its niri answer.

