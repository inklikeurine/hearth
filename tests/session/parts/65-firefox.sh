# SPDX-License-Identifier: GPL-3.0-or-later
# The on-screen keyboard in Firefox. The page's title says what its text box
# holds: [before the cursor|after it].

mkdir "$work/firefox"
cat >"$work/firefox/box.html" <<'END'
<!DOCTYPE html>
<title>starting</title>
<input id="box" value="hello">
<script>
    const say = () => document.title = `[${box.value.slice(0, box.selectionStart)}|${box.value.slice(box.selectionEnd)}]`;
    document.onselectionchange = box.onselectionchange = box.oninput = say;
    onload = () => { box.focus(); box.select(); };
</script>
END
# Its own pages stay shut, and nothing leaves this machine: the proxy isn't there.
cat >"$work/firefox/user.js" <<'END'
user_pref("browser.aboutwelcome.enabled", false);
user_pref("browser.shell.checkDefaultBrowser", false);
user_pref("browser.startup.homepage_override.mstone", "ignore");
user_pref("browser.warnOnQuitShortcut", false);
user_pref("datareporting.policy.dataSubmissionEnabled", false);
user_pref("network.proxy.type", 1);
user_pref("network.proxy.http", "127.0.0.1");
user_pref("network.proxy.http_port", 9);
user_pref("network.proxy.ssl", "127.0.0.1");
user_pref("network.proxy.ssl_port", 9);
user_pref("termsofuse.bypassNotification", true);
END
box_has() { wlrctl toplevel list | grep -qF "org.mozilla.firefox: [$1]"; }

tile 10
key Return
# Its first start makes a profile.
try 30 state_is keyboard True
check "Firefox opens, with all of its text box's text selected" box_has "|"
check "  the keyboard appears" state_is keyboard True
picture 65-firefox
wtype -k BackSpace
wtype ab
check "  Backspace deletes what's selected" box_has "ab|"
wtype -k BackSpace
check "  Backspace deletes a letter" box_has "a|"
wtype bc
# From "q" to the Left key.
for way in Down Down Down Right Right Return; do key "$way"; done
check "  the Left key moves the cursor" box_has "ab|c"
wtype -k BackSpace
check "  Backspace deletes before it" box_has "a|c"
key Right
key Return
check "  the Right key moves it back" box_has "ac|"
wtype -M ctrl -k q -m ctrl
check "  it quits" no_window app_id:org.mozilla.firefox
