# Phone

KDE Connect's security record and limits, casting and mirroring receivers, and private listening (the TV's sound in your headphones). All phone features come in 2.0.0. Tags: [C] primary source read, [T] tested, [S] secondary source, [M] memory. Read 2026-11-18 to 11-22.

## What we know

### KDE Connect
- Needs TCP and UDP ports 1714–1764 on the home network [C] ([KDE](https://userbase.kde.org/Translations:KDEConnect/108/en)). Its iPhone app is partial [C] ([App Store](https://apps.apple.com/ca/app/id1580245991)).
- On Wayland, KDE Connect 26.08.3 types through the desktop's remote-control portal (RemoteDesktop) and libei: its typing plugin (`kdeconnect_mousepad.so`) links libei and calls `ConnectToEIS` [C]. Fedora 45's portal for wlroots compositors (`xdg-desktop-portal-wlr` 0.8.5) offers only Screenshot and ScreenCast [C, its `wlr.portal` file]. So under labwc, KDE Connect would pair but couldn't type into apps [M, checked in the files, not tried].
- Encrypted connections (TLS); protocol 8 shows a verification key on both devices during pairing.
- The lead's idea (2026-11-22, not decided): KDE Connect may need to be forked at some point and become a standalone Hearth feature or app.

#### Security bugs [C, KDE's advisories]

| CVE | The bug | Fixed in | Advisory |
|---|---|---|---|
| CVE-2025-32898 | The 8-character pairing code was short enough to brute-force a matching key and pose as a device | Desktop 25.04, Android 1.33.0, iOS 0.5 (protocol 8) | [KDE](https://kde.org/info/security/advisory-20250418-3.txt) |
| CVE-2025-32900 | A forged network broadcast could change another device's shown name or type | Same | [KDE](https://kde.org/info/security/advisory-20250418-2.txt) |
| CVE-2025-66270 | Protocol 8 never checked that the device ID matched across two handshake messages, so a paired device could be impersonated. Critical | Desktop 25.12, Android 1.34.4, iOS 0.5.4 ([desktop fix](https://github.com/KDE/kdeconnect-kde/commit/4e53bcdd5d4c28bd9fefd114b807ce35d7b3373e)) | [KDE](https://kde.org/info/security/advisory-20251128-1.txt) |
| CVE-2026-111426 | A stream of malformed packets floods D-Bus and slows or freezes the desktop app | Desktop 26.08.3 | [KDE](https://kde.org/info/security/advisory-20261030-2.txt) |
| CVE-2026-111431 | Deeply nested data crashes the Android app, repeatably | Android 1.37.0 | [KDE](https://kde.org/info/security/advisory-20261030-1.txt) |

- The last two need someone on the home network; neither is a remote takeover. Fedora 45 ships the desktop app at 26.08.3 ([Bodhi](https://bodhi.fedoraproject.org/updates/FEDORA-2026-78c0581f85), filed as "enhancement" with no CVE named), past all five desktop fixes.
- Whether iOS is affected by the October 2026 bugs: NOT FOUND.

#### Pairing and old versions [C]
- No KDE Connect app pairs by QR code: the desktop, Android and iOS source has no "QR" or "barcode" at all, and no feature request was found (KDE's bug search was blocked to the research tools, so one may exist) ([desktop](https://github.com/KDE/kdeconnect-kde), [Android](https://github.com/KDE/kdeconnect-android), [iOS](https://github.com/KDE/kdeconnect-ios)).
- No setting refuses older protocol versions. 26.08 refuses only a paired device that drops below the protocol it used before; an unpaired old device gets a log warning ([lanlinkprovider.cpp](https://github.com/KDE/kdeconnect-kde/blob/v26.08.2/core/backends/lan/lanlinkprovider.cpp#L552)). KDE's 26.11 beta refuses every network device below protocol 8, with no switch ([commit 94b1f0a](https://github.com/KDE/kdeconnect-kde/commit/94b1f0a), 13 Sep 2026). The Bluetooth backend has no version check.
- Best practice for pairing is confirming out of band: the TV and the phone each show a short code (or the phone scans a QR code from the TV) and the user confirms they match, which defeats someone on the network posing as one side [M]. Matter smart-home devices turn a setup code into a shared key [M].

### Casting and mirroring receivers [C]
- AirPlay: [UxPlay](https://github.com/FDH2/UxPlay) (GPL-3.0) mirrors an iPhone's screen and plays its audio; non-mirror video only for YouTube; no Apple-protected video. It needs an H.264 decoder, so it depends on the codec add-on ([hardware](hardware.md#video-decode-on-fedora-45)).
- DLNA ("play to"): [gmrender-resurrect](https://github.com/hzeller/gmrender-resurrect) is a headless receiver.
- Google Cast: a real receiver needs Google-issued credentials; the open workarounds ([Shanocast](https://github.com/coder0107git/shanocast), [go-cast](https://pkg.go.dev/github.com/tristanpenman/go-cast)) are fragile. Open Screen uses Chromium tooling.
- Android screen mirroring: Linux Miracast receivers are immature [M].
- Every receiver is a listening port on the home network.

### Private listening
#### How others do it
| Platform | Where the sound goes | Lip sync |
|---|---|---|
| Roku | Over Wi-Fi to the Roku phone app; up to 4 phones; protocol not published [C] ([Roku](https://support.roku.com/en-gb/article/217479488)) | Restarts the video when turned on; manual delay wizard and slider [C]; newer: the phone's camera and microphone measure the drift [S] ([Cord Cutters News](https://cordcuttersnews.com/rokus-bluetooth-wireless-audio-gets-a-built-in-sync-tool-so-your-audio-matches-the-lips-on-the-tv/)) |
| Apple TV | Bluetooth headphones or AirPlay 2 speakers [C] ([Apple](https://support.apple.com/HT210526)) | Plays tones through the wired speakers to measure, then matches [C] ([Apple](https://support.apple.com/guide/tv/atvb228b7711/tvos)) |
| Google TV | Bluetooth headphones to the TV [C] ([Sony](https://www.sony.ca/en/electronics/support/audio-video-accessories-headphone-accessories/articles/00159290)) | Manual A/V sync setting |
| Fire TV | Bluetooth to the box, no phone app [S] | Not checked |

Every platform plays the audio with a known, fixed delay, holds the picture back by the same amount, and lets the user trim by hand. Bluetooth A2DP "delay reporting" lets headphones tell the player their delay; LE Audio carries a "presentation delay" [S].

How much people notice: ITU-R BT.1359-1 says audio leading by more than 45 ms or lagging by more than 125 ms; EBU R37 allows 40 ms early or 60 ms late; up to about 100 ms late is barely noticed [S] ([summary](https://en.wikipedia.org/wiki/Audio-to-video_synchronization)).

#### Audio from the box to a phone
| | roc-toolkit | Snapcast | PipeWire RTP | WebRTC to the phone's browser |
|---|---|---|---|---|
| Delay | About 7 ms on wired Ethernet (author's measurement); Wi-Fi untested [C] ([article](https://gavv.net/articles/roc-0.3/)) | Fixed `buffer`, default 1000 ms; Opus is the low-delay codec [C] ([snapserver.conf](https://github.com/snapcast/snapcast/blob/master/server/etc/snapserver.conf)) | Receiver default 100 ms; multicast by default, poor on Wi-Fi [C/M] | No source; two-way WebRTC audio measured about 230 ms [S]. `jitterBufferTarget` in Chrome 124+ and Firefox 115+, not Safari [C] ([MDN](https://developer.mozilla.org/en-US/docs/Web/API/RTCRtpReceiver/jitterBufferTarget)) |
| Fixed and known? | Yes, a target latency | Yes | Roughly | No, unless the page sets the target |
| Phone app | Android: Roc Droid 0.2.2 (June 2024, "work in progress"); no iPhone app found [C] | Android: Snapdroid; no iPhone app found | None | None needed: any browser |
| Upkeep | Last release v0.4.0, June 2024; Fedora packages `pipewire-module-roc` [C] | Active: v0.35.0, March 2026 [C] | Part of PipeWire | MediaMTX, go2rtc widely used [M]; WHEP still an IETF draft [S] |
| On the network | UDP to three ports on the phone; no encryption or login [C] | TCP 1704, 1705 (control, open to the LAN), 1780; optional TLS on 1788; no password found [C] | UDP, multicast 224.0.0.56, announced over mDNS [C] | An HTTP and a UDP port; MediaMTX defaults 8889 and 8189/udp, no TLS, STUN off; go2rtc's STUN is opt-in [C] ([mediamtx.yml](https://github.com/bluenviron/mediamtx/blob/main/mediamtx.yml), [go2rtc](https://github.com/AlexxIT/go2rtc/blob/HEAD/internal/webrtc/README.md)); media encrypted by WebRTC itself [M]; needs a pairing token |

- iOS Safari suspends WebRTC and Web Audio when the screen locks [S] ([Apple forums](https://developer.apple.com/forums/thread/774239)); a 2020 WebKit report says WebRTC fed into an `<audio>` element survives app switching [S].
- The phone path needs no radio on the box, only that the router lets Wi-Fi phones reach wired devices. Client isolation, guest networks and mesh systems that split subnets break it [M].
- A private-listening feed silences the TV, so it needs its own PipeWire sink [M]. Encoding Opus in real time on a floor CPU is untested.

#### Delaying the picture
- mpv: `--audio-delay=<sec>`; negative delays the video, e.g. `-0.15` holds the picture back 150 ms [C] ([options](https://github.com/mpv-player/mpv/blob/master/DOCS/man/options.rst)). Its PipeWire output already adds the delay PipeWire reports [C] ([ao_pipewire.c](https://github.com/mpv-player/mpv/blob/master/audio/out/ao_pipewire.c)). A network sink can't know the phone's delay, so the offset is network buffer plus phone output delay, plus a trim slider [M].
- Firefox has no picture-delay setting [M], but its audio clock follows the output's play cursor, so on Bluetooth or a remote output it holds the video back to match [C] ([AudioSinkWrapper](https://firefox-source-docs.mozilla.org/media/AudioSinkWrapper.html)). Whether PipeWire passes a network sink's delay to Firefox is the test that matters.
- WirePlumber's `node.latency-offset-msec` is documented for Bluetooth nodes and adjusts the reported delay [C] ([WirePlumber](https://pipewire.pages.freedesktop.org/wireplumber/daemon/configuration/bluetooth.html), [MR 460](https://gitlab.freedesktop.org/pipewire/pipewire/-/merge_requests/460)); not confirmed for other sinks.
- Delaying Firefox's picture by force (capturing the video and drawing it late) would be heavy on a 4 GB box and fail on DRM video [M].

#### Bluetooth headphones on the box
- PipeWire handles SBC, AAC, LDAC, aptX variants, LC3 and more [C] ([WirePlumber](https://tamborim.pages.freedesktop.org/wireplumber/daemon/configuration/bluetooth.html)). Fedora's PipeWire lacks aptX; RPM Fusion has `pipewire-codec-aptx` [C]; `libldac` is in Fedora.
- LE Audio needs Bluetooth 5.2+ on both ends, an adapter with isochronous channels, kernel 6.4+, and BlueZ's ISO sockets switched on in `main.conf` [C] ([Collabora](https://www.collabora.com/news-and-blog/blog/2025/11/24/implementing-bluetooth-le-audio-and-auracast-on-linux-systems/)). Check with `bluetoothctl` → `menu mgmt` → `info` for `cis-central` and `cis-peripheral`. Can't: Ezurio BT850 and BT860 [C], Intel AX200 [S]. AX210 reportedly can [S].
- Classic SBC measured 173 and 248 ms on two headphones; aptX Low Latency 34 ms with both ends supporting it [S] ([RTINGS](https://www.rtings.com/headphones/learn/latency)). Expect classic to be the common case.
- PipeWire logs a headset's reported delay [C] ([issue 2902](https://gitlab.freedesktop.org/pipewire/pipewire/-/issues/2902)), but many headsets don't report one (1 of 4 in one report) [C], and manual offsets are ignored in some setups [S] ([issue 3888](https://gitlab.freedesktop.org/pipewire/pipewire/-/issues/3888)).
- One listener only; nothing opened on the network.

#### The afternoon test
Measures the real delay on the lead's Wi-Fi, decides MediaMTX or go2rtc, and shows whether Firefox follows. Any Linux PC with PipeWire (on Ethernet, to match a radio-less box) and an Android phone. Untested; the clip command was run and the flash and beep line up.

1. Test clip, a white flash and 1 kHz beep for 0.1 s every second:
   ```
   ffmpeg -f lavfi -i "color=c=black:s=640x360:r=30:d=10,geq=lum='if(lt(mod(T,1),0.1),235,16)':cb=128:cr=128" \
     -f lavfi -i "aevalsrc='sin(2*PI*1000*t)*lt(mod(t,1),0.1)':s=48000:d=10" \
     -c:v libx264 -pix_fmt yuv420p -c:a aac -shortest sync-test.mp4
   ffmpeg -i sync-test.mp4 -c:v libvpx-vp9 -b:v 1M -c:a libopus sync-test.webm   # for Firefox
   ```
2. Phone: install Roc Droid from F-Droid, open Receive, note the IP, ports and settings.
3. PC: `sudo dnf install pipewire-module-roc`, then `~/.config/pipewire/pipewire.conf.d/roc-sink.conf`:
   ```
   context.modules = [
     { name = libpipewire-module-roc-sink
       args = {
         fec.code = disable
         remote.ip = PHONE_IP
         remote.source.port = 10001
         remote.repair.port = 10002
         remote.control.port = 10003
         sink.name = "Phone Sink"
         sink.props = { node.name = "phone-sink" }
         audio.position = [ FL FR ]
       }
     }
   ]
   ```
   `systemctl --user restart pipewire pipewire-pulse wireplumber` and `pactl set-default-sink phone-sink`. No sound usually means the phone's FEC setting differs.
4. mpv: in `~/.config/mpv/input.conf`, `F5 add audio-delay -0.010`, `F6 add audio-delay 0.010`, `F7 show-text "audio-delay ${audio-delay}"`. Run `mpv --loop sync-test.mp4`, press F5 until flash and beep line up; F7 shows the total delay. Leave it 10 minutes with the phone screen off, then copy a large file over the same Wi-Fi and watch for drift or dropouts.
5. Firefox: open `sync-test.webm` with the same sink and no offset. In sync means Firefox followed. `pactl list sinks` shows `phone-sink`'s latency.
6. Bluetooth, if the PC has a radio: `bluetoothctl`, `menu mgmt`, `info`; pair headphones, play the clip in mpv and Firefox with no offset; `journalctl --user -u pipewire -b | grep -i "A2DP codec"` for the reported delay.

Record: delay on Wi-Fi idle and loaded, drift after 10 minutes, dropouts, whether the phone reached the wired PC, Firefox yes or no, Bluetooth codec and yes or no per player.

### Claude's proposals, for when phone work starts
- Typing through KDE Connect's remote input, voice typing through the phone keyboard's own; photos and files through KDE Connect's "share" into a "From your phone" viewer; a shared link opens the matching web app at that video (Bigscreen has a link redirector to start from). A Hearth phone web page is the fallback if KDE Connect can't type into apps.
- Pairing: only while Settings → Phone → Pair is open, closing after two minutes; the verification key shown large on the TV; unpair from the TV or the phone. Require protocol 8 by waiting for KDE's release that drops older versions, not by patching; desktop 25.12 or later; KDE Connect Android 1.37.0 or later.
- Each receiver and the phone page get a name and a switch, off by default; STUN stays off.

## What we chose
- All phone features come in 2.0.0; what they're built on is decided then: [design doc, Phone](../design.md#11-phone).
- [Private listening: a WebRTC phone page first, then Bluetooth](../decisions/0022-private-listening-shows-what-it-cant-do.md).
- Casting and screen mirroring after 1.0.0: [design doc, After 1.0.0](../design.md#12-after-100).

## Still to test
The afternoon test above, when it runs: [questions and tasks](../questions-and-tasks.md). Anything on iPhone waits for a tester with one. Whether the test boxes have Bluetooth.
