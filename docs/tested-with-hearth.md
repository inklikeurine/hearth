# Tested with Hearth: how apps get rated

*Claude's proposal. Decided (the lead, 2026-11-22): it comes after 1.0.0. How others rate apps, with sources: [OS image](learnings/os-image.md#rating-apps-for-a-device-how-others-do-it).*

## What it is

A public page in Hearth's docs, with the same data shown as a line on each app in the Settings Apps page. It tells a user before installing whether an app or web app works on a TV with a remote. Each entry also carries the app's adapter, which makes the app follow Hearth's global key map (Back always means back, even if the app needs Esc for it). The rating and the adapter come from the same test record.

It covers:

- Apps: Flatpaks from Flathub, plus whatever ships in the image.
- Web-app definitions: user-built ones that get submitted.

A "Tested hardware" page uses the same process and record format, with different checks.

## Rating levels

| Level | Meaning | Shown as |
|---|---|---|
| Great on Hearth | Everything works with a remote, out of the box | Green |
| Works with tweaks | Usable after a one-time step (sign in with the phone keyboard, change one app setting). The entry says what | Yellow |
| Doesn't work | Can't be used with a remote, or breaks Hearth (stray windows, can't get home) | Red; hidden from the Settings Apps page unless developer mode is on |
| Not tested | No current test record | Grey |

## The checklist

Four areas, modelled on Steam Deck Verified. Each item is a yes/no question; the level is calculated from the answers.

1. Remote
   - Every main function is reachable with arrows, OK, Back and Home only.
   - Back does what a viewer expects on every screen: closes the menu, then goes back a page, then leaves the app.
   - Home always returns to Hearth.
   - No mouse needed.
   - Text entry works (on-screen keyboard).
2. Screen
   - Text readable from 3 m (10 ft) at 1080p.
   - Fits the screen: no cut-off edges, no tiny windows.
   - Clear focus highlight.
3. Seamless
   - Opens full screen, straight from the tile.
   - Returns home cleanly: no leftover window, no prompt the remote can't answer.
   - No pop-ups the remote can't close (password save, notifications, update nags, keyring prompts).
   - Survives sleep and wake, and a restart after an update.
4. System
   - Runs on the floor hardware (4 GB box) within its RAM budget.
   - Video uses hardware decoding where the hardware supports it.
   - Has a known update path (Flathub, or a pinned version in Hearth's channel).

Facts shown on every entry, never used to block it:

- whether it needs an account
- whether it uses Google's copy protection

## The process

1. Nominate. Anyone opens a GitHub issue form: app name, Flathub ID or URL, why. The lead can nominate directly.
2. Triage (lead, 5 minutes). Is it a TV-use app? A duplicate? Does it need hardware we don't have?
3. Automatic checks (CI, in a virtual machine):
   - it launches full screen and returns home
   - RAM use on the floor-hardware profile
   - AppStream input declarations read in as hints
4. Remote walkthrough (lead, on real hardware), handed over as numbered steps, expected result, what to report. 10–20 minutes per app. The adapter is written at the same time.
5. Record. One data file per app in the repo, for example `catalog/apps/org.example.App.toml`, holding:
   - the app's version, Hearth version, hardware tier, date and tester
   - every checklist answer
   - notes
   - the adapter
6. Publish. The docs page and the Settings Apps page are both generated from those files.
7. Re-test when:
   - a new major version of the app comes out
   - a Hearth release changes input or the compositor
   - a user reports breakage
   - the record turns 12 months old; it then falls back to "Not tested", with the old result shown as history

## Community reports

The box never sends a report. A user who finds a problem picks "Report how this app works" in the app's menu. The TV shows a QR code holding only the app ID, the app version and the Hearth version. Scanning it opens a GitHub issue form on the phone with the checklist questions. A report changes the rating only after the lead confirms it.
