# Decision 0012: Hearth writes its own shell and borrows parts from Bigscreen

Related: design doc: [Shell](../design.md#4-shell), [Key handling](../design.md#key-handling), [Settings app](../design.md#settings-app); [labwc for 1.0.0](0015-labwc-for-1-0.md).

## Context

The plan was to fork Plasma Bigscreen's interface and remove Plasma. Most of Bigscreen turned out to be Plasma glue:
- The home screen is a Plasma plugin that runs inside plasmashell, so it has to be rehosted anyway.
- `shell`, `lookandfeel` and `envmanager` are Plasma packages and Plasma configuration.
- The settings pages are tied to Plasma. The design doc already planned to rebuild them.
- `webapp-viewer` is built on Qt WebEngine, which is Chromium.
- The input handler types fake keys through a portal that KWin provides, and Hearth's compositor isn't KWin ([labwc for 1.0.0](0015-labwc-for-1-0.md)).

## Decision

- Hearth writes its own shell (home screen, settings, overlays) in Qt 6 QML.
- It borrows from Bigscreen, with credit:
  - the input handler: game controllers through SDL3, TV remotes through libcec, the device watcher, and the permission rules for the virtual-keyboard device (design doc: [Key handling](../design.md#key-handling))
  - the link redirector, for "cast a link" (design doc: [Phone](../design.md#11-phone))
  - design ideas from the home screen

## Consequences

- No upstream merges to track, and no cleanup passes that conflict with upstream.

## Turned down

- Keeping the fork: most of it is Plasma code Hearth would delete, and the rest would drift from upstream anyway.
- Taking nothing from Bigscreen: it would mean redoing controller and CEC code that already works.
