# Decision 0025: Standard and restricted users, the admin PIN, and three kinds of PIN

Related: [One Unix user per profile](0002-one-unix-user-per-profile.md), [Boot shows the profile picker](0004-boot-shows-profile-picker.md), [Guest user](0026-guest-user.md); design doc: [Profiles service](../design.md#profiles-service); [profiles and sessions](../learnings/profiles-and-sessions.md), [parental controls](../learnings/parental-controls.md).

## Why

The lead set these rules on 2026-12-15, replacing the earlier PIN decision after more thought.

- **Names.** Every profile is a Unix user, and each is a standard user or a restricted user. Names by age (adult, kid) don't fit a household where a teenager, a housemate or an older relative needs limits. "Privileged" and "unprivileged" were turned down because in Linux documentation "privileged" means root.
- **Leaving.** With parental controls on, every other user's PIN is on, so a restricted user who leaves their profile can't get into anyone else's. Nothing needs to stop them leaving.
- **The admin PIN on every box.** Deleting a user and resetting a PIN always need the admin PIN, so every box needs one from the start.
- **No administrator account.** Any standard user may do privileged actions unless the admin PIN guards them, so an administrator account type adds nothing. The admin is whoever knows the admin PIN.
- **Restricted users' own PINs** let siblings keep their profiles apart while all of them stay restricted.

## Decision

### Kinds of user

- **Standard user:** not under parental controls. The first user, made when the box is set up, is a standard user.
- **Restricted user:** under parental controls: allowed apps, screen time, DNS limits.
- **Guest:** a built-in user, off by default, always restricted ([Guest user](0026-guest-user.md)).
- There's no administrator account type. **The admin is whoever knows the admin PIN.**
- Parental controls are on whenever at least one restricted user exists, the guest counting while it's turned on. There's no separate switch (the lead: "for now").
- Every standard user is in the group that may change box-wide settings; restricted users and the guest aren't.

### Privileged actions

Any standard user may do a privileged action unless the admin PIN guards it. Restricted users and the guest need the admin PIN for every privileged action. The admin PIN is needed for:

| Action | When |
|---|---|
| Resetting a user's PIN | Always |
| Deleting a user | Always |
| Making a user | While parental controls are on |
| Installing an app, for one user or the whole box | While parental controls are on; always for restricted users |
| Removing an app from the whole box | While parental controls are on; always for restricted users |
| Turning sensitive settings and features on or off | While parental controls are on, or "Admin PIN for privileged actions" is on |

The list isn't closed; more actions may join it. The "Admin PIN for privileged actions" setting makes every privileged action ask for the admin PIN, with or without parental controls; changing it needs the admin PIN.

### Three kinds of PIN

Every PIN is numbers only, 4 to 12 digits. Hearth checks PINs itself; they aren't Unix passwords.

1. **The admin PIN:** one for the whole box.
   - Set when the first user is made, at setup. It can't be skipped.
   - The setup step says plainly to write it down, because a lost admin PIN can only be fixed with a factory reset.
   - Changed in Settings › Profiles and parental controls › Admin PIN: the old admin PIN, then the new one twice. A new admin PIN that is the same as any user's PIN is refused; this tells the admin nothing new, since the admin PIN already opens every profile.
2. **Standard user PINs, and the guest's.**
   - Set when the user is made. Off by default; the user can turn theirs on at any time.
   - On, and can't be turned off, while parental controls are on or "Require PIN to log in" is on. "Require PIN to log in" is one setting for the whole box, covers standard users and the guest, and needs the admin PIN to change.
3. **Restricted user PINs.**
   - Set when the user is made. Off by default.
   - Parental controls don't turn them on. The user turns theirs on or off at any time.

Every user can change their own PIN. Resetting someone's PIN, and deleting a user, need the admin PIN. The last standard user can't be deleted, even with the admin PIN.

### Entering a PIN

- On the profile picker, a user is chosen first, then the PIN is entered ([Boot shows the profile picker](0004-boot-shows-profile-picker.md)). Hearth is used with a remote; no other way of typing is designed for.
- A **"Use admin PIN"** button sits next to the PIN box. With it, the admin PIN opens any standard user, restricted user or the guest. Without it, only that user's own PIN is checked. A PIN typed once is never checked against two PINs.
- Leaving a restricted user's profile needs no PIN.
- **Wrong tries:** after 5 wrong tries, each further wrong try brings a wait that doubles each time, up to 30 minutes.
  - Each user's PIN has its own count. The admin PIN has one count of its own, the same rule, which every admin PIN try adds to: from the picker's "Use admin PIN" or from a privileged-action prompt.
  - Claude's proposal: the first wait is 30 seconds; counts survive a restart; no count ever locks anyone out for good.

### Matching PINs

- Hearth doesn't refuse a user's PIN that is the same as the admin PIN or another user's. Refusing it would tell that user what the other PIN is. Each PIN is kept as a slow hash with its own random salt, so matching PINs look different when saved (Claude's proposal; where they're kept is still open).
- When another user sets a PIN that is the same as the admin PIN, the first user sees this at each login until it's fixed:

  > WARNING: Another user has set the same PIN as the admin PIN. Recommend changing the Admin PIN.

  - **Fix now** opens Settings › Profiles and parental controls › Admin PIN. **Fix later** closes it until the next login.
  - It goes once either of the two PINs changes.
  - If the first user has been deleted, it shows after the next correct admin PIN entry instead.
  - The user who set the matching PIN isn't told.

## Consequences

- Setup asks for two PINs: the first user's and the admin PIN.
- Whoever knows the admin PIN can open every profile. A restricted user's PIN keeps out siblings, not the admin.
- The profiles service compares a newly set user PIN with the admin PIN, and a new admin PIN with every user's PIN.
- Anyone guessing at the admin PIN makes the real admin wait (Claude's note).
- Turning the guest on turns parental controls on, which turns every standard user's PIN on (Claude's note).
- A factory reset from the recovery menu needs no PIN, so a restricted user can wipe the box and come back to one without parental controls. Accepted (the lead: a non-issue).
- How the admin PIN meets polkit, which decides by user and group, is still to design (design doc, [Settings app](../design.md#settings-app)).
- malcontent counts Fedora's administrators (`wheel` members) as parents and everyone else as a child ([parental controls](../learnings/parental-controls.md#who-counts-as-a-parent-c)). If Hearth uses it, standard users have to be what it calls parents (Claude's note).

## Turned down

- A restricted user needing the admin PIN to leave their profile.
- Users under parental controls unable to manage their own PINs.
- The admin PIN made only once parental controls are first used, so a household that never uses them never meets it.
- An administrator account type, and a box-wide admin PIN that belongs to "the family's parents" rather than to whoever knows it.
- Names by age (adult and kid profiles), "managed" and "unmanaged", and "privileged" and "unprivileged".
- Refusing a PIN that is the same as another.
- Checking a PIN typed on a profile against both that user's PIN and the admin PIN, and one wrong-try count covering both.
- The admin PIN toggle on the on-screen keyboard: the keyboard can only send text, so it can't tell the PIN screen which PIN is meant.
- Guarding the recovery menu's factory reset with the admin PIN.
