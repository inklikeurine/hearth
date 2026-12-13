# Network and privacy

What the base system and Firefox connect to and how each is switched off, kinds of connection, what listens on the network, supply-chain risk, and how to record a box's traffic. Tags: [C] primary source read, [T] tested, [S] secondary source, [M] memory. Read 2026-11-19; host names tagged [M] need checking before they go in any allowlist.

The first allowlist draft (2026-11-19) drifted into per-app audits, which the lead said isn't the goal ("User decided, not me. Stop focusing on individual apps."). Only its platform-level findings are kept here; the per-app rows are gone. Redoing it at platform level is an open row in [questions and tasks](../questions-and-tasks.md).

## What we know

### What the base system connects to
- Almost every outgoing connection has an off switch or can be left out of the image. Three can't reach zero: DNS to some upstream, a clock source (secure websites fail with a wrong clock), and the OS update host (which can be a mirror).
- Defaults that would bypass AdGuard Home unless set: systemd-resolved's built-in fallback DNS servers (Cloudflare, Google, Quad9; empty `FallbackDNS=` turns them off) [C], and Firefox's DNS-over-HTTPS rollout [C].
- NetworkManager's connectivity check fetches `http://fedoraproject.org/static/hotspot.txt` every 300 s, only if `NetworkManager-config-connectivity-fedora` is installed [C] ([config](https://github.com/NetworkManager/NetworkManager/blob/main/contrib/fedora/rpm/20-connectivity-fedora.conf)); `[connectivity] enabled=false` turns it off [M].
- Time: systemd-timesyncd has Google's NTP servers compiled in [C]; chrony uses Fedora's pool [M]. Which one Fedora 45 ships by default: unconfirmed.
- systemd-sysupdate reaches only the host named in its `.transfer` files and checks `SHA256SUMS` [C] ([sysupdate.d](https://www.freedesktop.org/software/systemd/man/latest/sysupdate.d.html)).
- dnf and rpm-ostree send a "countme" flag to Fedora's mirror lists (`countme=0` turns it off) [C]; Hearth's box has no dnf.
- fwupd fetches firmware metadata from `cdn.fwupd.org`; upstream's default is on; `Enabled=false` in `/etc/fwupd/remotes.d/lvfs.conf` turns it off [C] ([fwupd](https://github.com/fwupd/fwupd)).
- Flatpak sends a `Flatpak-Os-Info: os-id;version;arch` header to its remotes; `report-os-info=false` turns it off [C].
- AdGuard Home fetches its filter lists every 24 h from `adguardteam.github.io` (list 1 on, list 2 off), uses Cloudflare DNS over HTTPS upstream with bootstrap `1.0.0.1`, `1.1.1.1` and their IPv6 pair, and checks `static.adtidy.org` for new versions; its Safe Browsing and parental lookups go to `family.adguard-dns.com` [C, `internal/home/config.go`] ([AdGuard Home](https://github.com/AdguardTeam/AdGuardHome)).
- Qt and KDE Frameworks' networking code has no hard-coded URLs; `QNetworkInformation` reads NetworkManager over D-Bus [C].

### What Firefox connects to [C, mozilla-central `firefox.js`, `Policies.sys.mjs` and the policy schema]
The `Preferences` policy accepts only prefs starting `browser.`, `network.`, `dom.`, `media.`, `extensions.`, `app.update.` and a few others; not `services.settings.*` or `toolkit.telemetry.*`.

| What | Where to | Default | How to turn it off |
|---|---|---|---|
| Remote Settings (blocklists, certificate data) | `firefox.settings.services.mozilla.com` [M] | On | Policy `DisableRemoteSettingsAndAcceptSecurityConsequences` (Firefox 153+) or `MOZ_REMOTE_SETTINGS_DISABLED=1` |
| Telemetry, health report | `incoming.telemetry.mozilla.org` [M] | On in Mozilla's builds | Policy `DisableTelemetry` |
| Studies | Through Remote Settings | On | Policy `DisableFirefoxStudies` |
| Region lookup | `location.services.mozilla.com/v1/country` | On | `browser.region.update.enabled=false` |
| Wi-Fi login page check (captive portal) | `firefox-portal-detection.com` over plain HTTP | On | Policy `CaptivePortal: false` |
| Safe Browsing | `safebrowsing.googleapis.com` | On | No policy; `browser.safebrowsing.*` prefs (exact names [M]) |
| Web push | `push.services.mozilla.com` [M], only when a site subscribes | Pref on | `dom.push.enabled=false` |
| DNS over HTTPS | Cloudflare, switched on by a rollout; canary `use-application-dns.net` | Rollout can switch it on | Policy `DNSOverHTTPS {Enabled:false, Locked:true}`; a user value in `network.trr.mode` also stops the rollout |
| Add-on updates | `versioncheck.addons.mozilla.org` | On | Policy `ExtensionUpdate: false` |
| Firefox updates | Mozilla's update server | On | Policy `DisableAppUpdate` |
| DRM and codec modules | `aus5.mozilla.org/update/3/GMP/…`, then vendors [M] | When needed | Policy `EncryptedMediaExtensions {Enabled:false}` |
| OCSP certificate checks | Each certificate authority [M] | Unconfirmed | `security.OCSP.enabled=0` |
| Accounts, Suggest, New Tab, search suggestions, prefetch, AI features | [M] | On | Policies `DisableFirefoxAccounts`, `FirefoxSuggest`, `FirefoxHome`, `SearchSuggestEnabled`, `NetworkPrediction`, `GenerativeAI` |

Telemetry code stays in the binary; policy only silences it.

uBlock Origin updates its default lists (uBlock filters, EasyList, EasyPrivacy, URLhaus, Peter Lowe's) from `cdn.jsdelivr.net`, `ublockorigin.github.io` and others, `autoUpdate: true` by default; it reads managed `userSettings`, so `autoUpdate: false` should work there, untested [C] ([uBlock](https://github.com/gorhill/uBlock), `assets/assets.json`, `storage.js`).

### Wi-Fi login pages (captive portals)
Hotel, café and shared Wi-Fi often block the internet until you accept terms on a web page. NetworkManager and Firefox each check for one by fetching a small test page from a third party over plain HTTP. On a living-room box it matters mostly for travel or shared Wi-Fi. NetworkManager's check is on, for the status row's "No internet"; Firefox's is off ([design doc](../design.md#local-only)).

### Kinds of connection (Claude's proposal, 2026-11-19, except where marked)
| Kind | Examples | Default | User can |
|---|---|---|---|
| A. Needed to work | Time sync, DNS | On | Point at their own servers |
| B. Updates | OS image, Flatpak apps, web-app definitions | On | Pause, delay, use a mirror, turn off with a warning |
| C. Home network only | Phone, casting, mDNS name (`hearth.local`), SSH in developer mode | Phone on; SSH off | Turn each off; the firewall keeps these off the internet |
| D. What you open | YouTube, Jellyfin, apps the user installs (allowed to connect, limited by Flatpak's own network permission: agreed 2026-11-22), DRM download for paid streaming | When used | Their choice |
| Never | Telemetry, analytics, automatic crash uploads | — | — |

Enforcement proposed with it: each Hearth service runs under systemd rules listing the addresses it may reach; an egress test in CI fails the build on any connection not on a reviewed allowlist; the allowlist is a repo file only the lead approves. The first allowlist is generated from Hearth's dependencies (agreed, 2026-11-19).

### What listens
Proposed by Claude; the lead agreed the defaults and reach on 2026-12-07 ([design doc](../design.md#network-and-permission-rules)). The last column says what the image has now.

| What | Default | Reach | Limits | In the image |
|---|---|---|---|---|
| Phone pairing (KDE Connect, ports 1714–1764) | On after pairing | Home network only | Refuse old-protocol devices ([phone](phone.md)) | Not yet (2.0.0); the firewall keeps its ports shut |
| mDNS (`hearth.local`, casting discovery) | On | Home network only | | Avahi, port 5353 [T] |
| SSH | Off | Home network only | Developer mode; keys only | Off; when started, port 22 and keys only [T] |
| DNS filter | On | This box only | Sharing it with the home network is opt-in | AdGuard Home on `127.0.0.1` and `::1`, port 53; its control page on `127.0.0.1:3000`, root only; port 53 stays shut to the network [T] |
| Bluetooth | On if present | The room | Discoverable only while the pairing page is open | No Bluetooth package yet: the pairing page comes with the Bluetooth settings |
| Firefox | When used | The internet | The biggest risk: one profile per app, its sandbox, fast updates | |
| USB | — | The room | Out of scope beyond Secure Boot and the read-only system | |

### The firewall [T]
- `/usr/lib/hearth/firewall.nft`, loaded by `hearth-firewall.service` before any network comes up. Nothing from the network gets in unless it answers something the box sent, or it comes from the home network to a port that's open right now. IPv6's router and neighbour messages and DHCP's answers get in too.
- The home network means private and link-local addresses: `10.0.0.0/8`, `172.16.0.0/12`, `192.168.0.0/16`, `169.254.0.0/16`, `fc00::/7`, `fe80::/10`. Two limits: a hotel or café network uses private addresses too, so its other guests count as home; and a home device reaching the box from a public IPv6 address doesn't count, so it has to use IPv4, a link-local address or `hearth.local`.
- Ports open only while their service runs: each service's unit has a drop-in that adds its port on start and takes it away on stop (SSH 22 over TCP, mDNS 5353 over UDP). A port that isn't open gets no answer at all, not even a refusal.
- SSH's drop-in turns off password, keyboard-interactive and Kerberos logins on sshd's command line, which wins over anything in `/etc/ssh`. A password attempt is told only `publickey` remains.
- The box is called `hearth` until someone names it: `DEFAULT_HOSTNAME=` in `/usr/lib/os-release`, which systemd uses when `/etc/hostname` is missing. Avahi publishes it as `hearth.local`; a second box on the same network gets a number added by Avahi [M].
- Tested two ways. `tests/image/firewall.sh` loads the ruleset in a private network namespace (no admin rights needed) with a virtual cable to a second namespace that has a home address and a public one, and sends real TCP and UDP over IPv4 and IPv6. In a VM, 2026-12-10: only sshd (started for the test) and Avahi listened on the network; from a home address on a second cable both answered, from a public address neither did; stopping sshd emptied its port.
- Avahi needs a few seconds to start answering on a network that has just appeared, and answers from the network card's first address.
- Avahi 0.9~rc2 reads the box's name only when it starts: after a rename it kept answering as the old name. Its D-Bus call for a new name is refused to everyone but root and the `avahi` group [C, `avahi-dbus.conf` in the image]. Hearth restarts it whenever `/etc/hostname` changes (`hearth-box-name.path`); in a VM, 2026-12-10, a rename from Settings was answered as the new name at once.

### What the built-in user may do [T]
In a VM, 2026-12-10, `pkcheck` for each of the 159 polkit actions against the shell's process (user `hearth`, active local session, no extra groups). Allowed without a password:
- Power: power off, restart, suspend, hibernate, holding off sleep and shutdown, restarting into the boot menu or firmware setup (logind).
- Network: switch networking and Wi-Fi on and off, connect, scan, share, and change connections that belong to the user (NetworkManager). Connections for the whole box (`settings.modify.system`) need a Hearth rule: `50-hearth-settings.rules` gives them to the `hearth-admin` group.
- Flatpak: update apps and runtimes, install runtimes, change remotes. Installing an app needs a Hearth rule, which the admin PIN may guard.
- Running sandboxes and mounting images through systemd's helpers, which exist for unprivileged use; registering containers (machined).
- Systemd's update service: checking for and installing the newest version. Hearth refuses this to everyone but root (`40-hearth-updates.rules`), since it would skip Hearth's updater and its list of versions that failed. With the rule in place, `pkcheck` refuses every `org.freedesktop.sysupdate1` action.
- Not allowed: starting or stopping system services, setting the time zone, language or box name. Hearth's settings rule (`50-hearth-settings.rules`) gives the `hearth-admin` group, which the built-in user is in, the time zone, language and box name, and starting Hearth's own settings services (`hearth-settings@CHANGE.service`) and its updater, nothing else ([design doc](../design.md#settings-app)).
- Allowing the box's name allows more than the name: hostnamed's `set-static-hostname` implies `set-hostname` and `set-machine-info` (its pretty name, icon, chassis and location) [C, `org.freedesktop.hostname1.policy`; T, `pkcheck` in a VM, 2026-12-10].

### NetworkManager from the Network page [T]
In a VM, 2026-12-10 and 2026-12-11, with simulated Wi-Fi: the kernel's `mac80211_hwsim` module, which Fedora keeps in `kernel-modules-internal` (not in the image), made three radios. Two ran `wpa_supplicant` as access points (`mode=2` in its config; it takes a few seconds to report `AP-ENABLED`), one with WPA2 and a password, one open. Moving each access point's radio into a network namespace of its own (`iw phy PHY set netns name NAME`) hides it from NetworkManager and keeps its traffic off the box's firewall; `dnsmasq` there (copied in from Fedora's package, run as root since the image has no `dnsmasq` user) gave out addresses.
- `GetDevices` lists every Wi-Fi card, including ones NetworkManager doesn't manage (`Managed` false). A join has to name the card whose scan saw the network: naming another one fails at once with "The access point … was not in the scan list".
- A connection added with no `permissions` list belongs to the whole box and is saved in `/etc/NetworkManager/system-connections`.
- A wrong password fails the join; deleting the new connection then leaves nothing saved.
- The card's state changes arrive as `PropertiesChanged` on `org.freedesktop.NetworkManager.Device` (and as its own `StateChanged`): 110 leaving, 30 disconnected, 40 to 90 joining, 100 joined, 120 failed.
- A join reaches 100 (joined) only once the network gives the box an address: with no address server, it stays in "joining". With one, the page showed "Connected to …" about two seconds after the password was sent. How long NetworkManager waits before calling a network with no address server failed: not measured.
- `RequestScan` returns before the scan ends; the access points it finds appear later. A page that reads the list straight away can find it empty. A scan has ended when the card's `LastScan` property changes, sent as `PropertiesChanged` on `org.freedesktop.NetworkManager.Device.Wireless` [C] ([NetworkManager D-Bus API](https://networkmanager.dev/docs/api/latest/gdbus-org.freedesktop.NetworkManager.Device.Wireless.html)); the Network page reads the list again then. Seen in the VM: a network that came up after the last scan appeared on its own a few seconds after the page opened.

### Supply chain
- A box that installs the newest release from a GitHub repo automatically installs a bad release on every box within a week if that account is taken over or a bad change slips in. Mozilla's signing doesn't stop it: unlisted signing is automatic, not human-reviewed [C] ([Firefox and web apps](firefox-and-web-apps.md)).
- Pinned versions and checksums mean a new version reaches boxes only through a release the lead approves. Two-factor login is on for the lead's GitHub (2026-11-22).

### Web content
A bad page in one app can't see another app's logins with one Firefox profile per app. Malicious ads are a common attack route, which uBlock Origin blocks [M].

### Recording a box's traffic (untested sketch)
DNS logs alone miss connections to raw IP addresses (AdGuard's `1.1.1.1` bootstrap, resolved's fallback DNS, NTP), so record both.
1. Boot the image in a VM on a private bridge (`br-hearth`); the host answers DHCP and DNS and forwards nothing.
2. Log every DNS question, answered or not:
   ```
   dnsmasq --no-daemon --interface=br-hearth --bind-interfaces --no-resolv \
     --log-queries --log-facility=/tmp/hearth-dns.log \
     --dhcp-range=192.168.100.10,192.168.100.50
   ```
3. Log every new outgoing connection, raw IPs included:
   ```
   nft add table inet hearthtest
   nft add chain inet hearthtest fwd '{ type filter hook forward priority 0; policy drop; }'
   nft add rule inet hearthtest fwd ct state new log prefix \"HEARTH-EGRESS \" counter
   tcpdump -ni br-hearth -w egress.pcap 'not (udp port 67 or udp port 68)'
   ```
4. From a fresh boot each: first boot and 30 minutes idle; 25 hours idle (move the clock forward for daily timers); each web app opened; an update check; each opt-in feature on.
5. Compare the names and IPs seen against the allowlist; fail on anything not in it.

## What we chose
- The local-only rule, network defaults (AdGuard Home's own defaults, the base image's time source) and security rules: [design doc, Rules for every part](../design.md#local-only).
- Firefox's connections are allowed, not locked down heavily; Remote Settings stays on (the lead, 2026-11-19: "We can allow firefox through. We want to trust apps (mostly). This needs to be seamless for the end-user."). [Firefox in the OS image](../decisions/0011-firefox-in-the-os-image.md).
- Safe Browsing off (the lead, 2026-11-19, confirmed 2026-12-12).
- NetworkManager's connectivity check on, every 5 minutes (the lead, 2026-12-13); Firefox's Wi-Fi login page check off (the lead, 2026-12-12).
- Moonlight's calls at every launch: "it's fine" (the lead, 2026-11-19).
- An AdGuard settings screen in Hearth "would be nice" (the lead, 2026-11-19); not scheduled.

## Still to test
Everything tagged [M] needs a real boot with traffic recorded, which the egress test does before alpha: Fedora 45's time service, its resolved fallback setting, whether the connectivity package is installed, fwupd's Fedora default, Flathub's hosts, Firefox's startup traffic in kiosk mode, OCSP's default, uBlock's managed `autoUpdate`. Open rows: [questions and tasks](../questions-and-tasks.md).
