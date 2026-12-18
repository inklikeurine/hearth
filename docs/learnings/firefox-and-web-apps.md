# Firefox and web apps

How far stock Firefox can be shaped from outside, how a Hearth extension gets signed and shipped, what a remote's keys do in Firefox, memory and language settings, and what TV platforms give web apps. Tags: [C] primary source read, [T] tested (by the lead in Leanback for Dropout, or in the shell spike), [L] written in Leanback for Dropout's docs with no test recorded, [S] secondary source, [M] memory.

## What we know

### Engines
| Engine | Who's behind it | Fit today |
|---|---|---|
| Gecko (Firefox) | Mozilla | Mature; runs YouTube, Twitch, Dropout; extensions (uBlock Origin, Leanback for Dropout) |
| WPE WebKit | Igalia, built for set-top boxes | Lighter on RAM; no Firefox-style extensions. Cog is an existing launcher |
| Servo | Linux Foundation Europe | Embeddable, not ready for YouTube-class sites |
| Ladybird | Ladybird Browser Initiative | Pre-alpha |
| Chromium, Electron, Qt WebEngine | Google | Ruled out by the no-Chromium rule; each Electron app ships its own Chromium |

Desktop Gecko can't be embedded in another app any more; Mozilla's embedding kit is Android-only. Owning a browser means forking Firefox (LibreWolf, Zen: a rebuild every four weeks and for each security fix) or keeping an embedding layer alive (Sailfish OS's small team has lagged years behind) [M].

### Shaping stock Firefox from outside [C, Firefox source and Mozilla's admin docs, 2026-11-19]

| Method | What it changes |
|---|---|
| Enterprise policies (`policies.json`) | Hides bars; blocks `about:config`, add-ons page and developer tools; force-installs and locks extensions (`ExtensionSettings`); turns off first-run and update pages; permissions; website filter; DNS over HTTPS; DRM downloads; sets and locks prefs under listed prefixes (`browser.`, `media.`, `dom.`, `network.` and others). No policy for shortcuts, full screen or the tab strip ([policies](https://firefox-admin-docs.mozilla.org/reference/policies/)) |
| Kiosk mode (`--kiosk`) | Full screen that stays; toolbars can't come back; `browser.kiosk.lockdown` sets how strict |
| `userChrome.css`, `userContent.css` | Restyle Firefox's own interface; off unless `toolkit.legacyUserProfileCustomizations.stylesheets` is set, which the `Preferences` policy allows |
| AutoConfig without its sandbox | `pref("general.config.sandbox_enabled", false)` in `defaults/pref/autoconfig.js` gives a startup script full browser rights: rebind or remove built-in shortcuts, change the interface, load style sheets ([nsReadConfig.cpp](https://github.com/mozilla-firefox/firefox/blob/main/extensions/pref/autoconfig/src/nsReadConfig.cpp)). Can break on Firefox updates. [fx-autoconfig](https://github.com/MrOtherGuy/fx-autoconfig) is a maintained loader [S] |

None of these makes the page an item inside Hearth's Qt scene.

### Signing and shipping an extension
- Release Firefox installs only Mozilla-signed extensions for good; Fedora's build sets `MOZ_REQUIRE_SIGNING: true` [C]. A temporary add-on can be loaded through Firefox's debugging channel, for testing only: anything running as the user can drive that Firefox while the channel is open [T].
- Unlisted signing: an addons.mozilla.org account and API keys, then `web-ext sign --channel unlisted` [C] ([signing](https://extensionworkshop.com/documentation/publish/signing-and-distribution-overview/), [web-ext](https://extensionworkshop.com/documentation/develop/web-ext-command-reference/)). Automatic checks first, "up to 24 hours"; a person may review at any time and can block it [C]. Manual reviews take days to weeks [S].
- Mozilla's Add-on Policies apply listed or not [C] ([policies](https://extensionworkshop.com/documentation/publish/add-on-policies/)):
  - Code must be reviewable. Minified is allowed, obfuscated isn't. Code from bundlers or build tools needs its source attached ([source code](https://extensionworkshop.com/documentation/publish/source-code-submission/)).
  - Data sent to a native program falls under the same consent rules; leaking user information through native messaging is banned.
  - Only the permissions it needs.
- Mozilla's policies say nothing about AI-written add-on code [C]; Firefox's own AI policy covers patches to Firefox ([AI coding](https://firefox-source-docs.mozilla.org/contributing/ai-coding.html)).
- `policies.json` with `ExtensionSettings` → `"installation_mode": "force_installed"` and a `file:///` `install_url` installs a signed extension in every profile and stops its removal; Firefox reinstalls it when the file changes [C] ([ExtensionSettings](https://mozilla.github.io/enterprise-admin-reference/reference/policies/extensionsettings/)). Read from `/etc/firefox/policies` or the install's `distribution/` folder; Fedora's path isn't documented. The box has `/usr/lib64/firefox/distribution/` and `/etc/firefox/pref/` [C].
- Extensions dropped in the system-wide folders (`/usr/lib64/mozilla/extensions/{ec8030f7-c20a-464f-9b0e-13a3a9e97384}/` and others) need the user's approval [C] ([sideloading](https://extensionworkshop.com/documentation/publish/distribute-sideloading/)).
- Native messaging manifests: `/usr/lib64/mozilla/native-messaging-hosts/<name>.json` system-wide, `~/.mozilla/native-messaging-hosts/` per user [C] ([manifests](https://developer.mozilla.org/en-US/docs/Mozilla/Add-ons/WebExtensions/Native_manifests)). The folder exists in Fedora's Firefox package [C].
- Firefox keeps extensions out of `file://` pages and its own pages (new tab, `about:`), so test pages are served over HTTP [T].

### A remote's keys in Firefox [T unless marked]

| Button | Linux key | Firefox `event.key` |
|---|---|---|
| Arrows, OK | `KEY_UP`…, `KEY_ENTER` | `ArrowUp`…, `Enter` |
| Back | `KEY_BACK` | `BrowserBack`; some remotes send `Escape` or `GoBack` [L] |
| Home | `KEY_HOMEPAGE` | `BrowserHome` [L] |
| Menu | `KEY_COMPOSE` | `ContextMenu`, which opens Firefox's context menu unless every frame cancels the keyboard-made `contextmenu` event [L] |
| Volume | `KEY_VOLUMEUP`, `DOWN` | `AudioVolumeUp`, `Down` [L] |

- A page can't stop Firefox's history-back: cancelling `BrowserBack` doesn't [T, Leanback Dev Probe].
- Back skips history entries nobody interacted with (`browser.navigation.requireUserInteraction`) [L]. From Firefox 147 a page can read its own history (the Navigation API) [L].
- Esc takes a page out of its full screen; Leanback fills the window with CSS instead [L].
- Game controllers reach Firefox only through the Gamepad API, after a button press while the page is in front [L].
- Remotes that send many quick presses for a hold: a press within 0.15 s of the same button's release counts as held [L].
- Taken by labwc before Firefox, Back reached a test extension over native messaging, which closed the page's menu, went back a page or left the app; Firefox stayed full screen [T, spike].
- Leanback for Dropout opens its own settings on the remote's Menu button [L]. With Hearth owning Menu, a site's menu has to arrive as items in the menu's app section, through the bridge ([Menu Contribution API](../menu-api.md)).

### Video, sound and closing [L unless marked]
- Autoplay with sound is allowed only by the profile (`media.autoplay.default = 0` in `user.js`) or a policy; no extension can.
- Firefox claims H.264 support even when Fedora's cut-down FFmpeg can't decode it; Leanback decodes one tiny frame to check (the failure [T] on bifrost).
- Hardware decoding in a kiosk profile: `media.ffmpeg.vaapi.enabled = true`.
- A page's `window.close()` is usually refused; an extension's background script can close the tab or window, and closing the last tab in kiosk mode ends Firefox.
- A kiosk profile's home page set to its site makes a stray `BrowserHome` harmless.
- Paid streaming needs Widevine, which Firefox downloads from Google itself; nobody else may repackage it [M]. Linux streaming quality is often capped below a smart TV's [M].
- YouTube's TV interface (`youtube.com/tv`) works in desktop Firefox without a changed user agent (the lead's experience).

### Starting
- On the OptiPlex's laptop hard disk, the first Firefox start after power-on took 11.7 s from the remote's press to its window, Hearth 0.0.34 [T, labwc's log, 2026-12-17]. Most of it is likely reading Firefox from the disk [M]; a second start wasn't timed. Starting it sooner: [issue #61](https://github.com/inklikeurine/hearth/issues/61).

### Memory
Defaults from Firefox `main` (163.0a1) [C]; Fedora's 160 may differ:

| Pref | What it does | Default | Cost of lowering |
|---|---|---|---|
| `fission.autostart` | Site isolation, each site in its own process | true | Weaker Spectre protection; isolated processes skip some JavaScript mitigations [C] ([Mozilla](https://blog.mozilla.org/security/2021/05/18/introducing-site-isolation-in-firefox/)) |
| `dom.ipc.processCount.webIsolated` | Processes per site with Fission on | 4 on desktop | Mixed memory results going from 1 to 4 [C] ([bug 1727158](https://bugzilla.mozilla.org/show_bug.cgi?id=1727158)) |
| `dom.ipc.processPrelaunch.enabled` | Spare processes started ahead (3) | true | Slower move to a new site |
| `browser.sessionhistory.max_total_viewers` | Pages kept for fast Back | 8 at 4 GB | Slower Back |
| `media.mediasource.eviction_threshold.video` / `.audio` | Streaming buffer | 150 MB / 20 MB | Possibly more stalls |
| `image.mem.surfacecache.max_size_kb` | Decoded-image cache | About 2 GB | More decoding |

Prefs are in [all.js](https://raw.githubusercontent.com/mozilla-firefox/firefox/main/modules/libpref/init/all.js) and [StaticPrefList.yaml](https://raw.githubusercontent.com/mozilla-firefox/firefox/main/modules/libpref/init/StaticPrefList.yaml). Measurements: about 19.5 MB per content process on Linux (2019) [C] ([wiki](https://wiki.mozilla.org/Project_Fission/Memory)); about 300 MB for the largest YouTube process [C] ([bug 1833296](https://bugzilla.mozilla.org/show_bug.cgi?id=1833296)); YouTube leaks reaching several GB over long sessions, unfixed [C] ([bug 1931717](https://bugzilla.mozilla.org/show_bug.cgi?id=1931717)). A kiosk profile takes about 0.5–1 GiB [L].

The biggest savings come from running fewer processes; with one site open, site isolation costs little, and turning it off weakens protection against Spectre-type attacks. No published measurement of one YouTube tab's RAM was found.

Claude's proposal for the lighter-Firefox review (parked to near 1.0.0): measure one YouTube web app with 4 GB (the OptiPlex limited with `mem=4G`) before and after, starting from site isolation on, spare-process prelaunch off and one process per site (`dom.ipc.processCount.webIsolated = 1`). Also to weigh: unneeded features off (Pocket, sync, studies, PDF viewer, spell check), faster start and close, how long a closed web app stays warm, and whether each web app needs uBlock Origin when AdGuard Home already blocks ad domains for the whole box.

### Language [C unless marked]
- `intl.locale.requested` sets Firefox's interface language, only from installed language packs; `""` follows the system ([locale docs](https://firefox-source-docs.mozilla.org/intl/locale.html)). `intl.accept_languages` (the `Accept-Language` header) follows the interface language unless set.
- Fedora's `firefox-langpacks` (160.0-1) installs 114 packs in `/usr/lib64/firefox/langpacks/` ([package](https://packages.fedoraproject.org/pkgs/firefox/firefox-langpacks/fedora-45.html)). The launch script links the pack matching `LC_ALL`, `LC_MESSAGES` or `LANG` into `~/.mozilla/extensions/`; `MOZ_DISABLE_LANGPACKS=1` stops it [S, CentOS Stream's copy of the script].
- The `RequestedLocales` policy sets the list and activates the pack ([policy](https://firefox-admin-docs.mozilla.org/reference/policies/requestedlocales/)). The `Preferences` policy can't set `intl.accept_languages`.
- YouTube keeps its web language in cookies; its TV apps follow the device ([help](https://support.google.com/youtube/answer/87604?hl=en)). What youtube.com/tv reads: NOT FOUND.

### What TV platforms give web apps [C]
- **LG webOS:** Back arrives as history `popstate`, or as key code 461 with `disableBackHistoryAPI`; `webOS.platformBack()` does the system's Back; events for the keyboard showing, language change and relaunch; settings read-only with subscriptions; toasts for system apps only ([back button](https://webostv.developer.lge.com/develop/guides/back-button), [webOS API](https://webostv.developer.lge.com/develop/references/webostvjs-webos)).
- **Samsung Tizen:** arrows, Enter and Back (10009) always arrive; apps register extra keys (`tizen.tvinputdevice`); on its home page an app must draw its own exit popup; `webapis.tvinfo.getMenuValue()` reads high contrast, focus zoom, voice guide, UI size and transparency ([TVInputDevice](https://developer.samsung.com/smarttv/develop/api-references/tizen-web-device-api-references/tvinputdevice-api.html), [TvInfo](https://developer.samsung.com/smarttv/develop/api-references/samsung-product-api-references/tvinfo-api.html)).
- Neither lets web apps show system overlays; neither offers a light or dark query.
- Claude's idea, not scheduled: a Hearth API for web apps, a small script the extension adds to every web app for consistent Back handling, theme colours, focus style and overlay requests, in the way LG ships a JavaScript library for its web apps. An overlay-request API would go further than either platform.

### Drawing browse screens from service APIs [C]
- **YouTube:** ruled out. The Data API's terms forbid embedding API credentials in open-source projects and apps that "mimic or replicate YouTube's core user experiences" ([developer policies](https://developers.google.com/youtube/terms/developer-policies)).
- **Twitch:** possible in part. Its device-code sign-in needs no client secret ([authentication](https://dev.twitch.tv/docs/authentication/)); playback must use its embed on an HTTPS page with a `parent` domain ([embed](https://dev.twitch.tv/docs/embed)).
- **Dropout:** no public API known [M]. **Jellyfin:** has an official API.
- Claude's idea, not scheduled: Hearth draws the browse screens and the page only plays video. Easy for Jellyfin, partial for Twitch, ruled out for YouTube, not possible for Dropout.

## What we chose
- [Firefox in the OS image](../decisions/0011-firefox-in-the-os-image.md); Firefox setup, web-app definitions and `hearth-web-bridge`: [design doc, Web apps](../design.md#5-web-apps).
- Back and other keys: [design doc, Key handling](../design.md#key-handling).

## Still to test
In the dev box: which `policies.json` path Fedora's Firefox reads; whether a policy-installed extension skips every prompt; whether Firefox reads the system-wide native-messaging manifest; unsandboxed AutoConfig in Fedora's build and which keys it rebinds; whether the language-pack link overrides `RequestedLocales`. On a 4 GB box: each memory pref's saving with YouTube, Twitch and Dropout. A test submission for unlisted signing with native messaging.
