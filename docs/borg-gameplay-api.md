# Borg API Battle Test, version 1

This is an executable package API for a bounded two-actor native test, not
retail combat admission. It reuses the native battle world's movement/contact,
projectile pool, damage, model, animation and renderer. It doesn't use saves,
Story rosters or the solo controls demo. Packages declare intent and assets;
they do not supply executable code, slot numbers, engine addresses or world
mutations. Audit and catalogue sidecars are not executable.

## Try it

To test without game files, use the original
[Flight Stick and Jump Stick examples](demo-borgs.md).

```sh
# New output folders only. If G-Red is already installed, retain the old
# package outside borgs/ before installing this build of the same stable ID.
python3 -B -m tools.extract.portable_borg_preview g-red borgs/g-red-api \
    --practice local/content/source-gred-ground-v9 --battle-test
python3 -B -m tools.extract.portable_borg_preview arc-scout borgs/arc-scout
python3 -B -m tools.extract.portable_borg_preview grapple-scout borgs/grapple-scout
python3 -B -m tools.extract.portable_borg_preview charge-scout borgs/charge-scout
python3 -B -m tools.extract.portable_borg_preview blade-scout borgs/blade-scout
python3 -B -m tools.extract.portable_borg_preview rotary-scout borgs/rotary-scout
python3 -B -m tools.extract.portable_borg_preview bomb-scout borgs/bomb-scout
python3 -B -m tools.extract.portable_borg_preview remote-scout borgs/remote-scout
python3 -B -m tools.extract.portable_borg_preview seeker-scout borgs/seeker-scout
python3 -B -m tools.extract.portable_borg_preview guard-scout borgs/guard-scout
python3 -B -m tools.extract.portable_borg_preview impact-scout borgs/impact-scout
python3 -B -m tools.extract.portable_borg_preview wingmate-scout borgs/wingmate-scout
python3 -B -m tools.extract.portable_borg_preview rewind-scout borgs/rewind-scout
python3 -B -m tools.extract.portable_borg_preview wire-trail-scout borgs/wire-trail-scout
python3 -B -m tools.extract.portable_borg_preview anchor-arrow-scout borgs/anchor-arrow-scout
python3 -B -m tools.extract.portable_borg_preview target borgs/training-target
# Optional Sasuke test package (same duplicate-ID rule as G-Red):
python3 -B -m tools.extract.portable_borg_preview sasuke borgs/sasuke-api --battle-test
build/direct/gf_native --battle-borg gg4e08:0615 --against-borg test:target
build/direct/gf_native --battle-borg test:arc-scout --against-borg test:target \
    --demo-package-battle --trace-package-battle --headless
build/direct/gf_native --battle-borg test:grapple-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:blade-scout --against-borg test:target \
    --package-battle-distance 90 --trace-package-battle
build/direct/gf_native --battle-borg test:rotary-scout --against-borg test:target \
    --demo-package-battle --trace-package-battle --headless
build/direct/gf_native --battle-borg test:bomb-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:remote-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:seeker-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:guard-scout --against-borg test:seeker-scout \
    --trace-package-battle
build/direct/gf_native --battle-borg test:impact-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:wingmate-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:rewind-scout --against-borg test:target \
    --trace-package-battle
build/direct/gf_native --battle-borg test:wire-trail-scout --against-borg test:arc-scout \
    --trace-package-battle
build/direct/gf_native --battle-borg test:anchor-arrow-scout --against-borg test:arc-scout \
    --trace-package-battle
```

For a reproducible host check with the prepared local assets:

```sh
PYTHONPATH=. python3 -B tests/host/borg_api_smoke.py build/direct/gf_native
```

Add `--opengl` to use the desktop renderer. The smoke test builds temporary
packages and gives the battle host a stage directory containing no loose Borg
art, so it cannot pass by reading the old duel's model and motion files.
To check only the installed normal G-Red/Sasuke socket and movement changes,
run `python3 -B tests/host/borg_presentation_smoke.py build/direct/gf_native`.

The stage is shared with the existing native duel (`--battle-mvp-assets`).
Normal G-Red also uses that stage's qualified grids (`--source-ground-assets`,
default `local/content/source-gred-ground-v9`). G-Red uses his existing
qualified movement subset and a **test-authored** B attack. Its release
ordering and stock are informed by recovered neutral B. It uses the
recovered key-7 local muzzle offset, but its raw timeline, aiming, flight,
collision and damage are not the verified retail beam transaction.
Other G-Red attacks are not approximated or filled in.
Source G-Red is allowed only as the first actor against a declared stationary
target. This preserves the movement adapter's unsupported hit/other-actor
refusals. Opt-in Sasuke uses the authored grounded component and one paid
energy shuriken per release. Holding B can repeat after a check-only stock gate,
with a bounded five-cycle cap and a separate debit at each release marker.
Close B takes precedence when its range gate passes, including in Sasuke's
test package. Those choices are informed by the recovered B path, but
timing, movement, pose, geometry and contact are authored test rules. No
charged B or X is supplied for Sasuke. The default
Sasuke export remains preview-only. Arc Scout and Training Target use local art as test stand-ins and
have no retail ID or custom C++ callback. Arc Scout's X is a paid pair of
ballistic shots with a recipient modifier; it is not Revolver Gunman X.
Grapple Scout's X queues a caster pull after a real hit. Charge Scout taps
or holds X to select different attacks on release; the quick shot spends
stock, and the charged attack is explicitly stockless. An authored grounded Borg can also
fight another authored grounded Borg. Blade Scout's B chooses a close cut
or a ranged shot. `--package-battle-distance` changes the initial separation
in the native test encounter; it doesn't declare retail spawn rules.

Keyboard: arrows move, Shift jumps, Space is gameplay B, E is gameplay X,
Q restarts and Enter pauses. G-Red uses WASD/stick flicks for dash. Authored
grounded movement uses the MVP controller's L/left trigger dash input.
The scripted test runs at least one hit on either side of a restart and
checks movement and airborne state. `--trace-package-battle` logs the
round, tick, selected move, marker, debit, object result, recipient and
retirement. `--borg-variant` and `--against-variant` can request an exact
variant; this version only accepts the profile's declared base variant.

### Choose a roster

Add `--roster-borg TEAM ID` once per CPU fighter, with team `0` or `1`.
`--battle-borg` and `--against-borg` are the two local players on teams 0
and 1. Each team can have up to two additional fighters. For example,
using locally installed packages:

```sh
gf_native --battle-borg test:arc-scout --against-borg test:blade-scout \
  --roster-borg 0 test:grapple-scout --roster-borg 1 test:seeker-scout \
  --roster-borg 0 test:guard-scout --roster-borg 1 test:wingmate-scout
```

