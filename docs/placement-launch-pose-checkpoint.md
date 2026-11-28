# Sample a placement point and direction from one pose

An authored [`dual-role-v1` placement](native-projectile-placement-checkpoint.md)
can now declare a split launch:

```text
placement-launch=parent|8|32.116|25.874|0|1|16384
```

The row specifies the point bone, local XYZ, direction bone, and
signed local Y angle. `16384` is a positive quarter-turn; `-16384` is a
negative quarter-turn. Point position includes its bone translation.
Direction starts at local +Z, takes the signed turn, uses the other
bone's basis without translation, and is normalized. The projectile's
speed scales that full 3D vector. It is not flattened or replaced by an
aim ray.

## One paid marker, one pose sample

The shared battle scheduler issues the query only during the paid
release marker. The normal package view checks the exact round, actor,
package, and immediately preceding pose publication. It evaluates the
native release pose **once** using the existing socket sampler and
returns both values from that pose. Decorative or held display poses do
not stand in for the release sample. Both bone identities must resolve
at package admission.

If that query is missing, stale, foreign, ungrounded, or invalid, the
marker creates no carrier and returns its paid unit on the same
update. It logs `placement-pose-refused` without using a default
muzzle. `placement-pose-launch` names the allocated carrier and packs
the point and direction bone numbers in the high and low bytes of its
value. Carrier and shape admission remain separate. A placement with
no new row keeps its existing authored launch policy.

## Scope and verification

The native controls use a tilted, scaled direction bone and a differently
rotated point bone. They verify signed yaw, translation-free direction,
a non-planar velocity, and refusal of degenerate or mismatched poses.
An installed control runs three authored launches over the exact
[Bomber bindings](bomber-pose-binding-checkpoint.md):

| Rig | Point bone | Direction bone | Yaw |
| --- | --- | --- | --- |
| Time Bomber | 8 | 1 | +16384 |
| Remote Bomber, first probe | 4 | 1 | −16384 |
| Remote Bomber, second probe | 8 | 1 | +16384 |

Those controls use a local authored action instead of the installed
close-B action. They also refuse a missing bone in either role and a
pose from a different round even at the same tick. They do not
implement automatic Remote parity, source cooldown or pose timing, or
terminal areas. Neither retail package nor any default release changed.

The [Time Bomber package follow-up](time-bomber-placement-package-checkpoint.md)
uses this query in a separately selected normal extraction policy.

The native and installed controls passed under ASan/UBSan. The previous
pose-binding and reserve-readiness receipts reproduced byte-for-byte.
Desktop placement, portable stage, reserve queue, legacy Force, and
Challenge smokes passed headless. Python: **1,132 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch,native_projectile_placement --jobs 1
build/direct/bomber_placement_launch --installed \
  local/time-bomber-reserve local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/projectile_placement_smoke.py build/direct/gf_native
```
