# Hardware

What old PCs decode in hardware, what Fedora 45 needs for it, how outside drivers (NVIDIA, Broadcom Wi-Fi) get onto a read-only system, kernel lockdown, NVIDIA's support and licence, the test boxes and TVs, and controlling a TV without HDMI-CEC. Tags: [C] primary source read, [T] tested (on the lead's boxes in bifrost unless noted), [B] written in bifrost's docs with no test recorded, [S] secondary source, [M] memory. Read 2026-11-19 to 11-22.

## What we know

### Hardware video decode by generation [C]
"Yes" means hardware decode through VA-API (Linux's video-decode interface).

**Intel** ([oneVPL tables](https://www.intel.com/content/www/us/en/docs/onevpl/developer-reference-media-intel-hardware/1-1/overview.html), [7th gen and newer](https://www.intel.com/content/www/us/en/developer/articles/technical/encode-and-decode-capabilities-for-7th-generation-intel-core-processors-and-newer.html), the driver's per-platform flags: [gen9](https://github.com/intel/media-driver/blob/3043e7c82a591f9c876b96b9f52dfdeb53818217/media_driver/linux/gen9/ddi/media_sku_wa_g9.cpp), [gen12](https://github.com/intel/media-driver/blob/3043e7c82a591f9c876b96b9f52dfdeb53818217/media_driver/linux/gen12/ddi/media_sku_wa_g12.cpp), [README](https://github.com/intel/media-driver/blob/3043e7c82a591f9c876b96b9f52dfdeb53818217/README.md))

| Generation | H.264 | HEVC 8-bit | HEVC 10-bit | VP9 | AV1 | Driver |
|---|---|---|---|---|---|---|
| 4th (Haswell) | Yes | No | No | No | No | i965 only (discontinued upstream) |
| 5th (Broadwell) | Yes | No | No | No | No | iHD or i965 |
| 6th (Skylake) | Yes | Yes | No | No | No | iHD or i965 |
| 7th (Kaby Lake) to 10th (Comet Lake) | Yes | Yes | Yes | Yes (8 and 10-bit) | No | iHD or i965 |
| 10th (Ice Lake, mobile) | Yes | Yes | Yes | Yes | No | iHD only |
| 11th (Tiger Lake) and 12th (Alder Lake) | Yes | Yes | Yes | Yes | Yes, non-free driver build only; early Tiger Lake-LP steppings have it off | iHD only |

iHD's free build compiles AV1 (and VC-1) out (`ENABLE_NONFREE_KERNELS=OFF`).

**AMD APUs** (Mesa `radeonsi`; [X.Org RadeonFeature](https://www.x.org/wiki/RadeonFeature/), which has no VP9 or AV1 column for older engines and doesn't split HEVC bit depths):

| APU | Engine | H.264 | HEVC | VP9 | AV1 |
|---|---|---|---|---|---|
| Kaveri (2014) | UVD 4.2 | Yes | No | Not listed | No |
| Carrizo (2015) | UVD 6.0 | Yes | Yes, no 10-bit noted | Not listed | No |
| Stoney Ridge (2016) | UVD 6.2 | Yes | Yes, 10-bit | Not listed | No |
| Raven Ridge (2018) | VCN 1.0 | Yes | Yes, 10-bit | Yes | No |
| Renoir (2020) | VCN 2.0 | Yes | Yes, 10-bit | Yes | No |

Bristol Ridge and Picasso aren't on the page. Raven Ridge is the first APU with VP9.

**NVIDIA** (discrete cards; [NVDEC note](https://docs.nvidia.com/video-technologies/video-codec-sdk/13.0/nvdec-application-note/index.html), [SDK 12.2 guide](https://docs.nvidia.com/video-technologies/video-codec-sdk/12.2/nvdec-video-decoder-api-prog-guide)):

| Generation | H.264 | HEVC | VP9 | AV1 |
|---|---|---|---|---|
| 1st-gen Maxwell | Yes | No | No | No |
| 2nd-gen Maxwell | Yes | "Select GPUs" (unnamed) | "Select GPUs" | No |
| Pascal, Volta, Turing | Yes | Yes, 8 and 10-bit | Yes | No |
| Ampere and newer | Yes | Yes | Yes | Yes |

- On NVIDIA, Firefox needs `nvidia-vaapi-driver` (VA-API on top of NVDEC), NVIDIA driver 470 or 500+, `nvidia-drm.modeset=1`, `NVD_BACKEND=direct` on 525+ ([driver README](https://github.com/elFarto/nvidia-vaapi-driver)), and `media.hardware-video-decoding.force-enabled`, because Firefox's graphics blocklist blocks NVIDIA VA-API ([GfxInfo.cpp](https://github.com/mozilla/gecko-dev/blob/master/widget/gtk/GfxInfo.cpp)). One user report says the Firefox Flatpak on NVIDIA stayed in software decode with the same settings [S] ([Fedora Discussion](https://discussion.fedoraproject.org/t/can-i-make-hardware-decoding-work-in-flathubs-flatpak-firefox-on-an-nvidia-gpu/146027)).
- Common forum advice that's wrong: "Skylake does VP9 or HEVC 10-bit" (its flags say no); "AV1 works on Tiger Lake with iHD" (non-free build only); "AMD works out of the box" (not on Fedora, below); "for NVIDIA just set `media.ffmpeg.vaapi.enabled`" (not enough).

### What sites send
- Sites ask the browser what it can play and choose from the answer. No primary source lists what each site sends to Firefox on Linux; check with YouTube's "Stats for nerds" and Firefox's `about:support`.
- YouTube uses VP9 for 4K and also AV1 [C] ([YouTube](https://support.google.com/youtube/answer/1722171)). Twitch sends H.264, plus HEVC at 1440p and 2160p [C] ([Mozilla bug](https://bugzilla.mozilla.org/show_bug.cgi?id=1962929)). Dropout is hosted on Vimeo, which transcodes to H.264 [S].
- A page asks three ways: `MediaSource.isTypeSupported`, `HTMLMediaElement.canPlayType` and `navigator.mediaCapabilities.decodingInfo`. h264ify hides VP9 and AV1 from the first two only ([inject.js](https://github.com/erkserkserks/h264ify/blob/master/src/inject/inject.js)). Changing a page's own functions needs a content script in the page's world (`"world": "MAIN"`) ([MDN](https://developer.mozilla.org/en-US/docs/Mozilla/Add-ons/WebExtensions/manifest.json/content_scripts)). On a GPU that decodes VP9, forcing H.264 gives up 4K.
- `media.av1.enabled=false` turns AV1 off in Firefox [C].

### Video decode on Fedora 45
- Fedora's FFmpeg (`ffmpeg-free`) hands H.264 to OpenH264, and Fedora ships `noopenh264`, an empty stand-in. So Fedora's Firefox lists H.264 as supported, accepts the video and fails when it starts playing ("This video can't play here.") [T] ([bifrost issue #12](https://github.com/inklikeurine/bifrost-htpc/issues/12)).
- Fedora 45's Intel driver (`libva-intel-media-driver`) decodes VP9 and AV1 on the GPU but not H.264 or HEVC; RPM Fusion's `intel-media-driver` adds both and installs alongside it [T, `vainfo`] ([bifrost PR #14](https://github.com/inklikeurine/bifrost-htpc/pull/14)).
- On the OptiPlex (UHD 630), Fedora 45's own `libva-intel-media-driver` 26.3.5 decodes MPEG-2, JPEG, VP8 and VP9 (profiles 0 and 2, so 10-bit too); no H.264 or HEVC, and the chip has no AV1 [T, `vainfo`, 2026-12-05]. So YouTube's VP9 can play on the GPU with Fedora alone; H.264 needs RPM Fusion's driver or the processor.
- AMD: `mesa-va-drivers` no longer exists in Fedora 45; its drivers are in `mesa-dri-drivers`, and RPM Fusion's `mesa-va-drivers-freeworld` installs alongside [T, Fedora 45 container].
- Swapping in RPM Fusion's full FFmpeg removes exactly eight `-free` packages and nothing depends on them; read the list from the box, since it varies (Kinoite 45 has no `libpostproc-free`) [T].
- With RPM Fusion's FFmpeg and Intel driver, H.264 played and was hardware-decoded on one of the lead's boxes [T] ([bifrost PR #16](https://github.com/inklikeurine/bifrost-htpc/pull/16)).
- RPM Fusion often trails a Fedora update by a day or two [B].
- How to check: `vainfo --display drm`, looking for `VAProfileH264…VAEntrypointVLD` (and HEVC, VP9, AV1); in Firefox, `about:support` → Media → Codec Support [B].
- How the image gets codecs: [OS image](os-image.md#codec-add-on-t).

### Flatpak apps and codecs [C]
- Since Freedesktop runtime 25.08, codecs come in a `codecs-extra` extension that installs automatically; the old "install `ffmpeg-full`" advice is outdated ([25.08 release](https://gitlab.com/freedesktop-sdk/freedesktop-sdk/-/releases/freedesktop-sdk-25.08.0), [write-up](https://bbhtt.in/posts/closing-the-chapter-on-openh264/)).
- 25.08 also dropped the i965 Intel driver, so in a Flatpak Intel decode is iHD only, Broadwell and newer ([Flathub](https://discourse.flathub.org/t/freedesktop-sdk-25-08-0-released/10399)).
- Unconfirmed: whether `codecs-extra`'s FFmpeg is built with VA-API, and whether the Flatpak's Intel driver is the free or non-free build.

### Outside drivers on an image-based Fedora
- Universal Blue and Bazzite build NVIDIA's kernel modules ahead of time, daily, in a separate image per kernel, sign them in their own CI with their own key, and copy them into the OS image; users enrol that key for Secure Boot [C] ([ublue-os/akmods](https://github.com/ublue-os/akmods), [Bazzite secure boot](https://docs.bazzite.gg/General/Installation_Guide/secure_boot/)). That's redistributing the driver.
- RPM Fusion's `akmod-nvidia` builds the driver on the machine; after a kernel update, `akmods` rebuilds missing modules at boot. It needs gcc and the kernel's build files, and the NVIDIA build can take up to 5 minutes. It signs what it builds with a key made on the box (`/etc/pki/akmods`), enrolled with `mokutil --import`. On OSTree systems signing needs a separate key package [C] ([RPM Fusion NVIDIA](https://rpmfusion.org/Howto/NVIDIA), [Secure Boot](https://rpmfusion.org/Howto/Secure%20Boot)).
- Broadcom's `wl` Wi-Fi driver is in RPM Fusion nonfree as `akmod-wl`, licensed "Redistributable, no modification permitted" [C] ([broadcom-wl](https://download1.rpmfusion.org/nonfree/fedora/releases/43/Everything/x86_64/os/repoview/broadcom-wl.html)).

### Drivers as system extensions [C]
- A system extension (sysext, a small image laid over the read-only `/usr`) can add kernel modules: its `/usr` and `/opt` are overlaid on the host's ([systemd-sysext](https://www.freedesktop.org/software/systemd/man/latest/systemd-sysext.html)).
- The catch is the module index (`modules.dep`): the host's doesn't list the extension's modules, and an extension's own copy hides the host's. Flatcar deletes the index from the extension and adds a modprobe hook that runs `depmod` in a private overlay before loading ([sysext_mangle_kmod](https://github.com/flatcar/scripts/blob/6b689271808788231a33a4c5193dd50d901f721c/build_library/sysext_mangle_kmod)). It also re-triggers udev after merging when the extension ships udev rules.
- An extension matches on `ID=`, then `SYSEXT_LEVEL=` or `VERSION_ID=`, and `ARCHITECTURE=`; systemd's source also checks `IMAGE_ID=` and `IMAGE_VERSION=` when set ([extension-util.c](https://github.com/systemd/systemd/blob/71ee298dc33560bac6435e6cf72feaa7706df379/src/shared/extension-util.c#L92-L122)). There's no kernel-version field. One that doesn't match is skipped and the boot carries on, with a log line only when nothing at all merged.
- Flatcar builds its NVIDIA and ZFS extensions in its own CI for every release, pinned with `VERSION_ID=` ([Using NVIDIA](https://www.flatcar.org/docs/latest/os-config/host-config/using-nvidia/)). fedora-sysexts' and sysext-bakery's NVIDIA extensions are userspace only. No project was found that builds a kernel-module extension on the box.

### Kernel lockdown and module signing [C]
- Lockdown's "integrity" mode refuses any module without a valid signature, Secure Boot on or off ([signing.c](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/plain/kernel/module/signing.c), [kernel_lockdown(7)](https://man7.org/linux/man-pages/man7/kernel_lockdown.7.html)). It can be switched on without Secure Boot (`lockdown=integrity`, or by writing to `/sys/kernel/security/lockdown`) and only goes up until reboot. It also disables hibernation; sleep to RAM still works.
- Trusted keys: those built into the kernel, plus MOK (keys the owner enrols through shim) in the `.machine` keyring; Fedora falls back to the `.platform` keyring (the firmware's db keys) ([Fedora patch](https://src.fedoraproject.org/rpms/kernel/blob/f45/f/patch-7.3-redhat.patch)). With Secure Boot off, MOK keys are skipped ("MOK/MOKx can not be trusted when secure boot is disabled", [load_uefi.c](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/plain/security/integrity/platform_certs/load_uefi.c)), so a key made on the box is trusted only if the owner enrols it in the firmware db.
- Fedora 45 sets `MODULE_SIG=y`, leaves `MODULE_SIG_FORCE` off, and turns lockdown on only when Secure Boot is on ([config](https://src.fedoraproject.org/rpms/kernel/blob/f45/f/kernel-x86_64-fedora.config)). So with Secure Boot off it loads unsigned modules and marks the kernel tainted. `module.sig_enforce` can be switched on while running, not off.
- With Secure Boot off, someone with full control of a running box can replace the boot files anyway, so lockdown adds little there, and it would block drivers built on the box [M, Claude's reading].

### NVIDIA's support and licence
- NVIDIA's current Linux driver (620.70.06) supports Turing (GTX 16 / RTX 20) and newer. Maxwell, Pascal and Volta stay on the 580 branch, still updated (580.196.07) [C] ([supported chips](https://download.nvidia.com/XFree86/Linux-x86_64/620.70.06/README/supportedchips.html), [deprecation schedule](https://forums.developer.nvidia.com/t/unix-graphics-feature-deprecation-schedule/60588)).
- NVIDIA promises quarterly security fixes for those cards through October 2028, in a GeForce-wide statement that never mentions Linux [C] ([NVIDIA news](https://www.nvidia.com/en-us/geforce/news/mafia-the-old-country-geforce-game-ready-driver/)).
- The licence (v. 2025-02-25) lets the user install the driver and lets anyone pass it on unmodified with the licence attached; it says nothing about software fetching it for the user [C] ([license.txt](https://download.nvidia.com/XFree86/Linux-x86_64/620.70.06/license.txt), sections 1.1(a), 1.1(d), 2.3, 2.7).

### Firmware [C]
UEFI at the floor, legacy (CSM) mode and Dell's and AMD's switches: [OS image](os-image.md#uefi-at-the-hardware-floor).

With Secure Boot on, Fedora's kernel turns lockdown on by itself: on the OptiPlex, `rtcwake` was refused hibernation ("hibernation is restricted; see man kernel_lockdown.7"); sleep to RAM still worked [T, Fedora 45, kernel 7.2.11, 2026-12-05].

### The test boxes

Untagged cells come from bifrost's records [B]; [T] cells were checked on the OptiPlex itself, 2026-12-05.

| | OptiPlex | ThinkCentre |
|---|---|---|
| Model | Dell OptiPlex 3080 Micro (`D14U002`) | Lenovo ThinkCentre M910q Tiny (`10MUS33K00`) |
| CPU, graphics | Core i5-10500T (10th gen, Comet Lake; 6 cores, 12 threads), UHD Graphics 630 (PCI ID `8086:9bc8`) [T]. No AV1 decode [M] | Core i5-7500T, HD Graphics 630: 7th gen, the floor generation. H.264, HEVC 10-bit, VP9 10-bit; no AV1 |
| RAM | 8 GB (7.5 GiB usable) [T] | 8 GB (7.6 GiB usable) |
| Firmware | UEFI, TPM 2.0; Secure Boot off, as Hearth's images aren't signed and Hearth shares the disk with Fedora (the lead, 2026-12-17); Fedora 45 starts with it off [T, VM, 2026-12-17]; deep sleep (S3): woke from a 30-second clock timer with the network back 3 s later and a running Hearth session intact [T] | Not recorded |
| Storage | 500 GB Seagate laptop hard disk (`ST500LM034`), not an SSD: slow installs and first app starts [T] | 238.5 GB NVMe |
| Video out | Rear HDMI 1.4: 4K at 30 Hz at most, no HDR [M]; 4K at 60 Hz only over DisplayPort [S] | Not recorded |
| Network | Gigabit Ethernet, Realtek (`r8169` driver) [T]. Empty M.2 2230 Wi-Fi slot, so likely no Bluetooth either [M]; Intel AX200 or AX210 is the safe Linux pick; antenna cables may be missing (Dell's MFF antenna kit) | Wi-Fi only |
| TV, remote | LG TV, on the LAN only; the WeChip W1 air mouse ([remotes](keyboard-and-input.md#remotes)). With no speaker on the screen, Hearth's sound plays through the box's own speaker [T, 2026-12-17] | TCL Roku TV 49S405 (Roku OS 16.0.4) [T]; WeChip W1 air mouse |

The OptiPlex with no Wi-Fi card is a ready test of optional hardware never being assumed. The ThinkCentre sits at the floor in CPU and graphics; only its RAM is above it.

### RAM on a 4 GB box [M, estimates]
System, services and DNS filter 300–400 MB; compositor 80–150 MB; shell 150–250 MB; one Firefox web app 600 MB–1.2 GB (YouTube the worst); native video playback 150–300 MB. Measured on the OptiPlex: normally, and limited to 4 GB with the kernel setting `mem=4G`, which also shows what the system and Firefox do when memory runs short (the lead, 2026-12-07).

Measured on the OptiPlex, idle on the home screen with no screen connected (so no screen-sized buffers yet), the `--dev` session [T, PSS, 2026-12-05]: labwc 51 MB, shell 118 MB, on-screen keyboard 44 MB. The whole box, Fedora 45 minimal included, had about 1 GB in use.

### Sound to the TV [B]
- HDMI and DisplayPort outputs share one sound card with the analog outputs, and WirePlumber ranks analog higher, so a box with a built-in speaker plays through that. A rule (`device.profile.priority.rules` putting `output:hdmi-stereo` first) puts the TV first.
- The TV's output exists only while the screen is on: when the screen turned off, sound fell back to the box's speaker and came back when it woke.
- The TV names itself: `/proc/asound/card0/eld*` shows its name, with `eld_valid 1` while connected.

### Controlling a TV without HDMI-CEC
- Many PCs can't send HDMI-CEC at all; Intel and AMD graphics have no CEC on HDMI [M]. CEC over DisplayPort works only with specific active adapters [C, kernel docs].
- Bifrost controlled a Roku TV over the home network with Roku's [External Control Protocol](https://developer.roku.com/docs/developer-program/dev-tools/external-control-api.md): power, volume, mute and input switching [T, every key checked by hand on the TCL TV, 2026-10-19]. It found the TV with SSDP (`roku:ecp`) and woke it with Wake-on-LAN, retrying for 20 s [B].
- The TV needs two settings [B]: Settings > System > Advanced system settings > Control by mobile apps > Network access: **Enabled** ("Limited", the default since Roku OS 14.1, refuses key presses with HTTP 403 [S]); and Settings > System > Power > Fast TV start: **On**, so it stays reachable in standby [S].
- A held volume key repeats only as fast as the TV answers; repeats that arrive mid-request are dropped, so the volume stops when the key is let go [B].
- Bifrost caught the remote's volume keys by grabbing only the input devices with a mapped key (`EVIOCGRAB`) and passing their other keys on through a virtual device [B]. Plasma rewrites its own shortcut file while running, so rebinding there didn't hold [B].
- The WeChip W1's power button is infrared only, and it can learn the TV remote's power code (hold Power + OK until its light stays on, then press the TV remote's power button head to head), which turns the TV on and off with no box involved [B] ([manual](https://manuals.plus/asin/B07WRZNW6X)).
- Each TV brand has its own protocol; bifrost has nothing on LG's.
- Claude's proposal (not scheduled): a "home network only" connection, named, listed and off until the user pairs a TV.

### Other lessons from bifrost [B]
- Bifrost turned suspend off because a sleeping box may miss its update timers and may not wake for the remote.
- A box comes back after a power cut only if the firmware's power-loss option (AC Recovery) is set to Power On.
- Apps saved logins in plain files or failed without a secret store that never prompts; apps froze waiting for an answer without a notification service.
- Every app needs a known update path before it's offered: Moonfin's GitHub bundle has none, its Flathub package does ([OS image](os-image.md#apps-beyond-firefox-t)).

## What we chose
- Hardware floor, firmware, optional hardware, RAM rule, kernel and lockdown: [design doc, Rules for every part](../design.md#hardware) and [Security](../design.md#security). [UEFI only](../decisions/0014-uefi-only.md), [Optional hardware](../decisions/0008-optional-hardware-supported-never-assumed.md).
- Lockdown off in 1.0 (the lead, 2026-11-22: "lockdown off in 1.0"), to revisit with Secure Boot after 1.0. Turned down: on, and switched off only on boxes that need an outside driver (Claude's earlier proposal); on, with signed driver add-ons built by Hearth (that's redistributing them).
- The hardware check, tiers and add-ons: [design doc, Hardware](../design.md#8-hardware).
- Sound to the TV first: [design doc, Settings app](../design.md#settings-app).

## Still to test
In a VM: the old A/B slot's extension surviving a rollback; whether Fedora 45's systemd matches `IMAGE_VERSION` and mkosi writes it (the update test went from 0.1.0 to 0.2.0, so probably yes); update timers catching up after a wake. On real hardware: whether modules for hardware found at boot load before the extension is merged; whether NVIDIA's driver loads more modules later (needs an NVIDIA box); whether cheap boxes' firmware lets the owner enrol a db key with Secure Boot off; the installer with CSM on and off on the ThinkCentre (Raven Ridge: when a tester has one); Firefox Flatpak hardware decode on Intel and NVIDIA; sound staying on the TV when the screen sleeps; not now (the lead, 2026-12-07): waking from each remote; hardware video decode on the ThinkCentre, including AMD chips the sources didn't cover; what YouTube, Twitch and Dropout actually send. Open rows: [questions and tasks](../questions-and-tasks.md).
