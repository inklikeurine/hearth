# Parental controls: malcontent

What malcontent is, which of its parts fit Hearth's profiles, screen-time keeper and parental-control screens, and what Fedora 45 ships. Tags: [C] primary source read (malcontent 0.14.0's source code, Fedora 45's package data and source packages, Hearth's image manifest), [T] tested, [S] secondary source, [M] memory.

malcontent is freedesktop.org's parental-controls project, used by GNOME ([repository](https://gitlab.freedesktop.org/pwithnall/malcontent), link taken from its README). Read from a source copy of its `main` branch whose program code is the same as the 0.14.0 release; only translations, man pages and the services' system-call lists differ.

## What we know

### What it is [C]
- It stores per-user rules, and every program that gives access to content is expected to check them and refuse. It isn't a hard security boundary; its README says a "sufficiently technically advanced user may always work around" it.
- Rules live in `/var/lib/AccountsService/users/<name>`, readable only by accountsservice, a system service that keeps per-user account settings. Programs read and write them through accountsservice over D-Bus. polkit decides who may read or change them.
- "All the library APIs are currently unstable and are likely to change wildly" (README). 0.14.0 is the first release with screen time and web filtering.
- Licence: the libraries are LGPL-2.1-or-later, the control app GPL-2.0-or-later. Both can be used in a GPL-3.0-or-later project.
- The source tree has no AI contribution policy, so under Hearth's ground rules any change stays in our repo.

### What Fedora 45 ships [C, Fedora 45 repositories, 2026-12-10]
- malcontent 0.14.0-8 in updates (0.14.0-7 at release), split into `malcontent` (the screen-time and web-filter services), `malcontent-libs`, `malcontent-pam`, `malcontent-control` (the GTK app), `malcontent-tools` (the `malcontent-client` command).
- Fedora's one patch adds `@signal` to the services' system-call lists, so they stop when systemd asks; without it they ignore the stop request until they time out. malcontent's `main` already has the same change.
- Fedora's Flatpak needs `libmalcontent-0.so.0`, and `malcontent-libs` needs accountsservice. So Hearth's image already has `malcontent-libs` 0.14.0-8, `accountsservice` and `accountsservice-libs` 26.27.3-2 (manifest of image 0.1.0, built 2026-12-10), but not the `malcontent` services.
- Fedora builds accountsservice with `admin_group=wheel`: members of `wheel` are its administrators.

### The parts and how they fit [C]

| Part | What it does | Fit for Hearth |
|---|---|---|
| Screen-time service (`malcontent-timerd`) | Keeps each user's usage in a file only it can read (`/var/lib/malcontent-timerd/<name>.gvdb`); works out bedtime and the daily limit; answers how long until the session must end; passes on requests for more time. D-Bus activated, exits when idle, tightly sandboxed (no network, no home folders) | The counting, storage and time maths for the screen-time keeper |
| App filter | Per user: blocked or allowed apps by Flatpak ID, program path or file type; maximum age ratings (OARS, the age-rating labels in Flatpak app data) for installing; whether the user may install apps | Flatpak checks it itself when an app starts, so a blocked app stays blocked when started outside Hearth's shell. It can't name one Firefox web app, only Firefox as a whole |
| Login check (`pam_malcontent`, a PAM module: code that runs during login) | Refuses login outside the allowed hours and tells logind when to end the session | Bedtime only; see Screen time below |
| Web filter (`malcontent-webd` and an NSS module, `libnss_malcontent`) | Per-user block lists and safe search, applied when a program looks up a website's name | Overlaps the DNS filter (AdGuard Home with per-profile firewall rules, [profiles and sessions](profiles-and-sessions.md#adguard-home-and-profiles-c)) |
| Control app (`malcontent-control`) | GTK 4 and libadwaita settings window | Hearth draws its own screens in Qt |
| Extension agent (`malcontent-timer-extension-agent`) | Approves a request for more time with a polkit password prompt in the child's session | Asks for a parent's Unix password; Hearth uses the admin PIN, which Hearth checks itself |