For a reusable roster on an authored stage, use
[`--battle-roster FILE`](portable-content-v1.md#reusable-battle-test-rosters)
instead of listing the fighters and spawn markers on every launch.
Use `--list-battle-rosters DIRECTORY` to discover presets and
`--check-battle-roster FILE` to check startup without playing. Use
`--browse-battle-rosters DIRECTORY` to pick and launch a preset in the desktop window.
Presets also support local co-op: set both local rows to team `0` and
add at least one CPU on team `1`. Set `locals=1` to play without a
second local player; only the first fighter is then under local control.
Set `rounds-to-win=2` for a first-to-two
match instead of playing isolated rounds. Add `round-seconds=45` for a
round timer; expiry compares the teams' remaining HP fractions.

CPU fighters use the package's move range and timing. They close in for
short-range attacks and prefer a ready B attack. They can use X when B
isn't ready, including while B's stock refills. They check entry stock
and the first release cost, and release held fire when that weapon empties.
They can hold for a charge and take a simple jump for air-only attacks.
For direct melee they also check the target's height. They can hop to
meet a reachable high target if the move is allowed in the air, but do
not try to jump to unreachable targets or turn a grounded move into an
aerial one. This is a planning estimate; contact is still resolved at
the move's actual active frames.
The normal scheduler still owns move selection, ammo, release timing,
and contact. In this native test AI, short-range fighters with ordinary movement can go around
authored partitions or turn toward a different enemy with a clear
approach. This changes their aim, not which body an attack actually
hits. They do not plan around fighters or floor hazards.
The planner does not reproduce retail tactics or tap combos.

By default, both local players move relative to the same resizable camera. It fits
each living fighter's posed body and collision proxy without rotating
when an aim target changes. Aim labels sit above the visible body.
Health and KO status are grouped by team; very small windows show
surviving fighters per team instead.
Authored obstacle fades in this shared view account for both living
local players, not just the player in the first slot.
For two opposing locals, `--split-battle` with either roster launch form puts
each player's camera, movement basis, aim label and obstacle fade in its own
half of the window.

The roster HUD shows ammo for each living local player. These are live
stock-pool counts, not a count of remaining attacks. B/X means that
both buttons reference the same pool. `REFILL` means its timed clock
is active; `RETURN` marks a depleted return-only pool, without
predicting when or whether it comes back. Attacks that do not reference
a stock pool show no counter. The HUD can omit extra rows in a small
window; `--trace-package-battle` reports local changes as `borg-ammo`.

Configured movement resources appear beside ammo: `LIFT` (remaining
powered-lift ticks), `JUMPS` (including takeoff), `AIR ACTIONS` (a shared
jump-and-dash budget), or `BOOST` (cruise boost units). These readings
come from the live native actor; they do not predict whether the next
input will be accepted. Fighters without one of these authored resources
get no movement counter. The trace reports local changes as `borg-mobility`.

P2 moves with I/J/K/;, uses H to jump, M to dash, comma to strafe, U
for B and O for X. N restarts, and keypad Enter pauses.
`--package-battle-distance` adjusts separation between team columns.

Aim starts on the nearest opponent. Press the controller's **right
shoulder** (P1 keyboard **Z**, P2 **.**) to cycle through living opponents
in slot order. The `P1 AIM` and `P2 AIM` labels show each player's current
selection. When a target is defeated, aim returns to the nearest living
opponent. Restarting clears both selections. Cycling does not turn the
body, retarget a committed launch or an in-flight shot, or override
physical contact. If co-op players aim at the same fighter, both
labels are shown above it.

Roster controls appear on pause. With `--split-battle`, each player sees
their own target, ammo and movement meters. Both team health panels and
the result are visible in each half. The default shared view shows both
local players' resources.

Explicit rosters require native package movement. Use the standalone arena
(`--battle-mvp-assets`) or an [authored stage](portable-content-v1.md#stages).
With an authored stage, supply `--borg-variant` and `--against-variant`
for the local players and one distinct `--stage-spawns` marker per actor:
P1, P2, then CPU fighters in `--roster-borg` order. Stage markers replace
the default team columns and cannot be combined with
`--package-battle-distance`. Additional packages use their default variants.
If using indexed damage, supply one rank per actor in the same slot order.
An optional third group in `--package-damage-indices` supplies one damage
table bank (`0` or `1`) per actor in that order:
`--package-damage-indices 7,7:0,0,0:0,0,1`. It does not change teams.

### Optional KO Force accounting

`ko-force-cost=N` declares a **1–32767** cost for an ordinary normal
package fighter. It is not a catalog/formation cost, HP damage, or a
default battle rule. Native package Battle Tests can opt in with
`--package-ko-force TEAM0,TEAM1`, supplying two nonzero budgets in
the same range. All participants must declare a valid cost. Source
G-Red motion, nonordinary damage kinds, and legacy Force/reserve
accounting are not admitted in this mode.

An actual positive-to-zero HP transition debits the receiving fighter's
team by at most its available pool, once per seat per round. A zero
crossing is reported separately from the native elimination or timeout
result. The KO pools are not inputs to the damage ladders. This does not
admit new contacts or perform replacement, and it is not a Story,
Challenge, or save capability. See [the normal Tau trial](ko-force-accounting-checkpoint.md).

The separate `--package-force-result` selector consumes those pools
after the completed update. A single exhausted team loses. Elimination
with unspent Force and simultaneous exhaustion stop without a winner or a
replacement. This selector is not implicit in a cost row or accounting
flag, and cannot be combined with a timed roster preset. See the
[Force result contract](force-round-result-checkpoint.md).

The [reserve body preparation trial](funded-handoff-checkpoint.md) is an
internal boundary check, not a new gameplay row or live host option.
It binds detached assets only; it cannot advance a seat or resume a
refused round.
Its [release audit](reserve-release-audit-checkpoint.md) can report remaining
incumbent owners. It does not make a new generation available.
The [owned-body trial](owned-body-retirement-checkpoint.md) can retire one
seat's model and textures in a recording view without retiring that actor
from gameplay. Ordinary shared-texture views do not opt in.
The [separate gameplay retirement trial](gameplay-seat-retirement-checkpoint.md)
requires that presentation receipt and leaves a frozen vacancy. Neither
receipt activates a reserve. The [pending reserve trial](pending-reserve-checkpoint.md)
uses both to bind a new generation, but still refuses input and receiving
queries until the [scoped readiness trial](reserve-readiness-checkpoint.md)
opens those gates separately and resumes the shared tick. The standalone
desktop Battle Test can opt in with an [authored reserve preset](authored-reserve-checkpoint.md)
that names the exact package and startup policy. Positive Force alone
does not enable that path. A [bounded queue](authored-reserve-queue-checkpoint.md)
can also name a second entry for the same seat.
In a preset, `damage-indices=7,7:0,0,0:0,0,1` stores the same selection
for both direct and browser launches. Supply one source, not both.
Explicit rosters do not combine with the mirrored `--demo-roster-battle`,
battle picker, or borrowed source-motion actors.

## Profile

In a `GFBORG 2` manifest declare `gameplay=gameplay.txt`. The file is optional:
its absence doesn't change discovery, previews, ownership or legacy practice.
This slice uses HSD body and motion assets through the existing shared
sampler. It requires an exact, compatible rig and clips, with no fallback.
For an authored profile, optional `body-record=0` declares that only archive
record zero is the actor's body. The body root must match the declared rig.
Other records are not evaluated as body skin or drawn; separately declared
parts still have their own validation. The selected body keeps the strict
material and skin rules: this does not enable normal repair or shape
deformation. Omit the field to keep legacy archive-wide validation. The
field cannot override the exact G-Red binder.
Optional `body-material=immutable-highlight` admits exactly the reviewed
immutable highlight stage (`flags=0x00030082`, `src=4`, identity texture
matrix, weight one, no TEV). In battle, the shared draw path generates
highlight coordinates from the transformed normal, current camera and
eligible scene light. A light-list change invalidates the cached draw
even at the same pose. Inspection and the no-light control use the constant
`STQ=(1,1,0)` path at UV `(0.5,0.5)`. This does not admit other mode-2 stages, generated
coordinates outside that signature, or the general preview relaxation.
Optional `idle-loop=authored-bit` and `walk-loop=authored-bit` admit
their respective clips when every animated joint carries only the supported
AObj loop bit and shares a single end frame. The native locomotion clock
still samples the bounded clip; it does not execute the source AObj
lifecycle. Unnamed roles and action clips remain strict. The walk option
requires animated grounded locomotion, not a cruise-entry or source adapter.
`idle-wrap=end-exclusive` is a separate sampling policy for a normal
animated grounded package without cruise. It requires a positive
integral last sample `E` on the loaded idle clip and loops through
`0..E-1`, instead of the default `0..E`. It neither relaxes the
clip loader nor changes other roles. An authored roster can separately
[seed the initial idle sample](portable-content-v1.md#reusable-battle-test-rosters).

`ground-pose=flat-legs-v1|clearance|max-drop|query-band` optionally
adapts a normal animated grounded pose on static flat ground. Pair it
with one to four distinct terminal leg chains:

```text
ground-pose=flat-legs-v1|15.86|40|10
ground-leg=14|15|16|-2|3|1|2|3
ground-leg=17|18|19|-2|3|1|2|3
```

Each `ground-leg` names logical hip, knee and foot bones, then the
signed primary, hint and bend axes for the chain and primary and hint
axes for its foot. `1/2/3` are X/Y/Z. Signs are meaningful. A chain and
the exact rig must agree: the leg is a non-overlapping, terminal
hip→knee→foot branch under bone one. `clearance`, `max-drop` and
`query-band` are in world units (0–300, with `max-drop` at least 0.01).

This adjusts the pose only; it cannot ground a Borg, move its gameplay
root, or acquire support. The same static floor must be flat and
coplanar with the grounded root at the queries that the solve uses.
Air, defeat or an unavailable/incompatible selected floor clears the
pose velocity and uses the ordinary pose for that tick. A numeric or
rig failure refuses the solve rather than publishing part of it. The
round owns the same stage provider for movement and pose sampling and
must publish tick zero and consecutive poses. Preview queries do not
write velocity; a same-tick view repeat reuses the original inlet.

`ground-pose-reaction=damped-y-v1|factor` optionally uses
[damped local Y](native-reacting-spring-checkpoint.md) while an
accepted terminal-area flight owns this recipient. It requires
`ground-pose`, accepts a finite factor in `[0,1]`, and uses no leg
solve. The current pose and any scoped landing query use the
preceding published velocity; only publication commits the damped
result. It is not an airborne rule for other movement. An admitted
exclusive recovery clip takes precedence.

`ground-pose-recovery=clip-exclusive-v1` explicitly
[combines flat standing pose with clip recovery](native-ground-clip-recovery-checkpoint.md).
It requires both `ground-pose` and `area-reaction-recovery`. Bound
recovery samples, including the terminal frame, bypass the spring
and leg solve and publish zero spring velocity. Ordinary standing
resumes from zero. Pose markers do not grant input or end clip
ownership.

This scope does not combine with source movement, reserve handoffs,
rigid ground offsets, trailing chains, pose holds, decorative bone
motions/spins, or unscoped socket releases. It does not affect a profile
that omits both rows. See the [native ground pose checkpoint](native-flat-ground-pose-checkpoint.md).

An animated grounded package can declare `takeoff-clip=group:choice`,
`landing-clip=group:choice`, `dash-back=group:choice`, `dash-left=group:choice`,
`dash-right=group:choice`, and `air-dash=group:choice|start frame`.
These are exact local clips and must pass the strict loader. The air start
is an in-clip presentation offset, not a source-scheduled launch. Declare
`air-dash=none` to refuse airborne bursts while leaving ground dash enabled.
Omitting the new keys preserves older authored profiles.

`landing-sequence=end frame` opts a non-sliding normal grounded controller
into a timed landing with `landing-clip`. The end must match the actual clip
(1–600). After floor contact, the first attack check still uses the airborne
stance. The next check can select a landing attack, through the visit that
observes the end sample. The following visit returns to ordinary grounded
selection. A jump, dash or full-body action can replace the landing.
Without this declaration the existing short native landing stays in use.

`air-dash-sound=path` binds one local raw stereo 48 kHz s16le clip
(maximum three seconds). Only an animated normal grounded controller
with dash and aerial dash enabled can declare it. Cruise, powered
flight and flight toggling are excluded. A successful ordinary airborne
dash emits `air-dash-sound` once at wind-up entry, or at the native
burst start when no wind-up is declared. Held inputs, rejected requests,
ground dashes, charge moves, drive handoff and recovery emit no such
event. It shares the one-shot pool; `borg-air-dash-audio` reports its
own starts, contributing blocks and nonzero flag.

`push-weight=weight` with 1–12 body parts enables posed separation:

```text
push-weight=110
push-capsule=15|0|-43|2|0|5|-4|14
push-sphere=3|0|3|0|30
```

`push-sphere=bone|x|y|z|radius` and
`push-capsule=bone|ax|ay|az|bx|by|bz|radius` use local joint coordinates
from −500 to 500 and a world radius above 0.1 through 1000. Bones 0–31
must bind to the rig. Capsule endpoints must differ. Weight accepts 0
through 10,000,000. The minimum effective weight is 1. A body weighing
50,000 or more takes no displacement from a lighter body below that limit.
These declarations support ordinary animated, unit-scale, grounded
packages. They are separate from damage receivers and target anchors.

Both members of a pair must opt in. A round with a posed pair needs the
same live pose provider throughout. Mixed pairs use ordinary native
collision. After both actors move, the last declared part is tested
first. Each overlap changes the positions for subsequent pairs. The
actor remembers contact with its current physical target for one visit.
Walls, allies, changed targets and legacy body proxies cannot supply
this condition. It supplements the approach distance checks for
`step-strike` and `air-strike` and the entry aim check for `rush-aim`.
It does not admit an otherwise out-of-range close attack.

`stage-body=sole|limit|query-height` and one to four `wall-sphere` rows
enable static wall and ceiling contact independently of peer separation:

```text
stage-body=-5|7500|175
wall-sphere=root|0|60|0|60
wall-sphere=3|0|30|0|60
```

The sole is a signed offset from the feet (−500 to 500). The horizontal
limit is exclusive on both axes (1–100000). Query height (0.01–1000)
controls the floor search after a push. `wall-sphere=bone|x|y|z|radius`
uses joint 0–31 and local offsets from −500 to 500. `root` takes a vertical
offset at the feet with X and Z both zero. Radius is in world units,
at least 0.01 and strictly below 250. A part whose bottom is below the
sole skips this visit. Later rows are tested first.

The same animated, unit-scale controller restrictions apply as for
`push-weight`. The stage must supply the three static 500-unit grids,
and joint spheres need consecutive poses from the same battle view.
Each sphere sees earlier body and stage pushes. A rush with
`rush-pass-bodies` still tests the stage. A solid correction can raise
the actor onto a floor without starting a landing or changing velocity.
Arena bounds, authored partitions and mixed-peer blocking still use
native movement constraints. `--trace-package-battle` reports
`borg-stage-contact` with the stage correction and accepted position.

`ground-drive=entry|walk|dash` supplies ground-only speeds for an ordinary
grounded controller with dash enabled. Without `ground-walk`, walking applies the entry speed on
the first admitted visit and the sustained speed thereafter; a ground dash
keeps its entry direction. This key does not change action clocks.

`ground-walk=front|diagonal-front|side|diagonal-back|back|travel|steer|front-turn|back-turn|stop`
binds ordinary grounded turn and travel. The five entry speeds are
0–25 units per update; sustained travel is 0.4–25. Steering gain is
greater than zero and at most one. The two integer turn counts satisfy
`1 <= front-turn <= back-turn <= 120`. If `ground-drive` is also present,
its entry and walk speeds must equal `front` and `travel`.

The request chooses a sector from the signed yaw difference and moves
zero units. During the turn the fighter travels along the initial input
heading at the selected speed. Even a straight request spends its first
moving update at entry speed. Subsequent travel steers the body by a
truncated fraction of the remaining angle. `clear` stops on release,
`damp` uses a declared brake program and `native` keeps the provisional
brake. Dash, jump, strafe and interruption
end this walk. Collision and action priority remain native.

`walk-stick=radius` requires `ground-walk` and accepts an integer from
1 through 127. For P1 and a second local player with a movement frame,
a signed stick sample for ordinary walking is
neutral when `x*x + y*y < radius*radius`. Equality counts as movement.
The engine rounds an admitted direction to the nearest of eight headings
before applying camera yaw. A nonzero D-pad direction takes precedence.
The desktop adapter uses routed axes as provisional post-clamp units.
While WASD is held, keyboard movement owns both left-stick axes; release
restores the controller sample. World-space peer commands bypass this gate.
Omitting the row preserves continuous steering. CPU commands, strafing,
airborne control and dash direction use their existing inputs.

`walk-cycle=loop-start|end` requires `ground-walk` and a walk clip with
that exact integral end. `0 <= loop-start <= 255` and
`loop-start < end <= 8192`. The mode-2 blend takes the interpolated turn
duration. The target advances from zero, repeats the preceding sample
when blending ends and wraps to `loop-start` at the exclusive end.
`walk-reselect=last-sample|clip-end` is an alternative to `walk-cycle`
for a nonlooping walk with a frame wait and an instant restart. Both
require `ground-walk`. The wait checks the prior frame, so sample
`last-sample` appears before the next update selects sample zero.
Only the first selection blends. The maximum turn duration must fit
within `last-sample`, which must be below the exact clip end (at most
8192). For example, `99|140` plays samples 0–99 of a 140-frame clip.

`walk-stop=blend|idle-end` requires a walk clock and `clear` or `damp`. It blends
the last accepted walk or brake pose into the idle clip over 1–120 updates,
then continues the same idle cursor with loop start zero. Its exclusive
end must match the bound idle clip (1–8192). This only changes idle
playback entered from a walk. Both transitions use the same local
pose for pending sockets and display. Omitting a clock keeps the native
pose policy for that transition.

`damp` requires `walk-stop`, `idle-wrap=end-exclusive` and exactly one
of the following declarations. Release retains the travel heading and
speed for one displacement. Subsequent unit-time updates advance the
program, clear speed on terminal completion, multiply by `retention`
(strictly between zero and one) and move. The two forms are:

- `walk-brake=start|blend|retention` plays the tail of `walk-reselect`,
  starting one sample after the last walking sample. `start + blend`
  must precede the clip end. Completion tests the previous end sample.
- `walk-brake-clip=group:choice|end|blend|idle-wait|retention` requires
  `walk-cycle`. Play the separate clip from zero through its exact end
  (at most 8192), then blend to idle using `walk-stop`. The terminal wait
  tests elapsed idle updates, including the repeat at blend completion.
  The wait must exceed the idle blend and precede the idle end.

Both brake blends take 1–120 updates and must finish before the clip
ends. The native scheduler provisionally requests idle on the next
uninterrupted neutral visit after completion.

`ground-dash-timing=direction|cue|hold|speeds` optionally replaces the
fixed ground-dash clock for `forward`, `back`, `left`, or `right`. It
requires `ground-drive` and the matching dash clip. The clip advances
from frame zero to `cue`, then holds that frame while driving. Release
can enter the settle after the cue; the release update still drives.
Holding expires after `hold` updates counted from the cue. `speeds` is
a comma-separated list of settle speeds in world units per update, one
per following clip frame.
The dash cannot exceed 60 updates or run past its clip. Solid contact
and ledges still use native collision and can end the dash early.

`step-dash=rest|near distance|far distance|angle|far angle|turn share`
opts into constant-speed, non-sliding steps. All four timed clips must
end exactly at the last settle sample. `rest` is the first standing
sample, after the hold cue. One terminal wait follows the last sample.
Solid contact limits displacement while the sequence continues. Leaving
the floor or taking a hit cancels the step. Jump cannot interrupt this
dash. The stick direction holds the cue, including after an explicit
dash command. An analogue push can start a step on its own; keyboard
movement stays independent. Side steps bend toward the camera's forward
direction by `far angle` degrees beyond the far threshold, `angle` between
thresholds and `angle − 5` below the near threshold. A forward step keeps
its heading once inside the near distance. `turn share` controls how much
of the remaining body turn is taken each tick.

`ground-jump=launch|rise-visits|rise-gravity|fall-gravity|fall-steer`
supplies an ordinary grounded jump's entry speed, light-gravity duration,
two positive gravity magnitudes, and camera-relative fall steering speed.
The durations are in battle updates; speeds and gravity are in world
units per update and per update squared, respectively. Dash and airborne
relaunch exit this trajectory; the native controller still owns input
admission, the point count, and floor contact. Profiles without this key
keep the existing native jump.

`ground-jump-clips=rise|fall` binds two clips to that trajectory. Each
starts at frame zero on entry and holds its end sample. It requires
`ground-jump` and an animated body and conflicts with `takeoff-clip`.
`landing-clip` remains a separate role. Air relaunch uses the ordinary air
clip. The recovered flat-floor path requests landing on contact and enters
it on the next update if the actor is still on that plane.

`air-dash-drive=visits|speed|planar-loss|gravity|playback` optionally
sets the active burst for a grounded-movement profile with a bound
`air-dash` clip. The entry clears vertical velocity and travels at
`speed`. The burst subtracts `planar-loss` and `gravity` each update;
`visits` includes the entry. With `air-meter`, this count opens release
and landing, and held direction can extend travel. Numeric `playback` is the loop start used
when the clip reaches its end. `hold:N` instead stops playback at
absolute frame N while the drive timer continues. N must be between
the declared start and the loaded clip end, inclusive, and at most 600.
An admitted jump takes priority over the dash.
Touchdown, collision and relaunch can end the burst early. The native
dash admission and air-point rules still apply.

`air-dash-windup=clip|carry|forward|forward-diagonal|side|back-diagonal|back`
optionally precedes `air-dash-drive`. Entry plays the clip at frame zero,
scales incoming planar and vertical velocity by `carry`, and does not
move. Subsequent updates keep the reduced planar travel, apply the
air-dash gravity, and turn toward the direction chosen at entry. The
five values count these updates in 45-degree sectors from forward to
backward. The active burst follows on the next update. An earlier floor
or body contact or accepted relaunch can end the wind-up.

The optional `clip@N` form ends wind-up animation advancement after N
elapsed updates (1–59), including time spent blending. It requires
`air-dash-blend` with wind-up duration at most N. For example, `0:23@5`
with a five-update blend holds the target at frame zero until the drive
begins. Movement continues to use the turn sector's own duration.

`air-dash-turn=gain` requires wind-up. Active travel inherits the final
signed 16-bit body heading from wind-up. Each update, including entry,
adds the signed shortest angular difference to the current held direction
multiplied by `gain` (0–1) and truncated toward zero. Travel uses the
resulting heading. With no direction the heading stays fixed. Local
controllers use camera-relative octants when `walk-stick` is present;
world-space CPU commands retain their own basis. Recovery keeps the
outgoing heading and applies independent stick drift.

`air-dash-turn=gain|push` also admits an unspent analogue push from
`step-dash` during ordinary flight. The wind-up uses the saved octant
relative to the current view, including diagonals. Active steering
still reads the live direction. The explicit dash button, native
cooldown and dash limit remain available. Without `|push`, a stick
push alone cannot start an air dash.

`air-dash-ring-key=joint|record|age|scale|alpha` places a ring once
on entry to `air-dash-drive` for a normal profile. It uses the same
key limits, static banks and world-space transform as `air-strike-ring-key`.
An interrupted wind-up produces no ring. Dash and strike effects may
overlap and have independent clocks, even with the same record.

`air-dash-recovery=clip|end|retention|gravity|steer` requires `air-dash-drive`.
The integral end (1–120) must equal the loaded clip end. Use `start:end`
in the same field to begin partway through a clip; `0 <= start < end`.
For example, drive `hold:9` followed by recovery `10:34` plays through
frame 9, waits for the phase change and resumes at frame 10. Recovery retains
the final active speed, multiplies it by `retention` (0–1) each update and
adds independent stick travel (0–16). Gravity is positive (0.01–8).
The previous-sample completion check holds the terminal pose one more
visit. Fall switches to `air` and continues the same motion until landing
or cancellation. A blocked path stops the carried horizontal speed.

`air-dash-recovery-followup=end|blend` gives recovery a second clip.
The visit after the first clip reaches its end requests `air` at frame
zero. Recovery keeps its current speed, gravity, steering, floor policy
and age through that request. `end` (1–120) must match the loaded air
clip. `blend` (1–60) applies only to this second request. Its terminal
wait precedes the separate fall request, which starts a fresh transition
even though it uses the same clip. This field requires `air-dash-recovery`
and a positive fall duration in `air-dash-blend`.

`air-dash-blend=windup|drive|recovery|fall` selects unit-rate mode 1
for the named phases. Each field is a duration from 0 to 60. Zero keeps
the existing sampler; at least one duration must be positive. This
requires a normal animated `air-dash` body with one whole-body lane or
two primary lanes. Wind-up requires `air-dash-windup`; recovery and its
carried fall require `air-dash-recovery`. A drive-only declaration can
use the native burst. Flight toggles and powered flight are excluded.

On entry, the source is the preceding composed local pose. At age `a`
the source weight is `max(0, 1 - (a+1)/(duration+1))`. The target
holds its start sample through completion, then advances by
`max(0, a-duration)` frames. The same clock controls the recovery
completion check, extending the collider offset by the declared
recovery duration on uninterrupted travel. The other phase timers stay
independent. Socket queries and redraws use the same transition; a
presentation hold leaves the live pose available for the next entry.

`air-dash-floor-offset=height` requires recovery. The engine scales this
0–100 unit height with the actor during wind-up, drive and recovery.
The collider and follow-camera anchor use the shift; local bones retain
their own authored translations. On a qualified flat floor the root
can snap to `floor - height` without a landing request until the final
drive update. Recovery may request landing immediately. Fall clears the
offset. Other terrain uses native contact.

`cpu-scan-radius=radius` opts a roster CPU into nearest eligible rival
selection by squared XYZ distance, including the radius boundary (1–20000).
The later seat wins a tie. Human aim cycling and planar body queries stay
independent. Omit it to retain the authored CPU selection policy.

`cpu-pursuit=axes|arrival|timer-speed|amplitude` adds a clear ground
approach to the scan. `axes` is `xyz` or `xz`; arrival is inclusive
(1 through scan radius). The timer uses the **previous** XYZ goal distance
divided by `timer-speed` (0.4–32), truncated, doubled as a 16-bit count
and clamped to 90–360 updates. An unseeded goal gets 90. Steering scales
the signed stick components by 0.8 before truncation (amplitude 40–127).
At a radial magnitude of 30 or higher, the resulting octant supplies
the pad direction for walking. The scaled axes are retained for tracing;
they do not attenuate the walking speed a second time.
This option excludes cruise, powered flight and flight toggles. The
current native goal is a snapshot of the rival position. Native routing,
ally avoidance, close combat and action admission still apply.

`camera-follow=height|min|max|lower|upper|air-lower|air-upper` supplies the
actor anchor height, radius bounds and opponent projection bands for the
follow camera. Heights and radii are world units; bands are projected
vertical offsets. The camera follows the published actor root and uses a
native target proxy. Shared roster framing continues to use posed bounds.

`camera-body=height|width` declares unscaled dimensions (1–4000 each)
for an ordinary animated body with a `target-anchor`. These dimensions
are used only for framing a two-body shot.

`rush-hit-camera=move|ticks|reach|pitch|yaw0|yaw1|yaw2|yaw3` enables a
single-screen shot on the first hit response of an aimed rush. The owner
needs `camera-follow`, `camera-body` and `rush-aim`. The opponent needs
`camera-body` and the original retained anchor. Missing or replaced
targets cannot supply a new focus. The timer (1–600 ticks) includes the
wait for the target to come within `reach` (0.01–100) times the owner's
scaled width. Angles are signed binary turns (65536 units per turn).
Pitch must be strictly between −16384 and 16384. Each of the four
starting yaws (−32767 to 32767) has equal weight before an independent
mirror draw. Repeat a value to give it more weight. The shot keeps a
fixed direction and distance, follows the midpoint in X/Z, and ends
on expiry, loss of framing or action exit. Movement always uses the
ordinary follow camera.

For `grounded-v1` with `cruise-boost`, `body-motion=static-cruise` explicitly
binds a static rig. Such a package declares no motion bank or locomotion clips,
and uses `none` in each move's pose field. The usual move markers, collision
and sockets still run. Action pose offsets and animated/decorative part
bindings are not supported in this scope. This policy never substitutes a
static pose for a failed animated binding.
Alternatively, `cruise-entry=GROUP:CHOICE` binds one strict whole-body
motion-bank clip with `cruise-boost`. It replaces the four ordinary
locomotion rows and is mutually exclusive with `body-motion=static-cruise`.
The clip plays once per spawn and holds its final pose through cruise,
boost, and attacks. Moves in this scope use `airborne` and `none`, with
the same paid-release restrictions as other locomotion-preserving moves.
Draw and launch sockets sample the same pose; no action or boost clip is
substituted.
`body-motion=static-grounded` binds a motion-bank-free body to
`grounded-v1` without cruise. It takes no locomotion clips and permits
only grounded `none` moves under the paid-projectile constraints below.
The authored controller still handles travel, jump and dash; the body
does not need a clip to change position.
An authored `grounded-v1` move may also use `none` to keep its ordinary
locomotion pose while attempting a paid projectile release. This is
limited to paid releases without melee, held fire, deployment, fields,
guards, anchor markers, detonation, or action/decorative pose changes.
The package must still supply its exact four locomotion clips.

```text
GFBORG-GAMEPLAY 1
variant=normal
health=180
movement=grounded-v1|7|13|14
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
idle=0:0
walk=0:1
air=0:7
dash=0:2
stock=arc-stock|2|150
projectile=arc|bullet|2|52|5|0.5|0.06|8|100|12|stop-on-floor
on-hit=arc|walk-speed|60|30
move=arc-twin|x|20|grounded|24|0:2
release=arc-twin|6|arc-stock|1|arc
```

- `grounded-v1|walk speed|jump speed|dash speed` is a configurable native
  movement component, not a recovered retail controller. `stationary-v1`
  uses just `idle` and no moves or stock. `normal-gred-gfmm9` must bind the
  exact qualified normal G-Red practice assets and supplies its own locomotion.
- `ground-drop-limit=<units>` (`0..300`) overrides only the downhill
  threshold for ordinary, non-dash ground motion on a normal animated
  `grounded-v1` body. After native contact accepts X/Z, a drop at or
  below the limit snaps to the selected floor; a larger drop preserves
  root Y and leaves the floor. The step-up limit, peer and wall checks,
  air motion and landing stay native. The round must use its start
  terrain; this option does not combine with source-owned movement,
  the provisional walk lab, or reserve handoffs. See the
  [natural ledge comparison](natural-ledge-checkpoint.md).
- `dash-policy=disabled` is an explicit `grounded-v1` policy for animated,
  non-cruise bodies. Omit `dash` and bind exact `idle`, `walk` and `air`
  clips. Both ground and airborne dash inputs are refused; no other
  animation is substituted. Walking, jumping and move admission are
  unchanged.
- `cruise-boost=height|capacity|cost per tick|refill per tick|delay|minimum boost ticks`
  opts `grounded-v1` into the authored continuous-flight pilot instead of
  ordinary jumping. Cruise uses walk speed, travelling forward when there
  is no steering input; a fresh jump-button press starts boost at dash
  speed while meter is available. Release or depletion exits after the
  minimum boost visits, counting entry itself. At zero meter an unfinished
  latch stays active but grants no boost speed. Held input doesn't
  automatically start a new boost. Refill uses the previous boost state, not floor contact:
  delay-to-zero does not also refill. The pilot maintains the declared
  offset from accepted floor support and never publishes a landing.
   Ordinary locomotion uses `air`/`dash` clips for cruise/boost; the entry
   and static policies above use one shared pose. This does not reproduce retail
  vertical controls, landing callbacks, glide, or aircraft trajectories.
- `pose-ground-offset=<units>` (integer, `-1000..1000`) shifts the drawn body
  on Y and nothing else. The shift is applied inside the pose evaluation, so
  bounds, the camera fit and the draw all agree, while the actor's position and
  collision stay where they were. It exists for rigs whose authored bind pose
  floats above their root; the value is an authored presentation correction, not
  a recovered source height. Omit it and the pose is unchanged.
- `stock=id|capacity|refill ticks`: fills on the last debit's eligible timer
  expiry. Declare `on-return` instead of a number for a pool without a
  timer. Capacity is 1–255 units; individual debit fields keep their
  existing limits. Neither policy implies a refund on failed allocation.
- `stock-clock=id|add-on-debit`: opt a timed pool into a clock that
  starts on the first one-unit debit and adds one refill interval per
  subsequent debit. Stock returns as the clock crosses the interval
  boundaries, with full capacity at zero. Check-only gates never
  add time; a failed projectile allocation doesn't undo an accepted
  debit. The clock uses native simulation ticks, not recovered
  per-Borg source update rates. Return-only pools and multi-unit
  debits are not supported by this clock.
- `entry-stock=move|stock|minimum` adds a read-only stock condition
  to move selection (including held repeat re-entry). If the check
  refuses, a lower-priority eligible move can still start. It does
  not reserve units or change the timer. The selected move's later
  release still checks and pays its own cost; it does not select a
  new move when that payment fails. Omitting the entry check on an
  authored press action permits starting while empty, not paying an
  empty cue or retrying it after refill. See the
  [native stock cue comparison](native-stock-cue-checkpoint.md).
- `release-aim-gate=move|release frame|half angle radians|timeout ticks`
  holds one release marker until the current visible target is within
  the declared angle of the accepted body heading, or until the wait
  expires. A button release cannot replace the marker. The clock
  starts at the marker; the move holds that pose frame while waiting.
  Damage interruption cancels payment and emission, while movement
  and other actors continue. This pilot is for moves with a single
  release marker and no co-scheduled mechanics, not a retail VM
  instruction or a native frame inferred from a source visit.
- `turning-volley=move|close range|turn step|aim budget|rearm|repeat aim budget|wind-up clip|blend|wind-up end|shot end|terminal wait|repeat blend`
  binds a grounded press to one paid marker and optionally one distinct
  `release-followup`. Both shots require `continue-once-per-actor`.
  A tracked point at or inside the close range excludes this action.
  Entry probes the channel for feedback (`entry-stock-empty`) and can
  start empty. Each cue attempts a one-unit debit before any allocations.
  The pool refills on depletion. Entry stock gates, hold repeats,
  release aim gates and alternate pose clocks are incompatible.

  The heading uses signed 16-bit turns per visit. Entry turns once.
  While waiting, a failed turn spends aim time; a successful turn skips
  subtraction. A pending upper event freezes the VM step only. The
  post-update event must still be nonzero to pay, even on timeout.
  Once released, a fresh button press can buffer a successor. A positive
  rearm timer decrements without servicing the buffer until the next
  visit. An eligible repeat probes stock before cancellation and requests
  the shot prefix directly. An airborne successor is unsupported.

  Entry and grounded repeat install the pending rival and its actor
  generation. Switching targets mid-shot changes the pending selection.
  Losing membership or replacing the occupant invalidates the installed
  target. The next repeat can acquire the new rival.

  The unit-step VM stand-in uses `blend + wind-up end` for the marker
  and adds `shot end + terminal wait` for the initial duration. A repeat
  publishes its cue on request, then holds the shot cursor through the
  repeat blend. The profile loader checks both centre clip end frames.
  See the [rifle comparison](live-b-p076-checkpoint.md#native-grounded-rifle-test)
  for the bounds on targeting, animation and cancellation.
- `projectile=id|visual|count|planar speed|initial Y speed|gravity|spread
  radians|radius|lifetime ticks|damage|floor policy`. `visual` (`bullet` or
  `beam`) selects only the shared test rendering. `ignore-floor` skips the
  floor check; `stop-on-floor` retires at contact, and `land-on-floor`
  keeps the supported carrier in place. Both use the native floor proxy,
  not a general sweep against all stage geometry. Missing floor isn't
  replaced with a hit. For static walls as well as floors, use
  `stop-on-stage` with the qualified stage-segment service.
  The bounded duel aims horizontally at the other actor from a native
  root-relative muzzle proxy; initial Y speed comes from the projectile.
  The hit still needs
  actual swept contact. The `count` within a projectile uses simultaneous,
  all-or-none allocation. A paid follow-up makes a separate allocation.
- `origin=projectile|bone|local X|local Y|local Z|fixed` binds a logical
  rig bone and a local emission offset. It is sampled on the accepted
  action frame at the accepted simulation root, not from a previous draw.
  `target-height` instead of `fixed` adds a native initial pitch toward
  the opponent's body centre. Neither setting decides the recipient.
  Invalid bone bindings fail at load; an unavailable pose refuses a
  paid emission without substituting the root. Unbound projectiles retain
  the existing root origin. Emitter volleys still use their own positions.
- `launch-sound=projectile|path` binds a local stereo 48 kHz signed 16-bit
  little-endian PCM sample (up to three seconds). A successful direct
  action release starts one sample per accepted volley, including each
  separately accepted follow-up. Refused shots are silent. This is not
  a marker or debit sound, and doesn't run on detached emitter or child
  updates. The native SFX mixer uses bounded voices and drops excess
  requests without changing the simulation. Restart discards old tails.
- `release-sound=move|frame|path` binds the same PCM format to a specific
  paid release marker. It starts once after a successful debit, before
  attempting allocation. It can therefore play when a paid shot fails
  to spawn; it never plays on a refused debit. One actor cue covers a
  marker with follow-up shots. It neither replaces nor implies any
  `launch-sound` bindings.
- `launch-heading=projectile|body` uses the accepted body heading at
  release instead of the tracked or committed target direction. It
  still samples a declared `fixed` socket for position. Target-height
  sockets, sustained beams, and child or emitter projectiles are
  refused with this setting. It does
  not change presentation aim, steering after launch, or contact.
- `aim-lock=move|frame` freezes direct release aim at an accepted
  action frame, before any release on the same frame. Frame `0` locks
  on entry. Presentation uses the stored heading while the action
  is active; a socket still comes from the actual release pose.
  `target-height` uses a frozen centre-height slope, not a late
  retarget from the socket. A move without this binding keeps its
  existing aim behavior. Completion, interruption and each accepted
  repeat clear the lock; a new cycle can commit again. This does not
  steer the Borg, make a hit inevitable, or change the selected wall
  policy. Direct marker projectiles using guidance, held-fire actions,
  and melee moves cannot use this binding. Following emitters retain
  their own targeting policy.
- `look=projectile|size|R|G|B` is independent of launch and collision
  radius. In addition to `bullet` and `beam`, `shuriken` renders a
  spinning four-blade energy shape. `pose-start=move|frame` starts the
  action's visual clip at an authored frame without changing its marker
  clock. The release socket uses the same pose as the body. Changing the
  pose can therefore move the launch point and change time to impact.
- `pose-walk-aim=move|positive|centre|negative|upper blend|lower blend|return blend|turn|limit`
  selects three `group:choice` clips with the same end as the move clip.
  Requires `walk-cycle`. When a walk is active at admission, the upper
  lane mixes the centre and signed side clips. The lower lane keeps its
  own walking, stopping or restarting sample. The upper target stays at
  `pose-start` during entry. From rest, the move clip supplies the upper
  sample and the lower lane advances from zero during its own blend.
  A moving throw can return to the live walk or stop clip, extending the
  return if the lower transition has more time left. `turn` is 1–16384
  binary angle units per visit; `limit` is 16384–32767. Beyond that
  limit the pose-only binding uses its ordinary clip.
- `neutral-chain-preview=hex` opts a normal two-lane package into a
  **non-damaging** idle grounded B preview. It needs a retained B throw,
  a separate X, a preferred target, matching close range and ground pulse
  height, and both effect archives. Targets without a prepared point
  keep ranged selection. X has priority. The preview uses the prior
  completed pose, the shared ground step, native flat body clipping and
  a fresh-B continuation during the swing. The terminal pose is published
  before the native locomotion scheduler resumes.

  GFNC1 is at most 512 bytes, lowercase hex, big endian. Header: `GFNC`,
  byte version 1 and local group, signed 16-bit turn step, 32-bit model
  hash, 16-bit approach time, two byte choices. Fourteen floats follow:
  proximity, cap, three damping factors, movement epsilon, five dimensions
  and three ranges. Each of the two steps carries a 20-byte descriptor,
  three allocation bytes, one motion byte count, three `(u16 wait offset,
  u8 selector, u8 argument)` events, a 44-byte slash row and the motion
  stream. The slash row contains two record bytes, signed joint, group
  and lifetime halfwords, XYZ offset, speed, delta and XYZ scale floats,
  signed roll and unsigned flags halfwords. No sound or extra rotation.
  Only selectors 2, 1 and 3 in that order are admitted; 1 requests the
  projected child. GFMP readers retain their existing opcode restrictions.
- `neutral-contacts-preview=hex` adds non-damaging contact observations to
  that preview. GFHC1 is at most 4096 bytes before hex encoding. The
  header is `GFHC`, 32-bit version 1, model hash and uncompressed bank
  hash (big endian, same FNV-1a as GFMP). Five 24-byte reaction records
  precede a strictly increasing sequence of `(u16 offset, u8 nonzero
  value)` entries in a zero-filled 7840-byte bank. Both combatants need
  a bound bank for a probe. The shared bank reader, joint bounds and
  attack validators apply before playback. The preview accepts two finite
  hand spheres, a non-repeating quad group and ordinary receiving spheres
  or capsules. Each receiver keeps a private 48-token history. No
  observation alone authorizes a hit award, damage or reaction dispatch.
- `neutral-response=path` supplies a package-local GFNR1 bank for an
  explicit `--neutral-response-duel`. Both fighters need this declaration,
  the two preview declarations and `ko-force-cost`. Only standalone
  elimination with physical seats 0 and 1 on teams 0 and 1 is admitted.
  A regular preview remains non-damaging. The response duel uses setting
  7, rank 0 and the side number as the amount bank. Force starts at
  300 per side unless `--package-ko-force A,B` declares the two pools.

  GFNR1 is bounded to 1 MiB. All numbers are big endian. Its header is
  `GFNR`, u32 version 1 and two GFMP-style hashes for the model and
  common motions. Five u16 values identify self, peer, wear, impact and
  landing sound. Six bytes select the middle joint, two feet, selector
  and handler pair. Three movement limits and two matchup floats follow.
  At offset 52 each side has credit then defense rows, each with setting,
  rank, 32 HP and 32 Force floats. Offset 1108 holds 64 tier floats.
  The 1628-byte reaction section at 1364 contains ground and air strengths,
  translation scales, angle reset joints, 18 common prefixes and descriptors,
  their tails, two air loops, local idle, dimensions and six landing programs
  with descriptors. The prefix hash at 2992 covers all preceding bytes.
  A complete common motion bank starts at 2996. Hashes check binding;
  the program, motion, rig and numeric validators still apply.
- `neutral-sparks=team0|team1|delay|lifetime|gain|fade|extent` optionally
  enables contact art for `neutral-response`. The two record numbers
  select static art by sender team. Delay is in ticks, strictly between
  zero and the lifetime (at most 60). Gain multiplies initial speed to
  give the increment per tick. Fade is the alpha decrement beyond the
  sampled distance. Extent multiplies that distance for the stretch curve.
  Include both `neutral-wave` rows and all three flash layers. The contact
  rows must select 1 for each projected child and 2 or 4 for each hand.
- `neutral-wave=index|scaleMin|scaleMax|speedMin|speedMax|distanceMin|distanceMax|stretchMin|stretchMax`
  describes wave 0 or 1. Ranges are positive and ordered, with maxima
  16, 200, 10000 and 32 respectively. Wave 1 moves on its first tick.
- `neutral-flash-key=layer|record|duration|channel|time|value` describes
  layers 0–2 with independent `scale` and `alpha` curves. Each channel
  starts at tick zero and takes up to eight strictly increasing keys,
  through the layer duration (1–120). Scale is uniform, 0–4; alpha is
  0–1. The duration is exclusive for drawing. These declarations reuse
  the existing solo and split effect archives and leave GFNR1 unchanged.
- `neutral-sound=0|even-path|odd-path` binds the neutral response
  contact pair independently of the flash and spark rows. Both paths
  must resolve to bounded package-local stereo 48 kHz s16le PCM. The
  current duel supports lane zero, ordinary code `0x80` for both hands
  and both children, and `contact-sound-band=0` on both sides. The
  ordered hit proposal owns the four-tick sound gate. A committed
  `neutral-contact-sound` event names the attacking seat, receiver,
  melee token and variant 0 or 1. It uses the shared contact mixer
  without claiming a ranged move or projectile identity. Muting leaves
  events intact. Missing declarations leave the damage path unchanged.
- `neutral-motion-sounds=move|upper|lower|end|hex` follows the
  `neutral-chain-preview` row. It binds a model-matched GFSE1 bank to
  the two swings and one grounded `pose-both` action. The swing descriptors
  supply their own script indices. Upper and lower (0–127) select the
  action scripts; end must equal the loaded clip's end frame. The action
  starts at zero and cannot repeat, charge or use a separate action cue.
  Each selected script has one or two positive frame thresholds, with
  direct or unit-size sound selection. Rows outside the played window
  remain silent. `motion-sound` reports the sampled pose frame and cue
  number; the melee programs have no ordinary move ID.
- `neutral-motion-sample=cue|path` follows that bank and supplies a local
  stereo 48 kHz s16le clip (at most three seconds). Bind each referenced
  cue once, up to eight cues in 0–383. Missing samples and unused bindings
  refuse the profile. Motion events do not require a contact or a damaging
  duel.
- `neutral-landing-sound=cue|path` binds one additional sample from
  the same budget to a committed landing in a response duel. The cue
  must match GFNR1 and have its own sample slot. It produces a
  `motion-sound` event on the receiver at landing entry, frame zero.
  A refusal or interrupted flight cannot start this sound.
- `throw-aim=move|signed X|half angle|stationary turn|aim budget[|retain]` adds
  a grounded action handler to `pose-walk-aim`. The axis is `-x` or `+x`
  of the release joint, the angle is 1–180 degrees, the turn is 1–32767
  binary angle units and the budget covers 1–120 unsuccessful aim visits.
  A moving request outside the walk limit re-enters the stationary
  request on the following visit. Stationary aim turns the body and
  owns both lanes. Release needs the cue and either alignment or an
  exhausted budget. It accepts one paid, direct `target-height` socket
  after the upper blend, with one straight `stop-on-stage` projectile.
  It excludes guidance, independent aim locks, speed ramps and spreads.
  The engine tests the normalized hand axis against the full XYZ
  displacement from the retained socket. An accepted shot flies along
  that displacement (joint Z if coincident). No target or an angle above
  the limit uses actor forward, flattened if possible. This leaves target
  selection intact. A missing previous pose refuses the paid allocation.
  Optional `retain` applies to normal, non-repeating primary B throws.
  On action admission it captures the selected seat, generation and
  registered `target-anchor` identity. Both turning and release use that
  shape's latest completed point. Cycling the HUD target leaves the
  action reference intact. Losing membership or a registered point
  clears the reference. A moving arc refusal makes a new selection
  before stationary re-entry. A peer without `target-anchor` uses the
  native centre-height proxy on the retained seat. Legacy throws continue
  to use the currently visible opponent. Neither policy steers in flight.
  See the [Ninja example](sasuke-air-points-checkpoint.md#grounded-throws).
- `pose-both=move|blend` holds the action's start sample during entry
  on both lanes, then advances both together. Both pose policies require
  a grounded animated move on a two-lane rig with one upper root. They
  exclude each other, follow-ups, authored loop windows and turning
  volleys. Blend durations are 1–255 visits; entry blends must be
  shorter than the move. The native action clock still owns the markers.
- `pose-loop-window=move|authored-bit` accepts the uniform authored loop
  flag for one explicitly named action on a grounded record-zero body.
  Its native sample window must fit within the exact clip: it never wraps
  or runs the source AObj lifecycle. On a move with a pose follow-up this
  flag applies only to the initial clip. Mixed flags and other unsupported
  metadata still refuse.
- `pose-followup=move|switch tick|group:choice|start frame` plays one
  second exact local clip on a grounded, animated melee-only move. The
  switch must be after tick 0 and no later than the first melee-active
  tick. Before the switch the lead-in uses the ordinary `pose-start`
  clock; from the switch the second clip starts at `start frame`. Both
  assigned windows must fit, and the second clip uses strict metadata
  validation. No missing-clip substitution, loop, or blend is implied.
  This changes presentation only: the move, hitbox, activation, and
  damage clocks are unchanged.
- `target-anchor=descriptor|joint|x|y|z` identifies the preferred body
  point on an animated, normal, grounded record-zero rig. Both indices
  are 0–31. Offsets are finite joint-local units in ±4000. The descriptor
  identifies the shape within one actor generation. It does not add a
  receiver or grant damage permission. The bound pose provider must
  supply the preceding completed publication before every active visit.
  A stale provider refuses the visit. A masked or degenerate joint has
  no anchor. The HUD projects the current point, while the previous
  point and the entering owner's root and scale determine range.
  Older profiles without a declaration retain the body-bounds proxy.
  A sixth field, `target-anchor=descriptor|joint|x|y|z|sphere-radius`,
  supplies the preferred sphere's core radius (0.01–1000 world units)
  for socket guidance on an ordinary unit-scale body. Size receivers
  and special damage kinds cannot use this extension. It has no effect
  on the HUD range, melee admission or receiving geometry.
- `target-ranges=outer|melee` supplies two inclusive XYZ thresholds
  (0–40000 world units) for the optional opponent HUD. Melee uses the
  owner's current scale, with one quarter of the excess above 1. The
  four-toothed gear (48) gains spikes (50) only inside that threshold
  when the selected primary B move is melee and its entry range still
  holds. Zero melee range disables spikes. Both meshes use the same
  centre and rotation; the spike tips sit between the teeth. A ranged
  action keeps the plain gear even when the target moves closer.
  `80081018–80081034` selects the broken circle (49) only outside
  **both** cockpit ranges. Some profiles have zero outer range but a
  positive close range. Without thresholds the gear stays plain.
  The display has no authority over attack selection, hit tests or damage.
- `projectile-record=projectile|record|scale percent` replaces an `orb`'s
  procedural appearance with a static drawable record from the owning
  package's model archive. Record indices are 1–31 and scale is 1–400%.
  It is mutually exclusive with `look` and `projectile-animation`.
  The shared renderer positions the record at the accepted projectile
  location and applies the authored scale without changing collision,
  aim or simulation. Missing, empty or unsupported records refuse package
  binding rather than falling back to an orb. The record carries no
  scripted effects, animation clock or Dragon-specific behavior.
- `projectile-spin-record=projectile|record|scale percent|Y step` binds
  a straight `shuriken` to a model record with the same index and scale
  limits. The nonzero signed 16-bit step uses 65536 units per revolution.
  The velocity sets the orientation, then the record rotates around local
  Y, starting with one step on allocation. Split views and additional
  draws use the same simulation tick. Accepts `ignore-floor` or `stop-on-stage`; refuses
  gravity, guidance, speed ramps, placement, trails, procedural looks
  and separate projectile animation.
- `projectile-yaw-record=projectile|record|scale percent|Y step` starts
  from the launch heading and advances around world Y. Gravity does not
  pitch the model. The first step is visible on the allocation tick.
- `area-visual-key=projectile|record|static/material-zero|age|x|y|z|alpha`
  supplies up to 16 ordered scale and opacity samples per layer of an
  impact area or a paid placement's terminal area. Up to three records
  from `impact-record-bank` share one cosmetic lifetime. Ages are
  0–119, scales 0.001–4 and alpha 0–1.
  Interpolation is linear between keys. Each layer is hidden outside
  its own inclusive interval. `material-zero` binds the zero selector.
  Successful placement starts the effect. The last key determines its
  lifetime independently of damage queries. A terminal area starts its
  artwork only after shape admission. If the cosmetic pool is full, the
  existing procedural ring remains available and damage is unaffected.
- `ground-pulse=height|factor` enables a directional ground dash and
  landing effect for grounded profiles with all four `ground-dash-timing`
  rows. A normal `ground-walk` profile may also use the native dash
  controller without `ground-drive` or timing rows. It has no separate
  recovery phase. Height is 1–4000 world units and factor is 0.01–4. Body size
  scales both. The accepted root must be strictly less than half this
  scaled height from the floor. The effect stays at the sampled floor
  position. A dash uses travel yaw; a landing uses zero yaw.
  Air dashes, takeoff and pending floor snaps do not trigger these rows.
- `ground-pulse-key=dash/tail/landing|record|age|scale|alpha` follows
  `ground-pulse`. Each of the three segments needs 2–16 increasing
  keys starting at zero, one static record (1–255) from `impact-record-bank`,
  age 0–119, uniform scale 0.001–4 and alpha 0–1. Each final age defines
  the segment duration. Dash switches to tail at that age, preserving
  the previous sampled scale as the tail's multiplier. Landing plays
  independently. Both effects sample their final key, hide on the next
  simulation tick and release one tick later. The native eight-slot
  cosmetic pool drops requests when full.
- `ground-pulse-trail=melee/dash|interval|distance|offset` adds one
  optional travel trail. Use 1–120 visits, spacing 1–4000 and forward
  offset 0–4000. `ground-pulse-key=trail|record|age|x|y|z|alpha` supplies
  three independent scale components with the same limits as the burst.
  Only eligible movement visits advance the timer. A zero timer, reaching
  the interval or travelling at least the scaled XYZ spacing requests
  an instance. The saved point and timer update even if the pool is full.
  Successful allocation consumes one byte for artwork yaw before floor
  rejection. The travel heading determines the offset. Native battles
  use a deterministic cosmetic stream shared across seats, initialized
  on restart. Its phase in original matches is unknown. The `melee`
  trigger belongs to `BorgGroundMelee` and does not activate a close-B
  action or enable trails on ordinary dashes.
- `area-visual-split-bank=path` optionally selects a second package-local
  archive for `area-visual-key` layers and `ground-pulse-key` records
  in both split viewports. A normal profile must declare at least one
  of those effects and a distinct `impact-record-bank`.
  Both archives must load (4 MiB each at most) and bind the same declared
  record numbers and channels, even in solo play. Missing, linked or
  invalid declared archives refuse the package. Omitting this row keeps
  the original bank for both layouts. Keys, damage and lifetime are shared.
  Standalone `impact-record` bindings always use `impact-record-bank`.
- `projectile-record-trail=projectile|record|count|interval|scale percent`
  optionally draws another exact static record behind a `projectile-record`
  shot. It retains 1–5 previous positions on the projectile, sampled
  every 1–30 accepted ticks while it moves, and draws oldest to newest.
  Scale is 1–400%; missing or empty trail art refuses binding. History
  expires with the projectile and is never a child allocation, collision
  object, or independent effect clock.
- `impact-record-bank=path` and
  `impact-record=projectile|actor/floor/stage|record|scale percent|ticks`
  add a visual-only static record from a package-local archive. Record
  indices are 1–255, scale is 1–400%, and lifetime is 1–120 ticks.
  The lane must be reachable by the projectile. Only accepted terminal
  contact admits a draw at the final position; blocks, expiry and
  refused terrain queries do not. The pool holds 16 visuals and drops
  new submissions if full. Restart clears it. The visual adds no sound,
  collider, damage, child projectile or stock effect on its own.
- `impact-record-growth=projectile|end scale percent` optionally
  interpolates the impact record from its declared scale to the end
  scale (1–400%) over its visible ticks, multiplying its material alpha
  by the remaining lifetime fraction. The record must last at least
  two ticks and use source-alpha blending without depth writes. A record
  that cannot use the fade refuses binding; fixed appearances are unchanged.
- `impact-sound=projectile|actor/floor/stage|path` admits one package-local
  stereo 48 kHz signed-16 little-endian cue on the selected accepted
  terminal contact. It does not require an impact visual and never fires
  on blocks, misses, expiry, or refused terrain. Impact clips may last
  up to four seconds; launch, release and movement clips keep their
  three-second bounds. The shared SFX mixer owns playback; mute does not
  change simulation events, and restart clears active voices.
- `projectile-animation=projectile|spin radians per tick|pulse period|pulse percent`
  animates the rendered projectile on accepted simulation ticks since
  allocation, independent of its speed, gravity, and collision radius.
  `shuriken` and `orb` have visible rotation; other styles can pulse
  without spin. A positive pulse period (up to 240 ticks) grows the
  display size to its authored peak and back. Use zero period and
  zero percent for no pulse. Existing shuriken bindings without an
  animation row retain the original test spin.
- `part-spin=move|bone|axis|period|forward` adds a cosmetic local-axis
  spin while the move is active. Use `reverse` for the opposite direction.
  `part-motion=move|bone|group:clip|first frame|length` instead reads a
  loop from an authored clip for a specific decorative bone. It replaces
  that bone's render-local pose, and any declared spin adds on top. Both
  start with the action, not the first drawn frame. They are excluded from
  authoritative socket/FX matrices, body heading, and hit geometry. This
  supports a mounted spinner or independently rigged moving teeth.
- `part-scroll=move|bone|u|period|forward` cycles the U coordinate of
  eligible meshes owned by that bone during the action. Use `v` for
  the other axis and `reverse` for negative motion. The period is 2–240
  simulation ticks per repeat; the mesh must have explicit coordinates,
  an identity texture transform, and a repeating texture on that axis.
  Reflection, clamp/mirror and texture matrices are not scroll targets.
  A move can have up to eight
  decorative bindings total, and a scroll can run alongside bone motion.
  This is an authored presentation layer, not a retail material-script import.
  See the [retail attack-visual audit](borg-attack-visual-recovery.md) for
  the currently unbound exact cases.
- `part-record=slot|bone|default record` binds a named cosmetic slot to
  a logical bone. `part-swap=move|slot|first frame|last frame|record[|stock]`
  selects another published rigid model record for that slot, in an
  inclusive window of the accepted action's frame clock. Outside the
  window (including on interruption), the slot uses its default again.
  The optional stock ID requires a normally hidden slot and a nonzero
  replacement. It shows the item only while that channel has positive
  stock. Simulation publishes the balance after debit and refill; all
  views use the same result. Drawing never spends stock.
  `0` hides the slot; it does not select the body. Records are in the
  package model file and use shared model validation. Up to six slots
  and twelve prepared records are supported (material instances count
  separately per slot); a move can override each slot once. The slot
  follows rendered pose, including decorative motion, without
  publishing a socket, collider or child actor.
- `part-pose=slot|x|y|z|rx|ry|rz` places the record relative to its
  bone. `part-swap-pose=move|slot|x|y|z|rx|ry|rz` overrides that
  placement during the corresponding visible swap; otherwise a swap
  keeps the default placement. Offsets are local units (±1000) and
  rotations are degrees (±180). The renderer keeps the bone basis,
  transforms the offset through it, then concatenates local X, Y and
  Z rotations in that order. It does not modify the parent pose.
- `part-placement=slot|odd/even|growth` binds a fixed, nonzero part
  to the paid parent selected by `placement-command`. Both launch
  rows are required. The bone must match the odd (base) or even
  point bone. Each parity is unique and the slot cannot be swapped.
  The display offset stays independent of the launch offset.
  Scale starts at one growth step (0.001–1) and increases once per
  simulation visit up to 1. A debit resets the selected parity to zero.
  Stock below 2 hides odd; zero stock hides both. The mount visit
  precedes the carrier refund. Drawing additional views never advances
  growth. See the [Remote Bomber example](native-remote-bomber-battle.md).
- `part-basis=slot|world-zyx` keeps the mount point in the bone's
  local space, but uses world axes and unit scale for the record.
  It applies the configured rotations as `Rz * Ry * Rx`, without
  inheriting bone rotation or scale. The default uses the bone basis.
  `part-basis=slot|bone-zyx` keeps the bone basis but changes the local
  rotation order to `Rz * Ry * Rx`.
  `part-basis=slot|parent-aligned` uses the parent X axis, joint Y
  (or joint Z on degeneracy), and parent scale at the joint's origin.
  `part-basis=slot|parent-average` uses the mean of the parent's and
  joint's bases at the joint's origin. Both require a logical parent.
- `trailing-chain=bone|bone|bone[...]` gives a grounded record-zero body
  a native secondary-motion chain. It must name a terminal rig branch
  in parent-to-child order (3–8 distinct non-root bones, no side branches).
  The first joint follows the posed anchor; the remaining joints retain
  inertia and test their own static-floor heights while keeping the posed
  link lengths. Only the skinned presentation changes. The chain cannot
  change body height, landed state, hitboxes or launch sockets.
- `animated-translation-percent=25..200` (default 100) retargets only
  keyed local translations on an animated, grounded record-zero body.
  Rotations, unkeyed bind translations, model geometry, the world root,
  ground contact and animation timing are unchanged. Render poses and
  socket queries both use the retargeted animation.
- `idle-joint-translation-scale=group:choice|joint|factor` retargets
  keyed XYZ on one non-root joint in the exact declared `idle=` clip.
  It requires an active pose lane and all three translation tracks,
  accepts a finite factor in `[0.25,2]`, and cannot be combined with
  `animated-translation-percent`. It affects only fresh idle samples,
  not other playback roles, retained locals, or the actor/collider
  roots. See the [live idle-scale comparison](native-idle-joint-scale-checkpoint.md).
- `pose-look-tail=carry-v1|joint|reference|yaw+ limit|yaw- limit|pitch- limit|pitch+ limit|yaw+ weight|yaw- weight|pitch- weight|pitch+ weight`
  opts one normal animated grounded body into a [round-bound look cache](native-pose-look-cache-checkpoint.md).
  Joints `2..31` must be distinct and bind the rig; the driven joint
  cannot also be the upper-body action root. Limits and weights are
  signed 16-bit turn units and limits must have the indicated signs.
  `pose-look-anchor=receiver-index` makes one authored logical-bone
  `area-receiver-sphere` the target anchor (zero-based declaration order).
  Targets without an anchor are not replaced by an actor root.
  The previous completed view supplies the next visit's target and
  inlet; a surviving HP debit can reset the late pose without changing
  ordinary queries. Trailing-chain and legacy contact-pose-hold
  combinations are refused on opted bodies.
- `pose-look-tail-reset=area-recovery-v1` explicitly
  [combines look with clip-driven recovery](native-look-recovery-reset-checkpoint.md).
  It requires `pose-look-tail` and `area-reaction-recovery` on that
  recipient. The reset clears the tail's input to the **next cache**,
  not current angles. An accepted area flight or its admitted recovery
  owns it until completion or cancellation. The terminal recovery
  frame still publishes before fresh action input is admitted.
  The look/recovery combination without this row is refused.
- `body-mount=record|bone|x|y|z` explicitly assembles a record-zero body
  from static same-bank rigid subtrees. At most 16 mounts are allowed;
  each record/bone pair must be unique. The root uses the named logical
  bone and signed local translation (±4096); descendants keep their
  own transforms. This does not enable inspection-only materials,
  independently scheduled children, or additional colliders.
- `zero-reflection=hex-pobj-offset|count` opts a record-zero battle body
  into neutral `(0.5,0.5)` reflection coordinates for exact authored
  zero normals on an already supported mode-1 mesh. Up to four distinct
  meshes may be declared; each archive-relative PObj and exact decoded
  count (1–64) must match at bind time. Nonzero
  normals use the original path; the source normals, mesh data, and
  texture are retained. This is a native rendering policy, not a GX
  zero-normal equivalence claim or a general material fallback.
- `part-hierarchy=record` explicitly uses the shared static hierarchy
  path for a visible default part instead of the single-joint rigid
  binder. The exact record must qualify, and the same record cannot
  also declare a material clip in this mode. This does not instantiate a
  source child or enable its animation, collision or logic.
- `part-mount-spin=slot|x/y/z|period ticks|forward/reverse` rotates a
  visible mount about a local axis on the accepted round clock. The
  period is 2–240 ticks. It changes rendering only; sampled sockets and
  parent pose are unchanged.
- `part-swap-bone=move|slot|bone` changes the mount during the same
  visible swap window. Use it for a back-to-hand weapon transfer or
  to replace a hand-held part with a shoulder-mounted one. Outside
  the window or on interruption the default bone returns. This
  does not retarget a projectile origin or enable an emitter;
  those remain separate move bindings.
- `part-turn=slot|x step|y step|z step` limits each local angle's
  approach toward the current placement, in binary angle units
  (65536 per revolution, maximum step 8192). Zero snaps that axis.
  The angle survives a visible record swap and moves by at most one
  step per new presented simulation tick, not per draw. A hidden slot
  or reset starts turning from neutral next time. Skipped updates
  are not replayed; this is presentation, not a gameplay clock.
- `part-turn-start=slot|x|y|z` supplies initial signed 16-bit angles
  for `part-turn`. Each nonzero initial angle requires a step on that axis.
- `part-material=record|clip|first frame|last frame|loop` opts a used
  part record into its published material clip. `once` holds the last
  sample instead of looping. The inclusive window has 2–240 samples.
  Use `sample` with equal first and last frames for a fixed material
  selector (it never advances).
  Time starts at the first visible simulation update of that slot and
  record, and restarts if that slot changes away and comes back.
  Redrawing the same update does not advance the clip. Instances on
  different slots have separate clocks even when they use the same
  record. Stock-hidden placement slots continue sampling. A declared
  loop starting at zero can bind MObj AObj flag `0x20000000` when the
  stored end equals the period. A commanded projectile using the same
  mounted record and clip-zero loop samples it from its own birth tick
  unless it has an explicit team selector.
  This uses the shared MObj/TObj evaluator, not a source child
  lifecycle or a joint-animation override.
- `on-hit=projectile|walk-speed|percent|recipient updates` is optional.
  This walks through the accepted hit's actual recipient, never through
  aim. A surviving `grounded-v1` recipient takes it; unsupported movement
  components refuse it. It scales ordinary planar movement, not dash,
  jumping, input conditioning or animation clocks. Latest accepted effect
  replaces and refreshes the old one; expiry restores the base speed.
- `on-hit=projectile|pull-self|units` is another optional hit effect for a
  `grounded-v1` caster. The hit captures the actual recipient's X/Z at contact
  and stages at most one pull per caster per update. The next unpaused update
  asks the movement owner for one planar step toward that point (1–40 units).
  It doesn't track the target, move the recipient, turn the caster, or carry
  extra velocity into the next update. It takes the ordinary movement visit
  when it applies; a fresh jump, existing dash, landing, or hit lock refuses it.
  This is a short native flat-floor policy with midpoint/end support samples
  and a swept body check, not general wall or terrain traversal. Unknown
  support, height changes, body contact, or arena bounds refuse the entire pull.
  Older pending work never applies to a replacement round. A miss queues
  nothing. A projectile may declare both hit effects; neither is the other
  effect's precondition.
  `pull-queued` and `pull-applied` share the same round/object ID; refusal
  includes a reason, and a round-ending hit cancels its pending request.
  Outcomes are observable in the trace; branching to an authored follow-up
  animation is not implemented yet. This is not Switching Ninja's staged
  two-actor exchange.
- `move=id|button|priority|context|duration ticks|group:clip`: fresh `b` or
  `x` chooses the highest eligible priority, with `any`, `grounded` or
  `airborne` context. Up to ten moves can be declared. There is one active
  move per actor. Its authored clip advances on simulation ticks, subject
  to any action-specific holds.
- `range=move|units` adds an optional planar entry-distance gate (1–1200
  units to the remaining live opponent in this duel). Constrain the
  higher-priority melee row while leaving the ordinary shot unconstrained
  for a close/far split. Failing the gate on entry can select another row;
  once a move is selected, whiffing doesn't fall back to another attack.
- `melee=move|first frame|last frame|reach|radius|height|half height|damage`
  arms one actor-bound volume on the first active frame. It stays active
  through the inclusive last frame, then retires. Hit tests use a forward
  capsule in the actor's current body basis and an independent height band,
  not the aim point, the model mesh, or a shot object. A volume can damage
  the opponent only once. Interruption before arming prevents the volume;
  ending the action, ending the round, or restarting clears it. Melee
  windows are stockless; an optional projectile marker is a separate
  operation. This is native body-proxy contact, not recovered retail hit
  geometry, wall occlusion, or a continuous bone sweep.
- `full-body-action=move` samples all pose lanes from an animated action.
  It cannot be combined with walking aim, static poses or a two-lane blend.
- `swing-volume=move|first|end|kind|bone|ax|ay|az|bx|by|bz|radius[|repeat ticks]` binds
  up to four volumes to a melee window identified by its first frame.
  `capsule` transforms both points by the bone. `sphere` uses A and requires
  zero B. `placed-sphere` uses the socket origin and root axes. A placed
  group shares one socket. Spheres sweep between successive poses.
  The latest end must equal the window end. A missing pose refuses the
  window; the ordinary melee dimensions remain AI hints. By default a
  guard or hit spends the entire group. Ordinary receiving bodies use a
  native capsule.
  Direct spheres and capsules can optionally renew their group every
  1–127 simulation ticks. Time runs from appearance, including misses.
  The first new volume renews on appearance. Additional repeating volumes
  that appear together first renew one tick later. A repeating group keeps
  its object and sweep history; each recipient can be struck or guarded
  once until a volume renews the group. A refused pose ends the window.
  Placed swings cannot repeat.
- `attached-swing=move|extra visits|sound` spawns a single-strike child
  on the first frame of one `placed-sphere` group. All volumes must end at
  `first + extra visits` (0–127 extra visits). The child follows the same
  physical actor through action interruption. A missing pose, lost owner
  or out-of-bounds socket stops contact. The optional sound is `none` or
  a package-local stereo 48 kHz s16le PCM file up to three seconds long.
  A hit plays it on the next active visit. Guards and final-visit contacts
  are silent. Shape retirement and child release happen on separate visits.
  The native pool holds eight children, including those awaiting cleanup.
  Requires stage bounds and ordinary body kinds. Additional melee windows,
  combo links, held cycles, move contact sounds and move pose holds are
  unsupported on the spawning move.
- `strike-slide=move|gain|cap|turn degrees|near distance|damping|near damping|renew`
  drives a grounded strike from the initial gap, renewing at the optional
  nonzero frame. `combo-next=move|next|open` buffers a fresh press;
  `combo-next-hit` also requires an accepted hit.
- `chain-strike=move|turn|aim ticks|way ticks|drive|blind share|cap|near reach|damping|near damping|stop aim|renew`
  binds a grounded full-body press with a positive range, one unblended
  clip and posed volumes for every hit window. Entry requires a prepared
  target within scaled 3D range. Alignment and drive use the same units
  as `landing-strike`. The opening has 2–120 aim ticks after its entry
  turn. Subsequent `chain-only` stages require zero aim ticks. All links
  must share button, context and range, use this controller, and terminate
  without a cycle. A fresh press can latch only after alignment. The
  `combo-next` open value is the preceding sample tested before advancing.
  A successful link spends the press and holds position while selecting
  the next clip. The next visit consumes its drive against the retained
  target. `renew` optionally reapplies that drive on the given sample.
  Zero disables renewal; zero `stop aim` keeps turning through the end.
  Duration is the clip end plus one. The terminal wait moves before exit.
- `landing-strike=move|turn|aim ticks|way ticks|drive|blind share|cap|near reach|damping|near damping|stop aim|brake|acceleration share`
  requires `landing-sequence`, a grounded full-body press action, a positive
  `range` and direct swing volumes. Admission uses the prepared 3D gap and
  owner scale. The grounded slide is closed in the landing stance. The
  `turn` limit uses 65536 units per revolution. The opening holds frame
  zero through the alignment visit or timeout. The first
  drive uses `min(cap, planar distance × drive / way ticks)`; after target
  loss it uses range and blind share instead. Near damping applies strictly
  below `near reach` before regular damping. `stop aim` is the first
  unsteered action frame. `brake` starts a persistent acceleration equal
  to the incoming speed times the negative `acceleration share`. Each tick
  moves before adding acceleration. Duration must equal the clip end plus
  one. Held ticks are outside this duration.
- `step-strike=move|turn|aim ticks|way ticks|travel ticks|reach|speed|damping|spin ticks|share|mark|restart|brake`
  requires `step-dash`, a grounded full-body press, a prepared target in
  scaled 3D range and two segments of the same clip. The first advances
  through a blend and repeats one sample. The second starts unblended at
  its logical start minus one. Duration equals clip end plus two.
  `mark` pauses the first segment during aim and approach. The turn limit
  uses 65536 units per revolution. After alignment or timeout, speed is
  the greater of range and the previous 3D gap divided by `way ticks`.
  Horizontal `reach`, target loss or the travel budget starts the spin at
  `speed` with per-tick damping. The first segment loops from `restart`
  until a restart coincides with at least `spin ticks` elapsed. One direct
  melee window spans `restart` through the sample before the second
  segment. All its posed volumes share this lifetime, retaining repeat
  waits across loops. Optional arcs span `mark` through the same end.
  Damping continues in the exit segment. On `brake` the controller takes
  `share` of speed once, before damping. The repeat test counts the current
  visit. Reach is tested after accepted approach travel.
- `air-strike=move|joint|turn|aim ticks|travel ticks|cap|gap|share|damping|glide|hold|renew|fall|gravity|fall limit|height|recovery`
  binds a full-body, direct airborne melee on press. It needs a positive
  `range`, two held pose segments and posed volumes for every hit. A
  prepared 3D target within scaled range admits the move. `turn` is in
  signed-angle units per tick (65536 per revolution). Pitch uses the
  previous live joint and affects travel only. Alignment multiplies the
  incoming displacement by `glide` each tick. Approach travels at
  `min(cap, range / travel ticks)` until the post-movement gap is small
  enough, a preceding target contact qualifies or the travel budget expires. It takes `share` of both speeds
  on exit. The action clock can pause at the first blend end during
  alignment and at `hold` during approach. All hit and trail windows
  must start after `hold`. The strike restores thrust at `renew`, damps
  both speeds before moving, and applies downward acceleration after
  moving from `fall` onward. `fall limit` is a positive speed bound.
  The stage must supply bounds. Upward thrust uses the scaled `height`
  above the root for the ceiling test.
  The second segment begins one visit after the first clip reaches its
  end. Floor contact from this point requests landing and `recovery + 1`;
  otherwise the action ends one visit after the final blend completes.
  Append `|boost` to allow this move during a normal, unmetered
  `air-dash-drive`, its wind-up, recovery and subsequent fall. The
  reticle and attack check use the same prepared range. A pending
  landing still takes precedence. Without the suffix the move keeps
  its previous exclusion during those phases.
- `air-strike-ring-key=move|joint|record|age|scale|alpha` attaches an
  optional placed visual to the transition from alignment to approach.
  Supply 2–16 increasing keys starting at zero and ending by tick 120.
  `joint` (0–31) and `record` (1–127) must agree across the keys. The
  static record must support material alpha in `impact-record-bank` and
  in `area-visual-split-bank` when supplied. Scale is uniform (.001–8),
  opacity is 0–1, and both interpolate linearly. The effect snapshots the
  joint position, up direction and axis lengths with the travel yaw and
  a single random roll. It stays in world space through its last key.
  Missing poses, degenerate axes and a full eight-slot cosmetic pool
  suppress the visual without changing movement or contact.
- `rush=move|start|travel|speed|brake|miss share|through|hit share|lift|damping|aim ticks|turn degrees|glide`
  controls a full-body melee action. The final pose segment starts at
  `start + travel + brake` on a miss. A hit moves that transition to the
  first responding travel visit plus `through`, preserving the tail length.
  Both movement policies take over from walk, jump and dash input.
- `rush-aim=move|joint|range` enables 3D travel. It tests horizontal
  range on entry, keeps that target's identity, turns yaw on entry and
  aims from the previous live joint pose on the remaining aim visits.
  The mark fixes horizontal and vertical speed from the pitch. Without
  this option the rush retains its planar controls.
- `rush-aim=move|joint|range|momentum` takes over movement on the
  press itself. It saves the previous tick's accepted displacement in
  world space, or zero at spawn. From entry through the thrust mark,
  each visit multiplies this vector by `glide` before moving. Turning,
  wall contact and floor correction leave the saved direction intact.
  The thrust replaces the vector at the mark and moves on the next
  visit. This extension requires a press-activated, independently
  selectable `grounded-v1` move. Both ground and air contexts work.
  `--trace-package-battle` reports `borg-rush-glide` during windup.
- `rush-rest=move|land mark|clip end|gravity|recovery` allows a grounded
  exit after a negative mark and an airborne exit on clip completion.
  The declared clip end must match the final segment's asset. Both exits
  start a recovery timer of `recovery + 1` visits. The ordinary scheduler
  may select a new action during that timer.
- `rush-pass-bodies=move` disables solid peer contact from the thrust
  mark through braking. Damage, targeting, partition walls, floor and
  arena bounds remain active. Rest and interruption end the pass.
- `rush-flash=move|ticks|red|green|blue` starts an additive actor color at
  the thrust mark. The RGB bytes fade to zero over 1–600 simulation ticks,
  including after interruption. Supports a skinned body and rigid parts.
  Animated part materials, static part hierarchies and texture scrolling
  cannot be combined with this actor channel.
- `rush-pulses=move` uses the package's `ground-pulse` and
  `ground-pulse-trail` assets. The thrust mark requests the directional
  dash effect and resets the travel timer. Travel and braking check the
  distance and interval after movement. The floor gate applies in air.
- A full-body `pose-segment=move|start|clip|start frame` may append
  `|hold|ticks` or `|advance|ticks`. Both blend from the preceding live
  pose. Hold keeps the target's first frame during the transition; advance
  repeats one sample at completion. Frame waits test the prior sample.
- `trail-atlas=image.tpl|pictures.uv` selects one package-local image and
  consecutive tables from picture 1 through the largest `slash-arc` key
  (up to 16). Each table has 33 rows of four signed big-endian halfwords:
  second U,V then first U,V, in pixels. Missing or malformed declared files
  refuse battle loading. Picture zero and legacy profiles without the
  declaration use plain colour. See [trail fields](source-decoders-from-capsule.md).
- `contact-power=move|base` opts one direct melee-only or ordinary
  projectile-only move into a different positive HP base (`1..10000`).
  Projectiles capture the base at emission without altering their shared
  definition or other moves. Melee supplies it at accepted contact. In
  either case, existing power-field, role and hit-chain scaling remains
  in charge of the final amount. Mixed moves, child producers, blasts,
  sustained beams, rewind/anchor actions and fields cannot bind this key.
  It does not change collision, timing, stock or receiver rules.
- `contact-minimum=move|1` optionally keeps a positive, accepted direct
  hit from truncating to zero HP after its final multiplier. It has
  the same direct-move restrictions as `contact-power`; a rejected hit,
  zero base, or a native product explicitly scaled to zero stays zero.
  Without this key, the existing native truncation is unchanged.
- `damage-factors=credit|scalar|receiver-rank|relative` and
  `damage-chain=first|second|third|fourth` scale every package hit for the
  declaring package. The four factors are the measured contact multipliers
  (credit rows, battle scalar, receiver rank, relative); the chain is the
  legacy authored hit-count approximation, which can use the first
  four source tier factors (`1.0|0.8|0.5|0.25`). Both default to neutral,
  so a package that omits them keeps its
  authored damage. The chain resets after a 30-tick gap or when the
  attacker changes. These are scale factors, not recovered hit geometry or
  per-Borg branches.
- `damage-vs=model|credit|scalar|receiver-rank|relative` declares a contact
  factor row for one receiver model. The engine picks the row matching the
  target actor's model, otherwise the package `damage-factors` default,
  otherwise neutral. This mirrors the original's receiver-dependent amount
  without a branch on the Borg ID.
- `damage-model=id` optionally declares the package's damage-row id. `damage-vs`
  matches this id; it does not change the actor's motion model.
- `damage-side=team|credit|scalar|receiver-rank|relative` declares a row per
  attacker side (`0`/`1`). Selection order is: receiver `damage-vs` row, then
  attacker `damage-side` row, then the `damage-factors` default, then neutral.
  The side is the attacker actor's team, not its roster index. A package may
  declare only `damage-vs`/`damage-side` rows; the default factors are optional.
  This mirrors the original's side-paired credit rows. The battle host also
  supplies a damage scalar (the recovered settings-ladder value); it multiplies
  the profile factors before the hit-chain row.
- `damage-credit=team|difficulty|attacker-rank` and
  `damage-receive=team|class|receiver-rank` declare independent roles. Each
  declared role requires exactly one row for team 0 and one for team 1, with
  finite factors in `[0.01, 4]`. For direct melee and ordinary direct
  projectiles, the engine multiplies the attacker's credit row and the
  actual recipient's receive row, chosen by their respective teams.
  Without both roles it does not apply a partial multiplier. Blasts,
  fields, detached children and sustained beams do not use the split
  rows. Credit cannot coexist with legacy `damage-factors`, `damage-side`
  or `damage-vs` in the same attacking profile; receivers may still declare
  their own old attack policy independently. The battle scalar and optional
  hit chain apply as before. These rows contain a caller-chosen snapshot,
  not a mechanism for selecting live battle settings.
- `damage-credit-setting`, `damage-receive-setting`,
  `damage-credit-rank`, and `damage-receive-rank` each have the format
  `bank|cell0|...`. Supply 32 setting cells and 8 rank cells, all finite
  factors in `[0.01, 4]`, for both banks (`0` and `1`). Each indexed role must
  be complete and also declare its corresponding fixed role above.
  The caller may supply two setting indices (`0..31`, by team) and one
  rank index (`0..7`) per active actor at round start. This replaces
  the fixed role components on direct split-role hits; it does not
  stack with them. By default the bank equals the actor's team. An optional
  bank per active actor selects the indexed role and HP/force ladder rows
  independently. Both setting indices and the force pools still follow the
  teams, and rank still follows the actor slot. The caller chooses the bank;
  it is not inferred from the controller or CPU seat. Legacy damage, effects
  outside the direct split roles, and contact eligibility are unchanged.
  A declared fixed role
  without matching indexed rows refuses that round setup, as does a
  round with no indexed roles at all. An actor
  with no receiving role does not acquire one through round settings.
  With no round selection, existing fixed rows are used as before.
- `damage-matchup-group=id` assigns a package to an optional named group
  for the split damage roles. `damage-matchup-from=attacking-group|factor`
  declares an incoming multiplier on a **receiver** with `damage-receive`.
  It is selected by the attacking package's group, not by team, model ID,
  or roster index. Up to 20 distinct incoming rows are allowed, with
  finite factors in `[0.01, 4]`. Missing matches use 1. A matchup applies
  on direct hits with both split roles present and both actors alive.
  It is multiplied after credit/rank and before receiver class/rank.
  The separate ordered-area opt-in can use the same rows for a body
  contact; ordinary indirect hits and linked placements do not.
- `damage-receive-hp=bank|cell0|...|cell31` and
  `damage-receive-force=bank|cell0|...|cell31` optionally refine the split
  receiving role. Each declared ladder requires both banks and exactly
  32 finite factors per row (`[0.01, 4]`). HP selection subtracts the raw
  base, not the scaled or power-field-modified amount, from current HP.
  Probes above 200 are neutral; otherwise it uses
  `min(31, 32 - floor(32 * probe / min(maxHP, 200)))` with probe floored at
  zero. The force ladder uses `min(31, 32 - floor(32 * remaining / cap))`
  from the receiving team's pre-hit ledger; no configured cap is neutral.
  Ordinary indirect hits do not use these rows. The ordered-area
  opt-in selects them against its visit-start mirrors instead.
- `damage-credit-hp=bank|cell0|...|cell31` and
  `damage-credit-force=bank|cell0|...|cell31` declare the outgoing
  equivalents. The HP probe uses current attacker HP without subtracting
  the hit base; the force probe uses the attacking team's pre-hit ledger.
  A package can bind one set of outgoing curves and must opt individual
  direct moves in with `damage-credit-ladders=move`, or use an explicit
  ordered-area declaration. Unmarked moves, defeated attackers on
  the direct route, and ordinary indirect hits do not borrow the rows. Each
  declared curve needs both banks and a complete `damage-credit` role.
  Outgoing curves are applied after credit difficulty and before
  attacker rank, matchup and receiving factors.
- `damage-tier-receive=idle-ticks|cell0|...|cell63` declares a receiver
  meter with a `1..600` tick idle window and 64 finite factors in
  `[0.01, 4]`. It requires `damage-receive`. A package with `damage-credit`
  can add `contact-tier=move|charge|scale` (or `bypass`) to a direct
  melee-only or ordinary projectile-only move. On an accepted hit with
  both roles and declarations, `scale` uses the current tier after
  receiver rank; `bypass` omits only that multiplier. Both refresh the
  window and add charge (`0..255`) after the hit. At 100 the meter
  discards overflow and advances one tier, capped at 63. The meter
  persists across different attackers but clears on expiry, defeat or
  restart. `contact-tier` cannot coexist with the declaring attacker's
  legacy `damage-chain`; unmarked or indirect hits do not advance it.
- `damage-tier-reset=capacity` (`1..32767`) and
  `contact-tier-reset=move|wear` (`0..255`) optionally add a separate
  reset gauge. The receiver must declare `damage-tier-receive`, and the
  move must declare `contact-tier`. Without both reset declarations,
  the hit does not touch the gauge. Damage still samples the old tier.
  After the hit, wear is subtracted; at zero or below, refill the gauge
  and clear the tier and charge before adding this hit's charge.
  Further hits that tick still charge the tier but cannot wear the
  freshly refilled gauge. The gauge has its own idle countdown with the
  receiver's same `idle-ticks` duration. This does not lock movement,
  change the existing hit interrupt, or select a stagger animation.
- `contact-sound-band=0..3` declares a receiver's contact audio band.
  `contact-sound=move|band|lane|even-path|odd-path` declares a local
  PCM pair for one band on a direct melee-only or ordinary
  projectile-only move. The lane (`0..12`) shares an alternation
  counter across moves striking the same receiver. An accepted cue
  starts a four-tick receiver cooldown; further hits in that window
  do not play or advance the counter. A missing band or pair plays
  nothing. A move may not also declare projectile actor-impact
  retirement audio. Both paths are bounded package-relative stereo
  48 kHz s16le PCM, loaded before battle.
- `contact-impact-receive=normal` opts a receiver into move-bound
  hit visuals. `contact-impact=move|team|record|scale-percent|ticks`
  binds one static layer from the local `impact-record-bank`.
  Both attacking teams need 1–3 distinct record IDs (`1..255`) per
  move, with scale `1..400` percent and lifetime `1..120` ticks. Use
  only on direct melee or ordinary projectile-only moves, not together
  with actor-impact retirement art on a projectile from that move.
  Layers replace the normal hit ring at the existing contact
  cooldown; missing receiver admission or insufficient visual slots
  retains the ring. This does not change hit geometry, damage, audio
  or stock. Records share the existing static impact presenter.
- `contact-pose-hold=move|ticks|receiver` or `...|bodies` holds the
  preceding local skeletal sample for `1..7` native ticks on an
  accepted direct hit. `bodies` also holds the attacking body and is
  melee-only. Each participant must declare
  `contact-pose-hold-receive=normal` and use its own native package pose.
  Overlapping holds take the greater remaining count rather than
  adding. The deliberately presentation-only hold keeps the live root,
  reaction angles, attachment clocks and bone/socket queries; movement,
  collision, attack timing and resources continue normally. Missing
  snapshots, defeated actors and borrowed source poses are not held.
- `damage-attack-key=key`, `damage-mask=bits` and `damage-immunity=key`
  (repeatable, up to 48) declare the recovered `8002FD7C` pair-relation fields
  for the MVP hit boundary. Before a package hit is applied, the engine tests
  distinct actors/owners, the attacker key against the target immunity list,
  and the target mask against bit `2`. Defaults are neutral, so undeclared
  packages keep every hit. `damage-kind=0..255` declares the actor class for
  the class rules; the MVP supplies zero record flags, so only the immunity and
  mask rules change behaviour today.
- `reaction-mode=move|0..4` selects a native mapping of the `800300BC` reaction
  direction for hits from that move. On a direct main-move free-flight
  projectile hit, mode 0 uses the projectile's actual
  displacement up to contact, and mode 2 uses its full tested centre sweep.
  Both use the live projectile velocity only when that displacement is zero.
  Unsampled contact paths keep the planar attacker-velocity approximation.
  Explicit mode 1 subtracts the actual carrier origin from the receiver's
  body origin on that same path. Mode 3 instead subtracts the native proxy
  centres: clipped projectile position or melee capsule midpoint against
  the target cylinder midpoint. Without a qualified sample, modes 1 and 3
  use the two actor origins. Omitting `reaction-mode` keeps the existing
  caster-to-receiver default, including for projectiles.
  The source reads the mode from a signed byte at the attacker's
  move-table entry `+0x0E`. Mode 4 uses the attacking proxy's planar
  world-root forward at contact on a melee-only move. A projectile-only
  move requires the explicit `reaction-root` binding below. Mixed or
  indirect moves cannot declare it. Values outside 0–4 are refused.
  Content can explicitly declare a labelled mode-1 approximation. The default is 1. The
  engine writes the receiver's yaw/pitch relative to its facing (the source
  writes absolute link-object angles) and presents them on the upper-body root
  for an authored 8-tick window. The provisional G-Red exact-clip path keeps
  its existing no-aim rule but adds the reaction angles, so the hit pose shows
   without injecting attack aim. The pitch bone axis is an authored native
   mapping.
- `reaction-offset=move|yaw|pitch` declares the recovered attack-table bytes
  (`+0x14`/`+0x15`) subtracted from the reaction angles. Each value is a signed
  byte in 0x100 16-bit-angle units (one full turn per 256), from -128 to 127.
   The default is 0|0. The roster extractor emits offsets for reviewed
   projectile and direct neutral close-B moves whose steps agree. A hit
   without an explicit move can use the attacker's active package move; it
   does not inherit mode 4 or its offsets without the move's direct basis.
- `reaction-root=move|linked-owner` requires mode 4 and a projectile-only
  move. Every release must be a direct damaging contact, not a blast, field,
  sustained beam, child producer, anchor, or rewind. The shot takes the
  living original owner's planar forward at contact, even if the attack
  has ended. If the owner is defeated, the direct hit still applies damage
  with the unbound default reaction. The root is never reassigned to a
  replacement actor or inferred from flight direction, aim, or target.
- `activation=move|release-window|min ticks|max ticks` opts a move into
  selection on **physical button release**. Hold bounds are inclusive,
  from 0 to 600 qualifying simulation ticks. Two moves can share a
  button and use disjoint windows for a tap and a charged attack; if
  more than one qualifies, normal priority applies. A press and release
  sampled before an update can qualify as a zero-tick tap. Selection
  doesn't debit stock. A later marker may be stockless (`none|0`) or
  may declare its own cost; a charge gesture does not imply either.
  Holds don't survive interruption, pause, or restart. No release is
  queued behind an already active move.
- `activation=move|tap|max hold ticks|gap ticks` and
  `activation=move|double-tap|max hold ticks|gap ticks` use a short
  press/release and an inclusive release-to-release gap, each 1–60
  ticks. A lone tap selects after the gap closes. A second short release
  inside the gap selects only the double-tap move, not both. Rows on
  the same button must agree on both limits and use this gesture family
  exclusively. Interrupt, pause and restart clear the pending tap.
- `repeat=move|max cycles` opts a press-started move with one paid
  animation marker into bounded hold-repeat (2–16 total cycles including
  the first). It rechecks context, held input and stock at the authored
  end of the cycle. Stock is only observed there; another animation marker
  must actually debit and emit. Releasing, running out of stock, reaching
  the cap, or becoming ineligible ends the loop. Both activation policies
  use gameplay B/X independently of the native pad's jump binding.
- `release=move|frame|stock|cost|projectile`: at an increasing frame after
  entry, debit the named channel first and then attempt to emit. Use
  `none|0` for an explicitly stockless release. Multiple ordered releases
  compose a timed pattern. An empty pool does not refund a successful
  debit. Prior accepted damage interrupts a pending move before its next
  release. A launched object already in the world has its own lifetime.
  Restart retires the old round's actions, objects and modifiers together.
  Trace object IDs are local to a round.

### Variable-rate held fire

The user-observed normal Gatling Gunner `GG4E08:0102/0` B increases its
fire rate while held and stops firing when released. This is neither a
charge-release attack nor the fixed-cycle `repeat=` policy. The
[archived profile](https://gotchaforce.fandom.com/wiki/Gatling_Gunner?oldid=6629)
names Special Gatling and lists its B stock, but doesn't establish the
startup delay, cadence curve, or whether a release/re-press can reuse
some spin-up. Neither cadence nor cooldown is asserted for the retail Borg.
The [bounded retail check](borg-controller-audit.md#gatling-gunner-held-b-gate)
does verify a held-B repeat gate with a clock, a check-only stock query,
and a separate paid release.

The **authored** component used by Rotary Scout:

```text
move=rotary-b|b|10|grounded|12|0:1
held-fire=rotary-b|rotary-stock|1|rotary-shot|18|9|3|18
```

`held-fire=move|stock|cost|projectile|spin-up ticks|slow interval|fast interval|cooldown ticks`
requires a fresh press **and** a held button. The move's duration is its
upper-body pose loop, not an emission trigger. Starting doesn't fire or pay.
On subsequent eligible held updates, spin advances toward full and the
interval falls linearly in integer steps from slow to fast. When elapsed
held ticks since the last attempt reach the current interval, the service
attempts at most one emission. The normal debit occurs at that attempt;
`none|0` gives stockless fire. Refusal does not bank extra shots.

Release, interruption or loss of context/range stops firing before a due
debit can run on that update. The shot interval always resets. With cooldown
`0`, spin also resets immediately. A positive cooldown is the number of
nonfiring updates needed to cool from full, so a fresh re-press may reuse
partial spin, but never an unfinished shot interval. While idle, cooling
cannot emit. Spin belongs to a particular move and is discarded on
restart. These values (up to 600 ticks each) describe the test component,
not source timings. A held-fire move cannot also declare release-window
activation, fixed repeat, a projectile marker, or a melee window.

The trace reports remaining spin in thousandths (`held-fire-start` and
`held-fire-stop`) and the interval at each attempt (`held-fire-cadence`).

### Movement effect and sound bindings

The shared native mixer binds samples by actor slot for the entire
round. Roster actors can share the same package assets without sharing
playback cursors. Movement, launch, paid-release, action, impact and
contact cues all use those slots. The mixer reserves space for bound
movement lanes and drops new cues at its limit rather than cutting
existing voices or changing the battle. Starting a new round clears the
old cursors.

```text
movement-effect=left-jet|rise|jet|0|-25|22|-42|54|0
movement-effect=dust|landing|puff|0|0|0|0|72|20
movement-sound=landing|audio/landing.pcm
```

`movement-effect=id|cue|style|bone|X|Y|Z|size|duration` binds `jet` or
`puff` to `takeoff`, `air-jump`, `landing` or `rise`. Rising effects have
duration `0` and follow the accepted pose while vertical speed is positive.
Other cues are single accepted transitions: they capture the effect's
bone position and last 1–60 ticks. Pausing doesn't duplicate a pulse and
restart clears it. `air-jump-points=N` enables a jump-only count for native
grounded movement (1–8). Takeoff uses the first point and, by default, landing
resets the count immediately. `air-action-budget=N` instead shares a count
between jumps and air dashes; the two declarations are mutually exclusive.

Two optional rows require `air-jump-points`:

- `air-dash-point=seed-if-zero` makes an accepted air dash set the used count
  to one if it was zero. It leaves nonzero counts and dash admission unchanged.
  It refuses profiles with air dash disabled.
- `air-point-reset=next-grounded-update` keeps the count on the landing update
  and clears it before input on the next grounded update.

These rows reproduce the [scoped Sasuke count edges](sasuke-air-points-checkpoint.md),
not his original jump requests, animation clocks, or dash trajectory.

For a normal animated `grounded-v1` package, these three rows together
enable metered ascent and air dash at unit rate:

```text
air-meter=10000|0|2000|200|100|450|100
metered-lift=4|4|0.4|4096|0.05|6|5|15|30|0.98|0.8|20|11|13|15|17|19
metered-lift-clips=0:6|4|0:7|0:8|1|15|25
metered-relaunch-clips=0:14|1|10|5|15|9
```

* `air-meter` gives capacity (1–10,000), refill delay (0–120), refill
  increment and four costs: lift entry, held lift, dash handoff and active
  dash. Each cost and the increment must be positive and at most capacity.
  The meter starts full. Each debit reloads the delay. Only updates that
  began grounded count down the delay or refill. Landing itself gives no fuel.
* `metered-lift` gives launch speed, additive relaunch speed (both positive,
  up to 32), acceleration (positive, up to 4), pitch (0–16384 angle units),
  steering gain (0–1), minimum directed entry speed (0–32), then positive
  planar, rise and fall speed limits (up to 32, 32 and 48). Next are neutral
  and descending relaunch floor damping (0–1), relaunch readiness delay
  (0–120) and five turn counts (1–120, same order as `air-dash-windup`).
  The initial ascent keeps the entry direction through its turn. Relaunch
  steers immediately. Releasing lift or spending the remaining fuel selects
  fall on the following movement decision.
* `metered-lift-clips` gives takeoff clip and end, rise clip, fall clip and
  end, then mode-1 durations for fall and its continuation into `air` (0–60).
  Both ends must match loaded frames (1–120). Takeoff stays grounded through
  its terminal wait. The first lift debit occurs on launch.
* `metered-relaunch-clips=clip|end|opening-blend|rise-blend|fall-blend|tail-blend`
  optionally pairs both relaunch lanes when their opening, rise and all
  four coarse-direction fall requests select the same clips. `end` must
  match the loaded opening clip (1–120); opening and rise blends are 1–60,
  and fall blends are 0–60. Relaunch waits one visit before advancing,
  observes the opening completion on the next visit and selects rise on
  the following visit. Both latches clear on release. Without this row,
  relaunch uses the ordinary `air` pose.

These rows require `air-dash`, `air-dash-drive`, `air-dash-windup`,
`air-dash-turn`, `air-dash-recovery` and `air-dash-blend`. They exclude
jump counts, shared air budgets, `ground-jump`, `takeoff-clip`,
`air-dash-floor-offset`, `air-dash-recovery-followup`, `move-charge`,
cruise, powered flight and Fly toggles. Wind-up spends once on its last
movement update. Active travel spends before movement, including the
depleting visit. Early depletion carries the drive's planar loss into
recovery until fall. The numeric `FLIGHT` readout shows available fuel;
native dash count, cooldown and input admission still apply. Interruption
cancels takeoff or lift before the movement or launch update; fuel is
still read from the born-grounded update's prepared cache.

`fly-toggle=capacity|refill|handoff-cost|active-cost|windup|recovery|lift`
opts a grounded normal record-zero package into an X movement toggle.
The meter uses capacity 1–10,000 and positive costs/refill no larger than
capacity. Wind-up is 1–60 visits, recovery 1–120 visits, and lift is an
authored vertical speed of 0.5–8 native units per visit. A package with
another X move, charged motion, powered flight, or cruise refuses the row.
Fresh X starts wind-up with no debit; the handoff pays once, then active
visits pay until a fresh X or an empty meter requests recovery. After
recovery, the first fall visit clears the inhibit for the following
resource pass, not for the current one. The meter does not spend air
counts. While Fly owns the movement visit, ordinary jump, dash and new
attacks are suppressed; hit or forced displacement cancels the toggle.
Fly uses the shared native movement, contact and pose systems and does
not publish an attack. See the [experimental Fly test](native-type2-fly-checkpoint.md).

`action-sound=move|path` attaches one bounded PCM clip to a move; it plays once
when that move's start is accepted, through the same one-shot voice pool as the
launch, release and impact cues. The move must exist and the path must be
package-relative; an unknown move, an absolute path or a duplicate all refuse.

Extraction binds it from the curated action-SFX tables: the eleven recoverable
Borgs whose recovered cue group matches a bound button get
`action-sound=<move>|audio/action-N.pcm`, and each binding records
`retail_trigger_verified: false` because only the sample is recovered. The two
remaining Borgs with cues, `0104` and `0c05`, are refused deliberately: both
carry only a `b` move while their recovered cues belong to `X`, so binding them
would play an X action sound on B.

`ground-entry-sound=jump/dash/landing|path` binds one ordinary movement
entry per line on an animated normal grounded package without cruise,
powered flight or flight toggling. A disabled dash cannot own a dash cue.
Paths use local raw stereo 48 kHz signed 16-bit little-endian PCM, up to
three seconds per clip. An ascent from ground, an ordinary ground dash
and an accepted ordinary landing each request one independent voice.
`ground-sound` reports values 0, 1 and 2 respectively on the owning seat.
Air jumps, air dashes, charge travel, floor probes, knockdown landings and
area reaction handoffs have separate owners. A pending landing may be
cancelled by leaving its plane. It requests sound only on actual entry.
Ground sounds use the shared one-shot pool and `borg-ground-audio` meter.

`movement-sound=cue|path` keeps the same PCM format and its own movement
edges and looping rise lane. The older `--landing-pcm` conversion uses
`movement-sound=landing|audio/lab-landing.pcm` on the native contact edge.
The parser refuses double bindings of `takeoff` with ground entry `jump`,
or `landing` with ground entry `landing`. Both APIs work independently of
visual effects and permit muted simulation.
No original media is bundled in Git. Normal G-Red and Sasuke can opt into
locally extracted original movement PCM:

```sh
g++ -std=c++20 -O1 -I . tools/extract/borg_movement_pcm.cpp -o build/borg_movement_pcm
python3 -B -m tools.extract.borg_movement_sfx /path/to/afs_data.afs \
    build/borg_movement_pcm local/content/source-borg-movement-pcm-v1
python3 -B -m tools.extract.portable_borg_preview sasuke borgs/sasuke-api \
    --battle-test --movement-sfx local/content/source-borg-movement-pcm-v1
```

For G-Red, add the same `--movement-sfx` option to his documented practice
export. The tool refuses to overwrite existing directories; move an existing
copy outside `borgs/` first. These are original samples under native cue
policy, not reconstructed sound timing, pan or envelopes. The
[source recovery notes](borg-movement-effects-recovery.md) explain the
separate intro and battle evidence. G-Red's twin jets and Sasuke's dust and
air-jump puffs remain authored visual effects, not retail emitters.

### Direct contacts in roster battles

In roster battles with more than two actors, a direct shot or pure melee
window tests all eligible enemies with the existing collision proxy, rather
than only the current aim target. It contacts at most one body: smallest
sweep fraction first, later slot on a tie. Only that recipient can block.
For shots, an earlier or tied surface still wins. This does not change aim
or move admission. Duel contacts keep the previous policy. Sustained
beams use the same contact ordering at each eligible pulse; area effects
follow their own recipient rules below.

In the same roster scope, native movement checks every other living
body, including allies and damage-immune fighters. Body checks use the
existing vertical overlap and swept planar radius. Walking and cruise
clip at the first blocker, a clipped dash uses its existing exit rule,
and a blocked pull or rewind refuses without moving partway. Externally
accepted source-motion offers retain their original validation path.

### Directional guards

`guard=move|first frame|last frame|half angle radians|contacts|mask` arms a
guard for an inclusive animation window. It blocks up to 16 eligible
contacts in a cone around the defender's current **body heading**. Mask
values are `shots`, `melee`, `direct` (both), and `all` (direct and blast).
Shot direction comes from the incoming velocity; melee uses the attacker's
position and blast uses its centre. A coincident planar origin has no
direction and isn't blocked. A guard is not a separate wall or hit shape.

The engine checks the guard at an otherwise valid body contact, before
damage and accepted-hit effects. Blocking a shot retires it as `7` in the
trace, without applying direct damage, a hit modifier, a pull, an actor-hit
blast, or an actor-contact stock return. Blocking a cut consumes that
window's one contact with the defender. Blocking a blast protects that
recipient without cancelling the blast or its other recipients.

The last eligible block still protects the defender, then breaks the
guard. Later attacks can hit during the same animation. Interrupting or
leaving the window retires it. `guard-armed`, `guard-blocked`,
`guard-broken`, and `guard-retired` are distinct events. Guard Scout's X
braces for one direct hit. This doesn't implement reflection, armour,
shield projectiles, or the retail
[Shield Slash guard](borg-controller-audit.md#normal-knight-and-normal-samurai-shared-movement-distinct-melee).

### Travelling shots that continue after contact

Ordinary travelling shots retire on actor contact unless their definition
opts in with `actor-contact=projectile|continue-once-per-actor`.

The shot keeps its identity, velocity, remaining lifetime, and original
damage credit. An accepted, unguarded contact ends that update at the
contact point. On the next update the same shot can contact another
eligible enemy. It skips actors it already contacted, using their stable
round slots and the shot's own history. A new projectile starts with an
empty history. The engine still owns the sweep, damage, and HP writes;
this option does not spend additional stock.

The existing first-touch rule applies, including stage or floor impact
on a tie. A guard still retires the shot. A miss, ally, or relation-refused
body does not spend the continuation. The remainder of a contact update
is not replayed to search for simultaneous hits.

Ordinary direct positive-power single-projectile releases may opt in. A single grounded
press can also use `release-followup` for exactly one distinct positive-power
direct shot at the same one-stock marker, provided **both** projectile
definitions opt in. The second launch still has its own result and contact
history. Mixing continuation with a default or slot-hold policy in a pair
is refused. Guided, landing, sustained, child, and detached shots, longer
release sequences, stock returns, and actor-retirement effects are also
refused in combination. Move-owned contact presentation can still run on
each accepted hit.

This is an authored native rule informed by the
[two-receiver rifle comparison](live-rifle-team-checkpoint.md).
No default retail package selects it. The
[p076 Workshop opt-in](retail-roster-extraction.md#machine-red-projectile-continuation-test)
uses the native sweep rather than the original collision scheduler. The
[authored roster smoke](../tests/host/projectile_continuation_smoke.py)
compares both policies without retail assets.

### Stop on contact, return the slot later

```text
actor-contact=shot|stop-and-hold-slot|3
```

A direct projectile stops contacting and drawing on its accepted actor hit,
but its slot remains occupied for the declared **1–8 subsequent** projectile
updates. It cannot move, hit another body, or be allocated to an intervening
release. The opt-in reports `projectile-contact-closed` at the hit and `retire`
when the slot is free. A round restart discards the old pool. Without the row,
an ordinary projectile still returns its slot on the hit update.

This opts in only a single damaging travelling shot on a direct release. It
cannot be combined with recipient continuation, indirect emission, stock
returns, or actor-retirement effects that would otherwise run on contact.
Guard, terrain and expiry keep their existing exit policies. The rule does not
recreate the original attack-shape list or qualify an original callback visit
as a native tick.

### Travelling projectile speed ramp

`projectile-speed-ramp=projectile|gain|cap` optionally increases
a travelling shot's planar speed after each surviving flight
update. The current speed determines that update's sweep. A shot
that survives keeps the increased speed for its next update,
capped at the declared limit. All velocity components scale
together, preserving the accepted socket aim slope. For example:

```text
projectile=bolt|bullet|1|20|0|0|0|8|24|19|stop-on-stage
projectile-speed-ramp=bolt|7|35
```

It travels at 20, then 27, then 34, then 35 native units per
unobstructed update. A slow field shortens travel without changing
the stored speed; an actual shot-pull impulse cancels the ramp
for that projectile so pull physics owns the resulting velocity.
An opt-in actor-contact continuation may retain the ramp, but
guards, terrain, and expiration still retire as usual.

Gain must be `0.01..20`, and the cap must exceed launch speed
without exceeding 140. Guidance with a ramp requires one socket-heading
shot without spread. Sustained, landing, gravity, and explicit rise
combinations are refused. The existing default is
unchanged. The [original rifle replay](retail-code-atlas.md#type-2-carriers-across-the-roster)
informs the order, not the authored units or clock. The separate
[Machine Red Workshop ramp test](retail-roster-extraction.md#machine-red-projectile-speed-ramp-test)
preserves the authored launch speed and scales the verified proportions.

`projectile-spatial-ramp=projectile|gain|cap` selects a different clock
for a direct `turning-volley` shot with a `target-height` socket,
`ignore-floor` and actor continuation. The speed in `projectile` is now
the XYZ magnitude. The opening segment covers one unit without consuming
the active timer. Each active visit normalizes velocity, uses the stored
scalar for the displacement and increases the scalar for the next visit.
Gain is `0.01..20`; the cap must exceed launch speed and be at most 160.
Spread, explicit rise, gravity, guidance, body-heading launch, placement,
accuracy effects and a second ramp are refused. Native pull fields take
over velocity on deflection. An absent or coincident target uses the
normalized Z column of resident matrix 0 from the socket's release pose.
The pending rival, tracked centre, collision sweep and retirement remain
native stand-ins.

### Ballistic aim and gravity refit

`ballistic-aim=projectile|upward pitch cap` opts a single move-released
projectile into a lower ballistic arc. It samples a visible
enemy's native body centre when the projectile is allocated, then
rechecks the live aim gate before the first flight sweep. A changed
lock can keep that gate open, but it does not replace the sampled
point. If there was no point, the gate closes, or horizontal
separation is negligible, the shot keeps the caster's release heading.

Speed is the total launch magnitude. The upward cap is `0.01..1.4`
radians. An unreachable height or range gets a capped tangent arc,
not a guaranteed intercept. Opted-in shots use half a tick of gravity
in their vertical displacement before the normal full velocity
decrement. Existing shots keep their original native integrator.

```text
projectile=lob|orb|1|40|0|0.3|0|8|60|12|stop-on-floor
ballistic-aim=lob|0.8
ballistic-gravity-refit=lob|4|0|7.5|0.15
```

`ballistic-gravity-refit=projectile|interval|min|max|max change` is
separate. Every `interval` flight visits it estimates the gravity
needed to reach the original tracked enemy's current height. It
adjusts gravity by at most `max change` before that visit's sweep;
it never turns the shot and skips points behind it. The interval is
`1..60`, not longer than the
projectile's lifetime. The `0..8` bounds must enclose launch gravity,
and `max change` is `0.01..8`. Losing the tracked slot or taking a
shot-pull impulse cancels refits without reacquiring a target.

The rule requires launch gravity `0.01..8` and zero authored rise and
spread. It refuses competing socket height aim, angular guidance,
speed ramps, beams, landing carriers, emitter shots, and spawned
projectile children. It can be paired with an authored impact area,
but none of these rules binds a retail move. The
[bounded Ninja comparison](retail-code-atlas.md#ordinary-x-bombs-copied-aim-live-gate-and-gravity-refit)
motivates the separation; the native body centre, gate, and tick
timing are not claims about the original scheduler or hit geometry.

### Blast triggers and recipients

`blast=projectile|trigger|radius|damage|recipients` adds one instantaneous
spherical pulse. `actor` requires accepted actor contact; `floor` requires
a known retiring floor impact; `stage` requires an accepted static-stage
segment hit; `impact` allows actor contact or the contact supplied by the
chosen environment policy. `expiry` uses the carrier's lifetime; `remote` needs a
separate command. Contact or floor retirement, unavailable floor, leaving the
arena, and restart don't count as fuse expiry. `opponent` affects
living enemies only. `all` also includes allies and the owner if in
range. Radius is tested against current body centres. The ring is
presentation only; it cannot cause damage.

Direct damage is independent. A zero-direct-damage carrier must declare a
blast. Set `actor-contact=projectile|ignore` for a carrier that should pass
actors without contact or direct-hit effects. Bomb Scout uses that policy:
its paid X throws a fuse bomb, and only the expiry pulse checks who is in
range. A pulse can miss everyone. If you author both direct damage and a
blast, direct contact runs first and the blast considers surviving recipients.
Neither form silently queues a caster's defeat, and the scoped G-Red
movement adapter cannot opt into self-hitting blasts.

The trace distinguishes `projectile-contact` for zero direct damage,
`blast-triggered`, each `blast-hit`, and retirement under the same object ID.
This is not wall-occluded damage, a persistent or repeating field,
or Death ICBM's retail area
object. That object's contact gate, area allocation, separate self-defeat,
and scoped damage witnesses are described in the
[Death ICBM audit](borg-controller-audit.md#death-icbm-steerable-flight-and-guarded-game-impact).

### Sustained beams

`sustained-beam=projectile|length|damage interval|turn radians per tick`
uses a resident segment instead of a travelling bolt. A single accepted
release creates it, it starts along launch aim, and later horizontal
input turns it by at most the declared step (zero means no steering).
A sustained beam cannot commit an aim pitch: it starts at the caster's
horizontal launch aim, so a low origin is what lets it cross a shorter
recipient's band.
The muzzle offset is sampled once and follows caster translation;
turning does not re-aim at the opponent or resample the socket. The
beam ends on lifetime expiry, interruption, or round end.

The projectile's `radius` controls contact; `look` controls the drawn
width independently. The projectile's `damage` is applied on age zero
and then at the interval **only** when the current segment overlaps an
eligible recipient. A defender with `beam-recovery=ticks` refuses
sustained-beam damage during the declared period after an accepted hit,
including the hit tick. This opt-in does not change ordinary projectile
or melee recovery. A miss, block, or protected tick isn't accumulated
and does not retire the beam.

In roster battles, a main-move beam pulse tests the clipped segment
against all living enemies that pass the pair-relation gate, without
changing its launch aim or steering. Only the first body along the
segment is considered; an exact tie keeps the later actor slot. A
guarded or recovering body consumes that pulse rather than allowing a
hit farther down the beam. This changes which body can take damage,
not the beam's visible length or eligibility for direct-only damage
rows. Duel and detached-effect behavior is unchanged.

This pilot accepts direct single releases. Use `ignore-floor` to pass
through geometry or `clip-on-stage` to stop the visible and damaging
segment at the first qualified static-stage crossing. Clipping does
not retire the beam: each visit evaluates the current line and an
equal-distance obstruction wins. A failed stage query retires a clipped
beam without applying damage. The query tests the centerline, not the
swept beam radius or destructible props. `stop-on-stage` remains the
separate travelling-projectile retirement policy. Desktop Battle Test
admits the pinned ST42 pack separately from authored arenas. An authored
arena opts in with a local `projectile-stage.gfsr` rectangle and local
`secondary.stih` and `tertiary.stih` layers alongside `floor.stih`.
All three grids must cover that rectangle with 500-unit cells; an
explicit empty layer is valid, but missing or malformed data is not.
This does not qualify an authored arena as a retail stage. See
[the asset-free wall example](demo-borgs.md).

This does not cover prop damage, follow emitters, live animated muzzle
tracking, or exact retail steering and damage cadence.
The base projectile `speed` is the planar component of initial launch
aim, not sweep or travel speed. Flight Stick's X demonstrates it.

### Swept beams

`beam-sweep=projectile|travel distance|vertical drop|impact effect radius`
extends a non-steering `sustained-beam` with `clip-on-stage`. The firing
point advances along a straight world-space path from its committed
muzzle, covering the declared planar distance over the beam's active
samples. The ray keeps a fixed downward pitch; its drop must be less
than the beam length. Caster movement and input don't steer or relocate
the sweep after release.

Each contact pulse can place a **visual-only** explosion at its accepted
static-stage crossing. It doesn't add area damage; direct beam overlap
uses the usual damage and recovery rules, and terrain still clips it.
This is a sampled sweep, not continuous swept-volume collision or a
retail blast policy. Try the `--swept-beam` option in the
[wall arena example](demo-borgs.md).

### Registered battle fields

```text
field=scope|3|sphere|210|210|210|105|120|70|135|220|255|130
field-effect=scope|actor-speed|source|130
field-effect=scope|actor-speed|enemies|60
field-effect=scope|shot-damage|allies|200
field-effect=scope|shot-speed|enemies|60
field-texture=scope|scope.rgba
```

`field` takes the move, action frame, shape, three half-extents,
lifetime, forward and height offsets, then RGBA bytes. Spheres require
equal extents; boxes are world-axis aligned. Placement snapshots the
caster's position and facing. All fields share a bounded eight-slot
pool. Colour-only fields don't need a texture. Optional textures are
local 32×32 RGBA8 files, tinted by the RGBA declaration and drawn as
camera-facing art. Texture pixels never define the collision shape.
Add `field-follow=scope|source` to follow the source's accepted
translation instead of staying fixed. The placement offset is kept
in world axes, so later facing changes don't rotate it. Actor speed
uses the field position at the start of movement; projectile queries
use the refreshed position after movement. A followed field stops
if its source is defeated or its centre leaves the arena.

`field-socket=scope|bone|local X|local Y|local Z` replaces the
body-relative placement offsets (set both to zero in `field`). It
samples the same accepted pose path used by projectile origins; a
render-only part spin is not an input. Without `field-follow` the
sample is taken once. With `field-follow=scope|source`, it is sampled
from the caster's current action or locomotion each tick, even after
the placing move ends. The field's shape remains aligned to world
axes. A missing or nonfinite sample refuses placement or retires an
active following field; it does not fall back or keep a stale point.

A field can register up to eight `effect|scope|value` rows.
Effects are `actor-speed`, `shot-speed`, `shot-damage`, `shot-size`,
and `break-guidance` (value `0`); numeric effects are percentages
of normal. Shot-speed currently accepts only slowdown. Scopes are
`all`, `enemies`, `allies`, and `source`. For ammunition, scope looks
at the credited shooter. Battle Test has two opposing actors, so
`allies` includes the source and currently matches the same actor
as `source`; no same-team multiplayer behavior is claimed. A source
may speed up while enemies slow in the same field. Overlapping actor
speed rows use the strongest slow, or the strongest boost if there
is no slow. `--field-demo` supplies a playable combined example.

`field-shot-pull=move|scope|acceleration` adds a 3D inward velocity
increment (0.125–16 units/tick²) toward the field's current centre.
It applies to travelling projectiles whose starting point is inside
the field after guidance updates, before the shot's stage/contact
query. If several wells apply, the nearest centre wins (oldest ID
breaks ties). This does not capture, consume, re-credit, or disable
guidance on a shot. Resident beams and landed objects aren't pulled.
A fast crossing that never starts a tick inside isn't pulled. The
attraction cannot increase speed above 200 units/tick or above the
incoming speed if it was already higher.

`field-core-damage=move|scope|radius|damage|interval` independently
checks actor centres within a spherical core. It first checks after
one interval and repeats while the field is active, respecting `all`
guards. The core fits inside the smallest field extent; it doesn't
pull actors. Either declaration can be used alone. Try both on Flight
Stick's X with `--gravity-field`.

`field-debit=move|stock|cost` pays one declared stock on the accepted
placement frame. The field is refused without spending if the stock
cannot pay; an accepted payment records `stock-spent` and the field
placement follows. The debit happens before the free-slot check, so an
allocation refusal still spends the paid unit, matching the source
factory order. Use `entry-stock` when the move itself must also be
gated.

`move-charge=move|ticks` sets the native dash state when the move starts:
the profile dash speed is used for `ticks`, the normal collision/landing
exits still end it, and the move may also carry a `field` or `melee`.
This maps an authored charged-movement program; it does not implement the
source's typed contact shape.

The same `ticks` value is published as the actor's charge window
(`package_charge_total`) while the move is active, and the Battle Test HUD
draws it as `CHARGE [####------------] elapsed/total` beside the health
line. `battle_charge_gauge(total, born, tick)` is the clamped progress
helper: it reports zero when no window is open and never exceeds the
total. The gauge is presentation for the authored window, not a recovered
retail charge meter.

`free-release=move` marks a static-pose move whose releases are all
zero-cost; it is the explicit no-stock projectile form. It requires one
or more releases, no `entry-stock`, and no paid release in the same move.
Use it only where the source has no debit; it is not a discount on a
stocked move.

`field-drift=move|initial speed|deceleration per tick|active-or-after-stop`
captures the placing actor's heading and moves the field horizontally
from its accepted start. The first step happens on the next tick;
speed then drops to zero without reversing. `active` allows field
effects throughout; `after-stop` draws the travelling field but
enables its effects only once it settles. Lifetime and core cadence
remain measured from placement. Drift and `field-follow` are
exclusive. Drift declines out-of-arena travel but does not query stage
walls. This is not the recovered Power Scope flight or overlap clock.

`field-slot=move|slot ID|on-place` allows one published field
per owner and named slot. Successful placement replaces the prior
field; a failed position or socket sample leaves it alone.
`on-ready` instead requires `field-drift=…|after-stop` and a free
field record. One replacement can drift without effects while the
incumbent remains active. Reaching a valid settled point replaces
the incumbent; failing travel doesn't. Slots are local to the
owner, not to a team or global package ID. This is an authored
publication rule, not an exact retail Black Hole lifetime.

`field-actor-pull=move|scope|step|half angle radians` moves eligible
grounded Borgs toward the field centre without affecting shots. A
nonzero half angle (up to π/2) restricts the field to a forward cone
in the heading captured at placement; `0` allows any direction
inside the base field shape. The nearest eligible field wins, with
ties resolved by field ID. It starts on the visit after placement;
a following field uses the previously accepted position for this
movement step.

`field-actor-pull-point=move|forward offset|height offset|minimum distance`
separates the effect origin from the detection volume. Offsets are
relative to the field centre and its captured heading. The minimum
distance is a 3D eligibility check before a step, not a barrier.
`field-actor-polarity=move|away` reverses the actor step; omitted,
the field attracts. Both modes use the same volume, cone, scope
and collision checks. Neither changes projectile attraction.

The step is capped at 16 units and replaces walking for that visit
without turning the Borg or adding momentum. Jump/dash input and
accepted hit-driven pulls or rewinds take priority. Airborne,
stationary, landing, and interrupted actors aren't pulled in this
pilot. The shared grounded contact check refuses body collisions,
ledge or height changes, and unknown support. If the stage publishes
solid segment queries, the pull also refuses obstructed sweeps.

### Projectile power fields

`power-field=move|frame|radius|ticks|forward|height|damage percent|visual percent`
places a fixed sphere at an accepted action frame. Placement uses the
caster's body facing and authored offset; subsequent actor movement
doesn't move the sphere. Placement spends no stock by itself. There
are eight live field slots; a full pool refuses another placement.

An ordinary damaging package projectile from either actor can take
one boost. The first field reached by its actual travel segment wins;
an actor contact or terrain stop at or before that crossing takes
priority. A shot can start inside a field. The boost scales direct
damage and drawn size independently, without changing collision radius
or stock. Leaving or re-entering doesn't reapply it. The boost lasts
with the shot; restart discards both fields and shots.

Resident beams re-evaluate their current line on every sample. If
it reaches an eligible field, only the segment beyond entry is
visually widened or deals boosted pulse damage. A wall or shortened
reach can prevent entry, and expiry restores the base beam on the
next sample. Explosives with blast payloads and rewind carriers
remain outside the boost. This does not claim retail Power Scope parity.
Use `--power-field` to try Flight Stick's authored X placement, then
fire B through the sphere.

### Slow fields

`slow-field=move|frame|radius|ticks|forward|height|actor speed percent|shot speed percent|break-guidance`
places a fixed, owner-tagged sphere using the shared field pool.
This shortcut affects the opponent, not the owner or the owner's shots.
Use `keep-guidance` if it should only slow travel.

- Opponent walk and dash caps are sampled from the body centre at
  the start of normal native movement. Overlap chooses the lowest
  cap; exiting or expiry leaves no lingering status. Jump, fall,
  accepted pull/rewind and source-owned movement are not modified.
- A travelling projectile spends its update across all of the
  crossed slow intervals. Overlap uses the lowest speed cap rather
  than multiplying rates; outside all fields it uses normal speed.
  Its nominal velocity, fuse, gravity and
  damage are not rewritten. Contacts and boosts use the resulting
  shorter segment.
- `break-guidance` clears an existing shot guidance binding when the
  accepted segment reaches the field, or when the shot starts
  inside. The field does not hide targets, cancel actor aim, or
  destroy projectiles. Resident beams use the same geometric slow
  fraction as shortened reach: neither their pulse clock nor their
  manual steering changes, and there is no live guidance to cancel.

`power-field` and `slow-field` are compatibility shortcuts for a
single sphere plus effect rows. A move cannot mix a shortcut with
the explicit `field` declaration.

Use `--slow-field` to try Flight Stick's authored X sphere. This is
independent of smoke, ink and the power field, and isn't a retail
Jelly Scope binding.

### Static stage impacts

`stop-on-stage` queries the shared three-grid STIH service along the
projectile centre's complete travel segment. The engine compares the
nearest static contact and actor sweep by their distance along that
same segment. Earlier contact wins; a tie goes to the stage. A blocked
target-only blast retires at the stage with no blast. An `impact` blast can
trigger there, using the accepted contact position as its centre.

Today this capability requires the matching qualified **st42** body of
collision data: the stage and floor from `--battle-mvp-assets`, plus the
secondary and tertiary grids from `--source-ground-assets`. Missing or
mismatched grids refuse admission. Missing evidence during a query is not
a clear segment and cannot trigger a blast. The parked face 1130 remains
outside this acceptance seam. `stage-impact` reports the accepted grid
layer; retirement value `8` is static-stage contact and `9` is unavailable.

Impact Scout's B is a fast moving target-only explosive shot; X is an
arcing bomb with actor-or-stage impact. These are authored behavior tests,
not claims about Command Girl, Sasuke, or Normal Ninja's exact weapons.
The query covers static grid faces only, not moving or destructible props,
projectile thickness against terrain, or blast occlusion.

### Projectile guidance

`shot-aim=move|joint|turn step|damping` binds one full-body shot to
the same joint as its socket. The actor turns toward the retained
target during the first pose segment. Pitch uses the previous live
joint's world origin; the aim pass requires that pose while a target
is retained. The turn step is in binary angle units (65536 per turn).
Pitch decays before steering and continues to decay after the first
segment while yaw holds. This subset assumes an upright actor and
unit-rate playback. The shot must have one direct, socket-guided
release after its first segment.

`shot-phases=move|failed turns|opening end|release end|rest end|fall ticks|landing recovery|gravity|retention`
adds a three-clip timeline to `shot-aim`. The three end frames must
match the actual clips. Segment starts and move duration must agree
with the preceding-sample waits, including any blend. The failed-turn
budget and fall timeout each accept 1–600 visits. Only unsuccessful
yaw updates spend the budget. At the opening clip end, any remaining
turn holds the pose and delays all later cues until aligned or timed
out. The marker numbers stay relative to the animation timeline.

At release clip completion, a grounded actor plays the rest segment,
multiplying velocity by `retention` (0–1) each visit. An airborne actor
holds the last release sample until landing or timeout, using `gravity`
(0.01–8 units per tick squared). Landing seeds the recovery countdown
with `landing recovery` (0–120) plus one. Markers must precede the held
sample. Without `shot-travel`, the native incoming velocity supplies travel
while body yaw turns separately. Active phases own movement until exit or
interruption.

`shot-travel=move|moving|stepping|airborne|fall limit|height` opts a
press-activated `shot-phases` move into travel from the preceding stance.
Each `0`/`1` switch controls carry from that stance; standing clears planar
speed and acceleration. An incoming walk or step uses the controller's saved speed and
heading. Air dash recovery keeps its scalar drive separately from stick
drift. Generic motion uses the last accepted native velocity as a stand-in.
The shot takes the entry displacement, then advances independently of
stick input and aim. Speed changes apply after movement. An early floor
snap preserves the shot velocity; the release wait chooses rest or fall.
`fall limit` is a positive downward speed cap (0.01–140); `height` is the
unscaled ceiling probe height (0.01–4000). The stage must supply bounds.
The move cannot use an entry range, entry stock gate, placement cooldown,
guard or release gate, or share a package with `neutral-chain`.

`shot-trail=move|speed` requires `shot-travel` and the package's ground
pulse trail. The post-integration speed must **exceed** the threshold
(0–140). A held opening, release including its last visit, and ongoing
fall can request dust. Entry, the opening transition, rest and fall exits
skip it. The shared trail timer and distance gate use the displaced root;
placement uses the current body yaw. An unavailable effect slot costs no
attack stock and does not delay the next movement visit.

`socket-guidance=projectile|turn degrees|period|clearance|lock range` selects 3D
steering for a single, fixed-height `origin` with `launch-heading=...|socket`
and `projectile-speed-ramp`. It excludes ordinary `guidance`. The emission
visit captures the socket point and basis. Each subsequent visit applies
the capped gain to spatial speed **before** travel. A retained lock turns
at most the specified degrees every `period` visits (1–127). Clearance
is centre distance minus the retained anchor's sphere radius, falling
back to the native actor radius when absent. At or below the threshold
the projectile continues straight without reacquiring.

The host retains the selected anchor and generation at action entry, or a native
centre-height stand-in for targets without an anchor declaration. Missing
declared anchors, changed generations and lost targets cannot transfer
the lock to another actor. The lock range checks the pre-movement 3D
distance at entry. A field breaking guidance leaves the speed
ramp active; a shot pull takes over velocity. Stage and damage checks
remain in the ordinary projectile pass.

Append `|warn` to `socket-guidance` to notify an ordinary target on
steering refreshes. This needs a retained descriptor and the preceding
follow camera for that seat and generation. A shot still heading within
30 degrees of the target's root after movement contributes a sector bit:
1 forward, 2 positive yaw, 4 behind, 8 negative yaw. Bits accumulate
for one visit. Missing camera data suppresses the notification alone.
`--trace-package-battle` reports the recipient and mask as `borg-incoming`.
An optional [incoming HUD profile](retail-roster-extraction.md#incoming-projectile-indicators)
displays those sectors in ordinary single or top/bottom follow views.
Each viewer uses its own actor generation, sector clocks and placement
row. The cockpit projection and optional artwork have no effect on
guidance, hit timing or carrier retirement.

`flight-capsule=projectile|ax|ay|az|bx|by|bz|radius` attaches up to four
capsules in the projectile velocity frame to a `socket-guidance` shot.
If a record is specified it must use the velocity basis at 100% scale.
The group replaces the ordinary swept root for actor contact. It samples
the current axes at the end of each flight visit, shares one contact
across all capsules, and respects earlier stage crossings. The receiving
body is the same vertical capsule stand-in used for posed melee.

`socket-retirement=projectile|return visits` opts a direct socket-guided
shot with `flight-capsule` and `stop-on-stage` into delayed pool release.
The stage must supply both a segment query and a bounds box. On each
flight visit the engine checks owner identity, the previous body contact,
the incoming position against stage limits, then remaining life. The last
step can still hit. A stage crossing closes immediately; an actor hit
keeps its final draw sample and closes on the next visit. A closed shot
occupies its slot for `return visits` (1–8) without moving, drawing or
dealing damage. Owner loss consumes the first return visit immediately.
The `retire` event reports the original cause when the slot becomes free.
This rule excludes paired releases, followups, stock returns, impact
payloads, anchors and on-hit motion modifiers. Other socket shots keep
their existing lifetime and immediate return behavior.

`guidance=projectile|snapshot|turn radians per tick|ticks` steers toward the
opponent's X/Z captured when the shot was allocated. `tracking` instead
reads the same live opponent's X/Z each update and stops if that actor is
no longer eligible. It never searches for a replacement. The turn limit
is 0.001–1 radian per tick, and the guidance window cannot exceed the
projectile's lifetime. After the window the projectile coasts on its last
heading. Landing also stops steering.

Guidance only turns the planar velocity; it does not alter planar speed,
initial Y velocity, gravity, lifetime, or the contact policy. The aimed-at
Borg still has to intersect the projectile. `guidance-bound` reports the
aim recipient and mode (`0` snapshot, `1` tracking); `guidance-ended`
distinguishes window end (`1`) and loss of target (`2`). Retirement or
restart clears the projectile and its binding. Seeker Scout's X uses
tracking; its B stays straight. This is authored planar guidance, not an
inferred retail homing algorithm or vertical target steering.

### Landed charges and remote commands

`bomb-proximity=projectile|radius|arming updates|blast` adds one optional
proximity exit to a single `land-on-floor` carrier with ignored direct
actor contact and an `expiry` blast. The arming clock counts from
allocation; sensing requires an already-landed bomb with current floor
support. The engine selects the living enemy whose body centre is
nearest to the bomb in 3D; exact ties keep the later actor slot. It
does not use the caster's aim target or last contact. The sensor
does not apply damage filters.

`blast` uses the same area spec as expiry. Use `retire` if proximity
should end the carrier quietly while expiry still blasts. Under this
authored policy a valid proximity visit takes priority over same-visit
expiry. `return-stock=projectile|expiry-or-proximity` optionally returns
one paid unit after either exit; support refusal and restart do not pay
it back. A returned unit is not a timer refill. The `bomb-proximity`
trace is a sensor result, not proof of damage.

`bomb-attraction=projectile|outer radius|acceleration|speed cap` is an
optional, separate motion rule. An armed, supported bomb in the
outer radius but outside the trigger radius can move toward the
selected enemy in X/Z. Both ranges are measured to the same current
body-centre proxy. Each accepted step increases speed by the authored
amount up to the cap. Lost attraction eligibility or a refused step
zeros speed. The stage must supply current centre-segment queries;
walls, query refusal, or a change in midpoint or endpoint floor
height prevent the step. This is a flat-support pilot, not a swept
bomb-radius or solid traversal implementation. Attraction neither
damages nor returns stock; the next accepted sensor or expiry visit
still decides retirement.

`bomb-fuse-tail=projectile|ticks` adds a 1–120-update warning window
after the normal lifetime ends on supported ground. The bomb retains
its slot and spent stock, but stops attracting and sensing. On
completion it executes the expiry blast; proximity before the tail
still follows its own policy. Loss of support during the tail, or
expiry before landing, does not blast or return stock. This delay is
authored and does not emulate Roach's full area-object handoff.

The Roach pilot (`0f05`) uses this bomb shape with the source type-5
area row's radius-310 group-3 sphere, a 150-unit proximity radius and an
authored 30/70 arm/lifetime, cap three and return on expiry or
proximity. The source's 300-tick timer, scene receiver and ownership
return are recorded, not claimed.

`blast-children=carrier|child projectile` requests a radial volley
only when the carrier's actual blast runs. The child definition
supplies count, rise, speed, gravity, contact and appearance, but must
have zero spread and no further blast/child request, socket, guidance,
or stock return. The existing pool accepts the entire bounded volley
or refuses it. Actor credit survives the carrier's retirement; the
children cost no second stock unit and start updating on the following
tick. Failure to allocate them does not undo blast damage or stock
return. Use `--fragmenting-bomb` to try this with Jump Stick.

`flight-children=carrier|child projectile|first age|interval|volleys`
is a separate travelling-carrier rule. It makes up to eight
scheduled requests while the carrier is still airborne after its
movement/contact update. A landing, terminal contact, or retirement
on that update suppresses the request. The child volley starts at
the accepted carrier position, uses its current planar direction
and the child's own spread, and first moves on the next tick.
This uses the same bounded deferred pool as blast children: no
recursive child chains, extra stock debit, or retry of a refused
volley. A carrier may use either or both rules and need not deal
direct damage. Try `--elemental-ball` with Flight Stick's B.

`impact-children=carrier|child projectile|stage|forward` requests a
volley from a **terminal stage crossing**. Use `actor` for accepted
actor contact or `floor` for a retiring floor hit. Each must match
the carrier's contact policy. A landing that leaves the carrier live
isn't a terminal floor hit. Use `radial` for even directions instead
of the carrier's planar heading; that mode requires at least two
children and zero authored spread.

The children start at the accepted contact point after the object
pass. Pure impact carriers don't need a blast or direct damage. If
both a blast and an impact request are declared for the same exit,
they are separate requests, in that order. Guard rejection, expiry,
invalid terrain and restart do not qualify as impact triggers.
Try `--impact-ball` with Flight Stick in `arena-wall`.

`impact-trail=carrier|stage|count|interval|radius|advance|degrees|arms|mark size|mark ticks`
is a separate **visual-only** sequence. `actor` and `floor` use the
same accepted terminal contacts as `impact-children`. The sequence
captures the impact point and incoming planar heading. Starting one
interval later, it places one ring per interval. For ring `n` (starting
at 1), the radius is `radius + n × advance`, and its heading is rotated
by `n × degrees + ((n - 1) mod arms) × 360° / arms`. This is a horizontal
pattern at the contact height, not a decal projected onto terrain.
`impact-pattern-space=carrier|world` instead starts at world +Z and
rotates toward world +X for positive angles. It applies to both the
trail and the hazard pattern if the carrier declares both, without
changing the captured position or the travelling shot's heading.
`impact-pattern-timing=carrier|trail first age|hazard first age|hazard first query age`
overrides the three startup clocks independently. Zero preserves the
default (each pattern's interval, or one tick after hazard placement
for the first query). First placement ages are limited to 120 ticks
from impact and first query age to 60 ticks from placement. Later
placements advance by the pattern interval. The hazard's declared
query lifetime starts once warmup ends, not when it is placed.

Each sequence allows up to 32 marks and eight arms; at most eight
sequences can run at once. Rings fade over `mark ticks` using the shared
16-mark impact pool, where new marks replace the oldest slots. A full
sequence pool refuses only the visual effect,
not the hit or stock return. Marks have no collision, damage, or stock
behavior. Restart clears active sequences and marks. Try
`--impact-trail` in `arena-wall`.

`impact-hazard=carrier|stage|count|interval|radius|advance|degrees|arms|hit radius|height|ticks|damage`
uses the same placement pattern to create stationary collision objects.
`height` is the shaft length above the placement point, not the full
shape height; zero makes a sphere. In Battle Test, the receiver is
approximated by a vertical capsule. Sphere hazards include tangency;
nonzero-height hazards require penetration. These are authored
collision rules, not a retail receiver admission.

By default each hazard first queries on the next tick and only checks
the opposing actor. A hit or a block by an `all` guard spends its one contact
while leaving other hazards active. A miss remains live for the declared
number of queries. There are eight active pattern slots and 32 active
hazards; a full pool refuses the request without retry or changes to
the carrier's stock return. Hazards do not use projectile physics,
perform additional terrain queries, or stop at walls. A round restart
clears them.

Gameplay and presentation remain separate: use `impact-trail` with
matching placement parameters to mark the area. The marks can fade
independently of a spent hazard and do not represent its vertical
extent. The `--impact-hazard` demo binds both declarations on Flight
Stick's B. It does not use model 83 or the retail Dragon damage rules.

`impact-area=carrier|stage|initial radius|radius gain|radius cap|queries|damage`
opts into a single expanding sphere at the accepted impact point. Use
`actor`, `floor`, or `stage` to select one reachable retirement reason.
Use `impact` to accept actor contact or the carrier's known retiring
terrain contact, using the one reason that actually retired the shot.
Unknown geometry, guard-only retirement, and expiry do not trigger it.
For example, `impact-area=ball|stage|3.1|31|65.1|4|17` starts at radius
3.1, does not query on the impact tick, and queries at radii 34.1, 65.1,
65.1, and 65.1 on the next four ticks. Initial radius is nonnegative,
gain is 0.01–100 per query, cap is greater than initial radius and at
most 1200, and query count is 1–60.

`impact-area-scaled=carrier|trigger|base radius|initial scale|scale gain|scale cap|queries|damage`
uses the same triggers and budgets, with the scale limits of
`placement-terminal-area-scaled`. The clock adds and clamps the scale
in binary32 before multiplying by the base radius on each query.
The original `impact-area` format still adds world radii directly.

`impact-area-sound=carrier|path` binds a single local impact sample
(up to four seconds) to an area using `impact-area-shapes=carrier|shared`.
The child emits `impact-sound` once at successful binding, with the
child ID in `object` and the parent ID in `source`. Neither a refused
allocation nor a later damage query plays it. A parent cannot also
declare a retirement `impact-sound` when this row is present.

The area receives a separate object ID and uses the existing
sphere-versus-capsule query. Each living opponent can be hit or block
once per area, in actor-slot order; the area retains its credit and its
remaining lifetime for other opponents. Damage uses the shared damage
path with the authored value. The area consumes no stock and shares
the existing 32-object hazard pool and `impact-hazard-placed` /
`impact-hazard-refused` events; a full pool refuses at impact without
retry. The same carrier cannot also declare `blast` or `impact-hazard`,
and spawned projectile children and emitter shots cannot declare an area.
Existing fixed-radius hazards retain their placement and contact clocks.

`impact-area-shapes=carrier|shared` opts the carrier and its area into
one Battle Test shape budget. The host can set `impact_shape_slots`
to 1–32 (default 32). The carrier reserves a slot before its first
collision visit. If no slot is free, `projectile-shape-refused` retires
it without retry or an ammo refund. An area then needs a **different**
slot at impact, in addition to its normal hazard-pool entry. If none
is free, the area refuses and never retries after cleanup.

On actor contact the parent slot returns at the end of that tick.
An accepted `floor` or `stage` impact holds the slot through the
next projectile pass. This is occupancy only: the retired carrier
does not remain damaging. The area holds its own slot until its
queries end. The policy never spends stock or touches body shapes,
legacy hazards, or projectiles that did not opt in.

These are authored Battle Test capabilities, not retail move
bindings. The optional budget models the order observed in the
[bounded Ninja replay](retail-code-atlas.md#ordinary-ninja-actor-hits-unlink-request-versus-slot-return);
its capacity, geometry, and scheduling do not model the full
retail collision pool. Area visuals remain separate.
Try `--impact-area` in the Flight Stick `arena-wall` demo.

`blast-smoke=carrier|radius|ticks|visual` requests a bounded world
cloud from an accepted blast. A blast with smoke can have zero
damage. The cloud uses generic translucent puffs; its sphere is
centred half a radius above the blast. Use `block-aim` instead of
`visual` to deny ordinary target aim samples and new direct-shot
guidance acquisition when the actor-centre sight segment intersects
the cloud. Denied shots fall back to body facing, with no target
height correction. The check affects both actors; it does not
change target range, contact, beam clipping, following emitters or
already committed aim and guidance. The cloud starts affecting aim
on the visit after creation, lasts the declared number of visits,
and does not survive restart. The pool has eight slots and refuses
new clouds when full, without replacing an existing one.
Use `--smoke-bomb` for the authored demo.

`blast-ink=carrier|ticks|coverage percent|opacity byte` puts a fading
splatter on **each actual eligible blast recipient's viewport**, not
the caster or aim target by implication. It requires a damaging blast
and is applied only after a living recipient takes an accepted hit;
block, miss and defeat do not apply it. Coverage sets the percentage
of viewport width and height occupied by the splatter quad (10–80);
the texture has transparent holes. A new accepted application replaces
the previous one instead of stacking, and opacity falls with simulation
age. Restart clears it. The current authored example uses an original,
procedural texture, drawn behind the HUD. It has no lock-on, accuracy
or movement penalty. Use `--ink-bomb` to try it.

`blast-accuracy=carrier|ticks|max yaw radians` is a separate optional
effect from a damaging blast. It applies after an accepted hit to a
living recipient, whether or not the blast also paints an overlay.
It replaces an existing accuracy penalty and affects subsequent
simulation visits. Add `accuracy-sensitive=projectile` to an ordinary
damaging direct-shot definition to let the status deflect its release.
The volley gets one deterministic, bounded horizontal error; normal
spread is still applied independently. Aim state, release socket,
speed, damage, and receiver collision aren't changed. Guided shots,
resident beams, attached emitters and blast children are not deflected
by this pilot. The release test doesn't use display opacity as input.
Try combined ink and accuracy with `--accuracy-ink`.

This is the authored two-actor slice demonstrated by generating
Jump Stick with `--proximity-bomb`, or `--attracting-bomb` for
`arena-bomb`. It does not reproduce the retail Roach's multi-slot
proximity filters, 3D displacement, inner-phase delay, or area object.

`land-on-floor` stops the carrier on a verified support sample. It does
not trigger a floor blast. The same lifetime continues ticking on the
floor: an `expiry` blast can still run, but a `remote` charge that expires
retires silently. A carrier that loses its qualified support also retires
without a blast. There is no bounce, moving platform, or object targetability
in this slice.

`detonate=move|frame|projectile|landed` asks the engine at an action marker
to trigger all matching **live charges owned by the same actor**. Use `any`
instead of `landed` to include airborne charges. The projectile must declare
`blast=…|remote|…`; the marker itself spends no stock. Both actors may use
the same package/projectile ID without sharing ownership. A command
observes the current set before ordinary projectile travel and lifetime steps
of that update. No matching object means no blast and no queued retry.

`detonation-policy=move|first-eligible` lets only the first matching
charge visited in the engine's projectile pass consume the marker.
It clears the command before retiring that charge, so even a blocked
blast or failed child allocation cannot pass the command to another
charge. An unused command is discarded at the end of that tick.
Selection uses authored pool visit order, not a claim about the
retail scheduler or age priority.

Remote Scout uses paid B to throw, then X to detonate its landed charges.
`projectile-landed` identifies the carrier; `detonation` logs the number
selected by the command; each `blast-hit` is separately resolved at the
charge's location. Restart clears the charges. The
[archived Remote Bomber profile](https://gotchaforce.fandom.com/wiki/Remote_Bomber?oldid=6401)
names B **Set Bomb** and X **Detonation**. Remote Scout does not establish
that Borg's stock, timing, cancellation, or object behavior.

### Stock returned by an object

```text
stock=charge-stock|3|on-return
return-stock=charge|remote
```

`return-stock=projectile|actor`, `floor`, `stage`, `expiry` or `remote` specifies
one qualifying retirement reason, independently of the blast trigger.
The engine binds each successfully allocated carrier to its payer and
exact stock channel. An eligible retirement returns one unit, capped at
the pool size, **after** resolving that carrier's blast. A volley must
pay one unit per carrier from return-only stock. The validator rejects
pairing a return with timed stock or with a stockless release.

For `return-stock`, no carrier means no return. Failed allocation, unknown
support, leaving the arena, restart, or a different retirement reason doesn't restore a
spent unit. A new round initializes a new pool; it does not return units
from the old round. A return also refuses if the owner is already
defeated. `stock-returned` refers to the exact retired object, not a
generic refill. Remote Scout uses this rule to regain one deploy charge
on accepted detonation, not on natural expiry. The
[Roach audit](borg-controller-audit.md#roach-one-use-jump-control-only-programs-and-bomb-stock)
motivates separating these mechanisms; this test is not a retail Roach
or Remote Bomber stock qualification.

### Paid placement

[`projectile-placement=projectile|dual-role-v1|HP`](native-projectile-placement-checkpoint.md)
opts a single paid grounded press release into a shared attack/receiving
shape and distinct carrier and shape refusal schedules. Use one unit
of `on-return` stock and do not mix it with `return-stock`. A separate
plain direct shot opts in to target opposing placements using
`placement-hit=projectile`. This does not enable general object contact
or change the defaults above.

`placement-launch=projectile|point-bone|x|y|z|direction-bone|signed-yaw`
optionally requires a [current split release pose](placement-launch-pose-checkpoint.md).
The point uses its bone's transform; direction uses the other bone's
basis after a signed local Y turn, without translation. This cannot be
combined with an `origin` socket, `launch-heading`, or an extra rise
operand. A refused sample does not fall back to a proxy launch.

`placement-launch-even` takes the same fields. It requires a base
`placement-launch` on the same projectile. After the marker pays, an
even remainder (including zero) in that exact paying pool selects the
alternate pair; an odd remainder selects the base pair. Both pairs
must bind to the installed rig. Only the chosen pair is sampled and a
refusal does not try the other pair. The projectile and return policy
are the same for both.

`placement-flight=projectile|speed-first-bob-v1|deceleration|initial phase|phase step|amplitude|floor margin|anchor fall`
opts a paid dual-role placement into [speed-first travel and bob](native-placement-flight-checkpoint.md).
The launch point, direction, speed, and lifetime come from the existing
release. The row requires zero projectile rise and gravity. Deceleration
is 0.01–20 and cannot exceed launch speed; phase is an unsigned 16-bit
angle and phase step is 1–4096. Amplitude is 0.01–300, floor margin
0–500, and anchor fall 0.001–10 units per visit.

The paid visit publishes at the launch point, without moving or spending
a lifetime update. Later visits decrease speed before translating. The
first nonpositive result stops without translating and samples the
terrain once at the current root. The declared initial phase is not an
RNG draw. The following visit first advances phase, then computes bob
height from the previous anchor. If the anchor is above sampled height
plus floor margin, it falls by the declared amount after that output.
This is not grounding or a hard clamp on the bobbed height.

`placement-flight-stopped` names the carrier and reports the selected
phase in `value`. Missing, nonfinite or out-of-range terrain height
emits `placement-flight-floor-refused`: the parent closes and follows
its usual stock and cell returns without requesting a terminal area.
This unit-visit policy cannot share a battle with shot-speed or shot-pull
fields. The existing native contact proxy, command ordering, and normal
expiry policy still apply unless `command-damage-expiry` is selected.
Flight does not select a shape policy.

`placement-shape=projectile|swept-sphere-v1|threshold` opts a paid
dual-role placement into [swept publication](native-placement-swept-shape-checkpoint.md),
independently of `placement-flight`. The threshold is 0.01–32 units.
Displacement greater than the threshold publishes a capsule with the
previous and current committed roots as endpoints, their midpoint as
centre, and core radius plus half displacement as broad radius. At or
below threshold, publish a sphere at the current root with core radius
plus full displacement as broad radius. The core radius and shape cell
do not change merely because the kind changes.

The initial admission supplies a sphere at the launch point; if the
flight policy moves on the paid visit, the usual post-move publication
can update it that visit. `placement-shape-changed` names the existing
carrier and reports effective kind **0** (sphere) or **2** (capsule).
Direct `placement-hit` checks the frozen beginning-of-pass shape;
`placement-terminal-area-hit` checks the latest publication after
movement. Both use the core, not the broad radius, for contact. The
outgoing native body sweep and terminal area root are unchanged.

`placement-cooldown=move|visits` opts an exclusive button route into a
fresh-input gate. It requires one paid placement release and
`entry-stock` on that same pool with minimum 1. The number of visits
must exceed the move's duration and be at most 600. Each active actor
scheduler visit decrements the counter before checking input. A
matching fresh edge with a positive counter is discarded, not queued.
The selected placement route at zero arms the counter before checking
entry stock, even if empty stock prevents the move from starting. A
selected route that fails this check does not fall back to another move.
An already busy actor does not start a second move. The counter does
not change the release marker, and stock or carrier returns do not
rewind it. It is independent of the release-pose choice and defaults
to absent. See the [native schedule checkpoint](native-placement-schedule-checkpoint.md).

`placement-command=x|stock|projectile|first-placed-v1` exclusively
binds fresh X to a single paid B placement in a normal grounded
profile. The names must match the exact one-unit release and
return-only pool. No X move may share this capability. It is an
input command, not an action marker: it does not lock or replace B.
After the actor pass, it checks stock below capacity, chooses the
oldest eligible already-published parent of that owner, and closes
both shape roles. A newer carrier in a recycled cell does not jump
the order. Stock and cell return on their usual separate visits.
There is no debit or queued retry. A command without a separate
terminal-area row does not request a child.

`placement-command` trace events name the selected object and its
paying pool's current count. `placement-command-refused` names no
object and reports unavailable owner **1**, simultaneous fresh B
and X **2**, full stock **3**, or no published parent **4**. Held X
emits neither event. See the [native command checkpoint](native-placement-command-checkpoint.md).

`placement-terminal-area=parent|expiry|initial radius|gain|cap|queries|damage`
adds one [authored terminal child](native-placement-terminal-area-checkpoint.md)
to a published paid placement. Use `command` instead of `expiry`
only if that exact projectile is named by `placement-command`.
Other retirement reasons do not request it. The child needs its
own carrier and shared shape before the parent's shape is closed.
No cell refuses before allocating an ID; no shape refuses
publication and holds only the child cell for two more visits.
Neither refusal retries or changes when the parent's stock returns.

Initial radius is 0–1200, gain 0.01–100, cap greater than the initial
radius and at most 1200, queries 1–60, damage 1–10000. The child
publishes on the next visit and grows once per query. It uses the
shared opposing-body area query, gives each opponent one hit or
block, and has no receiving role or stock token. It uses a procedural ring
unless `area-visual-key` artwork was admitted. This is separate from `impact-area`
and the existing `blast`/`detonate` policies.

`placement-area-requested` names the parent. Its value identifies
expiry **0**, command **1**, owned area destruction **2**, outgoing
body contact **3**, direct destruction **4**, or stage contact **5**.
Allocated, bound, published, closed and retired events name the child.
`placement-area-refused` names the parent for no carrier (**1**)
or the allocated child for no shape (**2**).

`placement-sounds=parent|paid path|bound path` optionally binds one
pair of stereo 48 kHz s16le clips to the `command-damage-expiry`
route. The paid clip (up to three seconds) uses a release slot.
`release-sound` fires after the paid factory attempt, including an
allocation refusal that refunds stock. No debit means no cue.
The bound clip (up to four seconds) uses the parent's impact slot.
`impact-sound` names the new child, with `source` set to the parent.
It fires once on successful shape binding. Shape and carrier refusals
stay silent. The ordinary launch, debit and retirement audio rows
remain unavailable on this placement route.

`placement-terminal-area-scaled=parent|expiry|base radius|initial scale|scale gain|scale cap|queries|damage`
is an alternative to the linear row. The same exact-parent rule
applies to the `command` trigger. Base radius is 1–1200, scale is
0–8, positive gain and cap are 0.0001–8, and the cap exceeds the
initial scale. The resulting world gain and cap must also fit the
0.01–100 and 0.01–1200 budgets respectively. At bind, radius is
base times initial scale; each query adds and clamps the scale in
binary32 before computing the radius in binary32.

`placement-terminal-area-tail=parent|return delay` optionally keeps
the cell for **2–120** visits from normal shape closure to carrier
return. The effect is inert during this interval, and the shared
shape returns on the usual closure visit. Without the row the
carrier returns on the next visit. Opening refusal bypasses the
tail; owner loss closes normally without a tail or releases an
already-inert cell. See the [area clock checkpoint](native-placement-area-clock-checkpoint.md).

`placement-terminal-area-hit=parent|owned|placement HP` adds an
[object contact lane](native-placement-area-cascade-checkpoint.md) to
the declared terminal area. It checks current published placement
spheres after the ordinary projectile pass, only for that exact
owner. Damage is 1–1000, clamped to remaining placement HP. Each
area can hit a given placement ID once; a reused carrier slot is
not an old hit. It never writes body ledgers or spends stock.

A lethal area hit leaves the zero-HP parent owned until the next
visit. The existing fresh-X pass may select it first; other depleted
placements close in creation order. Both area rows accept
`area-destroyed` to request a child on that automatic closure, or
`command-or-area-destroyed` to also accept the declared X command
for that exact parent. A destruction trigger requires an expiry or
command area in the same profile that declares owned hits. Direct
projectile destruction does not count as area destruction.
Refusals and stock return use
the existing placement schedule. `placement-area-hit` names the
receiver in `object`, the attacking area in `source`, and the HP
removed in `value`.

`command-damage-expiry` combines the two triggers above with direct
destruction, outgoing contact, expiry and optional stage impact. It
requires a matching command and a source of owned area hits. A fresh
accepted command takes priority over the preceding visit's outgoing
latch, bounds check and depleted HP. Survivors decrement lifetime before
moving, starting the visit after publication. The zero visit uses the
previous root. Only this policy with `placement-flight` can bind
`stop-on-stage` on a paid parent. A stage hit requests the child at
the clipped point immediately. A surviving parent retains its completed
root through a body hit and reads the outgoing latch next visit.
Unknown terrain, owner loss and bounds exits request no child.

`placement-terminal-area-friendly=parent|self base|ally base`
adds independent [friendly body recipients](native-placement-area-friendly-checkpoint.md)
to a declared terminal area. The values are 0–10000 and not both
zero; zero disables its relation. The existing opponent base is
unchanged. The same shape query, pair masks and immunity, guard,
unbound damage scaling and per-body de-duplication still apply.
Self adds received damage only; ally adds separate caster ally
credit. Neither adds outgoing team tally or per-hit Force debit.
The existing victim-owned KO Force rule still applies where
explicitly configured. Placement HP still uses its own declaration;
direct hits and legacy area defaults are unchanged.

#### Current-pose body receivers

`placement-terminal-area-body=parent|pose-v1` opts a declared terminal
area into [current-pose body receivers](native-placement-area-receiver-checkpoint.md)
instead of the default body proxy. Add these rows to each receiving
package, independently of its own moves:

```text
area-receiver-sphere=bone|x|y|z|radius|broad padding
area-receiver-capsule=bone|ax|ay|az|bx|by|bz|radius|broad padding
area-receiver-root-sphere=world-y-offset|x|y|z|radius|broad padding
```

Only normal packages without source-owned G-Red movement may declare
receivers. At most 12 rows; bone index 0–31 must bind the actual rig,
bone-local coordinates are within ±500, core radius is 0.01–1000,
and extra broad padding is 0–1000. Both capsule endpoints are on the
same bone and must stay distinct. Radii and padding are world units:
bone transforms affect points, not radii.

A package may use one `area-receiver-root-sphere` within that budget.
Its point is local to the current actor basis; the signed offset
(±500 world units) shifts that entire basis along **world Y**, not
its local up axis. A zero offset still declares a separate receiver
frame, not logical bone zero. The row changes no actor or bone
transform, and still requires the same valid current pose query as
the logical-bone rows. Root capsules are not supported. See the
[collider-root checkpoint](native-area-collider-root-checkpoint.md).

Each visit samples the current body pose once before the terminal-area
pass. Broad overlap uses a padded bounding sphere. Narrow contact is
inclusive and uses only the core sphere or capsule, never the padding.
A body still gets at most one hit or block per area; team, pair, guard and
damage rules remain in force. No receiver declaration (**1**), no current
pose (**2**) or an invalid point set (**3**) reports
`placement-area-receiver-refused` (area in `object`, target in
`recipient`). Refusal skips that body's query only, without retrying
in the same visit or falling back to the proxy. The next visit can
publish fresh points. Other attacks, placement HP and stock are
unaffected by the declaration.

`placement-terminal-area-reaction=parent|above-floor-v1|magnitude|elevation|planar-loss|gravity|max-fall-speed`
opts an existing terminal area into an [authored airborne reaction](native-area-airborne-reaction-checkpoint.md).
Magnitude is 1–80, elevation is 1–89 degrees, planar loss is 0–10,
gravity is 0.25–10, and maximum downward speed is 1–80. The
engine aims the motion away from the area centre in X/Z, independently
of body heading. A degenerate direction refuses flight, not damage.
Only a surviving positive HP debit on a normal animated grounded
recipient can queue flight. A guard, lethal hit or refused receiving
pose does not queue it. The effect starts on the next simulation visit,
not in the contact pass.

`placement-terminal-area-reaction=parent|above-floor-origin-v1|magnitude|yaw-offset|pitch-offset|planar-loss|gravity|max-fall-speed`
is an alternative for the same terminal-area reaction, not an additional
row. It replaces fixed elevation and planar outward direction with
[contact-origin angles](native-area-origin-reaction-checkpoint.md).
Offsets are signed integers in `[-128,127]`; each unit subtracts
1/256 of a turn **after** the angle is converted to a signed 16-bit
turn word. The vector is the receiving actor root minus the committed
area root. It does not use shape centres, credit, body heading,
camera or aim. A squared distance below `0.01` uses `(0,0,-1)`;
invalid roots or an elevation outside `(0°,90°)` refuse flight only.
There is no fixed-angle fallback.

The opted round uses its declared terrain provider and does not
support source-borrowed movement or reserve handoffs. A step must
stay on the selected flat plane and pass the existing stage, bounds
and body contact checks. By default, floor, speed-limit and blocked steps hand off
without a partial flight advance; ordinary native movement then owns
that visit. Neither row automatically chooses source launch parameters,
pose retention or a landing/recovery state.

`area-reaction-heading=sector-turn-v1|duration|pose-rate`
opts a normal animated grounded recipient into a [body turn](native-area-heading-checkpoint.md)
when it accepts one of those launches. Duration is the signed turn
budget divisor (`1..600`), not a visit count. The constant authored
pose rate is finite and in `[0,2]`; it advances the turn only, not
travel or animation sampling. The body selects a sector from its
previous heading and the launch bearing. The first step publishes
after the hit pass without replacing that pass's receiving poses.
Subsequent steps publish only with accepted flight movement. The
landing probe reads the candidate heading without committing it.
Handoff releases the turn without finishing its remaining budget,
and does not change the recovery slide's axis. The row is not a
camera turn, aim target or replacement launch direction. It does
not enable the source's variable pose-rate producer.

`placement-terminal-area-reaction-pose=parent|retained-local-v1|ticks`
optionally holds the reaction's [local pose](native-area-retained-pose-checkpoint.md)
for 1–64 following simulation visits, only while the airborne
reaction still owns motion. It requires that parent's authored
reaction. The view captures the authoritative local pose on the hit
visit, then recomposes it at the current actor root for rendering
and current area receiving. The local sample remains fixed; facing,
the separate collider root, reaction angles, and both motion and
animation clocks stay current. This is not `contact-pose-hold`.
The opted round requires a matching bound view from tick zero and
consecutive publications. A missing or foreign sample is refused,
not replaced with some other display pose.

`area-reaction-landing=flat-pose-v1|body-probe|foot-a|foot-b|centre-allowance|foot-clearance|weight`
is a separate [recipient-side opt-in](native-area-pose-landing-checkpoint.md).
The three probe indices must be distinct bound logical joints in `2..31`.
The allowances are in `[0,300]` and weight in `[0,1]`. Only an animated
normal grounded body is supported. On a crossing, one current local pose
sample at the attempted root supplies the collider offset. A root below
the plane need not land if its collider is still above. Contact-approved
landing publishes native standing height and native landing state, not the
original offset-relative root, slide or recovery program. Unavailable pose
or blocked contact leaves the proposed move uncommitted.

`area-reaction-recovery=flat-program-v1|drag-clip|first|last|settle-clip|first|last|recovery-clip|first|last|idle-frame|ground-frame`
optionally adds a [clip-driven landing slide and recovery](native-area-recovery-program-checkpoint.md)
to that recipient. The exact nonlooping windows bind against the rig;
their endpoints and the two recovery markers produce program events.
The native engine checks contact before publishing a slide, and keeps
input closed through the final sample. The row requires
`area-reaction-landing`. Combining it with `ground-pose` requires
`ground-pose-recovery=clip-exclusive-v1`.

On this path `8005D258` selects recovery. The next accepted visit enters
`8005D494` and refreshes the protection timer to 60, as does each later
get-up visit. Completion (`8005D990`) clears the suppression mask and
removes the timer for CPU seats. The native duel treats seat 1 as the
practice opponent; larger rounds use the declared local count. The
unit-rate countdown runs before handlers (`80055BE8`). Pausing freezes
it. Failed pose and contact proposals cannot refresh it. Ordinary body
hits skip protected recipients before consuming a projectile, guard
or area contact. They remain selectable with a yellow target ring.
This only covers the declared recovery program. Ordinary extracted
rosters still lack the entry, stun and knockback protection producers.

`placement-terminal-area-amount=parent|ordered-v1|carrier-relative|tier|quarter`
opts only this terminal area into [ordered damage](native-area-ordered-amount-checkpoint.md).
The last two fields can instead be `tier-exempt` and `quarter-exempt`.
`area-damage-receive-relative=scale` supplies an optional defense scale.
Both relative inputs accept `[0,16]`. Explicit banks, complete indexed
rows and nonzero Force caps are required. The amount uses visit-start
HP and Force; the existing native HP writer still reports actual removal.

### Zero-HP size contacts and posed sphere receivers

```text
size-contact=projectile|signed steps
size-receiver=minimum index|base index|maximum index|excluded polarity|comma-separated scales
```

`size-contact` binds a single directly released, zero-damage projectile
to `-2`, `-1`, `1`, or `2` size steps. Use a grounded press and one
release with no follow-up or sustained attack. The receiver declares
exactly one bone-bound `area-receiver-sphere`. All indices are `0..31`;
the list supplies one `0.05..16` scale per index from minimum through
maximum. `none`, `grow`, `shrink`, or `both` specifies which contact
polarities to exclude, not which to enable.

Only opposing two-seat rounds with matching opted casters and receivers
are supported. Both packages must be normal animated grounded packages.
Source movement, cruise, KO Force pools/reserves, guard/fields,
special grounded pose, trailing chains, carried look and pose-aware
terminal areas are not combined with this lane. Unavailable pose reports
`size-contact-refused` (**1**) and retires the shot without fallback or
a stock refund. A masked overlap reports refusal (**2**) but still
closes that contact. A rejected queue reports **3**. No size contact
requests HP, hit credit, or an effect cell.

The receiver uses its current bone-local point and a core radius of
`binary32(authored radius × applied scale)`. The sweep ignores broad
padding. All casts in that visit use the same publication; the batch
changes the target after queries, and growth first appears on the next
visit. This does not scale body meshes, other attacks' proxies, peer
contact, or an authored `ground-drop-limit`. See the
[installed size receiver](native-size-receiver-checkpoint.md).

#### Opt-in powered size carrier

```text
size-carrier=projectile|sphere-sweep-v1|max speed|gain|turn degrees|refresh visits|stop clearance|closed visits
```

This adds an **authored** flight policy to a paid `size-contact`
release. Use a fixed `origin` socket, a positive launch speed
and radius greater than `0.1`, and no rise, gravity, generic
speed ramp, body-heading override, or record trail. Maximum
speed is the launch speed through `140`; gain is `0.01..20`;
turn cap is `0..45` degrees; refresh is `1..60` visits; inner
clearance is `0..1000`; closed custody is `1..8` visits.
It inherits the normal, grounded, opposing two-seat size scope
with one posed sphere, and refuses two-way size rounds when
this new row is present. Legacy linear size casts still admit
both directions.

An admitted birth uses the resolved socket and the current
visible target sphere before the size clock. With no eligible
visible target it uses the native body heading without a lock.
Unavailable required pose refuses the paid launch; it does not
fall back to a proxy. Birth does not spend a flight visit. Later
visits ramp before motion and read a frozen sphere publication
after the size clock. Inner clearance at or below the threshold
clears the held shape without reacquiring it. Contact separately
tests relation and swept geometry using linear broad bounds,
stops at the selected sphere contact point, and closes the
projectile slot for the declared custody period.

This row does not request HP, spawn a type-33 effect, bind an
original move, or change the linear `size-contact` default.
Normalization is approximate. See the
[installed carrier checkpoint](native-authored-size-carrier-checkpoint.md).

For a temporary two-seat setup, the desktop standalone
Battle Test accepts an explicit
[`--size-duel FILE`](native-size-duel-presets-checkpoint.md).
The file appends one paid X and one posed sphere receiver for
its exact ordered pair. It is not a variant override and does
not change the installed Borgs or apply to other matchups.

#### Optional recipient presentation

```text
impact-record-bank=relative/path.hsd
size-recipient-effect=projectile|two-wave-v1|bone|x|y|z|first record|second record|scale percent|delay|first life|second life|side offset
```

This is a visual-only addition to `size-carrier`. A fresh
accepted size request reserves three entries in the existing
impact-record pool or none. A size-mask refusal requests no
visual. Pool pressure or an unavailable anchor does not undo
the size batch or the carrier's retirement.

The first visual visit reads the struck actor's declared bone
and local offset after the applied-scale clock. All parts keep
that point and scale; the two delayed parts use the second
record at `±side offset` along world X. Bones are `0..31`, each
local component is `-500..500`, record IDs are `0..255`, scale
is `1..400` percent and side offset is `1..200`. Delay and
lifetimes are `1..127` visits, and the first life cannot be
shorter than the delay. The shared view refuses to load an
archive that cannot bind both static records. After playback, the entries stop
drawing before their separate return.

This is an authored static-record presentation, not a binding
to the original type-33 art, animation or RNG. Default
packages and the ordinary `impact-record` lane are unchanged.
See the [installed effect checkpoint](native-size-recipient-effect-checkpoint.md).

`scaled-ground-drop-limit=entering-scale-v1|coefficient` opts the
same sized recipient into a separate downhill policy. It requires a
unit base scale, a terrain-bound round, no fixed `ground-drop-limit`
on that package, and a coefficient and every reachable product in
`0..300`. On each visit the engine freezes `binary32(coefficient ×
entering applied scale)` before movement. Ordinary grounded descent
uses that value; the later size tick still supplies the current
collider radius. The size target is never a support limit.

This row does not change climb allowance, stage or peer truncation,
dashes, or airborne motion. It inherits the size lane's normal
two-seat scope and does not opt any generated package in. See the
[scaled support refresh checkpoint](native-scaled-support-checkpoint.md).

### Independent extra releases

`release-extra=move|frame|projectile` adds one independent projectile
request to a paid `release` marker. The engine spends once, attempts
the primary volley and then the extra volley, and does not try either
one if the debit is refused. Failure of either allocation does not
cancel or refund the other. The extra has its own projectile
definition and usual launch rules, but no stock-return token; neither
branch in this pair may use rewind or a sustained beam. Only a
successful primary emission triggers owner-following emitters below.
This is an emission rule, not a duplicate pose or actor capability.

For up to six total requests, use the paid `release` and up to five
`release-followup=move|frame|projectile` rows. Document order is
execution order after the primary. Each attempts allocation regardless
of earlier success or failure; each individual volley is still
all-or-none. `release-extra` remains the legacy single-followup
spelling; don't mix the two forms on one marker.

For a two-branch release, `release-return=move|frame|all-retired`
uses one unit from a capacity-one `on-return` pool. Both projectile
definitions must emit one ordinary carrier and must not declare
their own `return-stock`. The engine waits until neither accepted
carrier is active. A refused emission resolves its branch immediately;
if both are refused, the return first becomes eligible on the next
owner visit, not during the release. A hit is not required. Defeat
and round reset cannot publish a delayed return into another actor.
This does not implement orbiting or physical return paths.

### Passive walking pulses

`walk-pulse=distance|start radius|end radius|height tolerance|ticks|damage`
adds a passive shockwave to `grounded-v1`. The engine counts accepted
grounded walking distance while there is movement input. Idle, air, dash,
landing, forced movement and interruption do not advance that cadence.
A completed stride snapshots the accepted root at floor height, then
the pulse expands there for the declared ticks. Each update tests the
newly swept annulus against current planar body radii and root heights.
In roster battles it considers all eligible enemies, not the current
aim target. The first radial entry wins; ties keep the later actor slot.
An accepted hit or an `all` guard resolves that wave's only contact.
Allies, the caster, and relation-refused bodies cannot intercept it in
that roster path. Duels retain the previous contact policy. The
visual ring does not drive collision; this pilot does not sweep the
opponent's movement, clip the wave at walls, or conform it to slopes.
There are 16 wave slots; refusal spends the cadence and is not retried.
Try Flight Stick with `--walk-pulse`.

### Owner-following emitters

```text
emitter=left|primary|wing-beam|-35|82|28|35
deploy-emitter=deploy|2|left
```

`emitter=id|watched move|projectile|side|height|behind|lifetime ticks`
defines up to four emitters per Borg. `deploy-emitter=move|frame|emitter`
creates one at an accepted action marker, from the owner's current root
and body heading. A live emitter follows the owner, but it has its own
position, identity, and lifetime. A second deploy won't replace it or
refresh its clock. Deployed emitters retire at expiry or round end;
restart discards all old emitters.
Ordinary emitter expiry doesn't retire shots it already produced.

An emitter fires from its own position when the owner **successfully
allocates** a volley for its watched move. The main release is paid once;
emitter shots add no debit, and cannot claim a paid stock return.
An empty stock pool or failed main allocation signals nothing. If the
main volley fills the pool, followers can refuse independently with no
extra stock changes. Followers do not signal one another. A deploy
marker is processed after that update's owner releases, so it cannot
retroactively join a shot. Projectile collision and damage credit still
belong to the existing battle services.

Wingmate Scout's X deploys two guns above and behind it; B fires the main
shot and both guns while they are live. The test draws a marker at each
emitter, not a separate actor or a recovered weapon model. This covers
the owner-relative coordination described for Cyber Girl Super and
Hyper, not every retail gun phase, target-seeking child, or Double Ninja's
actor and action mirroring.

For Cyber Girl Super and Hyper, the player-observed sequence is
**mounted/inactive → deploying → active**. The pilot has an activation
marker, but neither an inactive back-mounted model nor a gun deployment
animation. Do not use the deploy button press to authorize shooting.

### Ordered anchors and self-rewind

```text
anchor-set=wire|4
place-anchor=place|2|wire|anchor-stock|1
rewind=rewind|2|wire|16
```

`anchor-set=id|capacity` defines at most two sets with 1–8 points each.
`place-anchor=move|frame|set|stock|cost` stores the actor's accepted world
root at a marker, including a midair root. A full set or busy traversal
refuses before debit. Use `none|0` for free placement, or a normal timed
stock pool; there is no automatic refund or return on rewind.

`anchor-return=set|on-reach` opts a self-rewind set into a different
stock rule. Each paid placement takes exactly one unit from an
`on-return` pool and tags that accepted point. The engine returns
one unit only when the owner reaches the point during self-rewind.
Starting the rewind, refusing placement, or stopping before a point
does not return it. A reached point remains credited if a later step
is blocked. Tagged points cannot become a recipient-rewind route
or an electric fence. This does not implement retail midair traversal.

`rewind=move|frame|set|speed` transfers that exact set to a pending
self-traversal, at 1–16 units per accepted tick. It starts on the next
simulation update and visits newest to oldest. The first policy accepts
only same-height, supported planar steps through the existing floor
samples and swept body proxy, not general wall or prop traversal. A
blocked step, midair destination, hit lock, or fresh jump
stops at the last accepted position. It does not skip points, teleport,
restore the consumed list, or continue against a new actor after restart.

Rewind Scout taps X to place and **double-taps X** to rewind. A first
tap waits for the configured double-tap window, so a rewind does not
also record an extra anchor. While stored,
the points display small world markers. The trace identifies each placed
and reached point and reports completion or refusal. This is not exact
retail Wire Girl.

### Electric fences

`place-anchor-offset=move|frame|forward|height` optionally offsets a
placement in the current body heading and world vertical axis. That
accepted point stays in space. This option works independently of fences.

`anchor-fence=set|radius|damage|anchor ticks` connects consecutive
surviving points in placement order. A single point is inactive. The
engine tests each eligible enemy's swept centre sphere against the
finite 3D links. Each enemy can take damage once when entering the
union of a set's links. Staying inside or straddling adjacent links
does not repeat the hit, and a guarded entry also counts. Immune
fighters cannot spend guard or receive recoil. The same link is drawn
only once, regardless of how many fighters cross it. Owners and allies
are excluded. Points expire individually in every actor slot and reset
with the round; defeated owners cannot keep a fence active. There is
no stage clipping or cross-set link, and a fence set cannot also be
consumed as a rewind route.

`fence-recoil=set|units` optionally requests one sideways/away step
on the next visit after an accepted hit. The shared forced-movement
checks can refuse that step without undoing damage. No recoil is
requested for a block. Airborne recoil and exact retail Lightning Robot
placement and connectivity are not yet qualified.

### Hit-triggered recipient rewind

`on-hit=projectile|rewind-recipient|set|speed` gives one contacting carrier
the owner-scoped anchor set at **successful allocation**, then clears that
set from the caster's storage. By default empty sets refuse before debit.
`empty-anchors=carrier|fallback-projectile` can instead choose a separate
projectile at the same release marker. The fallback must not plant or
carry a path, claim an object stock return, or fall back again. It uses the
original release's stock policy. Failed
allocation preserves the set. New placements can start a new set while
the carrier is live, but can never change the sealed one. A miss, guard
block or retirement doesn't queue movement or restore the sealed set.

An accepted hit can move only the actual struck actor; a stationary or
otherwise unsupported actor refuses. The current travel policy is the
same bounded, same-height ground route as self-rewind. It doesn't use
the caster's aim or raw button state. The hit that attaches the route
doesn't automatically cancel its own traversal, but later damage can
interrupt it. The trace includes separate caster and recipient slots
for queued, refused, reached and terminal results.

Wire Trail Scout pays X to place points. Tap B for a stock shot; hold and
release B for a stockless carrier that seals and delivers the path, or
an ordinary damage-only shot when the set is empty. The Move List
reports this distinction for Wire Gunner, and describes double-tap
rewind for Wire Girl. These tests establish API support, not exact
retail timing, control, stock or off-floor travel.

### Stage-contact anchors

`plant-anchor=projectile|set` gives a single `stop-on-stage` carrier
permission to store the point of its **accepted static-stage contact**.
This marker does not use aim, spawn position, actor contact, a computed
miss, or a lookup after the carrier expires. The normal stage-versus-actor
ordering still applies. No point is added if the set is full, its owner
is defeated, or the stage contact lies outside the test arena. The
projectile's stock cost is independent of whether a point is added.

`stage-impact` and `anchor-planted` identify the carrier; `anchor-placed`
identifies the stored point. Anchor Arrow Scout's paid X launches a
non-damaging plant arrow; its charged B seals and delivers the resulting
point to a struck Borg. Actor placement and travel still use the shared
anchor services. A wall contact may be recorded but does not authorize
ground travel to an unsupported height. This is not retail Arrow Ninja's
exact anchoring, ally targeting, stock, or movement.

## Coverage boundary

This slice covers package actor loading, configurable movement,
input priority and context, timed release, held repeat and variable-rate
held fire, phase markers, stock, straight/ballistic/guided
emission, bounded hit resolution, directional guards, a recipient movement modifier, a scoped
deferred self-pull, timed or impact-triggered blast pulses, owned remote
charges, synchronized emitters, stage-contact anchors, ordered self/recipient rewind, and
restart. It doesn't implement a general action graph, retail charge/aim
controllers, melee
combos and cancel trees, guard reflection, vertical guidance, moving links, persistent fields, general relocation, reloads,
form/fusion, custom scripts, or the rest of retail G-Red. Unsupported
fields, assets and capabilities refuse rather than silently choosing a
fallback. Continue using the recovered-behavior audit and wiki capability
matrix to select the next service; the package needn't gain a new operation
for each Borg or cosmetic difference.
