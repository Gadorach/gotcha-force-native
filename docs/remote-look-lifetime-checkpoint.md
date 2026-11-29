# Recurring look reset follows recovery, not landing

The [lifetime receipt](api-map/gg4e08-remote-look-lifetime.json)
joins **300 ordinary pose publishers** across the existing 100-visit
[Remote terminal replay](remote-post-hit-checkpoint.md). It follows
behavior bit `0x01000000` from the accepted hit to the first idle
publisher that no longer uses it.

| Recipient | First late reset | Ordinary reset visits | Landing handoff | Two-foot pose returns | First publisher without reset |
| --- | ---: | --- | ---: | ---: | ---: |
| Remote | 2 | 3–63 | 49 | 59 | 64 |
| Tau | 3 | 4–66 | 52 | 62 | 67 |
| Sasuke | 8 | 9–71 | 57 | 67 | 72 |

## Set and clear boundaries

- On the hit visit, the ordinary publisher still has the bit clear.
  The accepted-hit route through `8005C290` sets it at the
  `8005C468` store, before the post-pair pose publisher. This is
  separate from the [joint-list pose reset](remote-look-inlets-checkpoint.md).
- The bit survives landing and the return of two-foot pose mode.
  It clears when the **subtype-11 recovery program completes**:
  `8005D9B0 → 8006A474` masks `+0x5E0` with `00FF0003` at
  `8006A4A4`. The first ordinary pose after that call already sees
  it clear. The lower state is idle on that visit, even though the
  following normal idle visit is a separate boundary.
- In discarded recovery copies, setting the program-end byte at
  handoff age 11 clears the bit early. Masking the program lane on
  the nominal return visit keeps the bit set and the actor in
  recovery. The **six altered forks** preserve HP and tokens. The
  bit is neither an elapsed-visit timer nor a synonym for airborne,
  grounded, or a pose mode.

## The tail still does not write current matrices

In **24** discarded look-tail calls, the ordinary flight, landing,
two-foot and first idle cuts receive the same nonzero XY input and
the same forced no-aim condition. With the bit clear the output is
`0F5C/E148`; with it set the output is `0000/0000`. The Z angle,
composed matrices, root, heading, sampled locals and HP stay intact.
The shared portable look tail matches those reset/decay words.

This does not qualify every set/clear route or copy the lifetime into
the native engine. Any native opt-in needs a real recovery completion
event; neither clearing at native landing nor copying the measured
visit counts would reproduce this route. Default packages, body
heading, and retail keys **19/20** remain unchanged.
The later [authored native combination](native-look-recovery-reset-checkpoint.md)
uses flight and recovery ownership rather than copying these counts.

The O1/O2 source modules and ASan/UBSan and GCC `-O2` probes
produced the same receipt. The prior post-hit receipt reproduced
byte-for-byte. Python: **1,224 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_actor_look_tail --jobs 1
python3 -B -m tools.analyze.retail_remote_look_lifetime \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-look-lifetime.json \
  --look-probe build/direct/battle_actor_look_tail
```
