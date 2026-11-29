# Authored idle-joint translation scale

An animated normal grounded package can bind one joint's keyed
translation to its exact idle clip:

```text
idle=0:0
idle-joint-translation-scale=0:0|1|0.92300928
```

The fields are the exact `group:choice` from `idle=`, a non-root logical
joint (`1..31`), and a finite scale in `[0.25,2]`. The example's decimal
rounds to the binary32 factor `3F6C4A56` from the
[Tau idle comparison](tau-idle-pose-checkpoint.md). Loading the
package checks that the bound rig uses the joint in an active pose
lane and that the exact clip supplies keyed X, Y, **and** Z tracks.
It refuses missing tracks instead of scaling bind translations.

The shared sampler applies the factor to fresh idle XYZ samples
before building the local pose. It does not scale motion on any other
role, even if that role names the same clip. It also leaves rotations,
scales, other joints, the actor root, and the separate collider root
alone. Paid launch and receiving queries use the same sampler.
A retained local pose already owns its sample and is not rescaled
when recomposed. The older whole-clip
`animated-translation-percent` cannot be combined with this row.

`idle-wrap=end-exclusive` and the opening idle frame remain separate
choices. No retail ID or default package gets a new scale or clock.

## Live flat-pose witness

The installed test uses the normal Sasuke, Remote and Tau packages,
with authored copies of Remote and Tau's definitions. Remote's two
actual paid B markers still take the previously qualified warmed
release points. Tau starts at a declared idle phase, wraps before
the observed queries, and uses the selected scale and flat leg solver
at resolved frames **25/26**. Those two authorized queries compare
the actual bone-3 receiving centre and the separate collider root
with the original terminal cuts. The bone-3 centre matches within
**0.000008 units**, and the two collider-root centres match
bit-for-bit. A later jump checks the unscaled air clip at the actual
receiver query.

This is a supplied flat-stage and opening-phase comparison. The
terminal area serves as a query witness; it does not recreate retail
damage, pair admission, full reaction timing, or keys **19/20**.

The retained-pose control confirms that rendering and receiving
both reuse a retargeted hit-visit sample at the moving root without
applying the idle scale again. ASan/UBSan, the optimized installed
witness, and desktop headless smoke passed. The source Tau-idle
receipt reproduced unchanged.
Python: **1,209 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py --tests borg_gameplay,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-idle-joint-scale \
  "$GF_BORG_ROOT" local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/opening_pose_smoke.py \
  build/direct/bomber_placement_launch build/direct/gf_native \
  "$GF_BORG_ROOT" local/content/native-battle-mvp-v1 --ground-pose --tau-scale
```
