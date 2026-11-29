# Clip-exclusive ground pose recovery

An animated recipient can explicitly combine its flat standing pose
with its bound landing and recovery clips:

```text
ground-pose-recovery=clip-exclusive-v1
```

The row requires both `ground-pose` and `area-reaction-recovery` on
the same package. The combination is refused without the row. It
does not blend a recovery clip with standing leg IK.
Look remains a separate opt-in using
[`pose-look-tail-reset=area-recovery-v1`](native-look-recovery-reset-checkpoint.md).

| Phase | Pose and spring ownership |
| --- | --- |
| Ordinary grounded pose | The existing flat spring and leg solver run when their static floor queries admit the pose. |
| Airborne reaction and prospective landing query | Ordinary airborne pose clears spring velocity unless the separately [authored damped reaction](native-reacting-spring-checkpoint.md) is active. |
| Accepted recovery entry, drag, settle and recovery | The admitted clip sample supplies the local pose. Shared composition still applies the existing look and reaction modifiers, but the spring and leg solve do not run. |
| Idle and ground-pose markers, and the terminal sample | Clip ownership is unchanged. The terminal frame still publishes and fresh input is still closed. |
| Return to ordinary standing | Standing starts with zero spring velocity. A refused entry or later recovery sample falls back to the ordinary motor and uses its ordinary pose; the refused sample never becomes a pose. |

Paid launch and receiving queries do not advance the spring or the
recovery cursor. A completed clip publication carries zero spring
velocity into the next visit. The rule does not write roots,
grounding or heading, override stage contact, or consume the
recurring look-tail release event.

This is an authored boundary, not a replay of source mode-3
damping or source lane mixing. It does not bind retail keys
**19/20**, change default packages, or qualify dynamic support.

## Installed checks

The normal installed witness compares the actual queried and
published bone-one and foot matrices for all **20** program samples
against a clip-only control. The clip owns ticks **29–48**; ordinary
standing resumes on **49**. The witness checks a zero spring inlet
after completion, an entry refusal and a later sample refusal, and
observes a nonzero standing correction. A combined look run
checks that the recurring tail still releases independently of
standing pose and input ownership.

ASan/UBSan and GCC `-O2` passed. The installed Tau idle-scale and
three-Borg terminal regressions were unchanged. Python:
**1,224 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py \
  --tests native_projectile_placement,battle_landing_program,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose "$GF_BORG_ROOT" "$GF_STAGE_ART"
```
