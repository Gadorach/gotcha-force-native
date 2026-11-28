# Authored current-pose receivers for terminal areas

An authored area can now query [declared spheres and capsules](borg-gameplay-api.md#current-pose-body-receivers)
instead of the default body proxy. The attacker opts in with
`placement-terminal-area-body=parent|pose-v1`; the receiving package
owns its shape declarations. Neither declaration changes an
undeclared attack or receiver. No extracted package uses them.

## Pose and contact

- Once per terminal-area visit with a qualifying query, the engine
  snapshots participating receivers after movement, action progression
  and the earlier hit passes. All pose-based areas in that pass share
  the snapshot. The view supplies only points from the current bound
  body sampler. It does not use the last displayed pose, decorative
  transforms, attack release's forced aim, or interpolated transforms.
- Each sphere's broad radius is its core radius plus padding. Each
  capsule's broad sphere is centered at the segment midpoint and adds
  half the current segment length. A broad pass only nominates a
  candidate. Narrow contact uses the sphere centre or closest point
  on the capsule segment, with no broad padding.
- The existing relation filter still gates the query. Guard, damage,
  and body de-duplication use the same contact path after geometry.
  Several overlapping descriptors on the same body still yield just
  one hit or block. Receiver refusal never falls
  back to the legacy body proxy and never uses a partial sample.
  The area's publication, growth, return and placement-contact paths
  remain separate. Edited forms, source-owned receiver poses and
  body-only reserve replacement are not admitted by this capability.

The native unit test holds the attack sphere at the same radius while
a new receiver sample turns a broad-pass/narrow-miss into a hit.
It also checks inclusive tangency, endpoint projection, invalid or
missing samples, legacy defaults and parent stock return. The headless
smoke uses a disposable Time Bomber and Tau install and compares the
default proxy, a missing layout, a broad-pass/narrow-miss capsule,
and accepted capsule and sphere contacts from the bound rig.
ASan/UBSan placement, KO Force, gameplay, and installed B/reserve
checks passed. The original Remote narrow receipt reproduced
byte-for-byte. Python: **1,160 passed, 129 skipped**.

## Retail boundary

The [loaded Remote narrow replay](remote-area-narrow-checkpoint.md)
motivates the separation; it is not a native parity claim. This
contract uses authored geometry, inclusive tangency and constant world
radii. The [original capsule tests](retail-code-atlas.md#ordinary-spherecapsule-pairs-raw-broad-field-strict-narrow-test)
instead show strict sphere–capsule tangency and a distinct raw broad
field. Retail descriptor flags, receiver endpoints and scales, exact
pose timing and area placement geometry still need a matched
comparison. Keys **19/20** and retail package extraction are unchanged.
The [loaded geometry receipt](remote-area-geometry-checkpoint.md)
joins the original receiver slots and centres to the three HP writes,
but does not bind them to this authored contract.

## Reproduce

Use the [normal Time B extraction](time-bomber-placement-package-checkpoint.md#reproduce)
with normal Tau. The smoke edits only its disposable copy.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,native_ko_force --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_friendly_smoke.py \
  build/direct/gf_native local/time-bomber-placement local/content/native-battle-mvp-v1 --pose-receivers
```
