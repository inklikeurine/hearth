# Decision 0021: Every profile picks a PIN when it's made; parental controls switch adult PINs on

Related: [One Unix user per profile](0002-one-unix-user-per-profile.md), [Boot shows the profile picker](0004-boot-shows-profile-picker.md), design doc: [Profiles service](../design.md#profiles-service); [profiles and sessions](../learnings/profiles-and-sessions.md).

## Why it changed

The earlier PIN decision left PINs off by default and asked each adult to set one only when parental controls came on. An adult with no PIN could then stop parental controls from being turned on, or leave a profile a child at the picker could open. The lead, 2026-12-05: "Pins need to be created at account creation, but that doesn't mean they're on by default. The thinking is, that way if parental controls are enabled at a later date accounts already have pins that would be forced to 'enabled' at that time." The rest of the earlier decision is carried over.

## Decision

- Every profile picks a PIN when it's created, kid profiles and the first one made at install included.
- The PIN is kept but off until the profile turns it on. Kid (managed) profiles still enter without theirs.
- Turning parental controls on switches every adult profile's PIN on. It can then be changed but not switched off.
- Turning parental controls off leaves those PINs on, and each person can switch theirs off again.
- Users manage their own PINs; profiles with parental controls on can't manage theirs.
- Admins can set any profile's PIN to a new one, in case it's forgotten. A forgotten admin PIN means a factory reset.
- A user can set a hint, shown on the PIN screen.
- The admin PIN is one settable, box-wide PIN for the family's parents, not any profile's own PIN. It's asked for when someone first sets up parental controls; a household that never uses parental controls never meets it. Its setup flow is part of the parental-controls design.
- With parental controls on, a kid profile needs the admin PIN to leave.
- The admin PIN can guard settings, adding apps, and creating and deleting profiles. Each is a switch; all three are on once an admin PIN exists.
- Permissions come from Unix groups, which can also take permissions away.
- Hearth checks every PIN itself; PINs aren't Unix passwords.

## Consequences

- No account can block parental controls by having no PIN, and turning them on never leaves an adult profile open to a child.
- Profile creation, the install's first profile included, has a PIN step.
- Hearth needs admin machinery: a Unix group plus Hearth's own polkit rules, checked by Hearth's system services. Not built or tested.
- An admin can open any adult's profile by setting its PIN.
- Setting another user's PIN is a privileged job and goes through the profiles service.

## Turned down

- PINs on by default.
- No PIN at creation, with adults asked to set one when parental controls come on: one adult without a PIN could block parental controls.
- No admin at all, each profile managing only itself.
- An admin PIN set on every box at first install.
