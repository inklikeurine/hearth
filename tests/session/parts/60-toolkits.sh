# SPDX-License-Identifier: GPL-3.0-or-later
# The on-screen keyboard in other toolkits' apps: SDL, which Moonlight is built
# on, and GTK4.

tile 7
key Return
check "an SDL app with a text box opens" window app_id:h-sdl state:active
check "  the keyboard appears" state_is keyboard True
picture 60-sdl
key Return
check "  arrows and Select type" logged "sdl q"
wtype ab
check "  a real keyboard's letters go to it" logged "sdl qab"
key BackSpace
check "  Backspace deletes" logged "sdl qa"
key Return
check "  Enter is Enter" logged "sdl accepted"
key Home

tile 8
key Return
check "a GTK4 app with a text box opens" state_is running i-gtk
check "  the keyboard appears" state_is keyboard True
# GTK writes nothing down: what's typed shows only in the picture.
key Return
wtype ab
picture 60-gtk
key Home
