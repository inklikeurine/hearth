# OS image, updates and install

What a mkosi-built Fedora 45 image does in a VM, how systemd's update and install tools work and are changing, boot assessment, recovery, UEFI at the hardware floor, writing the USB stick, and fetching AdGuard Home. Tags: [C] primary source read, [T] tested in a VM (mkosi image of Fedora 45, systemd 262.1, kernel 7.3.4, UEFI and a virtual TPM, 2026-11-24) or in the dev box, [S] secondary source, [M] memory, [U] unconfirmed.

## What we know

### The image [T]
- Boots on UEFI in 11–13 seconds in the VM. `/usr` is read-only and verified (dm-verity); the second slot and the data partition are made on first boot. 1.9 GB on disk.
- A minimal Fedora image lacks two packages Hearth needs: `systemd-pam` (without it sessions never reach logind) and `systemd-container` (holds the updater's downloader).
- mkosi: `UnifiedKernelImages=unsigned` until Secure Boot; `UnifiedKernelImageFormat=` must be set so the boot file's name matches what the updater looks for.
- `/etc` is copied from the image once, on first boot; later images can't change it.
- `/var/spool/mail` and `/var/lib/greetd` don't exist in the image; `tmpfiles.d` makes them.
- SELinux ran in log-only mode.
- Hearth's own recipe (`src/image`), version 0.1.0, 2026-12-08: built in about 7 minutes on the OptiPlex, 6.1 GB disk (2.1 GB used). In a VM, greetd started Hearth's session for the built-in user and the home screen showed.
- The built disk has no free space. First boot needs about 9 GB more for the second `/usr` slot and the data partition; without it `systemd-repart` fails and the boot waits for a root partition that never appears. Test VMs get `RuntimeSize=20G`; a real install puts the image on a bigger disk.
- mkosi refuses a workspace folder inside the build sources (`BuildSources=`), so it can't live under `build/`.
- With `Incremental=yes`, mkosi re-reads the distribution's package lists only when a cached image is out of date (`CacheOnly=auto`), so later builds keep the packages of the first one until the package list changes or the cache is removed (`-ff`) [C] ([mkosi manual](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)). On 2026-12-13 the OptiPlex's images had Qt 6.11.2 while Fedora had 6.12.1 [T]. CI builds from nothing each time. `--cache-only=never` reads the lists again but keeps the cached image, so its packages stay as they were; a second `--force` drops it too, and the next build had Qt 6.12.1, in about 9 minutes against 3.5 for a cached build [T]. `tools/dev/image` does both on the first build of each day.
- mkosi: `ExtraTrees=` copies a folder into the image after packages are installed; build scripts have no network unless `WithNetwork=` is set; `Incremental=yes` reuses the installed tree while the package list stays the same [C] ([mkosi manual](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)).
- A build script named `mkosi.build` runs with the build machine's own programs, not the image's: the image and its build packages (`BuildPackages=`) are mounted beside it at `/buildroot`. Named `mkosi.build.chroot`, it runs inside the image with them [C] ([mkosi manual](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)). As `mkosi.build`, Hearth compiled against the build machine's cmake and Qt, and in a clean container it found no cmake [T].
- mkosi in a docker or podman container, as root: its scratch folder can't be on the container's own overlay storage (its build overlay won't mount there), and its cached trees must be in the same mount as its scratch folder, as it moves them [T].

### SELinux [T]
Fedora 45's targeted policy, in VMs of Hearth's image, 2026-12-13.
- systemd-repart labels nothing it makes, so a new data partition (`/etc`, `/var`, `/home`, and the root's own `/lib64` and `/tmp`) starts unlabelled, after a factory reset too. Under enforcing, confined programs then can't even load their libraries: journald exited at once, five times, and was given up on; the firewall (`libnftables.so.1: Permission denied`) and `systemd-network-generator` failed; PID 1 couldn't make `/tmp`.
- `restorecon -R -F -x /`, once the policy is loaded, labels the whole partition in under a second. Hearth runs it on the partition's first start (`hearth-relabel.service`), ordered before journald and `/tmp`. Ordered only before `sysinit.target`, it raced journald: of two first starts under enforcing, it won one and lost the other.
- A folder made under an unlabelled one gets the wrong label, so the relabel makes `/var/lib/hearth` first: made after it, `/var/lib` came out `var_t` and `systemd-random-seed` was refused.
- A service whose program is in `/usr/lib` runs as `init_t`, which may not connect to HTTPS (AdGuard Home's upstream). From `/usr/libexec` (`bin_t`) it runs as `unconfined_service_t`, which may.
- Fedora's policy doesn't let the updater's downloader (`systemd-pull`, `systemd_importd_t`) write the boot file to the boot partition (`dosfs_t`) or the new `/usr` to the disk (`fixed_disk_device_t`). Hearth adds those rules in `hearth.cil`, built into the image's policy by `semodule` at build time; the update then ran under enforcing with no denials.
- systemd's own update and reset helpers run as `init_t`, which Fedora's policy doesn't let rename or delete files on the boot partition or create EFI variables. Under enforcing, `systemd-bless-boot` couldn't mark a good start (so three restarts would have rolled a good update back), `systemd-sysupdate` couldn't delete the oldest boot file to make room for a third version, and `systemd-factory-reset request` couldn't ask for a reset. `hearth.cil` allows those three. The reset itself, and deleting the request afterwards, happen in the initrd before the policy loads.
- A service's own script and the programs it runs from `/usr/bin` (`mv`, `cp`) run as `unconfined_service_t`, not `init_t`; `systemd-run -p SELinuxContext=` doesn't change that for them. To test what `init_t` may do, run a systemd program labelled `init_exec_t`.
- After each start under enforcing, PID 1 logs one `getattr` refused on a kernel netlink socket; nothing failed with it.
- A build on a machine with SELinux on labels the image's files through that machine's kernel, which refuses any type its own policy doesn't know. On the OptiPlex (policy 45.23) building an image with 45.28, `setfiles` couldn't label `systemd-clonesetup-generator` as `systemd_clonesetup_generator_exec_t` ("Invalid argument"), so it was left `unlabeled_t` and systemd was denied running it [T]. `tools/dev/image build` warns when the machine's policy is older than the image's. mkosi says the same: unprivileged, setfiles can't set labels the host's policy lacks [C] ([mkosi](https://github.com/systemd/mkosi/blob/main/mkosi/resources/man/mkosi.1.md)).
- On a machine whose kernel has no SELinux (Linux Mint), an unprivileged build can't write any label: `setfiles` gets "Operation not permitted" for every file, and `mkosi.finalize`'s own `setfiles` stops the build [T, 2026-12-17]. As root in a privileged Fedora container, as CI builds, every label was written [T]. `tools/dev/image-docker` builds that way.
- mkosi labels the files before it runs the finalize scripts [C] (same page, execution flow). A file a finalize script writes anew (`sed -i`) keeps no label when the build machine has no SELinux: CI's images (Ubuntu) had `/usr/lib/os-release` unlabeled, which agetty and hostnamed were denied reading [T]. Changes to files go in `mkosi.postinst.chroot`, before the labels; `boot-test` lists files in `/usr` with no label.
- The downloader may only reach ports labelled `http_port_t`: 80, 81, 443, 488, 8008, 8009, 8443 and 9000. 8765 is `lirc_port_t` and was refused. An update server on any other port would be refused too.
- The box has no SELinux module store (it's in `/var/lib/selinux`, which isn't copied), so `semodule` can't list or change modules on the box; the policy is fixed in the image.
- `/etc/selinux` is a link to `/usr/lib/hearth/selinux`, so a new image's policy reaches boxes that are already installed, unlike the rest of `/etc` ([issue #28](https://github.com/inklikeurine/hearth/issues/28)). The link needs `/etc`'s own label (`etc_t`): with the SELinux settings' label, chrony, sshd's key maker, polkit and others were refused the link.
- `systemd-clonesetup-generator` stays unlabelled: Fedora's file list names a type its compiled policy lacks. Under enforcing it doesn't run, which Hearth doesn't need.
- `ausearch` isn't in the image; denials are in the journal: `journalctl -b | grep avc:`.

### Updates and rollback
- Version 1 to 2 installed into the other slot in 40 seconds. A deliberately broken version 3 failed three boots in about 90 seconds and the box went back to version 2 by itself, data kept [T].
- On the OptiPlex (laptop hard disk, update server on the lead's PC over a direct gigabit cable), 2026-12-17 [T]: 0.0.34 found 0.0.37 and installed it in 2 min 9 s; after a restart 0.0.37 showed the home screen and was marked good on its first try. A broken 0.0.40 (`--broken`) then failed three starts, each restarted 181 s after `hearth-boot-check.service` began waiting (`HEARTH_WAIT`, 180 s; the service's 5-minute timeout is only a ceiling), and 0.0.37 started by itself with `HEARTH-UPDATE-001`. About 11 minutes in all; 0.0.40 went into `/var/lib/hearth/bad-versions`.
- systemd counted a peak of 5.1 GB of memory for that update's `hearth-update.service`, on a box with 7.5 GiB [T]. The count includes the page cache the download goes through, which the kernel can drop [M]; whether a 4 GB box updates without trouble is unchecked.
- The boot file must be `Mode=0644`. systemd's own example uses `0444`, which sets the read-only flag on the boot partition, so the boot loader can't rename the file to count tries and rollback silently never happens [T, both ways].
- After a rollback, the updater still lists the bad version as "current" because it's the newest installed; the running version is in `/usr/lib/os-release` [T].
- Hearth's own update path in a VM, 2026-12-08 [T]: 0.1.0 found 0.2.0 and installed it in about 50 seconds (a 5 GB `/usr` over QEMU's network). With nobody pressing anything, the shell asked logind to restart 10 minutes after the session started. 0.2.0 showed the home screen 11 seconds into boot and was marked good. A broken 0.3.0 (greetd masked) failed the good-boot check three times, about 3 minutes each, and the box went back to 0.2.0 by itself and showed `HEARTH-UPDATE-001`. The data partition was made on the first boot only and kept through all seven boots.
- Installing 0.3.0 on 0.2.0 removed the 0.1.0 slot and boot file first: two versions at most, and never the running one (`InstancesMax=2`, `ProtectVersion=%A`) [T].
- `systemd-sysupdate check-new` prints the newest version it could install, or nothing [T]. In systemd 262 it lives at `/usr/lib/systemd/systemd-sysupdate`, in the `systemd-udev` package [T].
- mkosi rebuilds Hearth's image in about 2 minutes on the OptiPlex once its cache exists. It leaves older builds' split files in its output folder, because their names carry a checksum [T].
- mkosi refuses a scratch folder (`WorkspaceDirectory`) inside any build source, and `BuildSources=../..` makes the whole repo one [T]. A scratch folder on another mount works: mkosi can't rename the finished files into the output folder and copies them instead [T, 2026-12-17].
- systemd-boot keeps a try counter in each boot entry's file name (`+3-1`) and falls back when it runs out; `systemd-bless-boot.service` marks the entry good once `boot-complete.target` is reached. A unit ordered `Before=boot-complete.target` with `RequiredBy=boot-complete.target` holds the mark back, the pattern systemd's own walkthrough uses [C] ([boot assessment](https://github.com/systemd/systemd/blob/main/docs/AUTOMATIC_BOOT_ASSESSMENT.md)). It needs `FailureAction=reboot` so a failed boot restarts [T]. The counting is done by systemd-boot, a UEFI program [C].
- systemd 262 [C] ([NEWS](https://github.com/systemd/systemd/blob/v262/NEWS)):
  - `systemd-sysupdated`'s D-Bus API goes in systemd 263. Its Varlink replacement in 262 lists components and checks for new versions, but can't install yet.
  - `systemd-sysupdate` is experimental again, with "more breaking changes" to come, and moved out of the normal program path.
  - Its units are renamed `systemd-sysupdate-update.service` and `.timer`, with compatibility links.
  - Secrets sealed to a TPM are pinned to that TPM's own key; older systemd can't open them.
- sysupdate checks each downloaded `SHA256SUMS` against a detached `SHA256SUMS.gpg`, using `/usr/lib/systemd/import-pubring.pgp`; `Verify=` "should be left enabled, outside of test environments" [C] ([sysupdate.d](https://www.freedesktop.org/software/systemd/man/latest/sysupdate.d.html)). So signed updates need a long-lived GPG key whose public half ships in every image, and a box installed from an unsigned image has no key to check later signed ones [M].
- GitHub artifact attestations are signed claims about how a file was built, through Sigstore; they help only if someone verifies them, with `gh attestation verify` [C] ([attestations](https://docs.github.com/en/actions/concepts/security/artifact-attestations)).
- Signing wasn't tested: signature checking was off in the VM.
- sysupdate's downloader tells a compressed file by its first bytes, not its name, and unpacks it (`decompressor_detect` in [compress.c](https://github.com/systemd/systemd/blob/v262/src/basic/compress.c)); it follows HTTP redirects (`CURLOPT_FOLLOWLOCATION` in `curl_glue_make`, [curl-util.c](https://github.com/systemd/systemd/blob/v262/src/shared/curl-util.c)) [C]. A transfer file's `MatchPattern=` matches the name as written, so a `.xz` file needs a pattern ending in `.xz` [C] ([sysupdate.d](https://www.freedesktop.org/software/systemd/man/latest/sysupdate.d.html)), and a box finds only what its own version's patterns match [T].
- GitHub takes release files under 2 GiB each, with no limit per release [C] ([about releases](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases)). `/releases/latest/download/NAME` answers with two redirects, to the tag's file and then to `release-assets.githubusercontent.com` [T, curl 2026-12-13]. The latest release is "the most recent non-prerelease, non-draft release, sorted by the created_at attribute", the date of the release's commit, unless a release is made latest by hand [C] ([REST API, releases](https://docs.github.com/en/rest/releases/releases)).
- Sizes of 0.8.1 packed with `xz -6`: the whole disk 1.04 GB, `/usr` (erofs, 5 GB unpacked) 598 MB, its verity data 16 MB; the boot file stays 222 MB, as its kernel and initrd are already compressed [T].
- `systemd-sysupdate --definitions=DIR` reads its transfer files from DIR instead of `/usr/lib/sysupdate.d`; copies with another `Path=` sent it to another server [T, VM 2026-12-10].
- `check-new` exits with 1 both when the server can't be reached ("Could not connect to server") and when there's nothing new, which includes a newer version already installed and waiting for its restart [T, VM 2026-12-13] ([systemd 262's sysupdate.c](https://github.com/systemd/systemd/blob/v262/src/sysupdate/sysupdate.c)). With `--json=short` it prints `{"available":"VERSION"}` or `{"available":null}` once the server has answered, and nothing when it can't be reached [T].
- In a template unit, `%I` undoes systemd's escaping, turning each `-` back into `/`: `hearth-settings@updates-pause-week.service` passed `updates/pause/week`. `%i` passes the name as written [T].

### The installer
- `systemd-sysinstall` (systemd 261+) asks for a drive, checks its size, erases or uses free space, writes partitions from `/usr/lib/repart.sysinstall.d/`, runs `bootctl link` and `bootctl install`, and stores locale, keymap and time zone as credentials [C] ([man page](https://www.freedesktop.org/software/systemd/man/latest/systemd-sysinstall.html)). `--erase=yes --confirm=no` runs it unattended.
- systemd 262 adds a Varlink API, `io.systemd.SysInstall`, with `ListCandidateDevices` (size, fit, minimum size; leaves out the stick it booted from) and `Run` (with progress) [C][T]. Both ask polkit for an administrator's password [T].
- Its `fit` is worked out without erasing: a used drive comes back as `insufficient_free_space` ("the disk would fit, if emptied"), with a minimum that counts what's on it (516 GB for a 500 GB drive with Fedora on it). With `erase` only `disk_too_small` can't be installed on [C, `varlinkctl introspect`][T, the OptiPlex, 2026-12-16].
- The stick and the box it installed have the same partition IDs for `/usr` and its verity data, as both come from the image's hash. With the stick left in, whichever drive shows up first is used; when that's the stick, `systemd-repart` has no room on it for the data partition and the first start stops in emergency mode, before the network [T, a VM with the stick's copy on the faster drive]. With the hard disk first it starts as usual.
- It installed to a blank disk in 75 seconds with 118 progress messages, and the disk booted by itself [T].
- It writes `default hearth-*` in the boot loader's settings, which matches its own entry (`hearth-commit_1.2`) but not an update named `hearth_3.efi`: updates installed and were never booted. Removing the line fixed it [T].
- It keeps the kernel in `/boot/hearth/`, so the updater calls the installed version "incomplete" [T].
- It writes only the boot partition and the first `/usr` slot; the installed box's first boot adds the second slot and the data partition [T]. Hearth's install took about 40 seconds in a VM, 2026-12-09 [T].
- Each profile of a multi-profile boot file gets its own systemd-boot entry, `<file>@<profile ID>`, such as `hearth_0.1.0.efi@recovery`; `bootctl` writes `…@1.conf` for the second profile when it installs type 1 entries [T]. systemd-boot 262 lists every profile of every boot file in `EFI/Linux` and has no way to hide one [C] ([boot.c](https://github.com/systemd/systemd/blob/v262/src/boot/boot.c)), so the installer is a boot file of its own on the stick (`hearth-installer_VERSION.efi`, made by `mkosi.postoutput`).
- sysinstall copies the boot file it started from (`StubImageIdentifier`), unless `Run` is given `kernelImagePath` [C] ([sysinstall.c](https://github.com/systemd/systemd/blob/v262/src/sysinstall/sysinstall.c)). Hearth's install page passes the stick's `hearth_VERSION.efi`.
- sysinstall copies only the boot file: a boot add-on next to it on the stick (`hearth_VERSION.efi.extra.d/`, or `loader/addons/` for all boot files) doesn't reach the box [T, the OptiPlex, 2026-12-17]. An add-on copied into the installed box's `loader/addons/` applies to its boot entries, the installer's type 1 entry and later updates' boot files alike [T].
- Running from memory (`root=tmpfs`), `/etc` starts empty [T]. `systemd.mask=` doesn't reach the initrd: masking `systemd-repart` there takes `rd.systemd.mask=` [T].
- A service ordered before `systemd-sysusers` can't also wait for `local-fs.target`: that's a loop, and systemd breaks it by dropping a job, a different one from boot to boot [T]. Dropping `boot.automount` left the boot partition unmounted: the installer failed with "Unable to find UKI on ESP/XBOOTLDR partitions", and on an installed box `systemd-bless-boot` couldn't mark an update good. Dropping `systemd-sysusers` left no users, so greetd crashed. The ordering counts on every boot, even when the service's condition skips it [T].
- With QEMU's `bootindex` on the stick, OVMF boots the stick again after an install, ahead of the entry `bootctl` registered [T].
- ParticleOS installs the same way (an "Installer" boot profile) and promises no backwards compatibility [C] ([ParticleOS](https://github.com/systemd/particleos)). GNOME OS uses an ISO, a live session and an installer on `systemd-repart`, with Secure Boot off [C] ([GNOME OS](https://os.gnome.org/docs/install.html)).

### Recovery
- Holding a key while the box powers on shows systemd-boot's hidden menu; in QEMU, Space sent every 0.1 seconds through power-on did it [T].
- systemd 262's factory reset: `systemd-factory-reset-request.service` sets the `FactoryResetRequest` EFI variable, and at the next start `systemd-repart` erases every partition marked `FactoryReset=yes` and makes it again [C] ([factory reset](https://github.com/systemd/systemd/blob/main/docs/FACTORY_RESET.md)). `factory-reset.target` also clears the TPM [C]. In the VM the data partition came back empty with a new machine ID [T].
- systemd-boot counts a boot file named `+0` (no tries used) as out of tries, like `+0-3`, and sysupdate's pattern `hearth_@v+@l.efi` still knows it [T].
- journald keeps the journal in memory unless `/var/log/journal` exists, and a data partition made on first boot starts without it [C][T].
- `console=ttyS0` sends the kernel's and systemd's messages to the serial port only, and the screen keeps the PC maker's logo until the home screen. The OptiPlex has a serial port, at 9600 baud, and the whole start waits for it: 2 min 28 s with the option, 35 s without (firmware 10, boot loader 8, the rest 16) [T, 2026-12-16]. Without it the messages show on the screen about a second after the kernel starts, on the box and on the install stick [T, VMs]. A VM's serial port has no speed limit, so VMs don't show the delay. `tools/dev/image` adds the serial port for its test VMs.
- Cutting a VM's power loses the last 30 seconds or so of the journal: all of it when cut 20 seconds after the services start, the last 32 and 28 seconds when cut after 60 and 150 [T, 2026-12-15]. journald's own sync is every 5 minutes (`SyncIntervalSec=`, [C] `journald.conf(5)`); the kernel writes changed data sooner, after 30 seconds by default (`vm.dirty_expire_centisecs`). With `SyncIntervalSec=5s` the same cuts lost 3, 1 and 3 seconds [T].
- polkit reads rules only from `/etc/polkit-1/rules.d` and `/usr/share/polkit-1/rules.d` [C] ([polkit](https://gitlab.freedesktop.org/polkit/polkit)).
- QEMU's USB sticks show `HOTPLUG 0` in `lsblk`, with `TRAN usb` and `RM 1` [T].
- `lsblk` gives `TRAN` (`usb`) only on a whole drive's row, never on its partitions [T, the OptiPlex, 2026-12-17]. A stick's filesystem is usually on a partition, so finding it takes the partition's parent drive ([issue #60](https://github.com/inklikeurine/hearth/issues/60)).

### UEFI at the hardware floor
- Since Windows 8 (2012), PCs ship in native UEFI mode; most keep a legacy layer (CSM) that can be switched on [C] ([Intel 2012](https://intel.com/content/dam/develop/external/us/en/documents/sf12-efis004-100-820238.pdf)). Intel planned to drop CSM from 2020 platforms [C] ([Intel 2017](https://uefi.org/sites/default/files/resources/Brian_Richardson_Intel_Final.pdf)); Intel NUCs dropped it on some 10th-gen models [C].
- Dell 7th gen and newer: set Boot Sequence to UEFI and turn off "Enable Legacy Option ROMs"; a system installed in legacy mode needs reinstalling [C] ([Dell](https://dell.com/support/kbdoc/en-ie/000151899/no-boot-device-found-when-you-change-the-boot-sequence-to-legacy-mode)). AMD Ryzen with Vega: disable CSM under Boot [C] ([AMD](https://www.amd.com/en/resources/support-articles/faqs/CPU-UEFI-Mode.html)). Some AM4 boards won't disable CSM with a graphics card lacking a UEFI driver [S].
- One mkosi image can boot both UEFI and BIOS (`BiosBootloader=grub`); rollback on BIOS would need GRUB to count tries, unchecked [C].

### Writing the USB stick
- The release is a raw disk image, compressed `.xz`, plus a signed checksum. mkosi makes GPT disk images, not ISOs [S]. Every app below writes the file byte for byte, so it boots as it is. Rufus offers "ISO mode" or "DD mode" for hybrid ISOs and recommends ISO mode, which rebuilds the stick [C] ([Rufus FAQ](https://github.com/pbatard/rufus/wiki/FAQ)); a raw image gives no such choice [S].
- After writing, Windows may call the stick unreadable or offer to format it, and its spare space is hidden until it's reformatted [S].

| App | Platforms | Facts |
|---|---|---|
| Fedora Media Writer | Windows, macOS, Linux | Qt, GPL-2.0; "Custom image" button; reads the stick back to verify; builds with `xz-libs` [C] ([README](https://github.com/FedoraQt/MediaWriter)). On Linux from Flathub or `dnf install mediawriter` |
| Rufus | Windows 8+ | GPL-3.0+, 4.16; the only one with a checksum button; reads `.xz`; checks for updates without asking when named `rufus.exe` [C] ([rufus.ie](https://rufus.ie/en/)) |
| balenaEtcher | Windows, macOS | Electron, over 400 MiB [S]; analytics removed in 2.1.2 [C] ([balena](https://blog.balena.io/balenaetcher-and-privacy/)); Tails dropped it over privacy concerns [S] |
| GNOME Disks | Linux | Disk Image Writer from a file's menu; `.xz` support added in 2013 [C] ([man page](https://man.archlinux.org/man/gnome-disks.1)) |
| Raspberry Pi Imager | — | Shows its Pi device list first; statistics on by default [C] |
| Ventoy | — | No macOS [C] |

Checking a download: `Get-FileHash` on Windows, `shasum -a 256` on macOS, `sha256sum` on Linux. Dell's boot-menu key is F12 [M].

### Codec add-on [T]
- RPM Fusion's `libavcodec-freeworld`, `intel-media-driver` and `mesa-va-drivers-freeworld` installed over the image in a scratch copy, and what they added became a system extension (107 MB, built in 20 seconds). FFmpeg then had H.264 and HEVC.
- The extension must leave out the package database, or it hides the box's own; it needs `ldconfig` after loading. One tagged for another version was skipped and the box carried on.
- Package signature checks were off; rebuilding after an update wasn't tested. More on codecs and drivers: [hardware](hardware.md).

### Firefox from read-only `/usr` [T]
`policies.json`, AutoConfig with its sandbox off, two signed extensions installed by policy from files in the image, and a native-messaging host in `/usr/lib64/mozilla/native-messaging-hosts` all work. With telemetry and studies off by policy, Firefox still fetched its experiments list (Nimbus) and installed a new-tab add-on by itself. More: [Firefox and web apps](firefox-and-web-apps.md).

### Apps beyond Firefox [T]
- The on-screen keyboard showed and typed in a GTK4 Flatpak, a Qt Flatpak (shut on a page with no text box) and an SDL3 program; each went full screen and Home worked. Qt can draw its own title bar.
- One letter of four sent with no gap was lost in the GTK4 app; 30 ms apart, none were.
- A GTK4 app with unsaved text didn't close when another app opened, probably waiting to ask about saving.
- Flatpak apps see the Secret, file chooser, screenshot, open-link, notification, settings, inhibit and screen-cast portals once the session has a portal file for the desktop name `Hearth` and pulls in `graphical-session.target`.
- Some apps won't open full screen by themselves. Moonfin (the Jellyfin client the lead is considering) reopens the way it was last closed, first as a 1280×720 window; bifrost forced it full screen with a KWin window rule (bifrost's records, untested). It's on Flathub as `io.moonfin.moonfin` (3.1.1, 140 MB installed), a community package the Moonfin team doesn't support [C] ([Flathub](https://flathub.org/apps/io.moonfin.moonfin)). Its GitHub releases also carry an unsigned `.flatpak` bundle (`org.moonfin.linux`) built with no update source ([build script](https://github.com/Moonfin-Client/Moonfin-Core/blob/main/build-linux.sh)). It has a TV mode, switched on per box, and stores its server login through KWallet on Plasma (bifrost's records).
- Fedora 45's Flatpak is 1.18.6 and has `flatpak preinstall` [T, OptiPlex]: `.preinstall` files in `/usr/share/flatpak/preinstall.d/` name the apps, the OS runs `flatpak preinstall -y` at startup, and an app the user removes isn't reinstalled ([man page](https://man7.org/linux/man-pages/man1/flatpak-preinstall.1.html)) [C]. It needs internet at first boot.
- `flatpak create-usb` copies installed apps and their runtimes into a folder that another box installs from offline (`--sideload-repo`), and later updates still come from Flathub; the remote needs a collection ID, `org.flathub.Stable` for Flathub ([USB drives](https://docs.flatpak.org/en/latest/usb-drives.html)) [C].
- Fedora's `flatpak` package switches on `flatpak-add-fedora-repos.service`, which adds Fedora's own Flatpak remote [T, OptiPlex].

### Rating apps for a device: how others do it
| Project | How it rates | What to borrow | What to avoid |
|---|---|---|---|
| [Steam Deck Verified](https://steamdeck.com/verified) (Valve) | Four levels: Verified, Playable, Unsupported, Unknown. Verified means passing all four areas: input, display, seamlessness, system support [U] | The four-area checklist, and an "Unknown" level for untested apps | Valve tests privately; Hearth would publish every test record |
| ProtonDB (community) | Platinum, Gold, Silver, Borked. Reporters used to pick a tier, which was inconsistent; since 2019 they answer factual questions and the tier is calculated from the answers [S] ([Boiling Steam](https://boilingsteam.com/protondb-ratings-revised/)) | Factual yes/no questions with a calculated rating; reporters never pick the rating | Ratings that never expire |
| AppStream (the app-description format Flathub uses) | Apps can declare the inputs they support, including `tv-remote` and `gamepad` [U] ([control kinds](https://world.pages.gitlab.gnome.org/Rust/libappstream-rs/git/docs/libappstream/enum.ControlKind.html), [device and input metadata](https://blog.tenstral.net/?p=1969), [Flathub metainfo guidelines](https://docs.flathub.org/docs/for-app-authors/metainfo-guidelines)) | Read it as a hint; a test result wins | Trusting it: it's self-declared |

### AdGuard Home in the image [C]
- Not packaged in Fedora 45 (nor Blocky) ([package list](../f45-packages.txt)). GPL-3.0.
- v1.0.0 (2026-11-19): one archive per platform (`AdGuardHome_linux_amd64.tar.gz`), a web-interface archive, and `checksums.txt` (SHA-256). The archive holds the program, `AdGuardHome.sig`, licence, changelog and README ([release](https://github.com/AdguardTeam/AdGuardHome/releases/tag/v1.0.0)).
- v1.0.0's archive SHA-256: `19e023d98eb42eb1cdbfd6e4b6ebc937dade59e969506c62eafb3a3d6d2c1e4f`. The signature is good: "AdGuard <devteam@adguard.com>", fingerprint `2864 5AC9 776E C4C0 0BCE 2AFC 0FE6 41E7 235E 2EC6` (RSA 4096, 2022-08-15), key from [keys.openpgp.org](https://keys.openpgp.org/search?q=28645AC9776EC4C00BCE2AFC0FE641E7235E2EC6). No AdGuard page giving the fingerprint was found.
- From 1.0, patch releases are fixes; minor releases add features and may drop API calls; security fixes may break anything ([CHANGELOG](https://github.com/AdguardTeam/AdGuardHome/blob/v1.0.0/CHANGELOG.md)). v1.0.0's default upstream DNS is Cloudflare.
- Options ([options.go](https://github.com/AdguardTeam/AdGuardHome/blob/v1.0.0/internal/home/options.go)): `--config`, `--work-dir`, `--web-addr`, `--no-check-update` (stops its update check to `static.adtidy.org` before anything else), `--pidfile`, `--logfile`. `--update` replaces its own program file.
- Building from source needs Go plus Node.js and npm; the web interface pulls hundreds of npm packages [M].
- In the VM it ran as its own user with only the port-53 right, used 30 MB, and answered "server failure" at once when the connection was cut [T]. Per-profile filtering: [profiles and sessions](profiles-and-sessions.md).
- The archive holds one folder, `./AdGuardHome/`, with the program, its signature, licence, changelog and README [T].
- Its first start needs root, or the right to use port 53: as an ordinary user it stops with "you must run it as administrator" [T].
- A settings file without `schema_version` is taken for an old one and partly reset to defaults, the query log's lines included [T]. v1.0.0's is 35. A fresh install's file: Cloudflare over HTTPS upstream with `1.0.0.1`, `1.1.1.1` and their IPv6 pair to find it, safe search off, the query log saved to disk for 90 days, statistics on for a day, and a limit of 20 lookups a second per client [T].
- With `file_enabled: false` the query log stays in memory: no `querylog.json` is written [T]. Each entry has the name, the answer, `status` (`NOERROR` and so on), `upstream`, `cached`, `client` and the time [T].
- A lookup that fails because the upstream can't be reached gets "server failure", but isn't in the query log or the statistics [T, v1.0.0 with no network]. Its own log says `dnsproxy: exchange failed` with the reason.

### Update cadence (Claude's proposal)
| What | How it updates | How often |
|---|---|---|
| OS image | systemd-sysupdate, A/B, signed | Weekly, plus urgent security fixes |
| Firefox, AdGuard Home | In the image | With the OS, plus an image for each of their security releases |
| Flatpak apps Hearth preinstalls (agreed, see the design doc) | Pinned, through a Hearth release | When the lead publishes |
| Flatpak apps users install (agreed) | Flathub | Daily check |
| Web-app definitions and their extensions | Hearth's own signed channel, pinned versions | When the lead publishes |
| Codecs and drivers | Built on the box | After each OS update |

## What we chose
- [Installer](../decisions/0005-installer-boot-profile-sysinstall.md), [Release files](../decisions/0006-release-files-raw-image-signed-checksum.md), [USB install guide apps](../decisions/0007-usb-install-guide-apps.md), [UEFI only](../decisions/0014-uefi-only.md).
- Image build, boot and updates, installer, publishing: [design doc, OS image and releases](../design.md#6-os-image-and-releases).
- How apps would be tested and rated, after 1.0.0: [Tested with Hearth](../tested-with-hearth.md) (Claude's proposal).

## Still to test
In a VM: signed updates (after the signing key is chosen), the update timer catching up after sleep, rebuilding the codec add-on after an update. On real hardware: CSM on and off on floor boards, each USB app opening the `.xz`, SmartScreen and macOS prompts, the smallest stick that works. Open choices: [questions and tasks](../questions-and-tasks.md) (signing key, Raspberry Pi Imager).
