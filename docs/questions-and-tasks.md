# The lead's questions and tasks

*Running log. It holds only what's still open. When a question is answered or a task is finished, its line is deleted: the answer goes into the [design doc](design.md), what we learn into the matching doc in `docs/learnings/`, and locked-in decisions into decision records.*

## How to use this
- Questions are decisions only the lead can make. Answered in a design chat, each becomes an "Agreed" line in the design doc and is deleted here.
- Research tasks are small prompts for a fresh Sonnet chat. Sonnet is unreliable on big or loose tasks, so every prompt asks one narrow question, names the sources and the table to fill, and has a word limit (350–500 words):
  1. Paste the context block, then one prompt.
  2. The chat saves its answer to the Hearth project on claude.ai under the name the prompt gives.
  3. In a design session its findings are folded into the matching doc in `docs/learnings/`, and into the plan. Ranking and proposing happen there, not in the research chat.
- Lead tasks are for the lead: decisions, hardware, accounts and reviews.

## Context block: paste this first in any research chat

The Hearth project on claude.ai already carries this as its description. In a chat inside that project, you can skip it.

```
CONTEXT: I'm the solo lead of Hearth, an open-source operating system that turns a cheap PC into a smart-TV box. I build with AI help and am not a trained programmer, so explain plainly and show real examples.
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

## Open questions

| Question | Why it matters | Where it's discussed |
|---|---|---|
| Celebrations and particles: which occasions (birthdays from profiles, holidays from the region, the user's own dates), what particles look like, on by default or not | Blocks that part of the home screen | Design doc, Home screen |
| The Menu Contribution API: its format and limits (Claude's draft: three item types, no submenus, 12 items, 40-character labels, 10 updates in 10 seconds, only programs Hearth started). Still open from the lead's notes: what the menu offers apps that don't use the API; how it meets the on-screen keyboard; whether it opens over a web app's full-screen video, and whether opening it pauses the video; playlists, and apps with no media state | Native apps and the bridge build against it | [Menu API draft](menu-api.md), [Menu Contribution API](menu-api.md) |
| Word suggestions: how to rank words for a profile that hasn't typed anything yet | Blocks building suggestions | Design doc, On-screen keyboard |
| An app that won't close. Claude's placeholder, built: five seconds after Hearth asks it to close, a question offers "Go back to it" (the default, and what Back does) and "Close it anyway", which loses unsaved work. Hearth never ends it by itself | Unsaved work in apps | Design doc, Failure screens |
| `hearth-web-bridge`: plain, unminified JavaScript with no build step; passes Hearth's actions and page reports only, never page content or user data; force-installed through `policies.json` in the image (Claude's proposal) | Sets how the extension is written and shipped | Design doc, `hearth-web-bridge` |
| Hosted code reviewers, if any, and which checks run locally. Being researched (the lead, 2026-12-10): the two prompts under Research tasks | Milestone 0's last task; branch protection follows it, and the repo is public now, so GitHub offers protection | Design doc, Repo and code checks; [how we build](learnings/how-we-build.md) |
| Hardware add-ons: where the compiler comes from, in every image or fetched only on boxes that need it | Image size against setup time and network use | Design doc, Hardware add-ons |
| TV colour range: Auto, Full or Limited by default | The first-boot wizard and Display page | Design doc, Settings app; [TV design](learnings/tv-design.md) |
| The release-signing key: who holds it, its backup, and how alpha boxes move to signed updates (reinstall, or alpha builds with update checking off). Claude's proposal for custody: a protected GitHub environment that needs approval before a workflow can sign | The first signed image fixes the trust root; a lost or leaked key means every box reinstalls | [OS image](learnings/os-image.md) |
| Raspberry Pi Imager: left out of the USB install guide? Claude's reading of the lead's list, not confirmed | The guide's app list, written at 1.0.0 | [OS image](learnings/os-image.md) |
| Firefox Safe Browsing: the lead said "Off." (2026-11-19). It's only in the network allowlist draft, which is flagged for redoing. Confirm, so it goes into the design doc's Firefox setup | Firefox's checks send to Google | [Network and privacy](learnings/network-and-privacy.md) |
| Wi-Fi login pages (captive portals): hotel, café and shared Wi-Fi often block the internet until you accept terms on a web page. NetworkManager and Firefox each check for that by fetching a small test page from a third party, over plain HTTP. On, off, or off with a switch? Claude's pick: off by default, with a switch | A named connection under Local only | [Network and privacy](learnings/network-and-privacy.md) |
| Redoing the network allowlist at platform level, before alpha (the egress test needs it; the lead put the test before alpha, 2026-12-10): what the base system connects to, and how Hearth shows and limits what installed apps connect to. The first draft drifted into per-app audits and is flagged | Feeds the Privacy and network activity page and the egress test | [Network and privacy](learnings/network-and-privacy.md) |
| Private listening's proof of concept: an afternoon test with any Linux PC and an Android phone. It measures the delay on real Wi-Fi, decides MediaMTX or go2rtc, and shows whether Firefox follows the delay. When? | Private listening's server choice waits on it (2.0.0) | [Phone](learnings/phone.md) |
| AdGuard Home: also check AdGuard's signature on the program, not only the archive's checksum (part of Claude's option, which the lead didn't speak to). No AdGuard page confirming the key's fingerprint has been found | One more check on a program pulled from outside Fedora | [OS image](learnings/os-image.md) |
| Theming leftovers, all Claude's proposals: named steps instead of sliders (the design doc's Settings table says "sliders"); about eight curated accents instead of a colour picker; a 15-second "Keep this theme?" after applying an imported theme; hold Back 5 seconds anywhere for a built-in safe theme; theme-pack import rules (re-encode images and sounds, SVGs to PNGs, no URLs, USB only in 1.0.0); publishing dark/light, accent, contrast and reduced motion through the desktop portal so Flatpak apps can follow | The Appearance page and theme packs | [Theming](learnings/theming.md) |
| malcontent (freedesktop's parental controls, already half in the image through Flatpak) for screen time and the app filter: use Fedora's package unchanged, our own build with a one-line patch, or our own screen-time keeper. Claude's pick: Fedora's package unchanged, with Hearth's own agent for the admin PIN; skip its web filter (AdGuard Home covers it) | Blocks the screen-time keeper; sets where kid profiles' rules are kept | [Parental controls](learnings/parental-controls.md) |
| Boot-time target. Later (the lead) | Shapes the image and startup work | Design doc, section 2 |
| App tile art: where wide art comes from, the default tile, whether art is ever fetched online. Later (the lead) | Most Linux apps ship only square icons | Design doc, Home screen; [TV design](learnings/tv-design.md) |
| Guest profile: the rest of the details. Later (the lead) | First rules are agreed; more thought needed | Design doc, Guest profile |
| Gamepad-wheel keyboard: needs its own design time. Later (the lead) | Round 2 mockup didn't work | Design doc, On-screen keyboard |
| Volume overlay design. UI review round 3 (the lead) | Both round 2 versions rejected; right edge is a stand-in | [TV design](learnings/tv-design.md) |
| Notifications' look, and the menu in more detail. Future UI rounds (the lead) | Neither has been mocked up | [UI guide](ui-guide.md) |
| Profile picture crop controls: mock-up and flow. Later (the lead) | Needed before import can be built | Design doc, Profile pictures |
| Is importing profile pictures admin-only? To consider (the lead) | Pictures are shared by every profile | Design doc, Profile pictures |
| How Settings is built: native in the shell, thin screens, box-wide changes through system services and polkit. Taken provisionally (the lead, 2026-12-02); confirm to make it a decision record | Sets how every box-wide page is built from milestone 2 on | Design doc, Settings app |
| Review the failure screen's QR-code privacy wording. At alpha and each release candidate (the lead) | Depends on what diagnostic data the code carries | Design doc, Failure screens |

## Research tasks for a Sonnet chat

New prompts go here, written for a fresh chat with the context block above.

### Hosted reviewers (2026-12-10)

```
Hearth is a public GPL repo on a free GitHub account: Qt 6 QML and C++, shell scripts, mkosi image files. One solo lead who is not a programmer; AI writes the code. Local checks already run on every change: clang-tidy, qmllint, shellcheck, gitleaks, headless tests through ctest, and mutation testing of the tests.

