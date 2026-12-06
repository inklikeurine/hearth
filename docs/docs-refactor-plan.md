# Hearth docs refactor

> **Before each step: show the lead what that step will do, and wait for their OK.** Say which files change, what moves where, and what gets deleted. Don't start the step until the lead says yes. This catches misunderstandings before they're built. (The lead, 2026-12-02.)

**Status: steps 1 and 2 done; step 3 next.** The lead approved this plan on 2026-12-02. Steps 1-5 run one at a time, each after the lead's OK on what it will do. No other work continues until the refactor is done (README.md says so). When it's done, delete this file and the README flag.

Line numbers below are from the audit on 2026-12-02 (main at 8be5483). Re-find each spot before editing.

## Context
The lead says the docs need a refactor. No refactor was under way. The two pasted handoffs were separate threads: shell work (now 5 commits stale) and the skills-proposal revision (not started). A read-only audit (2026-12-02) found the four problems the lead picked: things are hard to find, docs are too long and overlap, status lives only in chat handoffs, and content is stale or contradicting.

**The lead's calls (2026-12-02, this session):**
- Audit first.
- Salvage the design-doc-detail snapshot, then delete it.
- A new status page.
- Contradictions batched for the lead, not settled by Claude.
- Then, in the lead's words: "I prefer documentation to be current-state only and not reference shit that doesn't exist, or was removed, or had a decision changed after the fact. I care about clean, simple, easy to read, concise yet informative documentation. TO BE CLEAR: I still want claudes calls and mine separated." The lead also asked whether the research notes can be folded into themed learnings docs. This plan does that, and it replaces the earlier "index + rename" pick.

