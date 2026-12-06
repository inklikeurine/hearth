# Menu Contribution API, version 1

*Claude's draft, 2026-11-24, from the lead's design notes below. The notes are agreed; the format and the limits after them are Claude's and wait for the lead.*

## The lead's design notes (2026-11-20)

The Menu button opens one overlay drawn by Hearth: a system section always (settings, power, network, accessibility shortcuts, profile switcher) and an app section when an app is open. The app sends a small structured description over a local channel (D-Bus for native apps, the Firefox extension's native-messaging channel for web apps); it never draws into the menu.

1. The OS owns the menu: Hearth decides where items appear, how they look, how focus moves, and whether they show at all (permissions, parental controls).
2. Structured data only: no HTML, QML, scripts, SVG or embedded surfaces; only set control types and fields.
3. Trusted identity: the app's name and icon come from its installed manifest (Flatpak metadata, web-app definition), never from the payload.
4. Bounded: Hearth enforces limits on depth, item count, label length, update rate and payload size.
5. Request, not command: the app reports its state ("paused at 12:34") and asks for changes ("pause"); Hearth decides whether to honour them.

The lead's idea (2026-11-22): Moonfin, the Jellyfin client the lead is considering, as a first outside app for the public SDK after 1.0.0.

Its open questions are rows in [questions and tasks](questions-and-tasks.md).

## The draft

An app adds items to the menu Hearth opens with the Menu button. The app sends data and Hearth draws it: an app can't put pictures, markup or code in the menu. The app's name and icon come from its installed files, never from here.

## Over D-Bus, for native apps

Name `org.hearth.Shell`, object `/org/hearth/Menu`, interface `org.hearth.Menu1`, on the session's bus.

| Member | What it does |
|---|---|
| `SetMenu(s json) → b accepted` | Replaces the app's items |
| `ClearMenu()` | Removes them |
| `ItemChosen(s id, v value)` (signal, sent to that app only) | The person chose an item |

Only a program Hearth started, or one that program started, can add items, and they show only while that app is in front. Anyone else is refused. The items go when the program ends.

## The menu

```json
{
  "version": 1,
  "items": [
    { "id": "next", "type": "action", "label": "Next episode" },
    { "id": "subtitles", "type": "toggle", "label": "Subtitles", "on": true },
    { "id": "audio", "type": "choice", "label": "Audio", "options": ["English", "French"], "current": 0, "enabled": false }
  ]
}
```

| Type | Extra fields | `ItemChosen` value |
|---|---|---|
| `action` | none | true |
| `toggle` | `on` | what it's asked to become, true or false |
| `choice` | `options`, `current` (the place in `options`, from 0) | the place it's asked to go to |

- `enabled` is optional; false shows the item but nothing can choose it.
- Choosing an item only asks. What the menu shows changes when the app sends its next menu.
- Submenus don't exist.

## Limits

| What | Limit | Over it |
|---|---|---|
| The whole menu | 8 KB | Refused |
| Items | 12 | Refused |
| A label or option | 40 characters, one line, plain text | Cut |
| An ID | 40 characters, each used once | That item is left out |
| Options in a choice | 20 | That item is left out |
| Menus sent | 10 in 10 seconds | Refused |
| An item of an unknown type, or with a missing field | — | That item is left out |
