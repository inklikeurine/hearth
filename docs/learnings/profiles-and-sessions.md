# Profiles, sessions and keyring

How a profile's session starts and ends, why a PIN isn't a Unix password, how users are created on a read-only system, how polkit grants rights, how the secret store unlocks with no prompt, and how AdGuard Home tells profiles apart. Tags: [C] primary source read, [T] tested, [S] secondary source, [M] memory.

## What we know

### Starting a session with greetd [C, greetd 0.10.3 source and man pages]
- The greeter (the profile picker) runs as the `greeter` user from `[default_session]`, without a password check. It sends `create_session` with the user name, answers the password prompts, then `start_session` with the command to run; the session starts once the greeter exits ([greetd-ipc](https://git.sr.ht/~kennylevinsen/greetd/tree/master/item/man/greetd-ipc-7.scd)).
- A root worker does the PAM check, `setsid` and terminal setup, opens the PAM session, then forks: the child drops to the user and runs `/bin/sh -c "exec <command>"`; the parent closes the PAM session when it ends.
- `[initial_session]` logs one user in with no password check, once per boot (a runfile, `/run/greetd.run`, stops repeats) ([greetd(5)](https://git.sr.ht/~kennylevinsen/greetd/tree/master/item/man/greetd-5.scd)).
- greetd never calls logind itself: it sets `XDG_SEAT=seat0` and `XDG_VTNR`, and `pam_systemd` registers the session. The compositor then claims the screen and input through logind's `TakeControl()` and `TakeDevice()` ([logind](https://www.freedesktop.org/software/systemd/man/latest/org.freedesktop.login1.html)). Sound and other `uaccess` devices follow the active session's user.
- Fedora 45's greetd login config includes `system-auth`, which loads `pam_systemd` [T, dev box]; greetd sessions register with logind [T, test image].

### Ending a session [C, systemd man pages]
- `loginctl terminate-user` ends all of one user's sessions and processes ([loginctl](https://www.freedesktop.org/software/systemd/man/latest/loginctl.html)). In a VM it ended Firefox, a Flatpak and a detached program in 0.6 seconds [T].
- `KillUserProcesses=` kills a session's processes at logout; upstream's default is yes, but it's set at build time ([logind.conf](https://www.freedesktop.org/software/systemd/man/latest/logind.conf.html)). Fedora 45 has it off [T, dev box], so a logout alone can leave programs running.
- Each user's own systemd (`user@UID.service`) stays `UserStopDelaySec=` (10 s) after the last session; programs it started can outlive the session. `loginctl enable-linger` keeps it running.

### PINs as Unix passwords [C]
- Fedora has no PIN login; a request for one was closed [S] ([bug](https://bugzilla.redhat.com/show_bug.cgi?id=1271831)).
- New passwords are hashed with yescrypt (`$y$` in `/etc/shadow`).
- libpwquality's `minlen` defaults to 8 and can't go below 6, so a user can't set a 4-digit PIN as their own password; root can, with a warning ([pwquality.conf](https://man.archlinux.org/man/pwquality.conf.5.en)).
- With faillock on, 3 wrong tries lock the account for 600 seconds (man-page defaults) ([faillock.conf](https://man.archlinux.org/man/faillock.conf.5.en)).

### Creating and deleting users [C]
- `useradd` and `userdel` write only to `/etc/passwd`, `/etc/shadow`, `/etc/group`, `/etc/gshadow` and `/home` ([useradd](https://man.archlinux.org/man/useradd.8.en)); both work with `/usr` read-only [T, test image].
- `userdel` refuses while the user has running processes; `-r` removes the home folder ([userdel](https://man.archlinux.org/man/userdel.8.en)).
- systemd-homed makes regular users with portable, optionally encrypted homes; with LUKS2 nobody can read a home without the user's password ([homectl](https://www.freedesktop.org/software/systemd/man/latest/homectl.html)). On Fedora 45, `homectl` is in `systemd-udev`; Fedora enables the service since 41 with its PAM feature off [S].
- `systemd-sysusers` makes system users only; `userdbctl` only inspects.

### polkit [C]
- Rules are JavaScript files in `/etc/polkit-1/rules.d` and `/usr/share/polkit-1/rules.d`, run in file-name order; `polkit.addRule()` decides, `polkit.addAdminRule()` picks who counts as admin ([polkit(8)](https://polkit.pages.freedesktop.org/polkit/polkit.8.html)). Fedora 45 ships polkit 127.
- Example: members of group `admin` manage users with no password:
  ```js
  polkit.addRule(function(action, subject) {
      if (action.id == "org.freedesktop.accounts.user-administration" &&
          subject.isInGroup("admin")) {
          return polkit.Result.YES;
      }
  });
  ```
- A system service asks with `CheckAuthorization` on `org.freedesktop.PolicyKit1` (`/org/freedesktop/PolicyKit1/Authority`), passing the subject (process, session or bus name), the action ID and flags; `AllowUserInteraction` lets polkit prompt ([Authority](https://polkit.pages.freedesktop.org/polkit/eggdbus-interface-org.freedesktop.PolicyKit1.Authority.html)).

### The secret store
| | oo7 | gnome-keyring | KeePassXC |
|---|---|---|---|
| Unlocks with no prompt | Yes: the daemon's unit imports the `oo7.keyring-encryption-password` credential [C, source] | Only with an empty password, stored unencrypted | No clean way |
| Flatpak secret portal | `oo7-portal`, which keeps each app's key in the default keyring; its `.portal` file says `UseIn=gnome`, so `portals.conf` must name it [C] | Yes, `UseIn=gnome;sway` [S] | No |
| RAM | oo7-daemon 8.9 MB, peak 10.4 MB [S, one sample] | Small C daemon [M] | Full Qt app [M] |
| Upkeep | Very active; Fedora 45's default Secret Service provider, 0.7.0 beta ([change](https://fedoraproject.org/wiki/Changes/oo7_Secrets_Service_Provider)) | Being replaced in Fedora | Active |

- oo7-daemon's unit sets `PrivateNetwork=yes` [C]. oo7-portal's unit has `Requisite=graphical-session.target` [C]. Only one program can own `org.freedesktop.secrets`.
- A random password sealed with `systemd-creds` stops someone who gets only the keyring file. With a TPM2 it also stops someone reading the disk in another machine; `systemd-creds` picks TPM2 when present and binds to no PCRs by default [C] ([systemd-creds](https://www.freedesktop.org/software/systemd/man/latest/systemd-creds.html)). Without one, the host key sits on the same disk. Nothing stops another OS booted on the same box, or any program running as that user.
- User credentials need systemd 258+; systemd 262 pins TPM2 credentials so older systemd can't open them [C]. A TPM cleared by a firmware reset makes the sealed password unreadable.
- With no desktop, a locked keyring has no prompter, so apps' logins fail or hang [C, source].
- Firefox keeps logins in its own profile (`logins.json`, `key4.db`), not the Secret Service [S].
- In a VM, the oo7 keyring opened with no prompt from the sealed password [T].
- Sources: [oo7 daemon](https://github.com/linux-credentials/oo7/blob/main/server/README.md), [secret portal](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.Secret.html).

### AdGuard Home and profiles [C]
- AdGuard Home tells clients apart by IP, range, MAC (only as DHCP server) or a ClientID (encrypted DNS only) ([clients](https://github.com/adguardteam/adguardhome/wiki/Clients)).
- Per client: filtering on or off, safe search per engine (Google, YouTube, Bing, DuckDuckGo, Ecosia, Yandex, Pixabay), blocked services with a weekly schedule, parental filter, safe browsing, upstreams ([configuration](https://github.com/AdguardTeam/AdGuardHome/wiki/Configuration)). Filter lists are global; per-client blocking uses custom rules with `$client`, such as `||example.org^$client='Kid'`.
- Firefox's DNS over HTTPS accepts only `https` addresses ([TRR](https://wiki.mozilla.org/Trusted_Recursive_Resolver)), so a per-profile ClientID in Firefox needs a trusted certificate and covers Firefox only.
- nftables matches a user's packets with `meta skuid` and can redirect them in a NAT output chain ([metainformation](https://wiki.nftables.org/wiki-nftables/index.php/Matching_packet_metainformation)). Per-profile clients through nftables work, Flatpak apps included [T, test image].
- Its control API (`/control/...`) listens on `http.address`, which can be loopback only; `users: []` turns its login off; no Unix socket [C]. A restricted user's session can reach a loopback API, so the login stays on with only Hearth's service holding it, or nftables limits the port to that service's user.
- Without systemd-resolved, AdGuard's own lookups skip a profile's rules [T].
- Blocky is lighter (about 30–50 MB) but has no safe search [M].

## What we chose
- [One Unix user per profile](../decisions/0002-one-unix-user-per-profile.md), [Standard and restricted users, and PINs](../decisions/0025-user-types-and-pins.md), [Guest user](../decisions/0026-guest-user.md), [Boot shows the profile picker](../decisions/0004-boot-shows-profile-picker.md), [Secret store: oo7](../decisions/0001-keyring-oo7.md).
- The profiles service and DNS filter: [design doc, Profiles](../design.md#7-profiles).

## Still to test
In a VM, with a software TPM that can be cleared or left out: oo7 after a cleared TPM, and on a box with no TPM; a reboot after an update keeping every keyring. Whether apps' logins hang when a keyring stays locked.
