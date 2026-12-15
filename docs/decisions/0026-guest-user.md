# Decision 0026: A built-in guest, always restricted, cleared when the guest leaves

Related: design doc: [Guest profile](../design.md#guest-profile); [Standard and restricted users, and PINs](0025-user-types-and-pins.md), [One Unix user per profile](0002-one-unix-user-per-profile.md), [Boot shows the profile picker](0004-boot-shows-profile-picker.md).

## Why

Visitors want to use the TV without signing in to the household's profiles or leaving their own logins behind. The lead set the first rules on 2026-11-25 and the Guest PIN setting on 2026-11-26, and on 2026-12-15 made the guest always restricted, with the same PIN rules as standard users. The rest of the guest needs more thought.

## Decision

- The guest is a built-in Unix user, off by default. Turning it on or off needs the admin PIN.
- The guest is always a restricted user: parental controls apply to it like any restricted user.
- Its PIN follows the rules for standard users' PINs ([Standard and restricted users, and PINs](0025-user-types-and-pins.md)). Settings › Profiles and parental controls has a Guest PIN setting. Resetting the guest's PIN needs the admin PIN, and the admin PIN opens the guest.
- A guest can open apps, change accessibility settings and join a network, but can't forget saved networks or see saved Wi-Fi passwords.
- Leaving asks "Clear saved logins?" Yes deletes the guest's whole home folder and makes a fresh empty one, since web-app logins live in Firefox profiles and app folders, not only the keyring. No keeps everything. If nobody answers (another profile logs in, sleep, power cut), the logins are cleared.

## Consequences

- With the guest turned on there are always two profiles, so boot always shows the profile picker (Claude's note).
- The guest being restricted means parental controls are on while it's turned on, so the guest's PIN, and every standard user's, is on then (Claude's note).
- The profiles service needs a way to wipe and remake one home folder (Claude's note).

## Turned down

- A guest that can be set as either managed or unmanaged.
