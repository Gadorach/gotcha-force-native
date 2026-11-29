# Authored clip-driven area recovery

An animated normal recipient with
[`area-reaction-landing`](native-area-pose-landing-checkpoint.md) can opt into
the [portable slide and recovery](portable-landing-recovery-checkpoint.md)
using three exact, nonlooping clip windows:

```text
area-reaction-recovery=flat-program-v1|drag-clip|first|last|settle-clip|first|last|recovery-clip|first|last|idle-frame|ground-frame
```

Each clip is `group:choice`; each window is `0 ≤ first < last ≤ 600` and
must fit the bound clip for that rig. The recovery markers satisfy
`first < idle-frame ≤ ground-frame ≤ last − 2`. This keeps both markers
separate from the end even at the fastest playback rate. Missing and
fallback clips are refused. Combining with `ground-pose` requires
the [clip-exclusive opt-in](native-ground-clip-recovery-checkpoint.md).

## Ownership

- The opt-in begins only after the pose-aware floor gate and native
  contact accept landing. The native standing snap and resource reset
  still happen on that visit, with no extra slide movement. The drag
  window's first frame covers the accepted snap and slide entry. If
  that frame is unavailable, ordinary native landing stays in charge.
- The cursor belongs to the simulation. Drag playback advances at
  1.5 frames per visit, settle at 1, and recovery at 2 until the idle
  marker returns it to unit rate. Crossing the exact window end or a
  marker produces an event; no retail handoff-plus-visit constants are used.
  The shared pose sampler reads the integer frame of that same half-frame
  cursor. It does not advance it during a query or draw.
- The idle marker and ground-pose marker are separate from program
  completion. The authored full-body recovery clip remains the visible
  sample through its end; the idle marker does not mix in a retail lane
  or enable a leg solver. No held-word shortcut is exposed.
- Each slide proposal must stay on the selected flat plane and pass
  native stage, partition, body, and bounds checks. The current bound
  view must also accept the exact proposed sample. If either check fails,
  no part of the proposed step or cursor is committed. Ordinary native
  movement takes over. Damage, displacement and round end cancel the
  active program.
- A successful recovery owns motion and blocks new action input through
  the terminal sample. Fresh input is eligible on the following native
  visit. Grounding and either pose marker are not input grants.

The [authored recurring look tail](native-look-recovery-reset-checkpoint.md)
can use this program's completion without changing clip or input ownership.

The trace publishes `placement-area-recovery-phase` (landing entry,
drag, stop, landing wait, recovery entry, recovery wait, complete:
`0..6`) and `placement-area-recovery-pose` (idle bit `1`, ground-pose
bit `2`), with the accepted clip frame. A refused program has a separate
`placement-area-recovery-handoff` row.

This is authored gameplay, not replay of the original programs. The
original offset-relative root, directional and roll recovery, mixed
pose lanes, slopes, moving support, and retail keys **19/20** are not
enabled. Existing profiles have no row and are unchanged.

## Reproduce

```sh
python3 -B tools/build_native.py --tests battle_landing_program,native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native "$GF_BORG_ROOT"
```

The smoke uses three bounded windows from a real installed rig and checks
the exact phase/marker frames, including refusal of unavailable or
oversized clip windows. The window timings are test content, not package
defaults. ASan/UBSan covered the native program and motion refusal paths,
including exact and stale installed-view sampling. The detached replay
still matched all 45 regular visits and 21 controls. Python regressions:
**1,196 passed, 129 skipped**.
