# Authored area-reaction body heading

`area-reaction-heading=sector-turn-v1|duration|pose-rate` is a
recipient opt-in. The portable sector snap and signed turn reuse
the [qualified source arithmetic](remote-body-heading-checkpoint.md).
The native engine supplies the accepted bearing, the old body
heading, and a constant authored pose rate. It does not run the
source rate producer or replay a table of visit counts.

- A surviving hit with an accepted flight can prepare a turn. The
  engine publishes its first step after all contacts, leaving that
  visit's pre-pair receivers and paid launch untouched.
- Subsequent flight visits commit one body step only after native
  stage and contact approval. A landing query sees a copy of the
  candidate heading and root; it cannot commit them. Accepted pose
  retention still holds the same locals and recomposes them at the
  current root and heading.
- Landing, refusal, superseding damage, or round end releases the
  turn. A remaining budget is not forced to completion. The native
  recovery clip/slide keeps its own sample and axes; the source's
  later motion-yaw copy is not emulated.

The pose rate changes neither contact-origin flight nor the animation
sample clock. The source's asymmetric zero-rate step is retained: zero
is not a general freeze. Camera steering and attack aim remain separate.
Rotated receivers can affect later contacts; keeping the launch axis
unchanged does not guarantee identical hit admission in other layouts.
No default package or retail key **19/20** selects this policy.

The installed Remote/Tau witness compares rates **0.75** and **2**
to a no-turn control. Both opt-ins turn first on tick **12** and
land on **29**, with the same paid launch, root motion, aim, HP and
recovery timing. Both landing probes read the candidate facing.
Refusing the first probe on tick **28** leaves the previous facing
intact and does not start recovery.
The extended portable probe matches the three supplied source
sector snaps and budgets, all **148** observed turn steps, and
**nine** discarded rate controls. The pinned source receipt did
not change.

## Warmed three-Borg cuts

The [comparison](api-map/gg4e08-native-remote-heading-cuts.json)
uses a constant **1.5** pose rate and divisors **120/116/120** for
Sasuke, Remote, and Tau. No original turn state or per-visit rate is
injected. With and without the turn, the paid points, ordered events,
roots, stock and HP agree through all **56** visits after X. Six
area masks change, including one narrow mask, with no new hit in
this layout.

On the **15** actual receiving and late cuts, Tau's body yaw matches
from its hit. Remote's driven receiver gap falls from **0.266 to
0.008 units** at visit 3 and **9.664 to 6.862 units** at visit 19.
Remote's immediate late hit yaw gets worse (**1 → 70** turn units
of error), so the constant rate is not the source clock. Later
local pose, look cache, and geometry still do not match generally.

The installed witnesses and the unchanged terminal regression
passed under Clang ASan/UBSan and GCC `-O2`. The two warmed
comparisons produced the same receipt byte-for-byte, and the
turn-disabled look comparison reproduced its previous receipt.
Python unit discovery: **1,212 passed, 146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests battle_reaction_heading,native_projectile_placement,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose "$GF_BORG_ROOT" "$GF_STAGE_ART"
PYTHONPATH=. python3 -B tests/host/placement_heading_cut_comparison.py \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch "$GF_BORG_ROOT" "$GF_STAGE_ART" \
  /tmp/opencode/gg4e08-native-remote-heading-cuts.json
```

Use the [phase-fixture build flags](retail-code-atlas.md#shared-action-gate)
for the source comparison. The installed test uses the normal Remote
and Tau packages; the warmed comparison also uses normal Sasuke.
