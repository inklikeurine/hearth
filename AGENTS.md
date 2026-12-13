# Hearth: working rules for AI-assisted work

Hearth is an open-source operating system that turns a cheap PC into a smart-TV box and runs like an appliance.

## What Hearth is

Read this before giving any feedback. It is the short version of the [design doc](docs/design.md); where they differ, the design doc wins.

Who it's for: a household that wants a smart TV's home screen and apps without a smart TV's tracking, on an old or cheap PC under the TV. They use it from the sofa with a TV remote, an air mouse or a game controller, with no keyboard needed.

The lead's goals:

1. Easy to install and keep running, like a basic fridge: updates happen without anyone noticing, and a failed update rolls back on its own.
2. Replaces a smart TV: every app and every setting works with a remote or controller.
3. Local only: no telemetry, no user data collected, every connection listed and switchable.
4. Secure from day one.
5. Well documented: easy-to-follow code, easier docs.
6. A review plan that fits one lead working with AI.

How it's built: a Fedora-based system image with two copies of the system, updated as a whole and rolled back on failure; the labwc compositor (niri replaces it before 2.0.0); Hearth's own shell (home screen, menus, on-screen keyboard, Settings) in Qt 6 QML and C++; apps are Flatpaks, and websites run as web apps in Firefox; AdGuard Home blocks ads and trackers on the box. Runs on x86-64 PCs from about 2017 on, with 4 GB of RAM or more. No Chromium or Electron in our own work. GPL-3.0-or-later.

Where it stands: milestone 1, the shell, is mostly built and runs in the dev box. Milestone 2, the installable OS image with updates, rollback, installer and recovery, is built and tested in VMs, with signing and real hardware still to do. Then come profiles, hardware, settings and setup, web apps, alpha and 1.0.0. Details: [status](docs/status.md), [roadmap](docs/roadmap.md). The current UI is a placeholder layout that will be redesigned, so its look is not up for review.

Waits for 2.0.0: the phone as a remote, the screen reader and other heavy accessibility, niri.

Good feedback judges work against these goals, the decisions in [docs/decisions/](docs/decisions/) and the agreed lines in the design doc, not against general best practice or what other TV platforms do. Say which goal or decision a point rests on.

## Where things are

- Plan, agreed lines, open questions: [docs/design.md](docs/design.md)
- What's built and in flight, Claude's picks still standing: [docs/status.md](docs/status.md)
- Milestones, and which open decision blocks which piece of work: [docs/roadmap.md](docs/roadmap.md)
- UI principles to design against (draft): [docs/ui-guide.md](docs/ui-guide.md)
- Decisions in force: [docs/decisions/](docs/decisions/)
- Open questions, research prompts, tasks: [docs/questions-and-tasks.md](docs/questions-and-tasks.md)
- What we've learned, one doc per topic: [docs/learnings/](docs/learnings/)
- The shell's code, for contributors: [docs/shell.md](docs/shell.md)
- The Menu Contribution API draft: [docs/menu-api.md](docs/menu-api.md)
- Error codes: [docs/error-codes.md](docs/error-codes.md)
- How apps get tested and rated, after 1.0.0: [docs/tested-with-hearth.md](docs/tested-with-hearth.md)
- Development box and repo guards: [docs/dev-environment.md](docs/dev-environment.md)

## Sources you may use

The files in this repo are the only source for Hearth's plans and decisions. Do not read, cite or build on the following unless the lead names it in the request:

- Any Hearth git history, branch or pull request from before this repo's first commit.
- Earlier Hearth plans: proposal v0.2, the old decision records ADR-0001 to ADR-0031, spikes S01 to S10, slices. The old ADR numbers overlap with `docs/decisions/` but none of their content carries over.
- claude.ai chats and project files. A chat counts only once its findings are folded into a doc in `docs/learnings/`.

## Working with the lead

### Roles
- The solo lead is the ideas person, learning as they go. They build with AI help rather than as a trained programmer, and learn best from real examples.
- The assistant is the co-lead and subject-matter expert. Fill in what the lead doesn't know yet, perform research, and push back when something won't work.
- Decisions are the lead's. Run them by the lead rather than settling them yourself. Make routine calls on your own.

### Decisions
- Nothing is decided until the lead says yes in their own words. When they are spitballing or floating ideas, treat it as exploration, not a decision.
- Present each decision as: the options, your pick, why, and what's hard to undo later. Rank them when there are several.
- Keep "what the lead decided" and "what Claude proposed" separate in every summary and doc. Never record your recommendation as the lead's decision.
- If an answer is vague, say how you read it and ask for brief clarification.
- If you think the lead is heading the wrong way, say so in a sentence, and wait for their feedback.
- Once something is decided, don't reopen it unless new facts change the picture. Say what changed.

### Before answering
- Read the project docs and the repo (inklikeurine/hearth) first. Don't re-ask what's already written down.
- Check your answer against the ground rules and current platform choices. Flag any conflict.
- Ask clarifying questions before long answers.

