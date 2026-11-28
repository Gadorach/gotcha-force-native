# Retire gameplay without replacing the seat

The [installed gameplay receipt](api-map/native-gameplay-seat-release.json)
extends the [owned-body lease trial](owned-body-retirement-checkpoint.md).
The declared reserve is still Time Bomber. The two controls retire
the defeated normal Tau on seat 0 or seat 1, during the same frozen
`continuation-required` update.

## Release order

1. **Keep the old gameplay owner until presentation returns.** Preparation
   alone is not authority. Gameplay retirement requires the matching
   complete model-and-texture return from the current view and renderer.
   A foreign view, missing receipt, or partial texture return is refused.
   This is a scoped native order, not a reconstruction of the original
   actor and archive schedule.
2. **Refuse resident work.** An actual carrier from either side, a deferred
   effect, live source-motion authority, or an unspent contact prevents
   release. The engine does not discard active hazards or spend a carrier
   just to make a slot available.
3. **Invalidate the old seat's live references.** Drop its package
   binding, action state, stock and recorded input. Clear aim links to
   that seat, close already-spent melee windows, and remove journal
   entries naming the departed slot. Survivor history keeps its event
   types, cursor and totals, but old seat indices become tombstones.
   Unrelated published events keep their order.
4. **Retain the round.** The vacant physical record keeps the defeated
   pose's location for the stopped view; it owns no live actor package.
   The old fighter's combat totals are archived, the original KO debit
   remains recorded, and survivor HP, position, action, damage totals
   and draw binding stay current. There is still **90 Force**. No
   second debit is made.

Each installed control closes one spent strike, invalidates five survivor
history references, and drops one old-seat event. The survivor can draw
again through the same view. Both receipts remain current on the frozen
round; a restart cannot reuse them. Input cannot advance this vacancy,
and no successor is active. Time Bomber is still detached.

**No default gameplay change.** The shipped desktop refusal still applies.
This is a two-seat, normal melee trial with a recording renderer. It does
not qualify arbitrary actor/effect teardown, parts, audio, hardware,
replacement admission or resumed input.

The [pending reserve follow-up](pending-reserve-checkpoint.md) consumes the
two retirement receipts and binds a new generation without opening either
readiness gate.

The installed gameplay receipt reproduced under sanitizers, as did the
native accounting and portable duel-host tests. Both prior presentation
receipts reproduced byte-for-byte, and the default desktop Force smoke
passed unchanged.

## Reproduce

Use the installed [Tau accounting packages](ko-force-accounting-checkpoint.md)
and local Battle MVP stage art:

```sh
python3 -B tools/build_native.py --tests battle_reserve_preparation --jobs 1
build/direct/battle_reserve_preparation --gameplay-release \
  local/tau-ko-force local/content/native-battle-mvp-v1
python3 -B -m tools.analyze.native_gameplay_seat_release \
  build/direct/battle_reserve_preparation local/tau-ko-force \
  local/content/native-battle-mvp-v1 /tmp/opencode/native-gameplay-seat-release.json
```