## The lead's answers to the conflicts (2026-12-05)
Applied in the step named; each row then leaves this list.
- **Unavailable options:** Claude's pick. Show them greyed, with the reason, wherever a setting or feature is missing. Tested with Hearth keeps hiding apps that don't work. Step 3 (design doc, Settings app), step 4 (a new record replaces Private listening's "detect and hide").
- **Profile PINs:** the lead: "Pins need to be created at account creation, but that doesn't mean they're on by default", so that turning parental controls on later finds every account with a PIN to switch on, and no account can block it. Every profile, kid profiles and the first one made at install included, picks a PIN when it's created; it's kept but off until the profile turns it on. Kid profiles still enter without theirs. Turning parental controls on switches every adult profile's PIN on; it can then be changed but not switched off. Turning parental controls off leaves those PINs on, and each person can switch theirs off again (the lead, 2026-12-05). Step 3 (design doc, Profiles service), step 4 (a new record replaces Profile PINs).
- **Noto Sans:** the variable package, `google-noto-sans-vf-fonts`, in the package list. Step 4 (Theming record's consequence line).
- **Single-row keyboard:** Claude's pick. On hold; the 2026-11-26 lines stay, marked held, as the starting point for the lead's review. Step 3.
- **Private listening:** Claude's pick. The record stands; "decided then" covers the other phone features. Step 3 (design doc, Phone).
- **"Discovery":** Claude's pick. "Building milestone 1, the shell." Step 5 (AGENTS.md).
- **Roadmap "(proposed)":** Claude's pick. The order and the grid are agreed as they stand; later milestones' tasks stay Claude's proposal until each starts. Step 4 (roadmap).
- **Tested with Hearth:** decided, it comes after 1.0.0; the rest Claude's pick. The page says it's Claude's proposal; "the weekly restart" becomes "a restart after an update"; the "add an app" screen becomes a line on the Settings Apps page, after 1.0.0. Step 4.
- **1.0.0 accessibility list:** Claude's pick. The design doc lists the record's set, with "longer hold times" back in, and the lead's two additions as Agreed lines. Step 3.
- **Older "Agreed" blocks:** Claude's pick. They stay Agreed lines; two become records: the keyboard's makeup and the guest profile. Step 4.

## The new shape
```
README.md            what Hearth is; links to status, design, questions
AGENTS.md            working rules (doc rules updated, see step 5)
docs/status.md       NEW: what's built, Claude's picks standing, open threads
docs/design.md       the spec, current state only
docs/ui-guide.md     UI principles
docs/questions-and-tasks.md   everything waiting on the lead, research prompts, tasks
docs/roadmap.md      plan and grid only
docs/decisions/      records (unchanged in substance)
docs/learnings/      NEW: ~10 topic docs, replacing docs/research/
docs/dev-environment.md, shell.md, menu-api.md, error-codes.md, tested-with-hearth.md
```

## Writing rules for every doc touched
- Current state only. No "was", "changed from", "superseded by", "as of commit", "(from bifrost)", or links to deleted files. Git keeps the history.
- Who decided stays on every decision line: **the lead** or **Claude's pick / Claude's proposal**, with one legend at the top of design.md. Dates stay only where they help tell a decision's age; no change trails.
- Facts keep their evidence tags ([C]/[S]/[M]) and primary-source links. Those are evidence, not history.
- Short: one fact once. Other docs link to it instead of restating it.

## Step 1: catch everything open before deleting anything
**docs/questions-and-tasks.md**
- **Conflicts to settle:** one row each, with both sides quoted, Claude's pick, and what's hard to undo:
  - hide vs show unavailable options
  - PINs "off by default" vs "required at setup" (0018)
  - font package (0016 vs design.md)
  - single-row keyboard: agreed vs on hold
  - phone stack: 0010 vs "decided at 2.0.0"
  - "Discovery, everything up for debate" while Milestone 1 is being built
  - the roadmap "(proposed)" while being built against
  - Tested with Hearth: decided, or proposed?
  - its weekly restart and "add an app" screen vs design.md
  - accessibility list in 0019 vs design.md:69
  - whether the ~12 older "Agreed" blocks become records
- **Open items that today exist only in research notes or the snapshot:**
  - signing-key custody
  - Raspberry Pi Imager
  - Safe Browsing off
  - captive portal
  - the allowlist redo
  - the CI egress test
  - the private-listening proof of concept
  - the menu API's open questions
  - the screensaver D-Bus inhibit question and its before-building check
  - the AdGuard signature check
  - OptiPlex CPU and RAM
  - the theming leftovers: named steps vs sliders, curated accents, "Keep this theme?", hold-Back safe theme, pack importer rules, portal keys
- A row for each design.md "Waiting on the lead" item that has none.
- Prune rows already answered.

**docs/status.md (new):**
- What's built, per milestone: moved from roadmap.md's Milestone 1 section and design.md's "Built (Claude's technical picks)" blocks.
- Claude's picks still standing, labelled as Claude's.
- Open threads, listed but not acted on:
  - the skills proposal on branch docs/skills-proposal
  - two old design/* branches that hold only replaced records
  - the merged keyboard branch and its prunable worktree
- A rule at the top: update it in the same commit as the work.
- Gotchas (sysfs readAll, layer-shell visibility, mid-slide session pictures, one-off gdbus) go in shell.md "Rules that aren't obvious".

## Step 2: research → docs/learnings/ (about 10 docs)
Each topic doc has the same shape:
- **What we know:** current facts only, tagged, with source links.
- **What we chose and why:** a link to design.md or the record, not a copy.
- **Still to test:** a link to the questions row; it isn't kept here.

Proposed topics, with what folds in (today's file names):
1. **TV design and appearance**: A1-A7, B1-B4, the Appt handbook line, and the facts from the lead's visual references (V1). V1's lead decisions move to design.md and the UI guide.
2. **Theming and fonts**: the theming note (only what still applies; no Kirigami route), B5, L2.
3. **Keyboard and input**: K1-K5, remotes and air-mouse facts, Bigscreen input comparison from the snapshot.
4. **Compositor and shell**: E1-E6, labwc protocols, shell spike results (current facts only).
5. **Firefox and web apps**: F1 (firefox-outside-customising), F4, M1, M2, L4, G1, service-APIs browse, Leanback learnings, snapshot 8.7.
6. **Profiles, sessions and keyring**: P1-P5, keyring store, AdGuard per profile.
7. **OS image, updates and install**: test-image results (traps included), systemd 262 APIs, boot assessment, U1, installer and USB guide (wiki picture plan), AdGuard import, update cadence from the snapshot.
8. **Hardware and drivers**: D1-D4, video decode, bifrost boxes and TVs.
9. **Phone and private listening**: C1-C3, private listening, the phone and casting log, phone pairing from the snapshot.
10. **Network and privacy**: allowlist draft (only what's agreed or open), connection kinds A-E from the snapshot.
11. **Languages**: L1, L3.
12. **How we build**: agentic review checks, product code setup, the KDE and Qt AI policies (X1).

Then:
- Delete docs/research/ (including the snapshot and the open-questions assessment) once every item has a home.
- Repoint all links. The two source comments that name research files (themetokens.cpp:30, fieldkind.cpp:6) are updated to the learnings docs.
- The Appt handbook PDF (514 KB, nothing links to it) is deleted unless the lead wants it kept. **Ask the lead when presenting step 2.**

## Step 3: design.md, current state only
- One legend: Decided (the lead, record) / Agreed (the lead, no record yet) / Waiting on the lead / Claude's pick / Claude's proposal / Provisional.
- Re-label the mixed spots the audit found without changing what they say.
- Add the lead calls that are only elsewhere today:
  - Shift lock within 0.4 s
  - notifications open opposite the menu
  - principle 16 (link to the UI guide)
  - the next-row sliver and rows 25% closer
  - the single-row keyboard as on hold, with a link to the conflicts row
- Remove what's answered or built-and-recorded-in-status:
  - "to be tried in dev" (243)
  - the strip proposal (277)
  - "Built" blocks
- Move how-to (mkosi dev settings) to dev-environment.md; test results to the learnings docs.
- Lines that only repeat a decision record become one line plus a link.
- Fix the duplicate `### Apps` anchor, the 569 fragment, and the repeated 44/45 line.
- Drop parenthetical histories ("(from bifrost)", "the lead took Claude's pick 2026-11-24") but keep who decided.

## Step 4: the other working docs
- **README.md:** status and design and questions links. Nothing that points at research.
- **roadmap.md:** plan and grid only.
  - Fix the grid cells: Settings gets Keyboard; add Blocked-by marks for home, menu, keyboard and failure screens.
  - Drop the dangling "those answers".
- **ui-guide.md:** keep its rules. Line 3 says rules marked "(the lead)" are decided. The code detail in rule 2 goes to a comment in TileGrid.qml, which already has it.
- **dev-environment.md:** fix the session-test bus line, the dated package heading, the spike keyboard, and the spike run script. Define "the lead's log" or drop it.
- **shell.md:** add src/keyboard and the gotchas.
- **tested-with-hearth.md:** move its "how others do it" and sources to the learnings docs. Mark its status per the conflicts row.
- **Decision records:**
  - Replace old "section N" references with names and links.
  - Drop mentions of deleted records (0016's "the lead's first answer in 0009", 0018's and 0019's mentions of 0017 and 0013).
  - Mark 0002's answered "to be researched" lines by rewriting them to the current answer, with a link to 0018.
  - Fix the 0011 typo.
  - What was decided does not change.

## Step 5: AGENTS.md doc rules (the lead approves the wording)
Proposed changes:
- **Index:** list every doc, plus status.md and docs/learnings/.
- **"Research results: docs/research/"** becomes "learnings: docs/learnings/, one doc per topic, current facts only". A chat counts once its findings are folded into a learnings doc.
- **New rule:** docs describe the current state only. When something changes, rewrite the line and don't add a history note; git keeps the history.
- **Decision records:** "To change a decision, write a new record saying why it changed". Claude's proposal: the new record says what's decided now, why, and what was turned down, with no story of the old one. This touches a rule the lead set, so the wording is the lead's call.

## Out of scope
- Writing new decision records from "Agreed" lines (it's a conflicts-batch question).
- The skills proposal.
- Deleting branches or the worktree.
- .claude/ and .githooks/.
- Pushing without the lead's OK.

## Verification
- Every commit (one per step, local): `python3 -I tools/dev/check-docs` passes.
- Before deleting docs/research/: go through the audit's list of "only here" items and grep each one's key phrase in its new home.
- After step 3: grepping docs/, README.md and AGENTS.md for `research/`, `superseded`, `was replaced` and `design-doc-detail` finds nothing.
- One `tools/dev/check` at the end, since two source comments change. Only one run, with nothing else using build/.
- For the lead: the commit list, the conflicts batch, and a before/after line count of docs/.
