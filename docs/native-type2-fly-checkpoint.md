# Experimental native X Fly

The [original Fly comparison](type2-fly-cohort-checkpoint.md) now
drives an optional **meter and toggle** test for all 19 exact normal
Wings and Valkyries. Build a fresh local Battle Test with the ordinary
recovery flags plus `--fly-test`:

```sh
python3 -B -m tools.extract.interactive_battle_demo \
  /path/to/roster /path/to/current/gf_native local/content/native-battle-mvp-v1 \
  local/battle-test-fly --practice local/content/source-gred-ground-v9 \
  --recovery-presets --fly-test
local/battle-test-fly/play-recovery.sh opt-fly-0a00-wing-soldier.roster
```

Press **E** (controller **X**) to take off, then release it. Flight
continues until another fresh press or an empty meter. The **FLY** gauge
shows the actual native meter. The first press costs nothing, the handoff
four visits later costs 450, and active flight costs 80 per visit.
The recovery lasts 23, 31, 41, or 51 visits according to the exact
normal profile. Refill starts after the separate fall-entry update.
You can toggle from the ground or in ordinary air movement. A native
attack, dash, takeoff, landing, or interruption can prevent admission;
there is no queued Fly request.

Outside the toggle, the existing authored movement and air-action
budget still apply. The lift, steering, pose, floor and falling
trajectory are native test behavior. No original glide controller,
Beam Wing Fly hitboxes, re-hits, or pose equivalence are implied.
The one-local layouts use the same Workshop and stationary targets
as the jump-point tests. **Q** restarts and clears the meter state.

The camera fits Fly-enabled bodies using a padded envelope relative
to each actor's root. It follows real movement, but folding the wings
doesn't zoom the camera back in or pull its aim to one side. A larger
pose can expand the envelope if it exceeds the padding; a new round or replacement starts
with fresh bounds. Aim labels and stage occlusion still use the
current visible pose.

To check the actual animation rather than synthetic bounds alone, run
`installed_fly_camera /path/to/fly-demo` after building that test. It
checks Wing Soldier and Quick Valkyrie while they fly in both landscape
and portrait views.

The assembler checks each normal member and package digest against
the installed extraction and pinned source receipts. It writes
opted-in gameplay only to the new demo directory. A demo without
`--fly-test` keeps its existing controls and 25 recovery presets.

```sh
python3 -B tools/build_native.py --tests native_fly_toggle --jobs 1
python3 -B -m tests.host.battle_fly_presets \
  build/direct/native_fly_toggle /path/to/roster local/battle-test-fly
```

GCC and Clang ASan/UBSan both ran all 19 installed profiles through
exhaustion, an airborne second-press exit, and delayed refill. The
OpenGL Wing Soldier run showed `10000 → 9550 → 9470` and continued
charging by 80. The existing p125 installed count comparisons passed
unchanged. All 44 recovery and Fly presets drew at startup, and the
existing rifle, jump-point and ledge launch comparisons passed.
Python: **1,338 passed, 146 skipped**.
