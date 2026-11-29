# Experimental Battle Test presets

These layouts use the same native Battle Test as the ordinary Borg picker.
The presets do not edit extracted profiles or add runtime branches by Borg ID.
`base-` and `opt-` in a preset name describe the installed policy for that
trial. Both are **authored native tests**, not original gameplay. To compare
the two policies on the same exact Borg, use two fresh installs; there is
still only one package per identity in each install.

The optional [native X Fly test](native-type2-fly-checkpoint.md) adds
19 more layouts when the demo is assembled with `--fly-test`. It matches
meter and toggle timing using authored motion and no Fly attack.

## Prepare and play

Set `GF_CATALOG` to your local GG4E08 `catalog.gfbc` export, `GF_RETAIL_ROOT`
to the extracted disc root, and `GF_NATIVE` to the native executable.
See [roster extraction](retail-roster-extraction.md) for the inputs and
optional sound and name exports. This command leaves the ordinary roster
and any existing demo untouched:

```sh
mkdir -p local/battle-recovery-roster
python3 -B -m tools.extract.retail_borg_roster \
  "$GF_CATALOG" "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  local/battle-recovery-roster/borgs --role-clips --source-pace --action-clips \
  --basic-shot-test --basic-melee-test --cruise-lab \
  --projectile-continuation-test --projectile-contact-tail-test \
  --p125-air-points-test --ground-drop-limit-test --ground-drop-short-ledge-test

python3 -B -m tools.extract.interactive_battle_demo \
  local/battle-recovery-roster "$GF_NATIVE" local/content/native-battle-mvp-v1 \
  local/battle-recovery-demo --practice local/content/source-gred-ground-v9 --recovery-presets

local/battle-recovery-demo/play-recovery.sh
```

Run the same extraction without the last five opt-in flags, using different
output directories, to get the `base-` comparisons. `--practice` keeps the
dedicated G-Red/Sasuke practice packages. To get the Sasuke 45-unit drop
preset, omit `--practice`: that preset requires the extracted normal
Sasuke rules, not the practice substitute.

- **Rifle `line` / `offset`:** choose Machine Red, Cyber Mars, Proto Red
  or Proto Mars. At spawn, press **Space** once, without moving or switching
  aim. The targets are stationary; no second player is needed. The
  `line` opt-in lets each of the one or two carriers hit both targets once
  for one stock debit. In `offset` the second target is out of the line
  of fire. The baseline retires at the first target. Geometry,
  balancing, launch timing and damage remain native.
- **Jump points:** choose Angel Nurse, Angel Rescue or Nao. Tap **Shift**
  three times in one jump to empty the `JUMPS` gauge, then try **Alt+Arrow**
  while still airborne. The separate count does not charge another point
  for the dash. The combined `AIR ACTIONS` baseline blocks dash at its cap.
  A landing restores the points on the next grounded update in the opt-in.
  The test does not change jump height, input windows or clips.
- **Drops:** walk toward the targets with **Up**, without jumping or
  dashing. The two-color lip marks a flat authored step, not the original
  room or its slope. For example, the 140-unit p076 limit steps down the
  100-unit ledge immediately and falls from the 185-unit ledge. Its
  45-unit baseline limit falls from both. The p125 40-unit limit falls
  from a 45-unit ledge where the baseline steps down. The smaller
  50- and 70-unit presets show Acceleration Ninja and Alien Worm stepping
  down at their opted-in thresholds; Gatling Gunner is a fall control at
  100. These trials do not bind upward steps or new landing clips.

**Q** restarts and **Esc** returns to the browser when opened from it. Use
`play-recovery.sh --list` to see the generated names or pass one exact
filename to open a match directly:

```sh
local/battle-recovery-demo/play-recovery.sh opt-cyber-mars-rifle-line.roster
```

Add `--trace-package-battle` to a direct launch to see the per-carrier hit
recipients and stock debit in the terminal.

The ordinary `play.sh` and `show-attacks.sh` remain available. The
optional type-0 slot-tail rows are also exercised by ordinary B in the
applicable packages (including the reviewed p125 shots); there is no
separate type-0 preset or animation. Standalone authored size casts remain
available through the [size-duel presets](native-size-duel-presets-checkpoint.md).

For a headless comparison with a second install assembled from the baseline
extraction:

```sh
python3 -B -m tests.host.battle_recovery_presets \
  local/battle-recovery-demo-base local/battle-recovery-demo
```

To drive the generated ledges through the native walking controller:

```sh
python3 -B tools/build_native.py --tests installed_ground_drop_limit --jobs 1
build/direct/installed_ground_drop_limit --authored-ledges \
  local/battle-recovery-demo-base/borgs local/battle-recovery-demo/borgs \
  local/battle-recovery-demo/stages
```

The desktop setup drew all 25 opt-in presets at startup. In the scripted
Cyber Mars line match, one debit released two carriers and each hit both
receivers; in the offset control each hit only the first. The headless
comparison also covered the other three rifles, all three jump gauges,
and all six representative walking routes across the five ledge heights.

## What isn't bound

The [12 normal type-4 Dragons](dragon-air-cohort-checkpoint.md) share
checked meter arithmetic, but not one recovered entry, ascent, dash,
fall or landing schedule. Their existing authored mobility and attacks
still run. Neither the fall-wing damage shapes nor the Cosmic re-hit
sequence are bound: the original comparisons don't establish a native
shape lifetime or a general re-hit policy.

For the [19 normal Wings and Valkyries](type2-glide-cohort-checkpoint.md),
the shared helper can compute refill from an explicitly supplied inhibit
bit. It is not a controller that owns the bit, separate air count,
glide-dash transitions or floor callback. The
[X Fly receipt](type2-fly-cohort-checkpoint.md) adds toggle, exhaustion and
meter observations. The optional native Fly test owns those meter
transitions but does not reproduce the retail trajectory. Beam Wing
Blue/Red published Fly shapes without any proved hit, so Fly damage
is not bound either.
