# Retire one body without resetting the view

The [native release audit](reserve-release-audit-checkpoint.md) found
that the ordinary Battle Test view's shared texture handles could not
safely be returned for a single defeated seat. Those default uploads
are unchanged.

The shared renderer now supports an **exclusive texture lease**. A
complete body set publishes together, using a bounded namespace that
legacy texture uploads, copies and deletes cannot claim. Equal pixels
on different seats are different owners. A lease cannot be used by a
different renderer, and retired numeric handles are not reused.
Dropping a lease alone does not call the backend; abandoned resources
remain unavailable until renderer shutdown. The trial explicitly retires
its outgoing lease between frames.

## Scoped native presentation trial

The [installed receipt](api-map/native-owned-body-release.json) uses two
normal Tau bodies with their own leases, plus a detached Time Bomber
reserve. Both bodies draw initially. On the native `continuation-required`
boundary, the trial retires the defeated seat's **model binding and ten
body textures**. It runs once with each seat defeated. The surviving
fighter keeps the same model binding and ten textures and draws again
through the same view. Stage textures are untouched.

Retirement requires a current, unborrowed body and a closed frame.
The old body is removed from drawing before backend deletion begins.
If deletion fails after a partial return, the old body stays unavailable
and no complete receipt is issued; the survivor still draws. Resetting
the round or shutting down the renderer invalidates the corresponding
retirement proof.

**This is presentation release only.** The defeated Tau remains the
gameplay incumbent at the stopped update. No generation advances,
no reserve is made active, and there is no change to input, collision,
Force results, saves or default package play. Parts, effect and audio
owners are outside this two-seat body-only trial. The viewport witness
uses a recording backend, not hardware.

The [later gameplay retirement trial](gameplay-seat-retirement-checkpoint.md)
uses this receipt to unbind the old gameplay owner separately. It still
does not commit or wake the reserve.

The renderer, installed reserve and stage viewport tests passed under
sanitizers, and both the new receipt and the earlier shared-owner audit
reproduced byte-for-byte. The installed desktop Force smoke still passes
with the default shared renderer.

## Reproduce

Use the installed [Tau accounting packages](ko-force-accounting-checkpoint.md)
and local Battle MVP stage art:

```sh
python3 -B tools/build_native.py --tests render_owned_textures,battle_reserve_preparation --jobs 2
build/direct/battle_reserve_preparation --owned-release \
  local/tau-ko-force local/content/native-battle-mvp-v1
python3 -B -m tools.analyze.native_owned_body_release \
  build/direct/battle_reserve_preparation local/tau-ko-force \
  local/content/native-battle-mvp-v1 /tmp/opencode/native-owned-body-release.json
```
