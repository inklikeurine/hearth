# Menu Contribution API, version 1

*The rules are the lead's: the design notes of 2026-11-20 and the answers of 2026-12-12 below. The message format (field names, the D-Bus members) and the limits not marked as the lead's are Claude's draft. The shell follows this page; what's untested is in [status](status.md).*

Version 1 is for Hearth's own screens and web apps, and may change until the version for outside app makers, which is in the roadmap's Future releases milestone (the lead, 2026-12-18).

## The lead's design notes (2026-11-20)

The Menu button opens one overlay drawn by Hearth: a system section always (a way into Settings, power, network state, profile switcher) and an app section when an app is open. The app sends a small structured description over a local channel (D-Bus for native apps, the Firefox extension's native-messaging channel for web apps); it never draws into the menu.

1. The OS owns the menu: Hearth decides where items appear, how they look, how focus moves, and whether they show at all (permissions, parental controls).
2. Structured data only: no HTML, QML, scripts, SVG or embedded surfaces; only set control types and fields.
3. Trusted identity: the app's name and icon come from its installed manifest (Flatpak metadata, web-app definition), never from the payload.
4. Bounded: Hearth enforces limits on depth, item count, label length, update rate and payload size.
5. Request, not command: the app reports its state ("paused at 12:34") and asks for changes ("pause"); Hearth decides whether to honour them.

The lead's idea (2026-11-22): Moonfin, the Jellyfin client the lead is considering, as a first outside app for the public SDK, in Future releases.

## Agreed (the lead, 2026-12-12)

- **The menu is not Settings.** The menu is a quick overlay for what's on screen now: control the app and its media, go home, close the app, notifications, power, and a way into Settings. Settings is the page for changing how the box is set up. The menu changes no settings itself: network shows as state that opens the Network page, and accessibility goes through Settings.
- **Hearth is a platform.** It doesn't decide how apps behave; it offers controls and passes on requests.
- **What every app gets without the API**, from MPRIS (below): Play/Pause, back and forward 10 seconds, next and previous. Controls an app can't do are left out; an app that reports no media gets no media items. Nothing else: no shuffle, repeat, up-next list or playlists from Hearth (an app adds those through the API if it wants), and no Hearth-made Play/Pause for apps that don't report media over MPRIS (the remote's own button still reaches them).
- **The keyboard:** Menu opens over the on-screen keyboard and the keyboard goes; Back closes the menu and the keyboard comes back with the text as it was; Home closes both. The menu never asks for typing: an app that wants it adds an action, and its own screen opens the keyboard.
- **Full-screen video:** Menu opens over it like anywhere else, and Hearth never pauses anything when the menu opens. Pausing is the menu's own Pause item.
- **Item types:** action, toggle, choice and submenu. A submenu holds actions, toggles and choices, never another submenu.
- **Going deeper replaces the menu's contents:** choosing a submenu or a choice shows its items or options in the menu in place of what was there, with its label as the title; Back returns, with the same item still selected. Nothing opens beside the menu.
- **Actions close the menu; toggles and choices keep it open**, and the item shows its new value once the app sends it.
- **Limits:** at most 8 items on any page (the top page and each submenu), labels up to 30 characters.
- **Who may add items:** every app Hearth starts may reach the menu; Hearth grants the Flatpak permission when it starts the app, so apps never ask for it.

## The format (Claude's draft)

An app adds items to the menu Hearth opens with the Menu button. The app sends data and Hearth draws it: an app can't put pictures, markup or code in the menu. The app's name and icon come from its installed files, never from here.

### Over D-Bus, for native apps

Name `org.hearth.Shell`, object `/org/hearth/Menu`, interface `org.hearth.Menu1`, on the session's bus.

| Member | What it does |
|---|---|
| `SetMenu(s json) → b accepted` | Replaces the app's items |
| `ClearMenu()` | Removes them |
| `ItemChosen(s id, v value)` (signal, sent to that app only) | The person chose an item |

Only a program Hearth started, or one that program started, can add items, and they show only while that app is in front. Anyone else is refused. The items go when the program ends. A Flatpak app reaches the bus name because Hearth starts it with `flatpak run --talk-name=org.hearth.Shell` ([command reference](https://docs.flatpak.org/en/latest/flatpak-command-reference.html)) [C]. Not yet tried with a real Flatpak app: that the option lets it through, and that the "started by Hearth" check still finds the app when Flatpak's bus filter passes the message on, since the bus may then name the filter's process instead of the app's [M].

### The menu

```json
{
  "version": 1,
  "items": [
    { "id": "next", "type": "action", "label": "Next episode" },
    { "id": "subtitles", "type": "toggle", "label": "Subtitles", "on": true },
    { "id": "audio", "type": "choice", "label": "Audio", "options": ["English", "French"], "current": 0, "enabled": false },
    { "id": "caption-style", "type": "submenu", "label": "Caption style", "items": [
      { "id": "caption-size", "type": "choice", "label": "Size", "options": ["Small", "Medium", "Large"], "current": 1 }
    ] }
  ]
}
```

| Type | Extra fields | `ItemChosen` value |
|---|---|---|
| `action` | none | true |
| `toggle` | `on` | what it's asked to become, true or false |
| `choice` | `options`, `current` (the place in `options`, from 0) | the place it's asked to go to |
| `submenu` | `items`: actions, toggles and choices | none: opening it is Hearth's |

- `enabled` is optional; false shows the item but nothing can choose it.
- Choosing an item only asks. What the menu shows changes when the app sends its next menu.
- IDs are unique across the whole menu, submenus included.

### What Hearth adds by itself

Media items come from MPRIS, the freedesktop standard media players use to report what's playing ([spec](https://specifications.freedesktop.org/mpris-spec/latest/)) [C]: Play/Pause from `PlaybackStatus`; back and forward 10 seconds when `CanSeek` is true; Next and Previous when `CanGoNext` and `CanGoPrevious` are true. Firefox reports a page's media over MPRIS, so web apps get them too [M]. With one app at a time, the player is the app in front, or over the home screen the app left running.

### Limits

| What | Limit | Over it |
|---|---|---|
| Items on one page (the top, or one submenu) | 8 (the lead) | Refused |
| A label or option | 30 characters, one line, plain text (the lead) | Cut |
| A submenu inside a submenu | — (the lead) | That item is left out |
| A submenu with nothing in it that can be shown | — | That item is left out |
| The whole menu | 8 KB | Refused |
| An ID | 40 characters, each used once | That item is left out |
| Options in a choice | 20 | That item is left out |
| Menus sent | 10 in 10 seconds | Refused |
| An item of an unknown type, or with a missing field | — | That item is left out |
