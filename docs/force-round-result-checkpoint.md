# Explicit Force round results

Standalone package battles can opt into a **Force result rule** with
`--package-force-result` alongside `--package-ko-force TEAM0,TEAM1`.
The accounting option alone still uses the authored elimination rule.

The [source contrast](api-map/gg4e08-world-force-result.json) separates
two different events:

- In the [loaded three-Tau example](world-allied-ko-checkpoint.md),
  an allied KO exhausts team 0's Force and the original result pass
  selects team 1, even though team 0 still has a living fighter.
- In the one-row, two-Tau example, the original KO debits **90** from
  **180 Force**. The last fighter on that team deactivates on visit 125.
  The team still has 90 Force, and no winner or new archive request
  appears through visit 130. The old archive remains bound.

## Portable rule

The engine reads both pools **after the completed native update**:

| Completed update | Explicit Force result |
| --- | --- |
| Exactly one team has zero Force | The other team wins, even if the exhausted team has a living fighter. |
| Both teams have Force and living fighters | Continue. |
| Both teams have Force, but a team has no living fighter | Stop with `continuation-required`. No winner, draw, or series point. |
| Both teams reach zero Force in one update | Stop with `force-tie-unsupported`. No order-dependent winner or fallback draw. |

The last two outcomes are **native refusals**, not claims about what
original code displays. The native world stops at the KO update when
further play would require an unsupported continuation; it doesn't
reproduce the original retirement wait, release the archive, or
create a replacement. A manual restart starts a new round. Authored
roster series can award a point for a single-team exhaustion win only.
Timed roster presets are refused with this rule; it does not silently
switch to a vitality tiebreaker.

The [reserve preparation follow-up](funded-handoff-checkpoint.md) can
validate a declared body's assets at this refusal. It does not authorize
live replacement or resume the stopped round.

The option does not change hit rules, damage, KO costs, default round
behavior, Story, Challenge, or saves.

All 10 new source observations matched across O0/O1/O2; the earlier
match-end and allied-KO receipts reproduced byte-for-byte. Native
sanitizer tests covered the result selector, roster series, package
team contact, and the standalone-to-campaign boundary.

## Run

Use the [installed normal Tau accounting package](ko-force-accounting-checkpoint.md):

```sh
gf_native --battle-borg gg4e08:0807 --against-borg gg4e08:0807 \
  --package-battle-distance 90 --package-ko-force 90,90 \
  --package-force-result --trace-package-battle
```

`borg-force-result` reports the outcome, remaining pools, and living
seat mask. For the installed-package regression:

```sh
PYTHONPATH=. python3 -B tests/host/retail_ko_force_smoke.py \
  /path/to/gf_native local/tau-ko-force local/content/native-battle-mvp-v1 \
  --force-results
```

To reproduce the source receipt, build `retail_dual_scene_entry_fixture.cpp`
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests native_ko_force --jobs 1
python3 -B -m tools.analyze.retail_force_round_result \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ko_force /tmp/opencode/world-force-result.json
```