### Who counts as a parent [C]
- Every account accountsservice calls an administrator (on Fedora, a `wheel` member) is a parent; every other non-system account is a child; all of them are one family (`libmalcontent/user.c`, marked as a stopgap in the code). On Fedora, `wheel` members can also use `sudo` [M].
- The `privileged_group` build option only changes which group's members may read anyone's rules without a prompt (`com.endlessm.ParentalControls.rules`).
- Reading a user's usage (`org.freedesktop.MalcontentTimer1.Parent.QueryUsage`) is refused to root and to system users, and allowed only to that user or a parent (`libmalcontent-timer/parent-timer-service.c`). A Hearth system service can't read it directly.

### Screen time [C]
- Rules per user: a daily window (bedtime), a daily limit, or both, and one active extension. The same window and limit apply every day.
- The session reports its own usage: the program in the child's session sends time spans with `RecordUsage`; a user can only add records for themselves. GNOME's shell does this every so often; the gap between reports is how much time a child could gain by killing the session at the right moment (`docs/screen-time.md`).
- `GetEstimatedTimes` returns when the current session must end and when the next may start, counting today's recorded usage. The `EstimatedTimesChanged` signal says when that changes.
- Usage per app is stored, but limits are for the whole session only.
- Nothing in malcontent ends a session at the daily limit; the session's own program does (GNOME's shell). At login, the PAM module counts today's usage as zero (`pam/pam_malcontent.c`, marked FIXME), so it enforces bedtime but gives a child who has used up the daily limit the full limit again. A login screen that wants the daily limit enforced at login asks the screen-time service.
- Requests for more time: the child's program calls `RequestExtension`; the service passes it to whichever one program owns the agent's D-Bus name; the agent answers with a signal, which may take minutes. Replacing the agent means owning `org.freedesktop.MalcontentTimer1.ExtensionAgent` and implementing its interface.
- Root is always let in by the PAM module.

### App filter [C]
- Checks exist for a Flatpak app, a program path, a desktop entry and a file type (`libmalcontent/app-filter.c`). Apps not installed aren't covered by the block list; apps already installed aren't covered by the age ratings.
- Flatpak links malcontent's library and checks the filter when an app starts [C for the link]; the error the README shows is "Running app/… is not allowed by the policy set by your administrator". What Flatpak does when accountsservice isn't running wasn't checked [M: it treats that as no rules].

### Web filter [C]
- The NSS module reads `/var/lib/malcontent-nss/filter-lists/<name>`, a compiled list per user, and either blocks a name, points it at a safe version (safe search), or passes it on. It always blocks `use-application-dns.net`, which tells Firefox to turn off its own DNS over HTTPS.
- `malcontent` has to be added to the `hosts:` line of `/etc/nsswitch.conf` by hand, and into every Flatpak runtime's own copy, or Flatpak apps skip it (`docs/system-integration.md`, `docs/web-filtering.md`).
- Programs that look up names themselves, not through the system's lookup, aren't filtered; the design doc lists a firewall backstop as future work.
- Filter lists come from outside over HTTPS, with no signature, refreshed by a timer.

## What we chose

Nothing yet; it's an open question in [questions and tasks](../questions-and-tasks.md).

Claude's proposal, ranked:
1. Use Fedora's package unchanged for the screen-time service and the app filter. Hearth writes its own extension agent (the admin PIN), usage reporting from the shell, the warnings, ending the session, and every screen. Skip the web filter, the control app and the polkit agent. The activity summary reads usage some other way (below).
2. The same, plus our own build with a one-line patch letting Hearth's service read usage. Means building the package in the image build and redoing it on every Fedora update.
3. Hearth's own screen-time keeper, no malcontent services. The app filter is there anyway through Flatpak.
4. A fork: turned down by Claude; about 45,000 lines of C and GTK to maintain for changes that sit where malcontent expects them.

Hard to undo later: rules kept through accountsservice would have to be moved if Hearth stops using it.

Ways for the activity summary to read usage without a patch (Claude's, untested): a root helper that asks as the child's own user; or Hearth keeps its own daily totals alongside.

## Still to test
In a VM (none needs real hardware):
- With an app filter set through `malcontent-client`, `flatpak run` refuses a blocked app; with accountsservice stopped, Flatpak still starts apps.
- The screen-time service started on demand in Hearth's image: memory use, and whether its sandbox works under Hearth's SELinux settings.
- The PAM module with greetd: a login outside bedtime is refused, and the session ends on time.
- accountsservice's memory use, now that it's in the image.
