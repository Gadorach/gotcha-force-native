# A frozen seat has not released its owners

The [funded handoff](funded-handoff-checkpoint.md) proves the original order:
Tau's body cells and view wrappers return before Time Bomber's new generation
is admitted. Native `continuation-required` is not that release boundary.
The native round freezes earlier and retains its old actor and view.

The release audit is read-only. It inspects the exact declared seat
using the current world scope, KO debit and outgoing package definition.
A prepared reserve does not discharge any of the old seat's obligations.
The [installed audit receipt](api-map/native-reserve-release-audit.json)
records **one spent strike, five survivor history references and ten shared
body textures** still present at the stopped boundary.

## What is still owned

- **Gameplay:** The installed Tau case retains the incumbent definition,
  the spent strike window, survivor hit-history entries that name the old
  seat, and the published hit event. The KO debit is historical accounting,
  not a live attack owner. Clearing the old pad does not clear the strike,
  references, or history. Separate controls retain an actual projectile
  from either the defeated actor or the surviving actor. Neither carrier
  can be ignored just because the round stopped.
- **Presentation:** The old Tau model binding remains current after
  Time Bomber's detached body is prepared. An outstanding model borrow
  and an open render frame are independent blockers. A stale view or
  a different renderer using the same numeric texture handle is refused.
  Re-uploading a texture at the same handle also invalidates its old receipt.
- **Textures:** The ordinary package view uses immutable shared uploads.
  The private texture-release operation refuses an incumbent shared
  handle without calling the backend. Dropping the entire view expires
  **both** model bindings but leaves the old textures resident. Global
  renderer shutdown clears them; that is not a per-seat release and
  cannot authorize a successor.

This is a native body-only audit with a recording render backend, using
the installed normal Tau and Time Bomber packages and the existing
Battle Test view. It does not claim a drained GPU, old-archive release,
part or audio teardown, or resumed gameplay. Unowned spatial impacts
and historical accounting need not be confused with live seat-keyed
work. An empty transient scan would still not retire the incarnation.

**No commit or replacement was added.** The next usable boundary needs a
seat-scoped texture owner, per-generation reference invalidation,
and release receipts for both gameplay and presentation. Release must
leave the surviving seat and round intact.

The [later owned-body trial](owned-body-retirement-checkpoint.md)
proves the presentation return with an explicit lease; the default
shared-texture case still cannot retire a single body.

The 36-observation funded source receipt reproduced byte-for-byte on
O0/O1/O2. The installed desktop headless smoke still verifies the
unchanged accounting and explicit Force-result behavior.
The installed audit reproduced byte-for-byte under sanitizers. Native
accounting and portable duel-host sanitizer tests passed; the viewport
render regression passed without sanitizers.

## Reproduce

Use the installed [Tau accounting packages](ko-force-accounting-checkpoint.md)
and local Battle MVP stage art:

```sh
python3 -B tools/build_native.py --tests battle_reserve_preparation --jobs 1
build/direct/battle_reserve_preparation --release-audit \
  local/tau-ko-force local/content/native-battle-mvp-v1
python3 -B -m tools.analyze.native_reserve_release_audit \
  build/direct/battle_reserve_preparation local/tau-ko-force \
  local/content/native-battle-mvp-v1 /tmp/opencode/native-reserve-release-audit.json
```
