# The lead's questions and tasks

*Running log. It holds only what's still open. When a question is answered or a task is finished, its line is deleted: the answer goes into the [design doc](design.md), research results into `docs/research/`, and locked-in decisions into decision records.*

## How to use this
- Questions are decisions only the lead can make. Answered in a design chat, each becomes an "Agreed" line in the design doc and is deleted here.
- Research tasks are small prompts for a fresh Sonnet chat. Sonnet is unreliable on big or loose tasks, so every prompt asks one narrow question, names the sources and the table to fill, and has a word limit (350–500 words):
  1. Paste the context block, then one prompt.
  2. The chat saves its answer to the Hearth project on claude.ai under the name the prompt gives.
  3. In a design session it's copied into `docs/research/` and folded into the plan. Ranking and proposing happen there, not in the research chat.
- Lead tasks are for the lead: decisions, hardware, accounts and reviews.

## Context block: paste this first in any research chat

The Hearth project on claude.ai already carries this as its description. In a chat inside that project, you can skip it.

```
CONTEXT: I'm the solo lead of Hearth, an open-source TV interface ("10-foot UI") for cheap Linux home-theatre PCs. I build with AI help and am not a trained programmer, so explain plainly and show real examples.
- Goal: a smart-TV replacement that runs like an appliance, as reliable as a basic fridge.
- Hardware floor: 4 GB RAM, x86-64: Intel 7th gen or newer, AMD Raven Ridge-class APUs (2018) or newer, NVIDIA GTX 16 / RTX 20 or newer (GTX 10 is legacy until October 2028). Raspberry Pi 4 is a design goal only.
- Optional hardware: on-board Wi-Fi, Bluetooth, USB infrared receivers, gamepads and HDMI-CEC are recommended and supported by default, but never assumed present; old laptops, desktops and mini-PCs often lack them.
- Platform: Hearth's own Qt 6 QML shell (GPL-3.0-or-later), borrowing parts from KDE Plasma Bigscreen (no Plasma underneath). One full-screen app at a time; Hearth draws the overlays and the Menu-button system menu, and apps add menu items through a Hearth API. Compositor: labwc for 1.0.0; niri replaces it before 2.0.0. Heavy accessibility features (screen reader, color filters) come in 2.0.0. OS image built with mkosi on Fedora 45, installed from an "Installer" boot profile running systemd-sysinstall, updated with systemd-sysupdate (A/B, read-only system, automatic rollback). Boots on UEFI only. Fedora's stock kernel, Secure Boot off by default in 1.0; drivers Fedora doesn't ship (NVIDIA, some Wi-Fi) are pulled at setup time for the hardware found.
- Hearth's own parts live in the OS image, never as Flatpaks; any other app can be a Flatpak.
- Each profile is its own Unix user (one active session at a time, optional PIN); logins are kept in oo7, the secret store.
- Apps: native apps and Firefox kiosk "web apps", with our own Firefox extension, hearth-web-bridge. Which apps ship isn't decided. One global key map for every app.
- Phone features come in 2.0.0. Ad and tracker blocking on the box: AdGuard Home, pulled from AdGuard's own releases and pinned by version and checksum.
- Hard rules: local only (no telemetry, no data collection; every network connection is named and switchable); security first; our own development doesn't build on Chromium or Electron (users may install anything); follow each upstream project's AI policy, and if there isn't one, assume they don't want AI-assisted contributions.

RULES FOR YOUR ANSWER
- Answer only the questions asked. You may give recommendations, marked as such. Don't decide
  anything.
- Tag every fact: [C] = you read the primary source (official docs, spec, source code) and it
  says this; [S] = secondary source (news, blog, forum); [M] = from memory.
- Give a link for every [C] and [S]. If you can't find something, write NOT FOUND. Never guess.
- Plain language. Define any technical term the first time. No praise, no filler.
- Stay under the word limit in the prompt.
- Save your answer to the Hearth project under the name the prompt gives.
```

## Conflicts to settle

Places where two docs say different things. Claude's pick is a proposal only; the lead settles each one.

