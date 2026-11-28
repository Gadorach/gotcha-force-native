# Opt-in normal Time Bomber B package

`--time-bomber-placement-test` installs one normal Time Bomber
(`gg4e08:0106`) gameplay profile with a grounded **Set Bomb** on B.
Without the flag, the existing package output is unchanged.

The recipe joins the verified [normal B route](bomber-b-context-checkpoint.md),
[paid admission and refusal schedule](bomber-b-placement-checkpoint.md),
and [package bone identities](bomber-pose-binding-checkpoint.md).
It uses the native [dual-role placement](native-projectile-placement-checkpoint.md)
and [split launch query](placement-launch-pose-checkpoint.md); there is
no retail-ID branch in the engine.

| Boundary | Opt-in package |
| --- | --- |
| Input and pose | One grounded fresh-B action. It keeps the indexed native locomotion pose (`move` pose `none`), not the authored close-B clip or its follow-up. |
| Input cooldown | A five-visit gate on fresh B, qualified at source unit rate. It arms even on empty stock. Holding a blocked press does not queue it. |
| Stock and release | One unit from a ten-unit return-only pool, at authored frame 1 of a four-tick action. Empty stock refuses without a melee fallback. |
| Origin | Point bone 8 at `(32.116, 25.874, 0)` and direction bone 1 with signed yaw `+16384`. |
| Carrier | One HP, radius 20, initial native speed 5 and a fixed 180-update budget. The shared renderer draws the normal model's record 3. |
| Closure | Native linear motion and a simple body-contact proxy using raw power 30. No stage contact, copied HP table, terminal area, child, remote command, or X action. |

The record, operands and unit-rate input interval are source-backed,
but display sampling, release timing, flight and damage are **authored**.
The package does not model the original cooldown under slowdown.
The fixed native lifetime is not a port of the original countdown RNG.
The proxy uses raw power 30 as native damage, not the original
receiver-specific HP result. Close-B, audio and optional retail contact
modifiers are not grafted onto this profile.

The extractor validates the exact normal member, rig, motions,
level-one stock, hand parts, and the preceding receipts. It refuses
`--time-bomber-reserve-test` in the same run: that earlier package
is a melee-only reserve, while this one has a live carrier. The
placement profile has no KO Force cost or reserve permission.
This flag does not select the [separate Remote Bomber package](remote-bomber-placement-package-checkpoint.md)
or affect campaign paths.

The [native schedule checkpoint](native-placement-schedule-checkpoint.md)
describes the current cooldown binding and the authored Remote rig test.

Matched extractions of all **206** normal packages changed only
Time Bomber's manifest, catalogue, gameplay and source index, plus the
roster index. His visual and pose assets and all other packages were
byte-identical. The headless desktop control selected close B without
the flag; the opt-in used paid placement at both tested distances,
kept one carrier on held B, and submitted record 3 through the
shared renderer.

The installed ASan/UBSan control verified held and empty stock, expiry
without a terminal area, and stock return one visit before carrier
release when the only shape is occupied. The prior launch and reserve
readiness controls also passed, as did headless placement, stage,
reserve queue, Force, and Challenge smokes. Python: **1,135 passed,
129 skipped**.

## Reproduce

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  local/time-bomber-placement --role-clips --source-pace --action-clips \
  --basic-melee-test --time-bomber-placement-test

python3 -B tools/build_native.py --tests bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-time-package \
  local/time-bomber-placement local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/time_bomber_placement_smoke.py \
  build/direct/gf_native local/time-bomber-placement local/content/native-battle-mvp-v1
```

For a manual Battle Test, put the generated Time Bomber and a
compatible opponent under the host's `borgs/` root and select the
explicit `normal` variants. The headless smoke uses normal Tau as the
neutral opponent.
