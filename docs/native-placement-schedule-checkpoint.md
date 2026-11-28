# Native placement input gate and post-debit pose

The normal Time Bomber placement opt-in now uses a **five-visit fresh
B gate**, based on the [joined source sequence](bomber-b-sequence-checkpoint.md).
A fresh B with one cooldown tick left before the actor update is accepted
when that update spends the last tick. A press blocked one visit earlier is
not queued, and holding it past zero does not fire. An open press arms
the gate even if the stock check refuses it. Stock refunds and carrier
retirement do not reset the clock.

The engine still starts the authored four-tick move and pays at frame
1, one native update after input. The gate does not advance or delay
that marker and does not import the original animation clock. It counts
native actor scheduler visits, not real time or a source slowdown rate.

At a paid marker, the optional alternate split launch uses the
**post-debit** count in that exact stock pool. A separate even-count
projectile is not created: this chooses only the point and direction
query for the same carrier. Missing either of the alternate bone
identities prevents package admission. A bad or unavailable selected
pose still refuses without a proxy. The normal Remote rig witness uses
point bone 4 and negative yaw at 8→7, then point bone 8 and positive
yaw at 7→6. In native pool controls, both refusal refunds make the
next payment choose the same odd branch again.

No default paid releases or retail-ID runtime branches changed. This
checkpoint's Remote rig test used an authored in-memory placement.
The later [Remote extraction opt-in](remote-bomber-placement-package-checkpoint.md)
uses these launch rows without claiming original action, flight,
damage, X, or terminal-area parity.

The ASan/UBSan run covered the native scheduler, placement pools,
installed launch poses, the extracted Time Bomber package, and reserve
readiness. The fresh GCC desktop build passed the extracted cooldown
and close-B control, default placement, stage, reserve queue, Force,
and Challenge smokes. Python: **1,139 passed, 129 skipped**.

## Reproduce

To reproduce, use the [Time Bomber package commands](time-bomber-placement-package-checkpoint.md#reproduce).
For the Remote rig control, run `bomber_placement_launch --installed`
on a qualified package set with both normal Bombers and supply the
same stage art. `native_projectile_placement` exercises the generic
parser, paid visits, carrier and shape pool refusals, pause, and new
rounds without retail input.
