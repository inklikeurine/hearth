# Decision 0024: A guest profile the admin can turn on, cleared when the guest leaves

Related: design doc: [Guest profile](../design.md#guest-profile); [One Unix user per profile](0002-one-unix-user-per-profile.md), [Boot shows the profile picker](0004-boot-shows-profile-picker.md), [Profile PINs](0021-profile-pins-made-at-creation.md).

## Context

Visitors want to use the TV without signing in to the household's profiles or leaving their own logins behind. The lead set these rules on 2026-11-25, and the Guest PIN setting on 2026-11-26. The rest of the guest profile needs more thought.

## Decision

- The guest is a Unix profile the admin can turn on or off, with its own PIN to give to guests.
- Settings › Profiles and parental controls has a Guest PIN setting, like Admin PIN.
- A guest can open apps, change accessibility settings and join a network, but can't forget saved networks or see saved Wi-Fi passwords.
- Parental controls apply; the guest can be set as managed or unmanaged.
- Leaving asks "Clear saved logins?" Yes deletes the guest's whole home folder and makes a fresh empty one, since web-app logins live in Firefox profiles and app folders, not only the keyring. No keeps everything. If nobody answers (another profile logs in, sleep, power cut), the logins are cleared.

## Consequences

- With the guest turned on there are always two profiles, so boot always shows the profile picker (Claude's note).
- The profiles service needs a way to wipe and remake one home folder (Claude's note).

## Turned down

- Nothing was weighed against these rules; they were set directly.
