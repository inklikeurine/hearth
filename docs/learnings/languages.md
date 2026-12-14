# Languages

How Bigscreen's text gets translated, and what system language data costs on Fedora 45. Fonts per script: [theming](theming.md). Firefox's language: [Firefox and web apps](firefox-and-web-apps.md). Tags: [C] primary source read, [S] secondary source, [M] memory. Read 2026-11-22.

## What we know

### KDE's translation system (KI18n) [C, Bigscreen and KI18n source]
- Bigscreen's QML calls `i18n()` (and `i18nc`, `i18np` and the rest) in 60 files, and never Qt's `qsTr()` ([plasma-bigscreen](https://github.com/KDE/plasma-bigscreen)). Example: `kcms/wifi/ui/main.qml:26` has `title: i18n("Network")`.
- Each component's `Messages.sh` runs `$XGETTEXT` (KDE's wrapper for gettext's `xgettext`) over its `.cpp` and `.qml` files to make a template such as `kcm_mediacenter_wifi.pot`.
- Translations are gettext catalogs: translators edit `.po` text files, compiled to `.mo` files under `/usr/share/locale/<lang>/LC_MESSAGES/<domain>.mo`. `ki18n_install(po)` in `CMakeLists.txt` builds and installs them at build time. Nothing is fetched at runtime ([kcatalog.cpp](https://github.com/KDE/ki18n/blob/master/src/i18n/kcatalog.cpp)).
- Loading without Plasma: a program calls `KLocalizedString::setApplicationDomain("<domain>")` after creating the app, then `KLocalization::setupLocalizedContext(&engine)` from KF6 I18nQml. `KLocalizedContext` is deprecated since KDE Frameworks 6.8 ([klocalizedcontext.h](https://github.com/KDE/ki18n/blob/master/src/i18n/klocalizedcontext.h)). Plasma sets the domain for packages itself, so outside Plasma the program does [M].
- The language comes from `LANGUAGE`, `LC_*` and `LANG` ([programmer's guide](https://github.com/KDE/ki18n/blob/master/docs/programmers-guide.md)).
- KDE's volunteer teams translate; a bot ("scripty") commits the `.po` files into each repo's `po/` folder nightly ("Sync po/docbooks with svn"). Bigscreen's `po/` has 53 languages. Templates moved to git in November 2025 [S] ([kde-devel](https://mail.kde.org/pipermail/kde-devel/2025-November/003911.html)).

### System language data on Fedora 45 [C, [mdapi](https://mdapi.fedoraproject.org/f45/pkg/glibc-all-langpacks), glibc 2.44]
- A glibc langpack holds one language's rules for dates, numbers, sorting and character classes. `glibc-langpack-en` is 6.0 MB installed, `-de` 3.8 MB, `-zh` 15.6 MB; `glibc-all-langpacks` is 238 MB (18.5 MB download). `glibc-minimal-langpack` limits the system to C, POSIX and C.UTF-8.
- systemd-localed (`localectl`) sets the system language in `/etc/locale.conf` (`LANG=`, `LC_*=`; every service inherits it; `locale.LANG=` on the kernel command line overrides), the console keymap in `/etc/vconsole.conf`, and the X11 layout in `/etc/vconsole.conf` and `/etc/X11/xorg.conf.d/00-keyboard.conf` ([localed](https://www.freedesktop.org/software/systemd/man/latest/systemd-localed.service.html), [localed-util.c](https://github.com/systemd/systemd/blob/main/src/locale/localed-util.c)). Setting one keymap converts and sets the other unless `--no-convert`. `/etc` has to be writable for it.
- Fedora's `langpacks-<code>` pulls in `langpacks-core-<code>` (default font, locale, input method where needed; since Fedora 31) and `langpacks-fonts-<code>`. Add-ons attach themselves with `Supplements:`: `glibc-langpack-de` comes with `langpacks-core-de` unless all langpacks are installed; `hunspell-de` (13 MB) comes with `langpacks-de` ([Packaging:Langpacks](https://fedoraproject.org/wiki/Packaging:Langpacks)).
- Most programs ship their `.mo` files in the main package; the rpm macro `%_install_langs` filters them at install time [M].
- In the image (all langpacks), `localectl list-locales` gives several hundred UTF-8 locales; Qt's locale names (`QLocale`) give most in their own language ("Afrikaans (Suid-Afrika)"), and a few only by code (`agr_PE.UTF-8`) [T, VM 2026-12-10].
- Without a font for a script, its text shows as empty boxes (Amharic's name did). Fedora's `default-fonts-other-sans` pulls in the default sans font for each language's script, all Noto variable fonts; with `default-fonts-cjk-sans` and `default-fonts-core-emoji` each of 32 languages checked with `fc-list :lang=` had a font, for about 100 MB more image with Firefox's language packs [T, VM 2026-12-13].
- timedated's `ListTimezones` includes tzdata's old names, which are links: countries (`GB`), abbreviations (`EST`), groups (`US/Eastern`), and old spellings inside the areas (`Europe/Kiev` next to `Europe/Kyiv`) [T]. Hearth's page keeps only the continents and oceans and `UTC`, which still leaves the old spellings inside them.
- A new language or region set through localed reached the session at the next start: the shell had `LC_TIME=af_ZA.UTF-8` after a restart [T].

## What we chose
- English only until 1.0.0, scoped so 1.0.0 doesn't block other languages; KI18n; every system language, the Chinese, Japanese and Korean fonts and Firefox's language packs in the image: [design doc, Languages](../design.md#languages).

## Still to test
Whether translations load in a labwc session without plasmashell; whether labwc and the shell read the keyboard layout from localed's files or need environment variables; how `%_install_langs` behaves under mkosi; which Fedora package ships Bigscreen's `.mo` files.