Research, with primary sources only (each service's own docs, pricing page, terms and privacy policy), tagging each claim [C] [S] [M]. Fill this table, one row each for: GitHub Copilot code review, CodeRabbit, SonarQube Cloud, Qodo Merge, GitHub CodeQL code scanning, Semgrep (hosted and CLI in Actions).

| Service | Free for a public repo? (exact limits) | Reads QML? C++? shell? | GitHub permissions it asks for (write or read-and-comment only) | Keeps the code, or trains on it? | Can it run on every pull request, and on direct pushes to main? | Link |

Then name the one row that best fills what the local checks above don't catch, and say why in two sentences.

Out of scope: paid plans, self-hosting a server, anything that needs Chromium or Electron locally. Write NOT FOUND rather than guess. Save as "Hosted reviewers". Under 450 words.
```

### Review plan for a solo lead (2026-12-10)

```
Hearth's lead is a hobbyist, not a programmer, who directs AI agents that write all the code. The lead can't read code changes the way an engineer would. Already in place: local checks on every change (clang-tidy, qmllint, shellcheck, gitleaks), headless tests through ctest, a test written to fail before each fix, mutation testing of the tests, git hooks that block force pushes and skipped hooks, and written results on each GitHub issue.

Research, with primary sources only (published guidance from GitHub, OpenSSF, Anthropic, Google, OWASP or peer-reviewed papers), tagging each claim [C] [S] [M]. Fill this table with up to 8 practices for reviewing code an AI wrote when no human can read it closely:

| Practice | What it catches that the list above doesn't | Cost for one person (time per change) | Evidence it works | Link |

Examples to check, not to assume: a second AI reviewing with no access to the first one's reasoning; property-based tests; reproducible builds; requiring a plain-language summary of every change; limiting each change's size.

Out of scope: team practices that need a second human. Write NOT FOUND rather than guess. Save as "Review plan for a solo lead". Under 450 words.
```

## Checks still to run

Most open checks are answered by building the part that needs them, with that part's tests; each learnings doc's "Still to test" names them. The rest run in three passes (Claude's sorting, recorded at the lead's request, 2026-12-10; the passes' contents are the lead's choices where marked):
- **Milestone 2, the OptiPlex on a TV:** the real-stick install, then boot, update, roll back and recovery; the shell on a real screen; the menu over playing video. Sound to the TV and a first RAM reading come with it.
- **Before alpha:** RAM and speed with web apps running, on the ThinkCentre (the floor box, the lead, 2026-12-10) and on the OptiPlex limited to 4 GB (`mem=4G`, the lead, 2026-12-07); SELinux enforcing in a VM, with the denial log read after each VM test until then (the lead, 2026-12-10); the egress test in CI (the lead, 2026-12-10).
- **1.0.0, on a TV from a sofa:** text sizes, safe margins, colour range on each graphics maker.

TV colour range is tested with the Display page in milestone 4 (the lead, 2026-12-10). Driver add-ons wait for a box that needs one. Not now (the lead, 2026-12-07): HDR, and waking from the remote.

For 2.0.0: the niri spike, in the [roadmap](roadmap.md)'s 2.0.0 milestone ([niri before 2.0.0](decisions/0020-niri-before-2-0.md)).

## Summarizing a chat for the design log

Paste this into any Hearth chat before closing it, and save the reply to the Hearth project on claude.ai. Bring it to a design session, where its findings are folded into `docs/learnings/`.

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
| Get a USB infrared receiver (the WeChip air mouse is already in hand) | Default key-map testing | About $15 |
| When the bridge is ready to sign: an addons.mozilla.org developer account and API keys | Unlisted signing needs them | 15 min |
| Paste the summary prompt (above) into the threat-model chat and bring the reply back | It's the only earlier chat not yet in the repo | 10 min |
