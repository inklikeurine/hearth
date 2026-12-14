# Error codes

Every failure screen says what happened, what still works and what to do, and shows one of these codes, small, with a QR code to its help page on the project's wiki (`https://github.com/inklikeurine/hearth/wiki/CODE?version=…&build=…&graphics=…&memory=…`). The address holds the code and what the box is: Hearth's version, the image build, each graphics chip's driver and ID, and the memory, as the screen's bottom line shows them. Never an app's name, and the box sends nothing.

How it works:
- A code is `HEARTH-AREA-NUMBER`, such as `HEARTH-APP-001`. A number is never used again for something else.
- Each part keeps its own codes next to its code. The shell's are in [failures.cpp](../src/shell/failures/failures.cpp). A test fails when a code is missing here, or is here and nowhere else.
- The wiki pages don't exist yet. Each starts as its row here.

| Code | What happened | What the screen says still works | What the screen says to do | What to check when it keeps happening |
|---|---|---|---|---|
| HEARTH-APP-001 | The app's program couldn't be started at all | Hearth and your other apps | Try it again; if it still doesn't start, remove the app and install it again | Whether the program in the app's `.desktop` file exists |
| HEARTH-APP-002 | The app ended with an error before it showed a window | Hearth and your other apps | Try it again; if it keeps happening, restart the box | The app's messages in the session's log |
| HEARTH-APP-003 | The app crashed, or was ended by the system, while it was open | Hearth and your other apps | Open it again; if it keeps happening, restart the box | Free memory; the app's messages in the session's log |
| HEARTH-INSTALL-001 | systemd-sysinstall refused or stopped partway: the drive may be half erased | The USB stick; the box can start from it again | Try again; then another drive, or write the stick again | The reason in the journal (`hearth-shell: install failed:`), and `systemd-sysinstall`'s own messages |
| HEARTH-POWER-001 | Sleep, restart or off was refused, or nothing answered | The box is still on; everything else | Try again; if it still can't, unplug it, wait ten seconds and plug it back in | The session's log for the reason; whether the profile may do it (polkit) |
| HEARTH-RECOVERY-001 | A recovery menu choice was refused or stopped partway: going back a version, safe mode, resetting settings, a factory reset, or saving diagnostics (other than no USB stick, which the menu says itself) | The recovery menu; the box as it was | Try again or another choice; Restart to start as usual | The journal: `hearth-shell: recovery:` for the reason, and `hearth-recovery@CHOICE.service` |
| HEARTH-SESSION-001 | The shell crashed three times in a row, each within a minute of starting, so the session stopped starting it | Apps, profiles and settings | Choose OK to start Hearth again; if it keeps happening, restart the box | The session's log for the shell's last messages; whether a recent update or setting came just before |
| HEARTH-UPDATE-001 | A new version failed its three tries to reach the home screen, and the box went back to the version before it | Everything, as before the update | Nothing; Hearth skips that version and waits for a newer one | The failed version's boots in the journal (`journalctl --list-boots`); `hearth-boot-check.service` in each |
| HEARTH-UPDATE-002 | No check for updates has worked for a week; shown as a notification, not a failure screen | Everything; the box keeps trying every six hours | Check the internet connection, and the address of another update server if one was chosen | `hearth-update.service` in the journal for why the checks fail; `/var/lib/hearth/failing-since` for when they started |
| HEARTH-SHELL-000 | A failure whose code this version doesn't know | Hearth is still running | Try again; if it keeps happening, restart the box | The session's log |