| What disagrees | One side says | The other side says | Claude's pick | Hard to undo |
|---|---|---|---|---|
| Unavailable options: hide or show | [UI guide](ui-guide.md), rule 10 (the lead, 2026-11-26): "Show unavailable options, don't hide them: greyed out, with one line saying why." | [Optional hardware](decisions/0008-optional-hardware-supported-never-assumed.md): features "appear only when it's there, or say what's missing". [Private listening](decisions/0010-private-listening-webrtc-then-bluetooth.md): "Detect and hide… shows only what works". [Tested with Hearth](tested-with-hearth.md): apps that don't work are "hidden from the shell's app screen unless developer mode is on" | Show, greyed, with the reason, everywhere a setting or feature is missing. Optional hardware already allows "say what's missing". Private listening's "hide" changes through a new record. Tested with Hearth keeps hiding broken apps: it's a catalogue, not a setting | Little: no such screen is built. Private listening needs a new record |
| Profile PINs at setup | [Profile PINs](decisions/0018-profile-pins-self-managed.md), the decision: "Every profile, the default one included, can have a PIN. PINs are off by default." Turned down: "PINs on by default." | The same record's Reading: "All accounts require a PIN at setup and users can manage their own PINs." | Off by default. A PIN becomes required only once parental controls are on, as the rest of the Reading says. A new record drops the first sentence of the Reading | The first-boot flow and the install guide's wording |
| Noto Sans package | [Theming](decisions/0016-theming-own-tokens-no-kirigami.md) names `google-noto-sans-fonts`: the per-weight files, 43.1 MiB ([font sizes](research/L2-font-sizes-per-script.md)) | [Design doc](design.md), Theme and controls (the lead, 2026-11-24): "Ship the 'variable' font packages (one file for all weights)." The dev box installs `google-noto-sans-vf-fonts`, 1.4 MiB | The variable package. The record names the package as a fact, not as what was decided, so correcting it doesn't change the decision | Nothing: one name in a package list |
| Single-row keyboard: agreed or on hold | [Design doc](design.md), On-screen keyboard, Agreed (the lead, 2026-11-26): a fixed row with a round highlight that wraps; keys at the bottom, suggestions above, abc / ABC / 123 / #+= below | Open questions below (the lead, 2026-12-01): "essentially a copy of how tvOS does it. The lead reviews how single-row keyboards work first; held until the next round of work" | On hold. The 2026-11-26 lines stay, marked held, as the starting point for the review. The single row as built stays until then | Nothing yet: the rebuild hasn't started |
| What private listening is built on | [Private listening](decisions/0010-private-listening-webrtc-then-bluetooth.md): "a WebRTC web page on the phone first, then Bluetooth" | [Design doc](design.md), Phone (the lead, 2026-11-24): all phone features come in 2.0.0; "What they're built on is decided then" | Both stand. The record settles private listening; "decided then" covers the other phone features (typing, photos and files, casting a link, mirroring). The Phone section says so | Nothing: no phone work before 2.0.0 |
| "Discovery" while building | [AGENTS.md](../AGENTS.md), Where we are: "Discovery: planning and design exploration, working out what to build. Everything is up for debate." | Milestone 1, the shell, is being built on `main` ([status](status.md)) | "Building milestone 1, the shell." Decided things stay decided unless new facts change the picture, as AGENTS.md's Decisions section already says | Nothing |
| The roadmap's "(proposed)" | [Roadmap](roadmap.md): title "Roadmap to 1.0.0 (proposed)"; "The order of the parts, the grid and the tasks are Claude's proposal. Nothing here is decided except those answers." | Work follows it: a piece starts when nothing in the grid blocks it (AGENTS.md, design doc), and milestone 1 is built against it | The lead agrees the order and the grid as they stand, or names what to change; then "(proposed)" goes. Each later milestone's tasks stay Claude's proposal until that milestone starts | Little: later milestones are cheap to reorder before they start |
| Tested with Hearth: decided or proposed | [Design doc](design.md), After 1.0.0: "Decided: casting…, screen mirroring, Tested with Hearth" (2026-11-22) | [Tested with Hearth](tested-with-hearth.md): "Rating levels (proposed)"; the rest isn't marked as anyone's. Its checklist asks whether an app "Survives… the weekly restart", but the design doc has no weekly restart (an update restarts only when nothing is playing). It shows ratings in "the shell's 'add an app' screen", but the design doc's Apps page has installed apps and "add a web app", no catalogue | Decided: it comes after 1.0.0. The page is Claude's proposal and says so. "The weekly restart" becomes "a restart after an update". The "add an app" screen becomes a line on the Settings Apps page, after 1.0.0 | Nothing before 1.0.0 |
| The 1.0.0 accessibility list | [Heavy accessibility in 2.0.0](decisions/0019-heavy-accessibility-in-2-0.md), for 1.0.0: text size, high contrast, reduced motion, mono audio, balance, slower key repeat, ignore double presses, longer hold times, never colour as the only signal, no more than three flashes a second | [Design doc](design.md), Accessibility: the same, plus "fewer rows and bigger tiles, reduce transparency (added by the lead, 2026-11-25; no record yet)", and without "longer hold times" | The design doc lists the record's set and the lead's two additions as Agreed lines, with "longer hold times" back in. A new record replacing this one only if the lead wants the additions recorded | Nothing: Reduce transparency is already built |
| The older "Agreed" blocks | [AGENTS.md](../AGENTS.md): "'Agreed' lines in the design doc are the lead's decisions that don't have a record yet." | Twelve Agreed blocks from 2026-11-24 to 11-26 sit in the [design doc](design.md): text sizes and margins, blur, colours and tiles, the status row, the menu (two), the keyboard's makeup, the keyboard from UI round 2, failure screens, development builds, the guest profile, profile pictures | Keep them as Agreed lines. Write a record only where undoing is costly: Claude would pick the keyboard's makeup (code is built on it) and the guest profile (it deletes a guest's files) | Nothing: a record can be written any time |

## Open questions

| Question | Why it matters | Where it's discussed |
|---|---|---|
| Celebrations and particles: which occasions (birthdays from profiles, holidays from the region, the user's own dates), what particles look like, on by default or not | Blocks that part of the home screen | Design doc, Home screen |
| The Menu Contribution API: its format and limits (Claude's draft: three item types, no submenus, 12 items, 40-character labels, 10 updates in 10 seconds, only programs Hearth started). Still open from the lead's notes: what the menu offers apps that don't use the API; how it meets the on-screen keyboard; whether it opens over a web app's full-screen video, and whether opening it pauses the video; playlists, and apps with no media state | Native apps and the bridge build against it | [Menu API draft](menu-api.md), [the lead's notes](research/2026-11-20-app-menu-contribution-api.md) |
| On-screen keyboard: reopening it in the same box after Back closed it. Claude's pick: keep today's way (leave the box and come back). The other way: Select on the box reopens it, which costs that box's Enter | How typing feels with a remote | Design doc, On-screen keyboard |
| On-screen keyboard: the strip covers boxes in the lower 40% of the screen. The lead (2026-11-26): what's typed shows inside the keyboard panel. Claude's pick: show it above the keys, never for passwords. How the keyboard gets the app's text is the research task below | Boxes low on the screen are hidden while typing | Design doc, On-screen keyboard |
| On-screen keyboard: the password note, "Password: what you type stays hidden and isn't remembered." Claude's pick: keep it | Wording on every password box | Design doc, On-screen keyboard |
| Word suggestions: how to rank words for a profile that hasn't typed anything yet | Blocks building suggestions | Design doc, On-screen keyboard |
| An app that won't close. Claude's placeholder, built: five seconds after Hearth asks it to close, a question offers "Go back to it" (the default, and what Back does) and "Close it anyway", which loses unsaved work. Hearth never ends it by itself | Unsaved work in apps | Design doc, Failure screens |
| `hearth-web-bridge`: plain, unminified JavaScript with no build step; passes Hearth's actions and page reports only, never page content or user data; force-installed through `policies.json` in the image (Claude's proposal) | Sets how the extension is written and shipped | Design doc, `hearth-web-bridge` |
| Hosted code reviewers, if any, and which checks run locally | Milestone 0's last task | Design doc, Repo and code checks; [agentic review checks](research/2026-11-19-agentic-review-checks.md) |
| What listens on the network (Claude's proposal): a firewall keeps home-network services on the home network; polkit rules for privileged actions; mDNS on, home network only; SSH off, keys only; the DNS filter for this box only, sharing it opt-in; Bluetooth discoverable only while the pairing page is open | Security defaults for the image | Design doc, Network and permission rules |
| Hardware add-ons: where the compiler comes from, in every image or fetched only on boxes that need it | Image size against setup time and network use | Design doc, Hardware add-ons |
| TV colour range: Auto, Full or Limited by default | The first-boot wizard and Display page | Design doc, Settings app; [TV colour range](research/A5-tv-colour-range.md) |
| The release-signing key: who holds it, its backup, and how alpha boxes move to signed updates (reinstall, or alpha builds with update checking off). Claude's proposal for custody: a protected GitHub environment that needs approval before a workflow can sign | The first signed image fixes the trust root; a lost or leaked key means every box reinstalls | [Installer and USB install, section 8](research/2026-11-19-installer-flasher-and-usb-install.md) |
| Raspberry Pi Imager: left out of the USB install guide? Claude's reading of the lead's list, not confirmed | The guide's app list, written at 1.0.0 | [Installer and USB install, section 1](research/2026-11-19-installer-flasher-and-usb-install.md) |
| Firefox Safe Browsing: the lead said "Off." (2026-11-19). It's only in the network allowlist draft, which is flagged for redoing. Confirm, so it goes into the design doc's Firefox setup | Firefox's checks send to Google | [Network allowlist draft](research/2026-11-19-network-allowlist-first-draft.md) |
| Wi-Fi login pages (captive portals): hotel, café and shared Wi-Fi often block the internet until you accept terms on a web page. NetworkManager and Firefox each check for that by fetching a small test page from a third party, over plain HTTP. On, off, or off with a switch? Claude's pick: off by default, with a switch | A named connection under Local only | [Network allowlist draft](research/2026-11-19-network-allowlist-first-draft.md) |
| When to redo the network allowlist at platform level: what the base system connects to, and how Hearth shows and limits what installed apps connect to. The first draft drifted into per-app audits and is flagged | Feeds the Privacy and network activity page and the egress test | [Network allowlist draft](research/2026-11-19-network-allowlist-first-draft.md) |
| An egress test in CI: boot the image in a VM, record every lookup and connection, fail the build on anything not on the allowlist. Which milestone? | Catches a new package or dependency that starts phoning out | [Network allowlist draft, how to verify](research/2026-11-19-network-allowlist-first-draft.md) |
| Private listening's proof of concept: an afternoon test with any Linux PC and an Android phone. It measures the delay on real Wi-Fi, decides MediaMTX or go2rtc, and shows whether Firefox follows the delay. When? | Private listening's server choice waits on it (2.0.0) | [Private listening research](research/2026-11-19-private-listening.md) |
| The screensaver and apps that ask over D-Bus to keep the screen on. Claude's pick: the shell answers `org.freedesktop.ScreenSaver` itself, about 150 lines. Before building: check whether the portal backend Hearth ships passes Flatpak apps' requests on to it. Also open: the home screen's screensaver ignores these requests | A film in such an app could get covered | [Screensaver scope](research/2026-12-01-screensaver-inhibit-scope.md) |
| AdGuard Home: also check AdGuard's signature on the program, not only the archive's checksum (part of Claude's option, which the lead didn't speak to). No AdGuard page confirming the key's fingerprint has been found | One more check on a program pulled from outside Fedora | [AdGuard Home import](research/2026-11-22-adguard-home-import.md) |
| Theming leftovers, all Claude's proposals: named steps instead of sliders (the design doc's Settings table says "sliders"); about eight curated accents instead of a colour picker; a 15-second "Keep this theme?" after applying an imported theme; hold Back 5 seconds anywhere for a built-in safe theme; theme-pack import rules (re-encode images and sounds, SVGs to PNGs, no URLs, USB only in 1.0.0); publishing dark/light, accent, contrast and reduced motion through the desktop portal so Flatpak apps can follow | The Appearance page and theme packs | [Theming research](research/2026-11-19-theming.md) |
| Boot-time target. Later (the lead) | Shapes the image and startup work | Design doc, section 2 |
| App tile art: where wide art comes from, the default tile, whether art is ever fetched online. Later (the lead) | Most Linux apps ship only square icons | Design doc, Home screen; [visual references](research/V1-visual-references.md) |
| Guest profile: the rest of the details. Later (the lead) | First rules are agreed; more thought needed | Design doc, Guest profile |
| Gamepad-wheel keyboard: needs its own design time. Later (the lead) | Round 2 mockup didn't work | Design doc, On-screen keyboard |
| Volume overlay design. UI review round 3 (the lead) | Both round 2 versions rejected; right edge is a stand-in | [Visual references](research/V1-visual-references.md) |
| Notifications' look, and the menu in more detail. Future UI rounds (the lead) | Neither has been mocked up | [UI guide](ui-guide.md) |
| Profile picture crop controls: mock-up and flow. Later (the lead) | Needed before import can be built | Design doc, Profile pictures |
| Is importing profile pictures admin-only? To consider (the lead) | Pictures are shared by every profile | Design doc, Profile pictures |
| How Settings is built: native in the shell, thin screens, box-wide changes through system services and polkit. Taken provisionally (the lead, 2026-12-02); confirm to make it a decision record | Sets how every box-wide page is built from milestone 2 on | Design doc, Settings app |
| Review the failure screen's QR-code privacy wording. At alpha and each release candidate (the lead) | Depends on what diagnostic data the code carries | Design doc, Failure screens |

## Research tasks for a Sonnet chat

New prompts go here, written for a fresh chat with the context block above.

### Keyboard: its own copy of the text field (2026-11-26)

```
Hearth's on-screen keyboard talks to labwc through input-method-unstable-v2; apps use text-input-unstable-v3. The keyboard panel can cover the app's own text field, and the lead wants the text being typed shown inside the keyboard panel.

Research, with primary sources (protocol XML, toolkit source, official platform docs), tagging each claim [C] [S] [M]:
1. Which messages in text-input v3 and input-method v2 carry the field's current text (surrounding text), the cursor's screen position (cursor rectangle) and the field type (password, number, email)? Link the XML.
2. Do Firefox on Wayland (GTK3 input method), GTK4, Qt 6 and SDL3 (Moonlight) send surrounding text, cursor rectangle and content type? Link source lines; say what's missing.
3. Does labwc (or wlroots) pass surrounding text and cursor rectangle from text-input v3 to the input-method v2 client? Link source.
4. Do tvOS, Android TV (Gboard for TV) and Fire TV keyboards show their own copy of the field? Official docs only.
5. Options for Hearth (always copy / copy only when covered / move the keyboard away from the field / none) and what each needs from 1-3. Passwords: dots, or nothing?

Out of scope: layouts, word suggestions, X11. Save a summary: facts confirmed, unconfirmed, open questions, conflicts with labwc, local-only, no Chromium/Electron. Under 500 words.
```

### Settings: the system interfaces behind the box-wide pages (2026-12-02)

```
Hearth's Settings pages run inside the shell, as the logged-in profile's own Unix user (not root). Box-wide changes go to the system's own services over D-Bus, and polkit decides whether that user may make them. Fedora 45, systemd 262, polkit 127.

Research, with primary sources only (the project's own docs, man pages, D-Bus interface XML, polkit .policy files in the source), tagging each claim [C] [S] [M]. Fill this table, one row each for: NetworkManager (connect to Wi-Fi, forget a network, read a saved password), systemd-hostnamed (set the box name), BlueZ (pair a device, make the adapter discoverable), systemd-timedated (set the time zone), systemd-localed (set the system language), systemd's manager (start, stop and enable sshd.service), Flatpak (install an app system-wide).

| Service | D-Bus name and interface | Method or property for the action | polkit action ID | Who the default policy allows without a password (active local session? admin only?) | Link |

Then say, for each row, whether a polkit .rules file that checks the user's Unix group can allow it without a password (yes / no / NOT FOUND).

Out of scope: KDE's Qt wrappers, the Display, Sound and Updates pages, anything about Plasma. Write NOT FOUND rather than guess. Save as "Settings system interfaces". Under 450 words.
```

## Spikes to add

The software spikes ran in a VM on 2026-11-24 ([test image results](research/2026-11-24-test-image-results.md)). Left for a VM: signed updates, SELinux enforcing, rebuilding the codec add-on after an update. Left for real hardware: labwc's Vulkan renderer and HDR, video decode, TV colour range, sound, sleep and wake, RAM on a 4 GB box, overlays over video, driver add-ons.

For 2.0.0: the niri spike, in the [roadmap](roadmap.md)'s 2.0.0 milestone ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).

## Summarizing a chat for the design log

Paste this into any Hearth chat before closing it, and save the reply to the Hearth project on claude.ai. Bring it to a design session, where it's copied into `docs/research/`.

```
Summarize this conversation for Hearth's design log, so a fresh session can use it without the chat:
1. Decisions I made (one line each).
2. Facts you confirmed, with source links.
3. Things you were unsure about or couldn't confirm.
4. Open questions I still need to answer.
5. Anything here that conflicts with the context block at the top of docs/questions-and-tasks.md (paste it in if this chat can't see the repo).
Plain language, under 400 words. No praise, no filler.
```

## Lead tasks

| Task | Why | Effort |
|---|---|---|
| Settle the conflicts and answer the open questions above, a few at a time: agree / disagree / discuss | Turns proposals into decisions and unblocks the roadmap grid | Ongoing |
| Create the roadmap's milestones and labels on GitHub, once the roadmap is agreed (Claude has no tool for either in this session) | Then Claude files each milestone's tasks as issues | 15 min |
| Get a real potato test box: an old 4 GB laptop or mini-PC with 7th-gen Intel or a Raven Ridge AMD APU. | The floor needs a test machine; the OptiPlex is above it | Cheap or free |
| Get a USB infrared receiver (the WeChip air mouse is already in hand) | Default key-map testing | About $15 |
| When the bridge is ready to sign: an addons.mozilla.org developer account and API keys | Unlisted signing needs them | 15 min |
| Paste the summary prompt (above) into the threat-model chat and bring the reply back | It's the only earlier chat not yet in the repo | 10 min |
| Look up the OptiPlex 3080 Micro's processor and memory | It's a test box; neither is written down ([bifrost: test boxes and TVs](research/2026-11-22-bifrost-optiplex-and-tv.md)) | 5 min |
