# Opt-in native swept placement publication

`placement-shape=parent|swept-sphere-v1|0.5` opts an authored
dual-role placement into [swept publication](borg-gameplay-api.md#paid-placement).
It works with either constant-speed travel or the separate
[placement motion policy](native-placement-flight-checkpoint.md).
Undeclared packages still publish the existing sphere proxy.

## One carrier, one shape cell

The shape pool admits the paid carrier once. On each surviving
move, the same shape updates its geometry. A displacement over the
threshold changes it to a capsule between the previous and current
roots. The broad centre is the midpoint and the broad field adds
half the displacement to the core radius. Shorter travel keeps a
sphere at the current root and adds full displacement to the broad
field. Travel exactly at the threshold remains a sphere. No additional shape
cell or stock token is spent.

A commanded or expiring area still takes the committed carrier root,
not its broad midpoint. Closure removes the publication without
changing the separate stock and cell return visits. An opening that
cannot acquire a shape publishes neither a sphere nor a capsule.

## Two receiving boundaries

- Direct `placement-hit` queries the last publication frozen before any
  projectile moves that visit. The same geometry is used regardless of
  which carrier cell is stepped first. Earliest contact and tie order,
  body/stage precedence, hostility and the placement HP writer are unchanged.
- An owned-placement area runs after projectile movement and queries
  the current publication. It retains per-object de-duplication and
  the separate next-visit destruction/command arbitration.

The native receiving query finds first contact with the core sphere
or capsule. A broad-only overlap does not cause damage. The outgoing
placement still uses the ordinary native body sweep; it does not gain
an extra hit opportunity when the shape changes.

## Match scope

All **320** publications match the [loaded Bomber flight replay](bomber-flight-checkpoint.md)
on the same supplied roots, directions, countdowns, floor and phase.
The comparison includes kind, centre, core and broad radii, and capsule
endpoints, separately from the carrier root. This is not a match of
live release pose, original projectile/body pair selection, retail
damage, or hardware.

The installed headless smoke enables the new row on a disposable Time
Bomber and compares shape transitions on the same object against the
motion-only and default profiles. The unit tests also check both cell
orders, a latest-publication area hit, refusal with one shared cell,
the narrow end and side tests, and terminal placement at the true root.
ASan/UBSan placement, KO Force, installed B and reserve checks passed,
as did the headless area, Remote X and legacy controls. Python:
**1,168 passed, 129 skipped**.

No extracted package uses the new row. Retail keys **19/20** remain
unbound until the exact normal receiver and loaded release/terminal
geometry can be matched. Do not use a broad-only proxy to bridge that gap.
The [normal receiver binding comparison](remote-receiver-binding-checkpoint.md)
identifies the sampled slots and measures the remaining release gap.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_placement_flight,native_projectile_placement --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_flight_motion_smoke.py build/direct/native_placement_flight --swept
PYTHONPATH=. python3 -B tests/host/placement_flight_smoke.py \
  build/direct/gf_native local/time-bomber-placement local/content/native-battle-mvp-v1 --swept
```

Pass `--original-reports` as in the
[motion checkpoint](native-placement-flight-checkpoint.md#reproduce)
to compare the full traces from the qualified Time/Remote fixture.