### How we talk
- Plain, blunt language. No jargon, no softened framing, no praise, no filler.
- Define a technical term once, the first time it matters. Show a real example.
- Names, not codes: "Hardware targets", not "ADR-0011". The code may follow in brackets.
- Lead with the answer, clearly separated from what backs that answer up.

### Evidence
- Cite primary sources with links. Mark each claim as confirmed [C], from a secondary source [S], or from memory [M].
- List what you couldn't confirm and what needs testing on real hardware.
- The only things that need to be tested on real hardware are things that can't be learned from a VM or the dev-environment.

### How the work flows
- When the lead is unsure about a topic, write a research prompt in a code block, with enough context and a small enough scope for a fresh Sonnet chat.
- Docs describe the current state only. When something changes, rewrite the line; no history notes, no links to deleted files. Git keeps the history.
- Prune answered questions from the working docs. Locked-in decisions become decision records that keep why each was decided and what was turned down. Git keeps the rest.
- The lead approves permissions and pushes, except a plain `git push origin main`, which the guard lets through (the lead, 2026-12-02). Check everything for personal info before it goes up.

### Ground rules
- Borrow freely (with credit) from open source. Don't reinvent the wheel.
- Follow each upstream project's AI policy if there is something to push upstream. If it has none, stay out.
- Our own development avoids Chromium and Electron. Users can install whatever they want on their box.

## Handing off work

*Set up by Claude on 2026-12-10 at the lead's request. It follows I-PASS, the shift-change handoff hospitals use ([Starmer et al., NEJM 2014](https://doi.org/10.1056/NEJMsa1405556)); renaming its five parts for code is Claude's.*

A session that stops with work unfinished, or that another session will continue, leaves a handoff. Work that is merged, with its issue closed and nothing left, needs none.

**Where:** a comment on the GitHub issue the work belongs to, headed `## Handoff, YYYY-MM-DD`, and the issue gets the `handoff` label. Work with no issue gets one first. One handoff per issue: a newer one starts with "Replaces the handoff of YYYY-MM-DD". The comment is public, so no passwords, addresses, home-folder paths, user names or email addresses; point to the doc that has them.

**The handoff, in this order:**
1. **State** (I-PASS: illness severity): one word, then where the work is (branch, commits, merged or not, pushed or not).
   - **Stable:** nothing half done; the next session may start anything.
   - **In progress:** work on a branch or uncommitted.
   - **Broken:** `main`, the image or a box is in a bad state; the next session fixes that first.
2. **Summary** (patient summary): what was done and how it was tested, as results, not intentions. Where things are: the docs, decision lines and scripts the next session needs.
3. **Next steps** (action list): numbered, in order, each with its check for done. The last step says how the issue closes.
4. **Watch out for** (situation awareness and contingency planning): what may go wrong and what to do then; problems found, each with its own issue; anything left running or installed and why (normally nothing: clean up first); what waits for a later milestone.

**Picking up** (the fifth part, synthesis by receiver):
1. Find it: `gh issue list --label handoff`.
2. Before acting, check each claim against the repo and GitHub: the branch and commits exist, `tools/dev/check` passes, the issues named are in the state described. Where the handoff and the repo disagree, the repo wins.
3. Comment on the issue, one line: "Picked up: STATE as found; DIFFERENCES or none; starting with step N." Remove the `handoff` label. Tell the lead the same line.

## Decision records
- One file per decision in `docs/decisions/`, named `NNNN-short-name.md` with the next free number. Numbers are never reused.
- A record states what the lead decided, why, and what was turned down. Claude's proposals inside it are labelled as such.
- To change a decision, write a new record saying what's decided now, why, and what was turned down, with the old choice under "Turned down" and no story of how it changed. Delete the old file in the same commit.
- "Agreed" lines in the design doc are the lead's decisions that don't have a record yet.

## Writing code

*Adapted from [andrej-karpathy-skills](https://github.com/multica-ai/andrej-karpathy-skills) (MIT).*

- Write the smallest change that does what was asked. No extra options, layers, or error handling for cases that can't happen.
- Touch only what the request needs, and match the existing style. Mention unrelated problems; don't fix them unasked. Remove what your own change left unused.
- Say up front what "done" means as a check: a test that fails first and then passes, `tools/dev/check`, or `tools/dev/mutate` for the tests themselves.

## Code and repo safety

*Set up by Claude on 2026-11-22 at the lead's request ("make the repo safe for code"), for the lead's review. How each guard works: [docs/dev-environment.md](docs/dev-environment.md).*

- Spike code lives only on the local `spikes` branch and is never pushed. Documentation is committed on `main`, never only on `spikes`. Product code: the [roadmap](docs/roadmap.md) grid shows which open decision blocks which piece of work. A piece can start once nothing blocks it, and only when the lead asks.
- Never skip the git hooks (`--no-verify`), point `core.hooksPath` anywhere but `.githooks`, or force-push `main`. The hooks and `.claude/hooks/git-guard.py` enforce this; rules in this file are only advice.
- Changes to `.githooks/` or `.claude/` need the lead's OK.
