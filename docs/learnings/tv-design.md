# TV design and appearance

What TV makers' guides and settings say about text, layout, focus, motion, colour and burn-in, and the lead's visual references. Tags: [C] primary source read, [S] secondary source, [M] memory, [calc] arithmetic. Makers' pages read 2026-11-20 unless noted; menus vary by model and software version.

## What we know

### Text size
Smallest body text at 1920×1080:

| Source | Smallest | Default | Notes |
|---|---|---|---|
| Google, legacy "Style for TV" | 12sp = 24 px [calc] | 18sp = 36 px | 1080p is the xhdpi bucket, 2.0× [C] ([page](https://developer.android.com/design/tv/style.html), [densities](https://developer.android.com/training/multiscreen/screendensities)). Current Google pages give no size [C] |
| Apple tvOS HIG | 23 pt | 29 pt | "Often 8 feet or more" [C] ([typography](https://developer.apple.com/design/human-interface-guidelines/typography)). 1 pt = 1 px at 1080p [M] |
| BBC GEL Connected TV | 24 px body, bold; 21 px only for uppercase | — | From a 2012 blog image [C] ([post](https://www.bbc.co.uk/blogs/internet/entries/69be18b5-a5d4-3996-9d1f-f45690533b37)); canvas size unstated: 36 px if drawn at 720p [calc] |

The [Appt accessibility handbook](appt-accessibility-handbook.pdf) gives no TV text size.

### Layout and safe area at 1920×1080

| Source | Edge margin | Grid |
|---|---|---|
| Google | Sides 96 px, top and bottom 54 px (5% of 960×540, ×2); the same page also gives 116, 56 and 48 px [C][calc] | 12 columns of 104 px, 40 px gutters, 116 px side margins [C] ([layouts](https://developer.android.com/design/ui/tv/guides/styles/layouts)). Most modern TVs no longer overscan [C] |
| Apple | Top and bottom 60 px, sides 80 px (HIG) [C]; WWDC talks say 90 px sides | 2 to 9 columns, 40 px gap, rows at least 100 px apart [C] ([layout](https://developer.apple.com/design/human-interface-guidelines/layout)) |
| Samsung | NOT FOUND | "Use a grid", no numbers; apps are 1920×1080 px [C] ([apps screen](https://developer.samsung.com/smarttv/design/apps-screen.html)) |
| LG | 20 px all round (webOS 6.0) [C] ([overscan](https://webostv.developer.lge.com/develop/guides/overscan)) | NOT FOUND |

### Principles
All four guides [C]: size for about 3 m (10 ft); four directions plus select and back must be enough; one clear focus; predictable movement on a grid; few screen levels; a TV is shared, so protect privacy and show who's signed in. LG adds "max two ideas per screen" and "80% of TV experience is motion, sound, immersion". Sources: [Google](https://developer.android.com/design/ui/tv/guides/foundations/design-for-tv), [Google navigation](https://developer.android.com/training/tv/get-started/navigation), [Apple](https://developer.apple.com/design/human-interface-guidelines/designing-for-tvos), [Samsung](https://developer.samsung.com/smarttv/design/design-principles.html), [LG](https://webostv.developer.lge.com/develop/guides/design-principles).

### Focus and Back

| Source | Focus | Back | Wrap-around, first focus |
|---|---|---|---|
| Google | Scale 1.025, 1.05 or 1.1×; glow 2–32 dp [C] ([focus](https://developer.android.com/design/ui/tv/guides/styles/focus-system)). D-pad goes to the nearest item that way | Previous destination; no confirmation screens, no loops [C] | Only for custom ordering; always have something focused [C] |
| Apple | Rises, lights up, animates; five states including unavailable [C] ([focus](https://developer.apple.com/design/human-interface-guidelines/focus-and-selection)) | Parent screen, top level goes Home; hold for Home [C] ([remotes](https://developer.apple.com/design/human-interface-guidelines/remotes)) | Focus stays put at an edge; first focus top-left (archived guide) [C] |
| Samsung | Clear, highly visible, focused differs from selected [C] ([checklist](https://developer.samsung.com/smarttv/design/ux-checklist.html)) | Required; behaviour NOT FOUND | NOT FOUND |
| LG | Every item needs a selection effect, "no exception" [C] ([checklist](https://webostv.developer.lge.com/distribute/app-self-checklist)) | Previous page; on the entry page an exit popup (6.0+); long press exits to Home [C] ([back button](https://webostv.developer.lge.com/develop/guides/back-button)) | NOT FOUND |

### Motion
- No TV guide gives durations. Material 3: selection controls 200 ms; standard easing `cubic-bezier(0.2, 0, 0, 1)` [S, snippet] ([tokens](https://m3.material.io/styles/motion/easing-and-duration/tokens-specs)). Apple: UIKit shortens focus animation when focus moves fast [S].
- Samsung: a progress indicator for waits of 100 ms or more [C] ([apps screen](https://developer.samsung.com/smarttv/design/apps-screen.html)).
- Reduced motion: Apple cuts automatic and repeated animation, zooming and scaling, and uses fades instead of movement, with no blur animation [C] ([accessibility](https://developer.apple.com/design/human-interface-guidelines/accessibility)). Material 3: subtle fades, no sliding or scaling [S]. Samsung and LG: no setting.

### Contrast and flashing (WCAG 2.2, [standard](https://www.w3.org/TR/WCAG22/)) [C]
- Text contrast AA: 4.5:1; large text (24 px, or 18.5 px bold) 3:1. AAA: 7:1 and 4.5:1. Not rounded: 4.499:1 fails.
- Controls, their states including focus, and essential graphics: 3:1 against neighbours. Disabled controls are exempt.
- Focus appearance (AAA): an area at least a 2 px perimeter, with a 3:1 change between focused and unfocused.
- No more than three flashes in any second, unless under the flash thresholds ([2.3.1](https://www.w3.org/WAI/WCAG22/Understanding/three-flashes-or-below-threshold.html)).
- Contrast ratio = (L1 + 0.05) / (L2 + 0.05), with L = 0.2126 R + 0.7152 G + 0.0722 B after each channel's gamma step ([contrast](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html)).

### What TVs and consoles offer in appearance settings

| Platform | Light/dark | Accent | Text size | Contrast, transparency | Colour filters | Reduce motion |
|---|---|---|---|---|---|---|
| Apple tvOS [C] | Light, Dark, Automatic | NOT FOUND | Slider, bold | Increase Contrast, Reduce Transparency, Focus Style | Yes, with intensity | Yes |
| Google TV | NOT FOUND | NOT FOUND | Slider (Android TV) [C] | High-contrast text, "experimental" [C] | Colour correction [S] | NOT FOUND |
| LG webOS [C] | None | NOT FOUND | NOT FOUND | High Contrast | Grayscale, invert | NOT FOUND |
| Samsung Tizen [C] | NOT FOUND | NOT FOUND | Zoom menu and text; magnification to 200% | High Contrast makes menus opaque | Grayscale, invert, SeeColors | NOT FOUND |
| Roku [C] | Theme packs (colour, background, screensaver, sounds) | — | None | NOT FOUND | NOT FOUND | NOT FOUND |
| Xbox [C] | Light, Dark, scheduled by time or sunrise | System colours or custom | NOT FOUND | High contrast | Three kinds | NOT FOUND |
| PlayStation 5 [C] | NOT FOUND | NOT FOUND | Text size, bold | High Contrast | With intensity | Yes |
| Steam Big Picture [C] | NOT FOUND | NOT FOUND | UI scaling | High Contrast | SteamOS only [S] | Yes |

Pages: [tvOS](https://support.apple.com/en-us/guide/tv/atvb46af4f11/tvos), [Android TV](https://support.google.com/androidtv/answer/6123320), [Google TV](https://support.google.com/googletv/answer/10070337), [LG](https://www.lg.com/us/support/help-library/lg-tv-how-to-adjust-the-grayscale-feature--20153258853854), [Samsung](https://www.samsung.com/us/support/answer/ANS10005236/), [Roku](https://support.roku.com/article/208756858), [Xbox](https://www.xbox.com/en-us/community/for-everyone/accessibility?xr=shellnav), [PS5](https://www.playstation.com/en-us/support/hardware/ps5-accessibility-settings/), [Steam](https://steamcommunity.com/groups/SteamClientBeta/announcements/detail/545612548924244050).

### TV colour range
- Full range: 0 is black, 255 white. Limited: 16 black, 235 white [C] ([kernel](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/drm_connector.c)). TVs expect limited on HDMI video modes [S] ([HDMI 1.4a](https://lists.freedesktop.org/archives/intel-gfx-bugs/2018-February/088420.html)).
- A mismatch: full sent to a TV expecting limited crushes dark greys to black; limited sent to a full TV turns black dark grey [C] ([Sony](https://www.sony.ca/en/electronics/support/articles/00013709)).
- Intel (i915, xe) and AMD: the kernel's "Broadcast RGB" setting, Automatic, Full or Limited. Intel's Automatic picks limited on HDMI video modes; AMD's Automatic is full [C] ([intel_hdmi.c](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/i915/display/intel_hdmi.c), [AMD patch](https://www.mail-archive.com/amd-gfx@lists.freedesktop.org/msg117199.html)). YCbCr output is always limited [C].
- NVIDIA's own driver: an X11 option only; nothing found under Wayland [C] ([README](https://download.nvidia.com/XFree86/Linux-x86_64/580.65.06/README/xconfigoptions.html)) [S] ([KDE forum](https://discuss.kde.org/t/use-hdmi-limited-colour-range-and-ycbcr444-on-wayland/41344)).
- labwc's output-management protocol has no colour-range setting [C] ([compositor and shell](compositor-and-shell.md)).

### OLED burn-in
LG, Samsung and Sony all warn that fixed logos and menus can mark an OLED for good, and all shift pixels, dim fixed logos and refresh the panel [C]. Samsung's own screensaver starts after 2 minutes of one still image [C]. None names clocks. Pages: [LG](https://www.lg.com/hk_en/tv/oled-tv/oled-reliability/), [Samsung](https://www.samsung.com/hk_en/support/tv-audio-video/how-to-troubleshoot-burn-in-or-image-retention-on-your-samsung-oled-tv/), [Sony](https://www.sony.co.in/electronics/support/articles/00173479).

### UI white in HDR
ITU BT.2408 puts graphics white at 203 nits [C] ([BT.2408-9](https://www.itu.int/dms_pub/itu-r/opb/rep/R-REP-BT.2408-9-2026-PDF-E.pdf)). GNOME's mutter defaults to 203 [C] ([MR 3886](https://gitlab.gnome.org/GNOME/mutter/-/merge_requests/3886)). KWin's code starts at 200 [C] ([backendoutput.h](https://github.com/KDE/kwin/blob/master/src/core/backendoutput.h)); a KWin developer says new outputs default to 500 [S] ([bug 494134](https://bugs.kde.org/show_bug.cgi?id=494134)).

### The lead's visual references (2026-11-25 and 11-26)
From 11 reference screenshots and the round 1 and 2 mockups on a private claude.ai design canvas.

The lead likes:
- Six app tiles per row, wide, with room for logo and text; one row by default, the next row peeking in with no heading.
- Controls and the clock at the top right.
- Showing the signed-in profile by its picture.
- A spare profile picker (YouTube's, Apple TV's), Guest on it, "Edit" under the highlighted profile (press Down), its own background.
- A Disney+-style picture picker: rows of round pictures by group.
- Blur, see-through panels, slick human-scale animation.
- Menu items with roomy spacing, an icon beside each label, a shadow only on the edge facing into the screen; Steam Big Picture's side menu.
- A Settings background that fades into the screen.
- Weather and other widgets above the rows as a possible future, not core.

The lead dislikes:
- A navigation rail on the left, a big hero banner (reads as an ad), category tabs along the top.
- Brand logos and "Add account" on the profile picker.
- A menu floating in space; Settings opening a new column per sub-menu.
- A black button-hint bar along the bottom.
- The volume overlay along the top edge (a hard no); the right-edge version is a development stand-in only.

### Default tile colour and art sources
- Flathub asks apps to declare light and dark brand colours (`<branding>` in AppStream) for use behind the icon [C] ([guidelines](https://docs.flathub.org/docs/for-app-authors/metainfo-guidelines/quality-guidelines)). It comes with installed apps: no new connection.
- A web app's manifest can list icons and a theme colour [C] ([MDN](https://developer.mozilla.org/en-US/docs/Web/Manifest)).
- SteamGridDB has community banners, logos and icons; each user needs a free account and API key [S] ([wiki](https://github.com/360900/tinkergame/wiki/SteamGridDB)). No general source of wide TV banners for Linux apps was found.

## What we chose
- Text sizes, safe margins, motion, focus and the contrast test: [design doc, Theme and controls](../design.md#theme-and-controls).
- Burn-in protection and the screensaver: [design doc, Overlays](../design.md#overlays).
- Colour range and HDR white: [design doc, Settings app](../design.md#settings-app).
- The rules screens follow: [UI guide](../ui-guide.md).
- Accessibility: [Heavy accessibility in 2.0.0](../decisions/0019-heavy-accessibility-in-2-0.md).

## Still to test
On a real TV from a sofa: text sizes, safe margins, colour range on each graphics maker. Not now (the lead, 2026-12-07): UI white in HDR. Open choices: [questions and tasks](../questions-and-tasks.md) (TV colour range, app tile art, volume overlay).
