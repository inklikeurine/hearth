# Decision 0015: labwc is Hearth 1.0.0's compositor

Related: design doc: [Session setup](../design.md#session-setup), [Key handling](../design.md#key-handling), [On-screen keyboard](../design.md#on-screen-keyboard); [compositor and shell](../learnings/compositor-and-shell.md); [Heavy accessibility in 2.0](0019-heavy-accessibility-in-2-0.md); [niri before 2.0.0](0020-niri-before-2-0.md), which replaces labwc before 2.0.0.

## Context

The compositor is the program that draws every window and passes input to apps. Hearth needs one full-screen app at a time, its own overlays above it (menu, volume, keyboard), switching apps and going home, and its on-screen keyboard typing into every app.

The candidates were KWin on its own, labwc (a small compositor built on the wlroots library), and Hearth as its own compositor (Qt Wayland Compositor). Cage and Weston were already out: neither speaks the keyboard protocols Firefox uses, and neither has an overlay layer ([compositor and shell](../learnings/compositor-and-shell.md)).

The shell spike ran on Fedora 45's labwc 0.20.2, headless in the dev box. Every software check passed (69 of 69, nice): home screen, menu overlay over full-screen Firefox, going home and back, forcing apps full screen, the remote's Back through native messaging, and typing with a test keyboard through input-method v2. 

## Decision

- Hearth 1.0.0 runs on labwc.

## Consequences

From the spike and the research:
- The shell and the keyboard use only standard protocols: layer-shell (overlays), foreign-toplevel (app switching), text-input v3 and input-method v2 with its keyboard grab (typing), virtual-keyboard v1 (keys with no text). Another wlroots-based compositor that offers the same set could take the shell as it is.
- Moving to KWin later would cost more: from memory, KWin offers keyboards only input-method v1, so the keyboard's link to the compositor would be rewritten. Not checked.
- labwc has no screen reader or colour filters. Those are 2.0.0 features ([Heavy accessibility in 2.0.0](0019-heavy-accessibility-in-2-0.md)); 2.0 needs its own plan for them.
- labwc does have a built-in screen magnifier (since 0.7.3): the `ToggleMagnify`, `ZoomIn` and `ZoomOut` actions, full screen when the `<magnifier>` width and height are -1 ([config](https://github.com/labwc/labwc/blob/aabfaf1/docs/labwc-config.5.scd), [actions](https://github.com/labwc/labwc/blob/aabfaf1/docs/labwc-actions.5.scd)). Hearth doesn't use it: screen zoom was dropped in [decision 0019](0019-heavy-accessibility-in-2-0.md). (Corrected 2026-12-10; this line first said labwc had no zoom.)
- HDR on labwc needs its Vulkan renderer; the default renderer has no HDR.
- The display settings protocol labwc offers has no TV colour-range setting (design doc: [Settings app](../design.md#settings-app)).

## Turned down

- KWin on its own: heavier, pulls in Plasma libraries; its built-in screen reader and colour filters matter for 2.0.0, not 1.0.0 (its zoom no longer counts: zoom was dropped, and labwc has a magnifier too).
- Hearth as its own compositor (Qt Wayland Compositor): Hearth would take on the whole compositor job (display modes, HDR, input devices, keyboard input into apps, screen reader), and it has no layer-shell for overlays drawn by other programs.
- cage and Weston (out before this decision): no text-input v3 or input-method v2, no overlay layer.
- gamescope (likely out before this decision): needs Vulkan, which a lot of floor-class graphics lack or only half-support.
