# Development environment

*Set up 2026-11-22. Hearth is developed on the lead's own machine, inside a Fedora 45 container, and tried on real hardware on the OptiPlex. This page says how to use both and what guards the repo.*

## The box: `hearth-f45`

A [distrobox](https://distrobox.it/) is a container that feels like a second Linux install: it shares your user, your home folder, your screen and the network, but has its own system and packages. Hearth's is a clean Fedora 45, the same base the OS image uses, with only the packages listed in [tools/dev/distrobox.ini](../tools/dev/distrobox.ini).

| Task | Command (on the host) |
|---|---|
| Create it | `distrobox assemble create --file tools/dev/distrobox.ini` |
| Enter it | `distrobox enter hearth-f45` |
| Run one command in it | `distrobox enter hearth-f45 -- labwc --version` |
| Rebuild it from scratch | `distrobox assemble create --replace --file tools/dev/distrobox.ini` |
| Remove it | `distrobox assemble rm --file tools/dev/distrobox.ini` |

- **Its own home folder:** `~/.local/share/distrobox-homes/hearth-f45`. Firefox profiles and config files made inside the box land there, not in your real home. Your real home is still mounted, so the repo is at the same path inside and out.
- **Process limit:** the host's podman (4.9) can't start a box with distrobox's default "no process limit", so every program in it fails to start. The manifest sets a fixed limit of 8192 instead.

### What's in it

| Group | Packages | Version |
|---|---|---|
| Compositor under test | labwc, plus wlrctl (switch windows from the command line), wlr-randr, wayland-info, wtype, wev, foot (a terminal) | labwc 0.20.2 |
| Shell toolkit | Qt 6 (base, QML, Wayland, SVG, shader tools, Qt tools), layer-shell-qt (turns a Qt window into an overlay), wlr-protocols-devel (the window-switching protocol's definition) | Qt 6.11.2, layer-shell-qt 6.8.3 |
| Building | cmake, ninja, gcc-c++, pkgconf, git | cmake 4.3.0 |
| Checkers | qmllint and qmlformat (from Qt), clang-tidy and clang-format (clang-tools-extra), gitleaks (secret scanner). ShellCheck (shell scripts) and clazy (Qt-specific C++ checks) installed by the lead, 2026-11-26 | clang-tools-extra 23.1.5, gitleaks 8.30.1, ShellCheck 0.11.0, clazy 1.17 |
| Apps the tests run against | Firefox; Stevia (a ready-made on-screen keyboard that doesn't run on labwc; Hearth's keyboard borrows its two protocol files) | Firefox 160.0, Stevia 0.57.0 |
| Building OS images | mkosi (approved 2026-11-22; pinned to Fedora 45's build). Installing it prints a harmless grub warning: grub can't find a real disk inside a container | mkosi 26 |
| Product code (approved 2026-11-24) | kf6-ki18n-devel, libxkbcommon-devel, qrencode-devel, hunspell-devel, hunspell-en-US | KI18n 6.32.0, libxkbcommon 1.13.1, qrencode 4.1.1, hunspell 1.7.6 |
| Faster builds (installed by the lead, 2026-11-25) | ccache (keeps compiled files), mold (a fast linker). Used by `tools/dev/check` since 2026-11-25 and by break-on-purpose runs | ccache 4.13.6, mold 2.41.0 |
| Milestone 1 tests (installed by the lead, 2026-11-25) | wayland-protocols-devel (the idle and blur protocols' definitions), dbus-daemon (a private message bus for notification tests), gtk4-devel-tools (gtk4-widget-factory, a GTK4 app with text boxes), SDL3-devel (for a small SDL text-box app of our own) | wayland-protocols 1.50, dbus 1.16.4, GTK 4.24.2, SDL 3.4.20 |
| Compositor blur (installed by the lead, 2026-11-26) | kf6-kwindowsystem-devel: KDE's KWindowSystem asks the compositor for blur behind the menu and keyboard (`ext-background-effect-v1`) | KWindowSystem 6.32.0 |
| Hearth's fonts | atkinson-hyperlegible-next-fonts, google-noto-sans-vf-fonts | 2.100, 20260601 |
| Firewall test (installed by Claude, 2026-12-10, for the network rules) | nftables: `tests/image/firewall.sh` loads the image's firewall in a private network namespace and sends it real packets, with no admin rights | nftables 1.1.6 |
| Basics the container image lacks | Mesa graphics drivers, Fedora's core sans fonts | |

Not in the box yet: Xwayland (the layer for old X11 apps; Firefox runs natively on Wayland).

### Running labwc

- **Headless, no window** (confirmed working, used for the [compositor and shell](learnings/compositor-and-shell.md)):

  ```sh
  WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 labwc -S wayland-info
  ```

- **In a window on your desktop:** `tools/dev/session`, after a build, opens labwc as a window with a whole Hearth session inside ([shell.md](shell.md)). labwc opens as an X11 window because `DISPLAY` is set and no Wayland session is.

Borrowed files: two Wayland protocol definitions from Stevia v0.57.0 (input-method v2, virtual-keyboard v1), in `src/keyboard/protocol/`, pinned by checksum in `src/keyboard/CMakeLists.txt` (approved by the lead, 2026-11-22).

### Reading Wayland messages

When the on-screen keyboard, app switching, an overlay or the screensaver misbehaves, the question is usually what the shell, labwc and the app said to each other. Those are Wayland messages, and there are two ways to read them.

- **Built in, nothing to install:** start any Wayland program with `WAYLAND_DEBUG=1` and it prints every message it sends and receives to its error output (`client` or `server` instead of `1` picks one side) [C] ([wayland-debug readme](https://github.com/wmww/wayland-debug/blob/fa01b14bb667dea1434c8c1b7fa4adf0f0320b8a/readme.md#pipefile-modes)). Example: `WAYLAND_DEBUG=1 foot 2> foot-wayland.log`.
- **Easier to read: [wayland-debug](https://github.com/wmww/wayland-debug)**, a Python command-line tool (MIT licence; last change 2026-10-23) that turns that output into a list you can filter, and can pause a program when a chosen message arrives [C] ([readme](https://github.com/wmww/wayland-debug/blob/fa01b14bb667dea1434c8c1b7fa4adf0f0320b8a/readme.md)). **Not installed anywhere yet**, and installing it needs the lead's OK. Fedora 45 has no package (checked in `hearth-f45`, 2026-12-10) [C]. Upstream offers a snap or a copy of the code, run as `./main.py`.
  - Read a saved log, showing only the app's text-box messages: `wayland-debug -l foot-wayland.log -f 'zwp_text_input_v3'`. The keyboard's own side is in `hearth-keyboard`'s log: filter on `zwp_input_method_v2, zwp_virtual_keyboard_v1`. For app switching, filter the shell's log on `zwlr_foreign_toplevel_handle_v1`.
  - Read live: `WAYLAND_DEBUG=1 program 2>&1 | wayland-debug -p`.
  - Limits: reading a log can't tell connections apart when one program opens more than one. Its run mode (`-r`) works around that with a patched libwayland, and its pause mode needs a debug build of libwayland. The snap carries both; a copy of the code has to build one (`resources/get-libwayland.sh`) [C].

## The hardware box: the OptiPlex

*Set up 2026-12-05, at the lead's request.* The OptiPlex (its hardware: [test boxes](learnings/hardware.md)) starts either of two systems from its one 500 GB hard disk (the lead, 2026-12-17): plain Fedora 45 with the same packages as `hearth-f45`, to build, run VMs and try the shell from a build of the repo on a real screen, and installed Hearth in the disk's last 64 GiB, to test the image, updates and recovery on real hardware. Fedora starts by default. Hearth builds are installed from the Fedora side, either fresh or keeping Hearth's data, picked at each install ([issue #142](https://github.com/inklikeurine/hearth/issues/142)). Day-to-day image tests run in a VM on Fedora; the box starts Hearth itself only for checks a VM can't make (video decoding, HDMI, the remote, speed). Secure Boot is off, as Hearth's images aren't signed. Installing through Hearth's own install page isn't used on this box: it erases the whole drive, Fedora with it; a dev-only option for it waits until it's needed.

Planned (the lead, 2026-12-19): the OptiPlex becomes a dev station as well. It builds VMs and reaches Hearth boxes over SSH, so its own install provides a public key too. Development images with SSH on need two public keys: the OptiPlex's and the one from the lead's Linux Mint dev station.

### Fedora

Installed again on 2026-12-18 from the stick below, with the disk laid out for Hearth. The rest isn't set up again yet ([issue #142](https://github.com/inklikeurine/hearth/issues/142)): the packages beyond the minimal set, the code in `~/hearth`, and the login and session on the screen. Their rows below say what to put back.

| | |
|---|---|
| Reach it | `ssh hearth-dev` from the lead's machine (a `~/.ssh/config` entry: `hearth-dev.local`, user `dev`, a key just for this box) |
| Network | An Ethernet cable straight to the lead's machine, which shares its internet (NetworkManager's "shared" mode: the box gets a `10.42.0.x` address). It isn't on the home network |
| Account | `dev`, an administrator; admin commands need no password (the lead, 2026-12-05). The password is the lead's; it isn't written here |
| System | Fedora 45, minimal set ("Fedora Custom Operating System"), SELinux enforcing; SSH and mDNS on. Packages: everything in [tools/dev/distrobox.ini](../tools/dev/distrobox.ini) (Firefox 161 on 2026-12-05), plus `libva-utils` (`vainfo`, lists what the GPU decodes) |
| Disk | The boot partition (EFI, 1 GiB), `/boot` (ext4, 1 GiB), then btrfs with `/` and `/home`; the last 64 GiB is left for Hearth. Fedora's partitions other than the EFI one have the plain "Linux data" type, because Hearth finds its own partitions by type: one typed as a system partition would be taken for Hearth's, and a Hearth factory reset would erase it. The EFI partition is 1 GiB because that's the size Hearth's partition rules ask for |
| Reinstall | A USB stick that installs with no questions: Fedora 45's network installer with an answer file (kickstart) built in. It erases the whole drive, Hearth's part too, lays it out as above and switches the box off; take the stick out before switching it on. The files that build it are on the lead's machine, outside the repo, in `~/.local/share/hearth-dev-box/`: the answer file, `build-iso.sh` (puts the answer file in Fedora's signed installer image, in a Fedora 45 container), `vm-test.sh` (installs from the stick image in a VM and prints the disk layout) and `write-stick.sh` (writes the stick, run with `sudo`; it refuses any drive but the 7.4 GB stick). The layout above is what it left on the OptiPlex [T, 2026-12-18]: Fedora's btrfs is 400 GiB, 64 GiB is free |
| The code | Copied from the lead's clone with `rsync` (the build folder left out) to `~/hearth`, and built there with `tools/dev/check`'s CMake settings. `tools/dev/check` itself only runs inside `hearth-f45` |
| On the screen | The box logs `dev` in on its screen (the first console) by itself, and that login starts the `--dev` session from `~/hearth`'s build, as `tools/dev/session` does on the lead's machine (`~/bin/hearth-tv`; log in `~/.local/state/hearth-tv.log`). When Hearth quits, a text console is left. Start it again: `ssh hearth-dev sudo systemctl restart getty@tty1` |

Speed: a build from scratch takes about 2 minutes (10 jobs); the drive is a hard disk, so first starts are slow.

The tests on the box: all 21 pass (2026-12-07).

### Installed Hearth

| | |
|---|---|
| Install | From the Fedora side, into the disk's last 64 GiB: fresh (Hearth's partitions written again from a build, so the next start is a first start) or keeping Hearth's data (a new system copy written into the spare slot, as an update does). Not built yet ([issue #142](https://github.com/inklikeurine/hearth/issues/142)). Until it is, Hearth can't be installed beside Fedora |
| Reach it | As root over SSH, with the same key as the Fedora setup: `ssh -i ~/.ssh/hearth-dev_ed25519 root@hearth.local` (or its `10.42.0.x` address). Until development images have SSH built in ([issue #51](https://github.com/inklikeurine/hearth/issues/51)), a boot add-on switches SSH on and passes the key's public half as a credential; it sits in the box's `loader/addons/`, as the installer doesn't copy add-ons from the stick. It's built on the lead's machine with `ukify build --stub=/usr/lib/systemd/boot/efi/addonx64.efi.stub --cmdline='systemd.wants=sshd.service systemd.set_credential_binary=ssh.authorized_keys.root:BASE64-OF-THE-PUBLIC-KEY-LINE'` |
| Updates | From the lead's machine over the cable: `tools/dev/image split RAW` for a CI image (a local build keeps its update files already), then `tools/dev/image serve 10.42.0.1`, and on the box Settings > Updates > Update server `http://10.42.0.1:8008/`, then Check for updates now. Clear the field afterwards: with no server answering, the box warns after a week (`HEARTH-UPDATE-002`). `--broken` builds test the rollback |
| Switching | Fedora starts by default, so any restart of Hearth, an update's included, comes back to Fedora. Hearth gets its own entry in the firmware's boot list and is started once from Fedora with `efibootmgr --bootnext`. Not built yet: it comes with the install command |

## Building and checking

`tools/dev/check`, from the repo, builds Hearth in the box and runs every check: the tests, qmllint, qmlformat, clang-tidy, clazy (Qt-specific C++ checks, level 1), clang-format, ShellCheck, the doc check, the Claude guard's cases and gitleaks. It prints PASS or FAIL for each (SKIP for ShellCheck in a box that doesn't have it yet). Run it once before each push; a push that changes only docs and `.md` files skips it, since the commit hook's doc check and gitleaks cover those (the lead, 2026-12-12). `tools/dev/check --fix` also reformats the code.

`tools/dev/check --staged` runs only the fast checks, on the files staged for a commit: clang-format, qmlformat, ShellCheck, the doc check, and the guard's cases when the guard changed. The pre-commit hook runs it, about 1.5 s (2026-11-26). It reads files as they are on disk, which differs from what's staged only when part of a file was staged.

The doc check, `tools/dev/check-docs`, checks that every link between repo files points at a file that exists (web links aren't checked; that needs the network). It also checks that decision records are named `NNNN-short-name.md` and that no number is used twice, counting deleted records. It found four links to replaced decision records on its first run (2026-11-26).

`tools/dev/check --quick` is for while you work: clang-tidy reads only the C++ files changed since the last commit, plus those that include a changed header. A change that breaks an unchanged file through a header elsewhere shows up only in the full check.

Both use 6 of the 12 cores at low priority, so the desktop stays usable, and build with ccache and mold. Times on 2026-11-25, nothing changed: full check about 2 min 45 s (6 min before: clang-tidy went from 275 s on one core to about 50 s on six), quick check about 90 s, nearly all of it tests. The QML tests draw with OpenGL (Mesa's software renderer, so no graphics card is needed), because Qt's own software renderer can't draw the panels' blur. They run inside a labwc with no screen (`tests/qml/in-labwc.sh`): Qt's `offscreen` platform gets OpenGL only through an X display, so without a desktop to borrow they couldn't draw. The session test keeps Qt's software renderer, so its pictures show panels solid. A build from scratch takes about 15 s once ccache holds the files; the first build after a change to the compiler settings takes about 2 minutes.

`build/tests/gallery/hearth-gallery` (in the box) shows every control in a window; add `high-contrast` for that theme. `build/src/shell/hearth-shell` is the shell itself: the home screen in a window, reading its settings from the box's `~/.config/hearth/shell.ini`.

`tools/dev/session` opens a whole session in a window: labwc with the shell inside, apps and remote keys included. It leaves your desktop's systemd alone.

`tools/dev/mutate BREAKS.json` breaks the code on purpose, one change at a time, in a copy outside the repo, and says whether the tests notice each one. Its builds use ccache, mold, no optimising and uncompiled QML, and build only the tests each break needs: about 5 seconds a break against 11 with a normal build (two breaks, 2026-11-25; the first run builds the copy once, about 90 seconds).

`tests/session/run.sh build` runs the session with no screen and checks it with key presses (part of `tools/dev/check`, about 48 seconds on 2026-11-25, up from 15 as the keyboard parts were added). Add a folder name to save pictures of the screen at each step. A step that fails for a reason with its own issue is written `known ISSUE ...` instead of `check ...`: it prints KNOWN and doesn't fail the test, and fails it once it passes, so it's made a `check` again. It can't reach your desktop: it has its own runtime folder, settings and apps, and its own private message bus, named in `HEARTH_TEST_BUS`, for the notification tests. The usual bus addresses point where nothing answers.

## Image builds for development

The lead's calls (2026-11-25) for development builds of the OS image:
- Incremental builds (`Incremental=yes`): mkosi keeps the tree after the packages are installed, and later builds reuse it while the package list stays the same. Its cache check isn't perfect, so a changed package list gets `-ff`, which builds the cache again ([mkosi manual](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)).
- Agreed (the lead, 2026-12-13): the first build of each day (by UTC) reads Fedora's package lists again and builds mkosi's cached tree again (`--cache-only=never` and a second `--force`; reading the lists alone keeps the cached tree), so Fedora's updates reach development images. Packages already downloaded aren't downloaded again. `build/image/refreshed` holds the day of the last refresh.
- Development VMs start with `mkosi vm`, which shares `build/` into the VM (`RuntimeTrees=`), so shell changes run without rebuilding the image.
- Image builds and VMs stay at 4 cores and the lowest CPU and disk priority, so the desktop stays usable.

`tools/dev/image build VERSION`, inside the dev box, builds the image from `src/image` into `build/image/out`, compiling Hearth inside the build. On a machine whose kernel has no SELinux, such as the lead's Linux Mint PC, the rootless dev box can't write the image's SELinux labels and the build stops; there `tools/dev/image-docker build VERSION [--broken]` runs it as root in a Fedora 45 Docker container, as CI does. The container is removed when the build ends, and mkosi's scratch folder is a Docker volume removed with it; if the command was killed, `tools/dev/image-docker stop` removes both. Each build keeps its update files in `build/image/releases`; `tools/dev/image serve` offers them as an update server to test VMs (port 8008, which a VM reaches as `10.0.2.2`; SELinux lets the updater reach HTTP ports such as 8008, not any port). `tools/dev/image build VERSION --broken` makes a version that never reaches the home screen, for testing rollback: greetd is masked on its kernel command line. `tools/dev/image vm` starts the last build with `mkosi vm`, on a disk grown to 20 GB (`RuntimeSize=`). It boots the way the USB stick does, into the install page, which finds no drive: the VM has only the image. Testing an install needs a blank second disk, and the stick taken out after turning off; that's done by hand for now. mkosi's scratch folder goes in `~/.cache/hearth/image-work`: mkosi refuses one inside the sources. It runs without admin rights. `tools/dev/image boot-test` starts the last build in a VM with no screen, booting Hearth rather than the installer (it changes the boot menu on a copy of the disk), and passes once the home screen shows (`/run/hearth/home-shown`) with no service failed; after 6 minutes without it, it fails and prints the end of the log. `tools/dev/image update-test` starts the build before the last the same way (each build keeps the one before it whole in `build/image/before`), offers the last as an update, installs it with Hearth's updater, restarts, and passes once the new version shows the home screen, is marked good, finds nothing newer and has no failed service; it takes about 4 minutes on the OptiPlex and CI doesn't run it. Both keep the VM's disk in `build/image`, as `/tmp` may be in memory and too small for an update. `tools/dev/image split RAW` makes the update files from a built disk, such as a CI build's, whose artifact is only the whole disk. `tools/dev/image serve ADDRESS` listens on that address instead of only for VMs, for a real box on this machine's cable. `tools/dev/image pack` makes the last build's release files in `build/image/packed`: the whole disk as `.raw.xz` for USB sticks, the update files with `/usr` and its verity data as `.xz`, the package list, and `SHA256SUMS`. `HEARTH_UPDATE_URL=ADDRESS tools/dev/image build VERSION` builds an image that looks for updates at ADDRESS. A tag such as `v0.1.0` on GitHub runs `.github/workflows/release.yml`: it builds that version looking for updates in the latest release, boot-tests it, packs it and publishes the files as the tag's release. Run by hand with a version, it makes a draft release instead, which only the repo's collaborators see. CI runs both on GitHub (`.github/workflows/ci.yml`), together with `tools/dev/check` in a Fedora 45 container with the dev box's packages, and once a day when Fedora has a Firefox no build has had. A change to docs alone starts no run, and the image is built only when something that goes into it changed ([design doc, CI](design.md#ci)). In its Fedora setup the OptiPlex builds and boot-tests too (it has mkosi, QEMU and the UEFI firmware).

## Repo guards

Set up by Claude on 2026-11-22, at the lead's request to make the repo safe for code. The lead reviews them.

### Git hooks (`.githooks/`, for everyone who commits)

Turn them on once per clone: `git config core.hooksPath .githooks` (done in the lead's clone).

| Hook | Refuses |
|---|---|
| `pre-commit` | Spike code (`spikes/`) on any branch but `spikes`; anything shaped like a secret (private keys, GitHub, AWS, Slack, Google, Anthropic and OpenAI-style tokens); your git email address or home-folder path in added lines. It also runs gitleaks, found on the path or inside `hearth-f45`, and the fast checks (`tools/dev/check --staged`) when the box is there |
| `pre-push` | Pushing the `spikes` branch anywhere; deleting `main` on GitHub; rewriting `main`'s history (a force push) |

Tested 2026-11-22 in a throwaway clone: each refusal fired, normal commits and pushes went through.

### Claude Code limits (`.claude/settings.json`, for AI sessions)

- A guard script ([.claude/hooks/git-guard.py](../.claude/hooks/git-guard.py)) runs before every shell command Claude makes:
  - Blocks force pushes, deleting branches on GitHub, pushing many branches at once (`--all`, `--mirror`, `--prune`), pushing, deleting, renaming or resetting `spikes`, skipping hooks (`--no-verify`, `commit -n`), pointing git's hooks anywhere but `.githooks`, and deleting `.git`.
  - Lets `git push origin main` (with or without `-q`) through without asking (the lead, 2026-12-02): it can only add commits, since force pushes are blocked here and by `pre-push`.
  - Asks the lead before any other push; before git commands that throw away work (`reset --hard`, `clean -f`, checking out or restoring files over changes, `stash drop`, `branch -D`); before GitHub commands that publish or change something (pull requests, releases, repo settings, secrets, and API calls that write); and before shell commands that write to `.githooks/`, `.claude/settings*.json`, `.claude/hooks/` or `.git/config`.
  - It splits a command into words the way a shell does, so it finds git behind `git -C <folder>`, `bash -c '…'`, `$(…)` and heredocs fed to a shell, and it doesn't read a commit message's text as flags. It catches mistakes, not someone set on dodging it: a command run through a variable (`G=git; $G push`) gets past, and the git hooks are the backstop.
  - If the guard itself breaks, it asks rather than lets the command through.
  - Its cases are in [git-guard-cases.txt](../.claude/hooks/git-guard-cases.txt): 161 commands with the answer each must get, run by `tools/dev/check`. Add one whenever the guard changes or lets something through. It replaced the first guard, `git-guard.sh`, on 2026-11-26, after `git -C . push --force`, `bash -c "git push -f"` and `git branch -D spikes` were found to get through it, and a commit message containing `-n` was blocked.
- Blocked outright: the GitHub connector's tools that write a file, push several files, delete files or merge straight on GitHub, which would skip the git hooks entirely. Creating a branch or pull request through it asks first.
- Asks first: any edit to `.githooks/` or `.claude/`, so the guards can't be loosened without the lead.
- Blocked: reading `.env`, `.pem` and `.key` files in the repo.

### On GitHub

Set up by Claude on 2026-12-12, from the lead's choices ([design doc, Repo and code checks](design.md#repo-and-code-checks)).

- A ruleset named `main` on the default branch refuses force pushes and deleting the branch, for everyone; no one can skip it. Direct pushes are allowed. It's under Settings → Rules → Rulesets.
- Secret scanning and push protection are on: GitHub refuses a push holding a known kind of token, and lists any it finds under Security.
- CodeQL ([.github/workflows/codeql.yml](../.github/workflows/codeql.yml)) scans the C++ and the workflow files when they change, and once a week. Findings show under Security → Code scanning; Claude reads them with `gh api repos/inklikeurine/hearth/code-scanning/alerts`.
- CI: [.github/workflows/ci.yml](../.github/workflows/ci.yml), described under [image builds](#image-builds-for-development).

## Spike code

Spikes are throwaway tests that answer one question. Their code lives on the local `spikes` branch, which is never pushed (agreed 2026-11-22). Results and every other documentation change are committed on `main` (the lead, 2026-11-22), then `main` is merged into `spikes` so the spike branch stays current. Until that day, documentation had been committed on `spikes` by mistake; fourteen commits were copied to `main`.

```sh
git switch spikes          # work on spike code
git switch -               # back to the branch you came from
```

`spikes` starts from `main` as it was on 2026-11-22. It has no copy anywhere else, so a lost disk loses it; that's the accepted cost.
