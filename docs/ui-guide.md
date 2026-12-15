# Hearth UI guide (draft)

The principles come from the lead's calls in UI review rounds 1 and 2; the wording is Claude's, reviewed by the lead on 2026-11-26. Rules marked "(the lead)" are decided. It grows with each review round. Sizes, timings and decisions live in the [design doc](design.md); this page is the short version to design against.

## Rules

Layout, Look and Behaviour apply to every screen and theme. Settings pages and the menu serve different jobs, so each also has rules of its own (the lead, 2026-12-12).

### Layout
1. **The home screen is a launcher, not a shop window.** No big featured banner, no category tabs, no side rail. Content lives in the apps.
2. **A calm home screen.** One row of apps by default, with a sliver of the next row showing: about 20 px of its tiles at 1080p with five columns, scaling with the tiles (the lead, 2026-12-02). The background does most of the work.
3. **Status in one row at the top right,** clock and date at the far right. The profile shows as its picture, never its name.
4. **Panels dock to a screen edge.** Menus, keyboards and the volume bar attach to an edge; they never float. Short yes/no questions are the exception: they sit in the centre.
5. **Never add columns.** Going deeper adds rows where you are, or replaces the page.

### Look
6. **Every tile has colour by default:** frosted glass tinted with the app's own colour.
7. **Blur and see-through panels are part of the look,** with a "Reduce transparency" switch.
8. **Focus is unmistakable:** a strong fill or ring and a slight grow. Single keys get a round highlight.
9. **Variants match in size.** Alphabet and QWERTY keys are identical. Text is never smaller than 24 px at 1080p. Exceptions are kept to a minimum.

### Behaviour
10. **Risky changes undo themselves.** A new resolution asks to be kept and goes back by itself if nobody answers.
11. **Errors speak plainly:** what happened (only what Hearth knows), what still works, what to do. The code is small, for support.
12. **Private by default.** A guest's logins are cleared unless the guest says keep; nobody answering counts as clear.
13. **The admin PIN guards shared things:** turning the guest on, the guest PIN, possibly importing profile pictures.
14. **The keyboard keeps the text with it:** what's being typed and the word suggestions sit in the keyboard panel.

### Settings pages
15. **Show unavailable options, don't hide them:** greyed out, with one line saying why.
16. **OK enters, selects, toggles or confirms. It never cycles.** A setting with several values opens a list of them, the current one ticked; OK picks, Back leaves it as it was (the lead, 2026-12-01). Left and right also step through the values in place, stopping at the first and last (the lead, 2026-12-02).

### The menu
All the lead's, 2026-12-12 ([Menu Contribution API](menu-api.md)).

17. **The menu is for what's on screen now,** not for setting the box up: it changes no settings, and opens Settings for that.
18. **Going deeper replaces the menu's contents.** A submenu or a choice shows its items or options in place of the menu, with its label as the title; Back returns to the same item. Nothing opens beside the menu.
19. **Controls an app can't use are left out,** not greyed.
20. **Actions close the menu; toggles and choices keep it open.**
21. **At most 8 items on a page,** labels up to 30 characters.
22. **No typing in the menu.** An app's own screen opens the keyboard.

### Already agreed elsewhere
- Remote first: everything works with arrows, OK and Back.
- Designed at 1920×1080 and scaled for 4K (×2).
- TV-safe margins: 54–60 px top and bottom, 80–96 px at the sides.
- Motion about 200 ms; reduced motion swaps slides and zooms for fades.
- Focus never follows a mouse pointer.

## Colours
No colour is fixed yet. Every colour in the mockups is a development placeholder. The one rule so far: unavailable options look greyed out.

## Choices a theme can make
Claude's proposal, from the lead's note (2026-11-26) that several alternate layouts suit themes:
- Tile style: tinted frosted (default), colourless frosted, a solid colour picked from the icon, or wide banner art mixed in.
- Which edge the menu docks to (also a user setting).
- The profile picker's background, separate from the home background.
- Art for app tiles (the lead, 2026-11-25).

Theme packs are data only and carry no fonts ([Theming](decisions/0016-theming-own-tokens-no-kirigami.md)).

## Mockups
The round 1 and 2 mockups are on a private claude.ai design canvas: home screen, profile picker, Settings with Display sub-pages, the menu over the home screen and over an app, three keyboards, the profile picture picker, the guest leave question, a failure screen and a volume stand-in. The lead's reactions: [TV design](learnings/tv-design.md).

## Still to design
- Volume overlay (round 3).
- Notifications, and the menu in more detail.
- The gamepad-wheel keyboard.
- Profile picture crop controls.
