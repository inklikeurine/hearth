# Decision 0023: The on-screen keyboard's makeup: four layouts, how Shift works, what the panel shows

Related: design doc: [On-screen keyboard](../design.md#on-screen-keyboard); [niri before 2.0.0](0020-niri-before-2-0.md); [keyboard and input](../learnings/keyboard-and-input.md).

## Context

Hearth's keyboard types into every app, driven by a remote, a gamepad or a keyboard. The lead set its makeup over 2026-11-22 to 2026-12-01, partly in UI review round 2 (2026-11-26). How it's built (a Qt QML keyboard talking input-method v2, with the protocol files from Stevia) stays provisional until it's tested on a TV.

## Decision

- Types into every app, including Flatpaks the user installs. Designed from scratch, themeable.
- Four layouts: QWERTY grid, alphabet grid, single row, gamepad wheel. The QWERTY grid may end up as an alternate layout of the alphabet grid, coming in from the side as it does rather than up from the bottom. The gamepad wheel is in scope and needs its own design time.
- Blur behind it, as behind the menu: a solid tint over apps in 1.0.0 on labwc, blur once niri comes in 2.0.0.
- Shift: one press shifts the next character only (digits become symbols); two presses within 0.4 seconds lock it; one more press from either turns it off.
- The alphabet and QWERTY grids use the same key size and panel; the number pad sits centred in the panel.
- The text being typed shows in the keyboard panel; in the grid layouts, word suggestions sit below the keys.
- Word suggestions are kept per profile, with an off switch.
- A layout per kind of field (text, email, password, number), as Gboard does; no suggestions in password fields.

## Consequences

- The single-row layout is on hold; the design doc keeps the lead's notes on it for when it's reviewed.
- The word-suggestion engine is left to Claude.

## Turned down

- Taking an existing keyboard as it is. Claude's reason: none is remote and gamepad first, themeable and able to type into every app on labwc ([keyboard and input](../learnings/keyboard-and-input.md)).
