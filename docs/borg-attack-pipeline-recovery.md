# Borg attack pipeline recovery

Where a contact comes from, traced from the input down to the data, and what
remains undecoded. This is a recovery record, not engine content.

## Where damage is not

Damage was searched for in the two projectile row tables and is in neither. The
56-byte child rows at `802D7B10` for `0f01` key 74 carry `51.8, 40.0, 100.0,
0.75, 15.0`, and the 80-byte rows at `802D9758` for `0f04` key 23 carry `-35,
100, 60, 0.3, 7.5, 25`: speed, lifetime, scale and timing, with no `8` among
them. It cannot be derived from the attack rating either — `0f01`'s ratings are
`[1,2,0,2]`, so its attack stat is zero while its authored damage is 8.

So damage lives in the program/cue path that the projectiles do not describe,
and recovering it means decoding that path rather than reading the row. Until
then every pilot's damage stays explicitly authored.

The static route to that path is now exhausted. The HP writer at `8003D358`
(the `HP - r4` site found during the Roach work) has no `bl`, no `b`, no 32-bit
pointer word in any data section, and no `lis`/`addi`/`ori` materialisation of
its address anywhere in either text section. The direct `+0x1C6` HP writes that
do exist are initialisation sites (`HP = +0x1C4`), such as `8004E318` and
`80081CFC`, not damage application.

The project does have a gated original-execution harness: receipts such as
`build/borg-ordered-audit/retail-0600-rifle-consumer-v3.json` record forked
observations under a 1 GiB address-space cap, an outer timeout and exclusive
creation. That harness can execute a **named** span with supplied operands, and
that is exactly what this case lacks: the damage writer has no static caller, so
there is no root to enter from and no operand context to supply.

Settling the amount therefore needs one capability the harness does not have
today — a dynamic trace of a live battle that records the caller and `r4` at the
damage site for a known attacker and defender. Until that exists, authored
damage stays labelled rather than guessed.

## One dispatcher, one missing subsystem

Melee, shots and breath all reach the same entry. The close-B request that the
knight pilot records as `800FEEA4` is
`8004BEB8(actor, 15, group, choice, -1, -1)`, and `8004BEB8` is the shared
cue/program request: it masks the request against `actor+0x579`, writes
`actor+0x709`, and starts a program object from `actor+0x1D84` on the context at
`actor+0x1CD4`.

So the difference between a sword swing, a bullet and a breath is the program
contents, not a per-family mechanism. `tools/analyze/lane_descriptors.py` already
decodes clip lanes from those programs, but it exposes **no** shape, collision,
hit or damage event.

That is the single missing subsystem behind three separate gaps: the melee
geometry for 91 Borgs, exact damage for all of them, and the attack timing that
the authored window proxies stand in for. Porting the lane-event to shape/damage
path is the next real unit, and it starts at `8004BEB8` and the program at
`actor+0x1D84`.

One concrete obstacle found while trying to start it: `descriptor_lanes` decodes
a per-lane `event` and `flags` byte, but `program_candidate` reduces each lane to
`lane/group/choice` and the export never persists the event. The shared
`shared-action-program-controls.json` stores programs, routes and wait commands,
not descriptor lanes. So before the shape path can be classified, the export
needs a lane-event index — a per-Borg list of `(action group, lane, group,
choice, event, flags, bank)` — which does not exist yet. Attempting it as a
silent enrichment of `program_candidate` produced no observable output, so that
change was reverted rather than left as dead metadata.

The index now exists: `tools/analyze/retail_action_links.py` exposes
`lane_events(roots, mask, group, choice)` and the extractor writes
`shared-lane-events.json`, copied here as
[`lane-events.json`](api-map/lane-events.json). It covers 147 of 206 Borgs and
records, per resolved entry clip, each lane's `group`, `choice`, `event` and
`flags`.

Its first result is a **negative** one, and it redirects the work:

| Group | Most common `(event, flags)` |
| --- | --- |
| `B-close` | `(-1,1)` 311, `(1,0)` 227, `(1,255)` 116, `(9,1)` 48, `(6,1)` 30, `(5,1)` 25 |
| `B-shot` | `(-1,1)` 214, `(-1,4)` 96, `(0,0)` 95, `(-1,0)` 50, `(0,4)` 48, `(3,0)` 37 |
| `X` | `(-1,1)` 67, `(4,0)` 39, `(-1,5)` 26, `(0,0)` 19, `(8,1)` 16 |

The event values overlap heavily across groups, so `event` is a lane action type
(play clip, sound, and so on), **not** an attack class.

The lane **group** does separate the families cleanly:

| Group | Dominant lane target |
| --- | --- |
| `B-close` | local group `1` (582), then local `2` (64), `7` (43), `6` (32), `0` (27) |
| `B-shot` | local group `0` (284), then local `3` (134), `2` (121), `5` (36) |
| `X` | local group `4` (112), then local `2` (36) |
| `X-charge` | local group `4` (88) |

So melee plays local group `1`, shots groups `0`/`3`, and X group `4`. Those
groups are animation bank selectors, though: they choose which clip a lane
plays, not which collision shape an attack uses. That places the hit-shape
request inside the **program bytecode** at `actor+0x1D84`, not in the descriptor
lanes at all — which is the next thing to decode, and the reason this index was
worth building even though its first answer was negative.

## The melee contact opcode

Decoding the exported programs (`shared-action-program-controls.json`, 245
programs: 226 `terminal_wait`, 19 `yielding_loop`) and cross-tabbing opcodes by
action group isolates one:

| Group | `actor_event_10` | `class_event` | `directional_select` |
| --- | --- | --- | --- |
| `B-close` | **85** | 31 | 0 |
| `B-shot` | 1 | 0 | 32 |
| `X` | 13 | 11 | 6 |

`actor_event_10` is the melee contact request: 85 occurrences in close programs
against a single one in the shot programs, which use `directional_select`
instead.

In the sampled programs the four-byte encoding is `0a AA BB ff`, with `AA`
in 0..7 and `BB` either `00` or `7f`. The handler (`8004C6B4`) advances the
cursor by four bytes and checks lane bit 0. On that lane, if signed `AA` is
positive, the call at `8004C6F0` passes `AA` to `8008AC80` and the following
store records it at `actor+0x744`. Zero does not allocate a contact via this
branch. Do not use the sampled `AA` range as the allocator's queue extent
or interpret `BB` as a shape or height without tracing its separate branch.

The allocator reads the hit block via `actor+0x90` → `owner+0x3FC`.
`block+0xA20` holds 32 inline four-byte queues, **not pointers**. Each
nonnegative byte in the selected queue chooses an 80-byte collision step at
`block+0xAA0`. The callback stored at pair `+0x0C` is `8008A65C`, **not**
`8009A65C`: this is a pair record, not a visual swing-only child. The pair
caches the step pointer at `+0x28`, owner's attack table at `+0x2C`, and low
byte of the step halfword at `+4` as its table index at `+0x11`. The amount
and reaction path (`8002E2A8`) consumes that index. See
[the battle recovery map](battle-engine-recovery.md) for the installer and
projectile selectors. The normal 7,840-byte source block is present in
`pl####.pzz` slot 2; it is not the 432-byte actor spec or a shape inside the
render model.

## Contact allocation and the animated hit window

Decoding the exported close-B programs shows the contact command is the **first**
command in the stream, before any descriptor select or wait:

```text
0x8030dc5c actor_event_10   0a0700ff
0x8030dc60 select_descriptor 0103030104000000
0x8030dc68 upper_controls   0200000000000000
0x8030dc78 wait             00020004
```

The example queues contact at program entry. `8008AC80` copies the step's
signed first and last frames to `+48/+4A` and, for an ordinary actor,
packs the current program identity into `+4C`. `8008A65C` retires a
disabled or inactive owner's shape. Unless the end is `-1`, a different
signed `(group * 4096) + choice` at `+1CEC/+1CED` also retires an ordinary
actor's shape before it can register. These bytes identify the program,
independently of the native actor generation.

The initial phase transforms the local point through the selected matrix
and waits for a positive first frame. The update phase retires **after**
the last nonnegative frame. Both compare `+1CDC` truncated toward zero
and narrowed to signed 16 bits. This is the upper program clock (clip
frame plus offset), so a held blend or a stalled approach can change
the battle tick of contact. The two comparisons run in different phases;
do not combine them into a single interval test when the clock skips.
Children use decrementing counters. See the [plane lifecycle](../engine/gameplay/collider_plane_lifecycle.hpp)
for the shared clock semantics; its geometry and side-effect restrictions
still apply.

The native pilots' `melee=...|9|14|...` window,
12 damage, and body proxy stay authored. For direct opening contacts the
packager joins the audited neutral programs and their lane-zero masks to the
positive `AA` queues. It emits only when all decoded routes and steps agree
on direction operands. For a verified pose-only windup it resolves the
first scheduled continuation instead of guessing from the empty windup.
The [close-B reaction map](api-map/reaction-melee-map.json) includes a
two-program entry (`0209`), distinct table rows that agree (`0202`), and
two continuation families (`0106` and `0301`), including alternate program
roots (`0304`). For the 14 verified continuations, `pose-followup` switches
from the lead-in to the exact local swing clip at authored tick 6. Only
the clip and its start frame are recovered; a collision trace is still
needed to establish actual hit timing, geometry, and which of those steps
overlap.

### Normal Ninja and Sasuke: neutral B

`80070604` selects one of two tables. Both neutral entries lead to
`80070670`, descriptor `802D3BFC`, and seed 1. `800FEDBC` clears the
input latch and requests `3:1` at `800FEEA4`. Phase 1 turns; phase 2
checks approach time and proximity. Phase 3 (`800FF058`) latches the
fresh B request (`+5D4 & 0x40`) **before** advancing the programs. A
negative signed `+1CF0` then consumes the latch, returns to phase 2
and requests `3:2` at `800FF10C`. The first program sets this byte to
`-1` after the frame-27 wait. The second writes zero after the frame-20
wait. Holding B alone doesn't generate a new press on every visit.

| Program | Both lanes | Blend mode / operand | Joint 7 contact | Projected event after wait | Normal / Sasuke child keys |
| --- | --- | --- | --- | --- | --- |
| `3:1` | `1:1` | 1 / 4 | group 2, frames 19–21 | 17 | 8 / 41 |
| `3:2` | `1:2` | 2 / 4 | group 3, frames 13–16 | 11 | 9 / 42 |

The projected slash has its own collision. `8006F99C → 80099E70 →
80099E94` creates a type-10 child from joint 0 at local `(0,100,50)`.
`8009A12C` requires a successful group-4 allocation (step 6, shape 3,
amount index 4) before selecting common effect record 15 and calling
the active handler immediately. The direct hand steps use shape 0 and
reaction mode 4; the child uses mode 0. A cosmetic trail on the hand
would miss this distinction.

On the unobstructed path `8009A2AC` decrements the 15-count timer and
reduces speed from 30 by 2 before each positive-speed movement. At
expiry it requests collision retirement, selects record 16 and sets a
ten-count fade. The fade advances position by the retained velocity,
grows scale and reduces alpha. Owner validity (`80084000`), bounds and
stage contact (`80084170`) can cut this short. `80047F60` composes
translation, Y/X/Z rotations and scale; the second swing has a `-8192`
Z angle. `8009A634` adds the child Z and Y rotations and submits queue
36. `8000726C` takes the team material selector, with a scene override.

Run the read-only cross-check on the supplied files:

```sh
PYTHONPATH=. python3 -B tests/host/retail_ninja_chain.py \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs"
```

This checks the program operands, two motion banks, hand and child
collision queues and both effect banks. To also run the native controller
and hand collision on those banks, use:

```sh
python3 -B tools/build_native.py --tests borg_melee_chain,collider_attack_sphere --jobs 2
PYTHONPATH=. python3 -B tests/host/retail_ninja_chain.py \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  --native build/direct/borg_melee_chain --roster local/walk-picker-source-v19/borgs
```

The fixture passes the entry allocation and upper class events separately
from the motion commands to [the native chain controller](../engine/gameplay/borg_melee_chain.hpp).
The shared VM still rejects actor events in motion-only files. Both lanes
use their original descriptors and wait for the old sampled frame. A new
selection starts with weight `4/5` on the outgoing pose. The first target
holds frame zero through blend completion; the second samples `0,1,2,3,3`.
The opcode-10 secondary write checks signed `+43D <= 2` and a changed
positive selector independently of allocation success.

The `192` argument to `8006D144` selects the signed turn rate at actor
record `+AC` (2560), updating travel and body headings. The throw uses
`+AE` (4864). `80066838` tests planar entry distance; `800668CC` uses XYZ
**after** travel. `800FF1EC` consumes signed `+1D0F` once. With a target,
speed is `min(40, (+760 * control / 16) / 20)` for these profiles; without
one the numerator is the selected reach. The approach and swing each
multiply speed by `.95`; the swing also applies `.8` when the saved
distance is strictly below 150. Entry and approach do not latch B.

`800FEF6C` and `800FF124` request a directional type-11 kind-0 pulse
on approach and continuation. In the moving-root fixture the first
request is on visit 1 and the buffered follow-up is on 32. Each leaves
its own ground anchor. The tests use the converted dash and tail curves.
The [battle preview](#neutral-chain-battle-preview) supplies its own
admission and uses the same requests.

The speed-gated calls at `800FF03C` and `800FF1D0` instead reach
`800B22F4`, also called from `80060F48` and `800610C0`. It requests
kind 1 when `+80C` is zero, at least 8, or the parent has moved at
least `100 × +B4 × +7FC` from the saved position at `+800`. It resets
the timer and saves the point before allocation, then adds `+768`.
Static record 69 has a 20-visit nonuniform scale curve ending at
`(1.25, 2.5, 1.25)`. `800B2924` consumes a shared `800055FC` random
byte for yaw and offsets the anchor 50 scaled units along travel before
floor selection. `800FEEAC` clears the timer once on entry. Continuing
the chain retains the earlier mark. Both moving-root fixtures request
record 69 on visit 2, then again on 35 for the buffered two-swing case.
The fixture supplies a deterministic stream; the intervening draws in
an original battle are unverified.

### Neutral chain battle preview

`--neutral-chain-preview` supplies local motion, event, collision and
reaction operands through the [package API](borg-gameplay-api.md).
`80056390..80056398` copies record `+140` into `+874`. `80067120`
reads `0.0001` at `804375EC`. The preview uses the selected point from
the preceding published pose, starts mode 1 from the actual outgoing
two-lane local pose and runs the shared action at unit rate. The hand
and projected child sample the same composed matrices used by the
body renderer. Allocation and observation happen in simulation.

The Workshop test starts at `(-400,0,-800)` against `(-400,0,-640)`,
after six idle visits. A fresh B on chain visit 12 continues on 32.
The native body resolver maintains 84 units of planar separation and
clips the attacker near `(-401.457,0,-723.987)`. This differs from the
permissive floor-only control below. The stationary receiver keeps
animating. With the preferred point on descriptor 7, the probes on
both rigs are:

| Visit | Source | Token | Reaction row | First body descriptor |
| ---: | --- | ---: | ---: | ---: |
| 22 | First projected slash | 1 | 4 | 13 |
| 23 | First hand | 2 | 2 | 13 |
| 45 | Second projected slash | 3 | 4 | 12 |
| 46 | Second hand | 4 | 3 | 13 |

These are four geometry proposals. A responding receiver would move,
change pose and possibly suppress a later contact. The ordered damage
mirrors, reaction takeover and KO continuations are still separate.
The preview uses slot order for children before hands, zero pair
displacements, empty type-7 slots and the lab top bound. Native hit
flash interrupts the preview on the next actor visit; already launched
children keep their own lifetime. Unsupported pair geometry records a
refusal and leaves the history unchanged.

### Neutral response duel

The separate [response duel](retail-roster-extraction.md#neutral-response-duel)
consumes the ordered contact proposals. The standalone round explicitly
chooses rank 0, setting 7, bank by physical side and unit scales. HP and
Force are captured before movement. Each contact uses the current tier,
the credit actor's own rows, and the receiver's projected HP cell. The
two participants have distinct ledgers. The implementation groups the
proposals by recipient and runs `battle_reaction_select` after that
recipient's pairs. A surviving response must bind both common lanes
before it can publish HP, the history or an interruption. Hand retirement
checks the new generation on its next visit. The child pool keeps its
own clock. No admission is inferred for a linked actor or a reserve.

`8002BBA4` decrements `+7D1` or clears the credit seat when already zero.
`8002BBE4` calls the contact reset before copying HP. `8002BC18` handles
the credit timer independently of `8002BC74` clearing `+6FD`. The branch
at `80055AF8` skips the `+684/+688/+68C` clocks while `+5E0 & 0x01000000`
is set. Otherwise `+1DCC` advances all three. The expiries respectively
restore wear, request `8003D3E8`'s impact reset (unit scale here), and
clear tier and progress.

The `8005F188` restart branch calls `8004BEB8`. Both qualified initial
common commands select mode zero. `8004D430` replaces the lower root
flag from descriptor byte 19 and `8004AC9C` clears the initial root
speed. `8005EC5C` clears the flag on ground hit entry. A fresh hit can
therefore replace an earlier root-driven slide. The early retained
`8005F204` update still refuses an unqualified root-driven advance.
`80067800..80067810` compares root plus pose offset against the selected
floor **before** the normal test. Flight may cross an incline below it;
actual slope contacts remain outside the flat landing owner.

The following native regression uses two B edges, input frames 6 and
18, 160 units initial separation, and a stationary opponent:

| Tick | Sender | Receiver program | Sasuke HP | Normal Ninja HP |
| ---: | --- | --- | ---: | ---: |
| 0 | — | local idle | 180 | 150 |
| 29 | first slash | 128:0 | 140 | 110 |
| 30 | first hand | 128:5 | 108 | 78 |
| 52 | second slash | 128:0 | 88 | 58 |
| 53 | second hand | 129:5 | 78 | 49 |

The last request is 10 versus 9. Projection by raw power 40 selects
the `0.98` cell for 58/150. The same cell lookup gives `1.0` for
88/180. Rank 4 slows the next three visits. Landing occurs at 113,
drag starts on 114, the rise starts on 152 and idle is requested on
179. The ordinary native seat policy supplies `+3F3`; the local player
retains the protection tail. Refused body travel hands back to the
native controller at the preceding accepted root.

This experiment uses native solid bodies, fixed static grids, an empty
type-7 list, the lab ceiling, same-visit children and stationary get-up.
The KO uses the mode-zero cost and observer proposals with an empty
round-local reward table and deterministic byte seed. The standalone
round ends on elimination. No retail respawn or persistent reward is
applied. Qualified visual requests feed the shared model queues. Ordinary shots
still own native damage and can interrupt common playback. Combined
projectile/melee ordering, airborne re-hits, linked actors, directional
recovery and complete scene scheduling remain open.

`80060F3C` and `800610B4` test `config+8 & 4`. The following `beq`
skips the call in **both** Ninja configurations. Ordinary Ninja dashes
therefore only request kind 0. The bit-set control samples spacing after
active travel but before recovery travel, with the constructor reading
the later accepted parent in both cases. It uses a separate authored
declaration to test record 69 in both split viewports.

With unit steps, fixed opposing roots 120 units apart, a rest-pose entry,
and visit 0 as the first request, both banks give these native results:

* A fresh press on visit 2 is ignored. Visits 3, 31 and 32 each lead to
  the second request on 32. A press on 33 still chains on 33. Completion
  is visit 64 for one swing or 48 visits after the second request.
* [Hand contact](../engine/gameplay/collider_attack_sphere.hpp) qualifies
  for the attack list on visits 23–25 and 14–17 after the second request.
  `8003A5E4` switches to a swept capsule above half a unit of travel. The
  moving segments overlap a frozen idle body sphere (row 9) on visits
  15 and 16 after the second request. This tests one receiver and excludes
  the unswept first sample. It does not establish a whole-body miss or hit.
* `80089954/80089A60` clear `+1CA` after the owning callback when `+86`
  is set. The first qualifying initialization in a pass advances the
  nonzero token before the column filter and registration. A freeze holds
  the prior geometry. Program changes retire finite hand shapes.

The same fixture now spawns an independent [projected slash](../engine/gameplay/borg_projected_slash.hpp)
on visit 22 and 13 visits after the second request. It uses the flags-1
type-10 rows without extra launch angle or speed/scale modifiers. Each
child registers its own group-4 [quad](../engine/gameplay/collider_attack_quad.hpp)
for 14 visits and draws for 24. Record 16 replaces 15 on contact retirement.
The first fade can coexist with the second swing. The headless draw check
uses mask 36 (queue 4, pass 2), both original effect banks and both team
relations. Record 15's friendly green channel is 127 in single view and
75 in split view. Alpha is applied after sampling the material.

The [projected contact tests](../engine/gameplay/collider_quad_pair.hpp)
follow the swapped entries `83` and `88` in `802CFF68`. `8003A2B8` applies
the actor displacement to six scratch vertices and rebuilds the normals.
`8003A260` translates capsule endpoints while retaining the published
directions. `8003A0C8` leaves sphere geometry alone. Both triangles use
vertex 2 as their plane anchor. `80030C30` accepts sphere face tangency;
`80031F30` first checks for a capsule axis crossing. Both perimeter tests
use strict distance and visit edges in the order `0,1,3,2,0`.

`80038C00` selects the parallel case by four endpoint projections. For
full containment `800392BC` and `800393E0` advance **half a unit** along
a normalized direction. The common exit adds two to the first point's X
when separation falls below `.001`. Incomplete axes and the no-points
return for inconsistent projections remain outside this implementation.
Visibility and authored carrier queries retain their narrower admission.

With the frozen 120-unit setup, neither projected quad intersects sphere
9. The second intersects capsule 11 at child ages **0–4** in both banks;
the first misses. Moving the two receivers 1,000 units farther away gives
no intersections. These are native geometric overlaps before hit history
or damage. Source signatures and dispatch tables are checked against the
supplied DOL; host floating point is an approximation.

### Ordered neutral melee contacts

The [direct pair pass](../engine/gameplay/borg_melee_contact.hpp) accepts
one opposing fighter's ordered receiving list at a time. `8008AB30`
allocates the body header in forward order. `80089AEC` starts at the tail
of group 48 and follows `+8`. With all joints enabled and the protection
timer clear, both banks publish **13, 12, 11, 10, 9, 7, 6, 5, 4** to
`417C`. The projected actor uses pool class 3, group 8 plus the ordinary
seat offset and kind **16**. Its credit follows `+90`.

`8002DB58` takes the nearest path only for effective shape 2 when the
attack row's `+10` bit 0 is clear. All three attack rows here set that
bit. The pass checks the `477C` and `417C` registrations, receiver hold,
relationship and 48 history entries, suppression, broad overlap and the
effective shape pair. `80039564` solves the sphere crossing using the
published normalized direction. The unswept hand also tests against
capsules, with the sphere first. `80031E50` accepts capsule tangency.

With the same frozen roots, the first projected contact reaches body **12**
on visit **22**, and the unswept hand reaches **13** on **23**. For a
continuation on visit 32 these repeat on **45/46** with independent
tokens. The receiver records each token at `+20C` before subsequent
descriptors or visits can repeat it. Those four proposals cover the
contact writes through `8002E6BC`, including the distinct attack and
credit latches, binding, rank and reaction fields. Only the contact
prefix carries forward in this frozen test. Each response below starts
from an independent snapshot, so these visits cannot establish four HP
deductions in a live battle.

### Neutral contact response

The [response proposal](../engine/gameplay/borg_melee_response.hpp)
covers ordinary unlinked opposing fighters. `8002E6C0` requests fade
curve 1 on channel 1 unless the struck binding is masked at `+5A0` or
behaviour `+5E0 & 0x20000000` inhibits the fade. The receiving descriptors
here have flag `0x40` clear. `8002EC6C` can still set `+1DA & 2` on the
receiver and `+1D9 & 2` on a kind-16 type-10 sender when the receiver
has `+5E0 & 0x10000000`. The direct hand bypasses this check. The blocked
slash skips ordinary credit and amount selection but still reaches the
team tally, angle writes, zero-amount HP writer and surviving counters.

`800300BC` reads the complete root +Z column for the hand. For the
projected actor it subtracts the previous position from the current
position and uses velocity for zero displacement. A resulting squared
length below `.01` selects `(0,0,-1)`. Pitch uses the squared horizontal
length. Signed byte offsets subtract multiples of 256 from the signed
angle words. The existing host math approximation for `800452A0` yields
zero yaw and pitches **−6144 / −10240** for the two frozen hand strikes,
and **−6144** for both slashes.

`8002ED64` checks the sender's receiver-seat mask separately from token
history. The eight-entry credit ring and the capped hit count have
different gates. `8002F108` uses the [shared amount calculation](../engine/gameplay/battle_area_amount.hpp);
`8002F110` credits the request before `8003D344` clamps HP. A new zero
crossing needs the separate `8002F8DC` continuation. Surviving fighters
use [shared reaction counters](../engine/gameplay/battle_reaction_counters.hpp)
through `8002F444`. The three attack rows have power 40, impact 100,
wear 100 and tier charge 100. Wear can reset the tier before charge.

The test reads both sets of original rate tables and compares all 64
tier results with an independent Python calculation, including the
float word before the minimum. It deliberately fixes both HP mirrors
and caps at 150, Force at 300/300, difficulty at 7, rank at 0 and both
relative scales at 1, with banks 0 and 1. Requests at tiers 0, 1, 2 and
63 are **40, 32, 20 and 1**. These are test inputs and results; live
round configuration, roster HP and changing mirrors remain caller-owned.

For surviving ordinary contacts the visual and sound latches at `+2AF`
and `+2AE` independently take 4. `80019550` gets selector 2 then 4 for
the hands and 1 for each projected child. The hand selectors choose
variants 0 and 2 of the same three-layer family (144–146). Selector 1
uses the parent lane for the particle record (2/3). `8002FC18` selects
sound lane 0 for either Ninja configuration at size 1. The
[video frames](borg-video-reference.md#frame-references) show
the arc and flash together; their appearance cannot identify a particular
receiver or damage award.

### Neutral contact effects

`8002F850..8002F87C` passes the actual sender, pair point and row byte
`+9` to `80019550`. The call through `8001959C` to `8008893C` inserts
a class-2 request at the head of group 31. `800294A8` has already run
the group traversal before `800294F4` starts the pair pass. Consequently
the [effect owner](../engine/gameplay/battle_neutral_impact.hpp) initializes
on the next simulation tick. `8001970C/80019750/8001978C/800197A0` separate initialization,
update, hiding and release. Rendering consumes no random bytes.

* `80019A14..8001A23C` reserves both waves together, up to 32 groups
  and 512 particles. One byte gives `8+(byte&3)` and `8+((byte>>4)&3)`.
  Each particle consumes three angle bytes in Z/Y/X order and four
  range samples from `802C81B4`. Wave zero starts at the contact;
  wave one travels on update five. Each particle has 16 visits, gains
  one eighth of its initial speed per update and loses 0.2 alpha per
  update after reaching its distance limit. `800484E8` keeps direction
  as X and uses the current eye minus particle position to orient the
  stretched record. `80007CAC` follows the child’s `+0C` parent before
  `800091E4` visits the children. The last writer sets shared alpha,
  even on retirement. A fresh instance restores the original material.
* `8001A288..8001A65C` uses parent minus contact, trying the Y axis
  then X, and one random Z turn per hand layer. Records 144/145/146
  last 7/10/13 visits. The third layer starts at zero, reaches full
  scale and alpha at age 3 and fades after age 8. `80007198` clones
  static spark joints; `80006FB4` binds the static hand hierarchies.
  Both use mask 68, queue 5, pass 2.

In the two-edge exercise the slash hits at ticks 29 and 52 take the
four-tick latch. The hands still deal damage at 30 and 53. Only the
sprays start, at 30 and 53, with 10+8 and 9+9 particles under the
native cosmetic seed. Moving just the projected children above the
receiver in temporary Workshop packages produces hand selectors 2 and 4
and flashes at 31 and 54. Removing the art rows preserves the contact,
HP and reaction traces. OpenGL frames match again after retirement;
the tick-46 ground trail shares the cosmetic stream, so its orientation
can change while it remains visible.

The close native camera shows a blue-white starburst for the hand
control and elongated pale violet highlights on the sandy floor for
the spray. The Japanese footage shows a broad arc remaining after a
blue-white burst. Camera, terrain, contact order and random history
differ. This comparison cannot establish the same effect selector or
pixel equivalence. The native 48-slot pool, initial random state and
CPU transforms are approximations. Coincident axes without a valid
basis suppress the affected draw. The duel remains single-view.

### Ninja motion audio

The normal installer at `8006F4F8` copies the word at `802D3AD4+34`
to actor `+4E8`. Both rigs select `802D3CA0`. `8004D244` writes
descriptor bytes 8 and 16 to the primary lanes' script selectors.
The actor update calls `8005B880` at `80055670`. Each selected script
starts at `table + 8 * index`, ending at row byte 6 equal to `FF`.
`8005B98C` tests the previous and current pose frames for these rows.
The shared [actor sound rule](../engine/gameplay/actor_sound_events.hpp)
handles the crossings. The native binding covers the two primary lanes
and the unit-size path. It leaves other actor lanes and biased requests
unbound.

| Action | Lane | Script | Pose frame → cue | Native exercise tick |
| --- | --- | ---: | --- | ---: |
| First swing | Lower | 12 | 15 → 15 | 26 |
| First swing | Upper | 11 | 16 → 10 | 27 |
| Second swing | Upper | 13 | 10 → 10 | 50 |
| Second swing | Lower | 14 | 23 → 103 | 63 |
| Grounded X | Upper | 22 | 22 → 9 | 122 |
| Grounded X | Lower | 23 | 35 → 103 | 135 |

Ticks here use the continuous `play-chain.sh` exercise. The two neutral
programs read the last accepted VM snapshots. A held snapshot has no
new crossing. If a visit replaces a program, only the final lanes are
observed. The independent contact sounds below still require a resolved
pair. The grounded X controller uses the visible native pose clock.
Action frame 22 releases the bomb at tick 116, while the six-frame entry
hold puts pose frame 22 at tick 122. A close hit can bind the explosion
first. Lower script 23 also contains frame 46; the non-looping clip ends
at 45 and the native action last samples 41. The row is preserved without
extending the animation or moving the cue. The X schedule remains a
native approximation pending a continuous comparison of both lanes.

### Neutral contact audio

`8002F894` calls `8002FC18` with the receiver, contact point and row
byte `+A`. Rows 2, 3 and 4 all supply `80`. Both configurations give
size 1 from `80068004`, so the threshold tests select lane 0.
`800F088C` reads base 48 at `8031B874`, adds the old low bit of the
counter at `803D3AE8 + 13 * receiver[96] + lane`, increments that
counter and calls `800F04B4`. The [original lookup replay](retail-code-atlas.md#contact-sound-installed-normal-receiver-configurations)
also covers held gates and shared partitions. The duel uses one
partition per physical seat, starting at zero on round start. It only
needs the low bit. Native direct contact and neutral contact share
that bit. Their gates still have separate owners pending mixed ordering.

The two `snd_com01` tone records differ at byte 6 (`80`/`81`), which
feeds the sound group in `startup_sound_commands.hpp`. Both resolve to
program 0, key 0, sample 0, DSP 0. The decoded dry PCM is identical.
The shared native mixer can overlap the two starts. It retains its
existing gain, voice cap and stereo mix. Original spatial gains, global
group competition, envelope and voice replacement remain unverified.

With sound enabled, the two-edge exercise starts variants 0 and 1 on
ticks 29 and 52. The hands on the next ticks leave parity unchanged.
The hand-only fixture starts the same pair on 30 and 53. A separate
fixture binds a silent even clip and a nonzero odd clip to distinguish
the two paths in the mixer. The muted run checks identical accepted
events and no starts. Older packages can omit the pair.

### Blocked and lethal contacts

The [combined proposal](../engine/gameplay/borg_melee_resolve.hpp) adds
the ordinary blocked and mode-zero KO continuations. For a blocked
type-10 child with the default receiver route, `8002F64C` calls `800DB250`
at the contact point with the **receiver** as parent. Variant 0 requests
definition 2, even with `+2AF` held. `8002FCBC` separately checks `+2AE`
before requesting sound 38. Attack visual `FF` skips both calls. Other
receiver variants require separate declarations.

The `8002F200` call to `8002F8DC` passes the credited fighter. A new zero
crossing skips the surviving counters and rejoins the cue dispatch after
the KO work. The [cost](../engine/gameplay/battle_ko_prefix.hpp),
[observer](../engine/gameplay/battle_ko_observers.hpp) and
[single-key tally](../engine/gameplay/battle_ko_tally.hpp) operations
are shared with the reviewed G-Red/Sasuke beam test. Both Ninja level-one
cost entries are 150. Their level-one HP values are 150 and 180.
These operands remain distinct from the controlled HP mirrors above.

With 7 HP and a request of 40, the damage ledgers gain 40. A declared
runtime cost of 150 exhausts a 140 Force budget. The reserve gate can
also succeed with debit disabled. `8002EDF0` and `8002FB14` use the same
eight-entry ring: the test appends `(1,1)` at 7, then `(3,1)` at 0.
Here the defeated physical slot is **2**, and its `+3E4` subject is **1**.
The active ally appends `(4,1)` and records a loss of 150. `8002F050`
and `8002FB10` both update the same team halfword. The original contact
charge and KO bonus each add 100 at tier zero. A stale ring, wrong
credit identity, invalid observer or full unmatched tally refuses the
whole proposal, including the prospective `800055FC` RNG step. No
inventory, save, victory, respawn or actor removal is performed here.

### Reaction selection after the pair pass

`8002BB14` revisits the active fighters after contact processing. The
[selection helper](../engine/gameplay/battle_reaction_selection.hpp)
accepts the final fields of one ordinary unlinked survivor, with both
scene overrides and `+599` clear. Positive `+6C6` retains the action
unless both `+6FD & 0x82` bits are set. At the threshold, `8003D3E8`
restores the scaled `+6C4` before `8002C6C0` calls `8005C290`. A blocked
contact checks `+7DC` and uses `8003D444` instead.

Both Ninja configurations use `+591 = 0`. The class table at `802D3580`
selects `8005C4A4 → 8005F00C`. With a fresh receiver and no overrides,
contact Y below `+920` (joint 1 translation Y) selects subtype 2 instead
of 1; the second hand's flag 2 selects 6 or 5. The wear reset can set
bit `0x80`, which installs `+720 = 60` and ORs `0x43` into `+272` on
this route. The selector request is **46**, secondary then primary
(`8006A750 → 8006A6FC`); its table pair is `[0,62]`. Scene mask `+D2`
can defer `8005C694` after selection.

### Interrupting a swing and playing the response

The [playback controller](../engine/gameplay/battle_reaction_playback.hpp)
accepts an immediate ordinary dispatch on a grounded, unlinked fighter.
`1161/8005C694 → 1153/8005C15C → 1152/8005C080` reaches the class cleanup
callback. For Normal Ninja and Sasuke, `8006F8D4` returns without taking
the model-3 path. Both configurations clear the angles of joints 12, 2,
7 and 11, then joint 1 and `+1D64`. The fixture seeds distinct nonzero
angles on the other joints to check that they survive.

`BorgGroundMelee::interrupt_into` replaces both attack lanes after the
new program has bound. A rejected dispatch preserves the target, buffered
B and old pose. In a fork on visit 23 the old hand remains allocated until
the next collider visit sees the change of signed program identity. The
projected child continues on its own clock with the parent still active.
This fork supplies an incoming hit to the acting fighter; it does not
infer an opposing attack from the fighter's outgoing strike.

The test reads all **18** entries from `802BC080` and their
descriptors from `802BAE60`. The [shared VM](../engine/gameplay/character_program.hpp)
and [motion driver](../engine/gameplay/character_motion_driver.hpp) have
an explicit common-bank path. The keys retain bit 7 until lookup inside
`cmn_data.pzz` block 2. The original descriptor's scale selector 0
applies the configured `+68 / +58` ratio to joint 1. Air choices 1 and 6
use mirrored clips. The nine complete ground programs also reference
the model's local idle descriptor. Null entries, substituted banks and
fabricated end waits refuse. The local GFMP admission rules stay unchanged.

| Handler | Entry and motion |
| --- | --- |
| `1163/8005C810`, `1164/8005C95C` | Subtypes 1 and 2 request group `80` hex. `1182/8005EC20` indexes `802DD8A0` with the absolute signed reaction byte. It multiplies the speed by the sender scale stored at receiver `+298` divided by receiver `+C4`. At unit scale the first hand starts at 14, the projected child at 21. `1183/8005ECB0` uses the measured root speed to gate ground travel and the switch to clip displacement. |
| `1166/8005CC00` | Subtypes 5 and 6 request group `81` hex. `1184/8005ED38` splits the selected `802D3664` magnitude by the negative signed pitch. The second hand uses magnitude 40 and pitch −10240. Movement uses the accepted yaw while the body snaps and starts its independent sector turn. |

`8004C298` writes the next program multiplier as `(byte[5] − 1) × .05`
after selection. Bytes 21 and 41 give 1 and 2. `1136/8005A378` decrements
`+71C` first. For an unmodified unit-rate receiver at rank 4, the next
three visits use `.03` for both travel and pose. Travel then resumes at
1 while the pose uses its multiplier. Eight visits after entry the lower
clock is **5.09** on the ground or **10.09** in the air. The launch
control reached Y **156.744** from zero. The common clips in this test
provide lower turn divisors of 23 or 39; the earlier [Remote trace](remote-body-heading-checkpoint.md)
observed 120 for Sasuke in its own setup. The two setups need a scheduled
comparison with the same common-bank binding before inferring live timing.

### Grounded mode-3 return

The first ground wait tests the old reaction frame against `end − 20`.
`895/80048A6C` adds one pose step to the outgoing motion, copies its
metadata into the alternate buffer and requests it at that frame.
It selects frame zero of the **local** `0:0` idle as the primary.
`909/8004A1CC` holds the primary sample while advancing the outgoing
common motion. The primary elapsed clock continues counting. At unit
rate the old weight is `1 − age/21` for ages 1–20. Age 21 re-requests
the primary and releases the alternate. The terminal wait tests elapsed
20 on the following visit. All nine ground choices on both rigs check
the two lane clocks, outgoing frames, weights, joint rotations and
transition lifetime. Only unit-rate mode 3 is admitted.

For the rank-4 front-hit control on the synthetic floor the return
begins on visit 44 after entry. The body stays at the accepted position
while the outgoing pose advances. The blend completes on 64 and
`1398/8006A474` requests secondary selector 0 on **65**. That call clears
the movement speeds, changes and suppression mask. The subsequent idle
handler owns its program request. This case is independent of the
two-hit comparison below.

### Airborne continuation and neutral get-up

Each of the nine group `81` hex choices selects descriptor 17 or 18 at
its first completion wait. The common clips `1:9` and `1:10` inherit
the lane mirror, loop at frame 30 and leave the accumulated program
clock running. The first wait uses the old motion's completion byte;
the second waits for completion without treating a rewind as an end.
The 31 operand changes the pose multiplier from 2 to 1.5 for the **next**
visit. Only those two common clip slots admit the uniformly looping
animation flags. Missing tails still refuse at the first wait.

`80055DCC → 8004D08C` uses the completed world pose at the beginning
of the visit. A lower descriptor change refreshes the offset at the
attempted root using the same joints. The Ninja controls use joint 1,
body probe 12, feet 16 and 19 and the class dimensions. `8005CDA0`
then tests the [flat landing candidate](../engine/gameplay/battle_flat_landing.hpp)
at root Y plus the current offset. A successful descending probe with
`+6B4` still positive multiplies vertical speed by −0.4. Otherwise it
clears vertical speed and acceleration and requests subtype 10.

`1170/8005D258` requests common group `82` hex choice `2 + control1[0]`,
then choice `control1[0]` after drag ends. The shared
[landing transition](../engine/gameplay/battle_landing_recovery.hpp)
consumes the lower VM's completion events. Root translation from the
drag clip precedes the separate `800670DC` travel. `8005D494` selects
`4 + control1[0]` on the neutral path, copies body yaw to motion yaw
and refreshes protection. The get-up's mode-2 blend and the following
mode-1 return to local idle each use duration operand 4. `+3F3`
controls whether the final visit clears `+720`; both arms clear `+272`.

On both rigs, the second-hand test at unit rank and pitch −10240
entered the loop on visit 24, rewound once, and landed on visit 60.
The synthetic plane is at Y 0. The offset was **0.824**, leaving
the root at **−0.824**. Raising only the sampled joints in a control
kept the actor airborne despite its negative root height. The first
landing handler takes half the incoming horizontal speed. It requests
effect kind 2 and sound 16 before travel. The following rows use
visits relative to that landing handoff:

| Visit | Loaded-bank control |
| ---: | --- |
| +33 | Planar stop after the 44-frame drag clip and its end test |
| +39 | Neutral get-up entry and voice request 7 |
| +61 | Local idle clip is visible during recovery |
| +66 | Secondary selector 0 requested |

With the converted `ground-pulse` rows, the recovery test allocates one
record-5 instance after accepted landing travel. The sound request keeps
the pre-travel position. The effect samples the moved root during the
later group-24 visit, then stays there as the receiver slides. The
transparent terminal sample falls on +26, hide on +27 and release on
+28. This uses the same [effect lifetime](../engine/gameplay/battle_ground_pulse.hpp)
as ordinary landings.

`8005D390` calls `800F0854`. It reads the signed high byte of the model
at `+3E8`, indexes the word table `8031B834` and calls `800F036C`.
Both normal Ninja models select entry 0, sound 16. The optional
`neutral-landing-sound` row binds the receiver's dry sample. Only an
accepted recovery step publishes the request. It plays on tick 114
in the installed forward exercise and 113 in the reverse exercise on
the higher floor. The native mixer does not spatialize the request.
Voice request 7 at get-up is separate and remains unbound.

These are native measurements with a supplied common bank, flat static
grids, zero incoming spring velocity, an unmodified status rate and no
held or directional recovery input. The [earlier Remote replay](remote-landing-checkpoint.md)
has different animation inlets and reaches idle at +15. The older dual
scene fixture delivers per-seat motion, common collision and effect
art; it does not supply the same `cmn_data.pzz` motion payload here.
Its timings cannot substitute for the loaded clips. A scheduled
original comparison with the same assets remains open. So do slopes,
moving platforms, directional rolls, linked actors, early repeated
air hits, full voice playback, the following idle visit and zero HP
`1145/8005BBC0`. Trigonometry and root length use bounded host math.

### Grounded admission and travel

The [grounded controller](../engine/gameplay/borg_melee_ground.hpp) covers
neutral flat choice zero after higher priority actions decline. Fresh B
sets both `0x40` and `0x20`. `80069B10` checks the selected shape's XYZ
range bit from `8006AE60`. `80069A88` can still route the second request
to close B when `+748 == 2` or `+58E & 1`. A ranged probe leaves the
separate ranged selector to its owner. Both Ninja banks have range 800
in all three slots. Above unit scale, the selection multiplier grows by
one quarter of the excess. The subsequent planar reach test uses full scale.

`8006A104` clears the attacker bit on six owners and assigns it to the
retained ordinary owner, unless `+6B8` suppressed retention. `8006660C`
checks that membership on a turn. Losing it resets the desired heading to
the current body angle. Recycled actor or shape identities refuse the visit.
The controller keeps `+760` while `800670DC` produces a static candidate.
A failed grid query or rejected downstream body movement leaves the VM,
timers and pending requests unchanged.

On a synthetic level floor at unit rank, a retained shape 160 units ahead
is 144.8 units away after the first approach step. The following swing
step travels 11.552 units. Both banks advance 63.333 units for one swing
or 101.587 for the visit-3 continuation. These are native regression
measurements with a permissive body predicate.

The moving contact run places the attacker at `(-400,0,-400)` and the
receiver at `(-400,0,-240)`. It advances the receiver's `0:0` clip one
sample per visit, uses sphere 9 as the selected target, accepts flat
travel and composes the two attack lanes at the resulting position and
heading. Both runs schedule children after the class event. The
[hand slot](../engine/gameplay/borg_melee_hand.hpp) binds the upper
program and the descriptor's joint, with explicit allocation failure.
The visit-12 continuation gives the following results on both banks:

| Visit | Owner | Frozen descriptor | Moving descriptor | Moving subtype with fresh counters |
| ---: | --- | ---: | ---: | ---: |
| 22 | First slash | 12 | 12 | 1 |
| 23 | First hand | 13 | 13 | 1 |
| 45 | Second slash | 12 | 7 | 1 |
| 46 | Second hand | 13 | 13 | 5 |

The frozen comparison uses its visit-3 continuation; both request the
second swing on 32 and finish on 80. The fresh-counter control starts
each proposal with the Ninja actor values 500 wear and 100 impact. It
keeps the receiver idle for geometry comparisons.

A separate two-visit comparison advances the receiver after the first
slash, recomposes all nine body descriptors, then checks the recorded
hand trajectory. This keeps the synthetic level floor, fixed amount
mirrors and attacker's original trajectory. `8002CDA4` decrements the
two cue latches to 3; `8002BC74` clears the per-pass reaction flags.
The second contact still reaches descriptor 13, now at Y **84.894**
against joint 1 at **85.377**. That selects subtype **2** and starts
`80:5` at zero. At equal comparison height a discarded control keeps
`80:0` and advances `.03 → .06`. `1190/8005F188` restarts a matching
program only above clock 2 for ground or 5 for air. Early repeated
airborne hits still require a separate path.

With these test mirrors HP changes **150 → 110 → 78**, the two attack
tokens are independent, and the second proposal requests neither a
new flash nor a new sound. This does not establish a second HP award
in the reference video or qualify a whole live chain.

### Preferred target and previous pose

The selected body centre is independent of which body receives a hit.
Both Ninja banks have exactly one ordinary descriptor with both the
registration bit `0x400` and preferred bit `0x200`: **7**, a sphere
on logical joint 3 at local `(0,1,0)`. The [original look trace](remote-look-inlets-checkpoint.md)
also observed opponents targeting Sasuke through 7. The descriptor-9
test above remains a geometry control.

Two more runs use identical actor positions and a fresh B on visit 12.
For each visit, the attacker reads the last completed point. Both poses
then advance before contact tests. The idle receiver advances once per
visit without reacting. The only input change is the selected descriptor.

| Selected descriptor | Initial XYZ distance | Final attacker XZ | First slash / hand | Second slash / hand |
| --- | ---: | --- | --- | --- |
| 9 (control) | 183.025 | −405.592, −263.007 | 12 / 13 | 7 / 13 |
| 7 (preferred) | 187.175 | −402.461, −254.842 | 12 / 13 | miss / 12 |

The numbers in the last two columns are receiving descriptors. On
both rigs the second projected child still allocates, but its geometry
misses. The hand reaches descriptor 12 on visit 46. Both programs
finish on visit 80. These cases use a permissive flat-floor body
predicate and independently initialized responses, so they do not
establish damage totals.

Ordinary package battles can now publish [target centres](../engine/gameplay/battle_target_anchor.hpp)
and retain a shape by round, seat, generation and descriptor. The
existing native owner selection, visibility assumptions and attack
declarations remain. Live close-B body acceptance, allocation and matrix
scheduling, cross-actor ordering, damage, particles and audio remain open.

## The trace harness exists

`tools/analyze/damage_observer_mod.c` is a read-only ModernGekko mod: a single
`RECOMP_HOOK` entry hook at `8003D358` that prints the target pointer, the amount
in `r4` and the type in `r5`. It patches nothing and writes no register.

`tools/analyze/damage_trace.py` builds it against the sibling checkout's
`external/ModernGekko/include`, refuses a missing runtime, module, header or
`main.dol`, refuses an existing run directory, and runs

```sh
moderngekko-run --game original/extracted   --module build/moderngekko-module/gGG4E08_recomp.so   --mods <dir> --graphics Null --audio Null --user-dir <dir>
```

Two things are established by running it:

- The recompiled original **does** boot headless: `--graphics Null --audio Null`
  completed 12,394,857 native dispatches and 2,359,304,477 cycles in 60 s, where
  `--graphics null`/`software`/`opengl` all failed to initialise and the
  documented `--headless` path aborts on an ImGui assertion.
- The run is bounded and repeatable.

A first version of this runner claimed the observer loaded while reporting zero
observations. That was wrong, and the cause is worth recording because it looks
exactly like a hook that never fires:

- a dynamic mod is only discovered when its file name ends in **`.mgm.so`**
  (`IsPackagedLibrary`); `damage_observer.so` was never enumerated;
- the descriptor `version` must be a **three-part** version (`1.0.0`); `"1"` is
  rejected with `mod rejected: ... invalid mod version`.

The runner now builds `damage_observer.mgm.so`, prints `mod loaded` / `mod
rejected`, and fails if the observer was not loaded. Battle entry is no longer
missing either: the bundled runtime's `--automation-dir` exposes frame-counted
pad input, pause/resume and `read_memory`, and the sibling checkout already keeps
battle savestates, so a recorded battle can be resumed and driven without any
guest-memory write. The remaining work is choosing the right observation point,
not reaching a fight.

Where pad injection would have to attach is now known, and it is not the game
code. The GameCube SI registers sit at `0xCC006400`, so the DOL was scanned for a
`lis rD,0xCC00` / `ori rD,rD,0x6400` pair that would mark the SI driver: there
are **zero** such sites. The module's generated tables likewise name no HLE
entries, and `decomp/symbols/functions.csv` holds six hand-curated rows with no
pad symbols. So the pad path is HLE'd in the runtime, and injection has to hook
that layer or write the guest pad buffer directly — both are runtime work in the
sibling checkout, not in this repository.

Do not scan for SI register materialisation again; it is absent by design.

Two further facts bound the route. The sibling checkout **does** bundle a working
emulator — `local/dolphin/usr/bin/dolphin-emu` (Dolphin 2609, needs
`LD_LIBRARY_PATH=local/dolphin/usr/lib`), and it boots the desktop disc image
offscreen until killed. But its input path (`tools/verify/reference_window.py`,
driven by `keyboard-inputs.jsonl`) injects **host** keys through X11/xcb, and
`Xvfb` is not installed here, so that harness cannot reach a menu in this
environment.

So the remaining options are narrow and all outside this repository: a Dolphin
movie (`.dtm`) played back headless, guest pad writes through the Dolphin GDB
stub, or a runtime HLE hook in ModernGekko. Each needs work in the sibling
checkout before this repo's observer can see a single damage event.

## The runtime already has pad input, memory reads and battle savestates

A cheaper route was under the earlier work all along: the bundled runtime's
`--automation-dir <dir>` is a file-based controller and observation interface.
It consumes command files from `commands/` and rewrites `status.txt` every
200 ms. The commands that matter here are `pad`, `pad_frames` (frame-counted
input on port 0–3), `pause`, `resume`, `read_memory`, `save_state`,
`load_state`, `screenshot` and `stop`. It is the documented controller path,
not a guest-state patch.

Measured with the recompiled original:

- `--graphics Null --audio Null` boots headless. `--graphics null`, `software`
  and `opengl` fail to initialise, and `--headless` aborts on an ImGui
  assertion.
- `pad_frames port=0 frames=45 main_y=1` moved the player from
  `z = -2437.18` to `z = -1937.41`, exactly 500 units, so the pad reaches the
  game's own input path.
- The sibling checkout already keeps battle savestates (`first_battle`,
  `kakeru_battle`, `mana_battle`, `mana_combat_hud`, …). They load into a new
  runtime with `--load-state` and resume the battle.

That removes battle entry from the blocked list. The observation points that
are now known:

- The HUD status object sits at `0x803C5500` with `0x3C`-byte entries. Each
  entry has an HP triple at `+0x34`, `+0x38`, `+0x3C`. Entry 0 is the ally
  (300/300/300) and entry 1 the enemy. Observed values: 540/78/540 in the first
  battle, 100/100/100 in the Kakeru battle, 580 in the Mana battle.
- A scan for `lha → subf → sth` sequences that load a signed field, subtract a
  register and store it back gives 44 distinct sites. The known `HP - r4` site
  `8003D380`/`8003D388` (offset 454) is one of them. Hooking those sites with
  `RECOMP_HOOK` makes the runtime print `mod fallback: chunk [...]`, and the
  hooks do fire, so mid-chunk observation works without a patched runtime.

What is still missing is a **damage event inside the observation window**. The
savestates available here are either at battle start (enemy out of reach for
the tested inputs) or after a combo (the enemy is already at 78 and stops
responding). Replaying the recorded pad stream that followed a savestate is the
next step: the recorded runs reached a WIN screen, so their input stream
contains at least one damaging sequence if it was the automation rather than
manual input that produced it. `tools/analyze/damage_trace.py --state <file>`
now drives a short script for exactly this purpose and reports `mod loaded`,
`mod rejected` and every observer line.

## The damage fields are already pinned by a bounded fixture

`build/borg-ordered-audit/retail-0600-rifle-outcome-v1.py` already executes the
damage tail with supplied operands and asserts the exact write. Its facts:

- the HP field is `actor + 0x1C6` (454) and the previous value goes to
  `actor + 0x1C8` (456);
- the applied amount is also recorded at `actor + 0x41C` (1052) and in a global
  ledger (`state word 1048`), and both equal the amount;
- the write is `HP_after = HP_before - amount`, and the receipt records
  `amount = 8` on its ordinary path (`0` on the binding-mask refusal) with
  `HP_before = 180`;
- the amount itself comes from `8002F108`, which performs three integer
  divisions; the receipt supplies `(3200, 100)`, `(5440, 180)`, `(3200, 100)`
  because it has no live Scene.

So the writer is no longer the unknown. What is missing is a **live hit** that
supplies the native operands, and the observation points are now explicit:

| Address | Meaning |
| --- | --- |
| `8002F108` | shared amount computation (three divisions) |
| `8002F110` | HP tail caller; `r4` is the final amount |
| `8003D344` | HP subtract tail; `r3` actor, `r4` amount |
| `actor+0x1C4` | maximum HP |
| `actor+0x1C6` | current HP |
| `actor+0x3E8` | model ID (halfword) |
| `actor+0x41C` | last applied amount |
| `actor+0x4AC` | actor data pointer |

`tools/analyze/damage_path_mod.c` is a read-only mod that hooks the pair entry
and those three damage entries and prints the caller (LR), actor, model ID, HP
and ledger. It loads, and
the runtime prints `mod fallback: chunk [...]` for the two containing chunks, so
the hooks are armed.

It has now observed a live application. Loading `kakeru_battle`, moving forward
45 frames and then holding boost+forward produced:

```text
damage-path: apply #1 caller=8002F1DC actor=805DDBC0 amount=22 hp=180 ledger=22
damage-path: apply #2 caller=8002F1DC actor=805DDBC0 amount=22 hp=180 ledger=22
```

A longer run continued with contact damage of **1 per frame**, HP falling
158 → 137 and the ledger 23 → 44. Three facts follow:

- `8003D344` is reached with `caller=8002F1DC`, which is exactly the audit
  fixture's `STOP` address for the same tail. The static fixture and the live
  battle therefore meet at the same call site.
- `hp` is read from `actor+0x1C6` and `ledger` from `actor+0x41C`; the ledger
  increments by the amount, matching the receipt's `damage_ledgers` assertion.
- The damaged actor is `0x805DDBC0`. Reading `actor+0x3E8` gives **model 0x0A**,
  i.e. `GG4E08:000A` SASUKE, and `actor+0x1C4` gives its maximum HP, 180. So the
  damaged actor is Sasuke, and it took 22 as a discrete hit and 1 per frame while
  contact continued. Its HUD entry (entry 1, the 100-HP target) never changed in
  the same window, so the HUD copy is not a reliable damage oracle when several
  actors are present.
- The apply's `r7` points at `0x802C7C80`. That is not a move ID: the bytes are
  the float ladder `1.15, 1.1, 1.05, 1.0, 0.95, 0.9, 0.85, 0.8`, and
  `0x802C7CA0` (the receipt's last indexed record) is a second ladder
  `1.0, 0.8, 0.5, 0.25, 0.1, 0.05, 0.02, ...`. They are damage multipliers, so
  the base amount still comes from `8002F108` and the actor stats.
- A control run with the same savestate, forward movement and **no boost**
  produced zero applies over 100 frames. The 22 and the 1-per-frame contact are
  therefore caused by the boost input, not by passive enemy action.
- The pair is the existing table's own case. The actor at `0x805DBDC0` has
  maximum/current HP **200**, and `0x805DDBC0` is Sasuke with 180. The native
  `engine/gameplay/borgs/normal_gred_beam_sasuke_damage_tables.hpp` already
  expects exactly a **credit cap 200** (G-Red) and a **receiver cap 180**
  (Sasuke), so the live hit is G-Red damaging Sasuke, and **22** is the first
  live value that can be compared against that table.
- The pair entry `8002E660` did not fire for this contact, so the hit is not
  routed through the shape-pair scan; it arrives at the reaction tail directly.

The amount arithmetic is now visible. With both chunks forced to the
interpreter, the same hit logs:

```text
division site=CF70 caller=8002F10C r3=0000012C r4=00002580 ...
return   site=D00C r3=00000000
division site=D1B8 caller=8003D00C r3=807469C0 r4=00000001 r5=805DDBC0 ...
division site=D214 caller=8003D00C r3=807469C0 r4=00000064 r5=805DDBC0 ...
return   site=F10C r3=00000016   (22)
```

`8003CF70` is `divw r3, r4, r3` followed by `subfic r9, r3, 32`, clamped to
31. So the factor index is `32 - (r4 / r3)`: live `9600 / 300 = 32`, index 0.
The index selects the first float of the receiver-rank sheet
(`0x802C7C60`/`0x802C7C80`, 1.15), and the base damage times that factor gives
the observed **22**. The two later
divisions return 0 and are the other factor rows (force/rank), which is the
same shape as `GRedSasukeDamageTable` (32-entry health/force rows, 3/4-entry
difficulty/rank/tier rows). This is the first live confirmation of that
index formula outside the supplied-operand fixture.

The call that produces the amount is `8003CD5C(credit, ?, receiver)`, reached
from `8002F108`. Its live arguments name the three records:

```text
amount-call r3=80365EC0 r4=80636130 r5=805DDBC0 r6=3F46FE14
            | r5 id=10 hp=180
```

- `r5 = 0x805DDBC0` is SASUKE (model 0x000A, HP 180), the receiver.
- `r3 = 0x80365EC0` is the credit/attack record. It is not an actor — its
  `+0x3E8` halfword is not a model ID — and its words are small operand-like
  values (`0x00140032`, `0x00180000`, `0x001E0064`, …).
- `r4 = 0x80636130` is the carrier/hit object; it holds three pointers
  (`0x8066140C`, `0x806369DC`, `0x80199C0C`) and the usual position/matrix
  floats.

So the full live chain is now:

```text
8003CD5C(credit=80365EC0, carrier=80636130, receiver=805DDBC0)
  -> divw index 32 - 9600/300 = 0
  -> factor 1.15 from 0x802C7C80
  -> amount 22 at 8002F10C
  -> 8003D344 applies it to actor+0x1C6 and actor+0x41C
```

The credit record is not a mystery address: `0x80365EC0` lies inside G-Red's
static action/movement configuration block. `tools/analyze/gred_movement.py`
uses `CONFIG = 0x80365AC8`, the block runs to the program root at
`0x80366220`, and `0x80365EC0 - 0x80365AC8 = 0x3F8`. So the credit side of the
hit is G-Red's own config record, which names the attacker without needing the
pair scan.

That closes the observed chain for this pair: **G-Red's boost/contact on
Sasuke** computes factor index `32 - 9600/300 = 0`, selects the receiver-rank
`1.15` entry, and applies **22** to Sasuke's HP and ledger.

The base amount is also already extracted. `tools/extract/gred_sasuke_damage.py`
guards `read(0x80365EC0, 2) == 20` and calls it the **source beam row amount**;
that is the first halfword of the very credit record the live call passes in.
The extracted GFDA table
(`fb220836…` for this DOL) has the matching factor rows:

| Row | First entries |
| --- | --- |
| CreditDifficulty | 1.02, 1.02, 1.01 |
| CreditRank | 0.85, 0.9, 0.95, 1.0 |
| ReceiverDifficulty | 0.9, 0.9, 0.91 |
| ReceiverRank | **1.15**, 1.1, 1.05, 1.0 |
| ReceiverTier | 1.0, 0.8, 0.5, 0.25 |

So the live value is `base 20 × factor product`, and `20 × 1.1 = 22` matches
exactly. But the full beam formula in
`engine/gameplay/borgs/normal_gred_beam_sasuke_health.hpp` multiplies **all**
nine factor rows (difficulty, health, force, rank, tier) and also applies a
projectile relative adjustment; with the live indices the full product lands
around 17–21, not 22. The boost/contact path therefore applies a **reduced
factor set** rather than the beam's full chain. The shared facts are the base
`20`, the credit record and the `1.15/1.1` receiver-rank row; the exact
per-hit factor selection is resolved below.

That distinction matters for shipping: the live 22 is a genuine contact amount,
but it must not be fed into the beam table as if it were the beam result.

The factor sequence inside `8003CD5C` was then measured directly by hooking
each multiply site and reading `fpr[31]`:

```text
amount-call base=20
D024  f31=17.340000      (x0.867)
D100  f31=17.340000      (unchanged)
D16C  f31=19.594200      (x1.13)
D1EC  f31=19.594200      (unchanged)
D260  f31=19.594200      (unchanged)
D270  f31=19.594200      (unchanged)
D290  f31=22.533329      (x1.15)
D31C  f31=22.533329  ->  s16 truncation -> 22
```

So the live boost amount is exact:

```text
22.533329 = 20 x 0.867 x 1.13 x 1.15
```

The checkpoint deltas give the net multipliers **0.867, 1.13, 1.15**. The
relative adjustment is neutral: the source actor is the receiver (`0x805DDBC0`,
Sasuke), its `+180` reads **1.0**, `owner+180` reads `1.0`, and `carrier+180`
reads `1.082251`; none produces a non-neutral relative.

The `1.13` row is resolved by logging the **final** load address:

```text
root 80433600[side 1] -> row table 802C6BC0 -> row 1 = 802C6820, offset 0x40
row 0x802C6820: 0.97 0.98 0.99 1.00 1.01 ... 1.12 [1.13] 1.14 1.15 1.16
```

So the `D100` factor is the defender class row cell `0x802C6820[16] = 1.13`,
reached from root `0x80433600[side][model+156]` with the per-team settings byte
as the element index. `802C6BC0` is the side-1 row table; row 1 of it is
`802C6820`.

The whole pre-matchup split is now static:

| Site | Net factor | Selection |
| --- | --- | --- |
| `CE94` | 1.02 | credit difficulty `804335E0[side][settings[attacker+136]]` → `802C4BA0` |
| `CF48` | 1.0 | attacker HP row `804335E8[side][record+6][HP index]` |
| `CFC0` | 1.0 | team-force row `804335F0[side][record+7][force index]` |
| `CFC8` | 0.85 | attacker difficulty rank `804335F8[side][attacker+1082]` → `802C5D20[0]` |
| `D024` | 1.0 | matchup `802C5D60[model row][model column]` |

`1.02 × 1.0 × 1.0 × 0.85 = 0.867`. The `D024` matchup cell is a separate
neutral multiply, not the source of `0.867`.

`owner998` in the older probe notes is the byte at `actor+998`; the code only
tests it as a nonzero flag (`(x | -x) < 0`), so it selects the side pair and
gates the conditional half. It is not an owner pointer.

The function materialises eight two-entry root pairs. `side` is a flag
(`actor+998 != 0`), not a signed owner id:

| Root | Role | Row / index |
| --- | --- | --- |
| `804335E0` | credit difficulty | direct float row, `settings[attacker+136]` |
| `804335E8` | attacker HP row | `record+6`, then attacker HP index |
| `804335F0` | team-force row | `record+7`, then force index |
| `804335F8` | attacker difficulty rank | direct float row, `attacker+1082` |
| `80433600` | defender class row | `model+156`, then `settings[defender+136]` |
| `80433608` | defender HP row 157 | `model+157`, then post-hit HP index |
| `80433610` | defender HP row 158 | `model+158`, then post-hit HP index |
| `80433618` | defender difficulty rank | direct float row, `defender+1082` |

The remaining checkpoint values are:

| Checkpoint | Net factor | Source |
| --- | --- | --- |
| `D100` | 1.13 | class row `802C6820[16]`; index from settings `803C4E60[defender+136] = 16` |
| `D270` | 1.15 | defender rank `802C7C60[defender+1082 = 0]` |
| `D290` | 1.0 | tier row `802C7CA0[0]`, `actor+0x6CA = 0` |
| `D16C` | 1.0 | relative neutral (`defender+180 = 1.0`) |

The full 19-stage translation is recorded in
[`api-map/damage-amount-model.json`](api-map/damage-amount-model.json) and
`tools/analyze/damage_amount_model.py`.

The exact arithmetic is `20 × 0.867 × 1.13 × 1.15 = 22.533329 → 22`.
The measured record is exported as
[`api-map/gred-sasuke-contact-damage.json`](api-map/gred-sasuke-contact-damage.json)
by `tools/analyze/gred_sasuke_contact_damage.py`; it is one pair and one
contact path, and explicitly does not generalise yet.

The class row is not a Borg value. `0x803C4E60 + actor+136` is a **battle/team**
byte that indexes the 32-entry defender class row at `0x802C6820`
(`0.97 … 2.0`). Both indices are now confirmed by captured hits:

| State | team byte | scalar | hit |
| --- | --- | --- | --- |
| Kakeru | 16 | 1.13 | credit `80365EC0`, base 20, receiver model 10, amount 22 |
| Mana combat | 30 | 1.40 | credit `802D4160`, base 5, receiver model 261, amount 3 |

The Mana hit is the generalisation check: a different credit record (base 5),
different receiver (model 261) and a different settings byte all flow through
the same computation, and the `D100` factor is exactly **1.400000**. The amount
comes from the base, credit difficulty, conditional half, attacker
rank, receiver class, and receiver rank. The other scale terms were
neutral on this hit.

The per-pair factor is resolved too. The Mana pre-`D024` factor `0.391` is
**credit difficulty × attacker rank × a conditional 0.5**:

- credit difficulty for that side is `0.92` (`0x802C4C20[0]`);
- attacker rank is `0.85` (`0x802C5D20[0]`);
- the branch at `8003CEB8` applies `×0.5` when the outer `Settings+50`
  state is 0 or 1, the `+998` flag is set, and `+136 == 0`. This is
  not a test for setting index 0.

`0.92 × 0.85 × 0.5 = 0.391`, and the full amount is:

```text
5 × 0.92 × 0.85 × 0.5 × 1.4 × 1.15 = 3.14755  →  3
```

The Kakeru hit has `owner998 = 0`, so the half does not apply:
`1.02 × 0.85 × 1 = 0.867`, and `20 × 0.867 × 1.13 × 1.15 = 22`.

The factors relevant to these observed routes are:

```text
amount = trunc(max(1, base
               × carrier_relative
               × credit_difficulty(side, settings[attacker+136])
                × (conditional_half ? 0.5 : 1)
                × attacker_hp_row(record+6, HP index)
                × team_force_row(record+7, force index)
                × attacker_rank(attacker+1082)
               × matchup(attacker model, defender model)
               × defender_class_row(model+156, settings[defender+136])
               × relative(defender+180)
                × defender_hp_row_157(projected HP from raw base)
                × defender_force_row_158(receiving slot force ratio)
               × receiver_rank(defender+1082)
                × tier(defender+1738)))
```

The [amount map](api-map/damage-amount-model.json) records the remaining
conditional stages and the two zero returns that bypass rounding.

Both captured hits reproduce exactly. The **credit difficulty** is a pair by
side at `0x804335E0`; the difficulty **ranks** are separate pairs:

| Root | Side 0 | Side 1 | Element |
| --- | --- | --- | --- |
| `804335E0` credit difficulty | 1.02 | 0.92 | `settings[attacker+136]` |
| `804335F8` attacker rank | 0.85 | 0.85 | `attacker+1082` |
| `80433618` defender rank | 1.15 | 1.15 | `defender+1082` |

So the credit factor is not a per-pair category lookup: it is the side's
difficulty row at the team settings index, times the separate attacker rank,
plus the conditional half. The only unnamed input is the semantic of the
`+998` flag; it behaves as a side/half-damage flag, but the name is not
recovered.

The per-move **base** is the first halfword of the selected attack record. Two
records are now identified:

| Record | Where | Base | Hit | Amount |
| --- | --- | --- | --- | --- |
| `80365EC0` | G-Red config (`CONFIG 80365AC8 + 0x3F8`) | 20 | Kakeru B-close/boost | 22 |
| `80366058` | G-Red config (`CONFIG 80365AC8 + 0x590`) | 30 | Kakeru **X** | 33 |
| `803661F0` | G-Red config (`CONFIG 80365AC8 + 0x728`) | 30 | **B-shot** (inferred) | 33 |
| `802D4160` | shared context table `802D4148 + 0x18` | 5 | Mana contact | 3 |

The two captured G-Red records sit in a **0x198-stride table** at
`+0x3F8`, `+0x590`, `+0x728`. The third entry is the remaining `B-shot` group;
its `base 30 → 33` is inferred from the stride and marked `verified=false`
until a ranged hit captures it. No pad sequence tried here reached that context.

The X hit confirms the per-move mapping: `30 × 0.867 × 1.13 × 1.15 = 33.8 → 33`,
with the same credit factor, defender class row and receiver rank as the boost
hit. Both
G-Red moves therefore select **per-Borg config records**, and the shared pool at
`0x802D4148` is used by a different carrier path.

The same X sequence uses the **ReceiverTier** row. Here `actor+0x6CA`
advanced on each observed hit and indexed the first cells of
`0x802C7CA0 = [1.0, 0.8, 0.5, 0.25, …]`:

```text
tier 0: 33.8 x 1.0 = 33.8 -> 33
tier 1: 33.8 x 0.8 = 27.04 -> 27
tier 2: 33.8 x 0.5 = 16.9 -> 16
```

The live checks are exact: `d290 f0=1.0 index=0 tier6ca=0`, then
`f0=0.8 index=4 tier6ca=1`, then `f0=0.5 index=8 tier6ca=2`. There is no
separate combo factor in this trace. The tier byte is **not** a general
hit counter: attack-record `+5` adds to a receiver-owned meter, and
reaching 100 advances the tier. See the
[contact tier map](api-map/damage-contact-tiers.json) for the full row,
bypass bit and expiry. The published move-base amounts are the first hit
(tier 0).

The Mana hit's carrier is `0x8064AAB8`, a separate object rather than the actor,
unlike the X hit where the carrier is `0x805DBDC0` itself. But the **B-close/boost
carrier is also separate** (`0x80636130`), so a separate carrier does not by
itself identify a projectile. The shot-versus-contact distinction is therefore
still open; neither carrier shape proves that `0x802D4160` is the shot base or
that `+0x728` is something else. An isolated ranged shot is still needed.

The third group, `B-shot`, is not isolated yet. Holding `B` at range on the same
state reused the `B-close` record `80365EC0` (base 20, amount 22), and `A` over
240 frames produced no hit at all. `B-shot` needs either a controlled ranged hit
or the action-program mapping that selects its context record.

The live stack at the first contact apply was captured by walking the PPC frame
chain:

```text
8002F068, 8002DED8, 8002C4D0, 800294F8,
800291C4, 8002891C, 800282A0, 8017FCC8
```

The `8002E2A8` call target does fire once its own chunk is forced into the
interpreter (`8002D5E0-800315E0`). Its two side objects carry the credit records
directly:

```text
pair-entry r3=80681A40 r4=8067FAC0 r5=80636244 ...
pair-link 80681A40 +0x02C -> 80365EC0
pair-link 80681A40 +0x1EC -> 80365EC0
pair-link 8067FAC0 +0x02C -> 802D4160
pair-link 8067FAC0 +0x1EC -> 802D4160
pair-link 80636244 +0x168 -> 80365EC0
```

On the B-close hit the r3 `+0x2C` link matched the applied record
(`80365EC0`), but on the X hit the pair links still read `80365EC0`/`802D4160`
while the **applied** credit was `80366058`. So `+0x2C` is a side/default
record, **not** the applied record; the action context still selects the applied
credit. The other-side finding stands: `802D4160` belongs to the other side, not
a G-Red shot. A future `B-shot` capture must read the credit at the amount call,
not at the pair object.

The earlier saved-LR/`8002E2A8` mismatch was only the missing fallback range for
the `8002D5E0` chunk, not a broken frame walk.

The second is the same context table the API map already lists for `B-shot`,
`B-close` and `X` (`context_count` 2/7/8), so the per-move base is an indexing
problem over that table, not a new data source.

The pool itself is now visible. After the six pointers at `0x802D4148`, the
inline array starts at `0x802D4160` with a **0x18-byte stride**; the first
halfword of each record is a base:

```text
5, 10, 40, 40, 40, 40, 40, 40, 40, 10, 1, 40, <sentinel>
```

The Mana hit used record 0 (`base 5`). The API map's `context_count` values
(2 for `B-close`, 7 for `B-shot`, 8 for `X`) are the record counts per action,
so the remaining step is assigning each action's record range. That needs one
runtime observation per action (which record the selected program passes in),
not more static reading.

The ladder is exported as
[`api-map/contact-scalar-ladder.json`](api-map/contact-scalar-ladder.json) by
`tools/analyze/contact_scalar_ladder.py`, with both hits recorded as verified.

This also explains the difference from the beam table. With the same caps the
host replay asserts **19** (depleted receiver Force) and **20** (full Force),
because the beam path applies the GFDA rows, including receiver difficulty
`0.9`; the boost path measured here instead reads the runtime tables and lands
on `0.867 × 1.13 × 1.15`. The two paths share the base `20` and the HP/ledger
write, but not the factor tables.

The move-level name still needs the carrier row, but the attacker, receiver,
base amount, the applied factors and the HP write are all identified, and the
live decimal value is reproduced to the last digit before truncation.

So the first live amounts exist: **22 discrete** and **1 per frame contact** in
this state. They are not yet attributed to a Borg or move — the apply tail only
receives the target and the amount. The next observation is the pair entry
(`8002E660`) and the reaction inlet (`receive: r3` hit table, carrier, target),
which names the attacker and lets the amount be bound to the shared move rather
than to one battle.

The recorded pad streams, replayed without the observer, produced no HUD HP
change; that confirms the earlier note that the recorded WIN screens came from
manual input, not the automation stream alone. The live damage event above came
from the boost/contact path, which is exactly the shared contact semantics the
native port already models.

- `audio` — the landing candidate (bank, tone, whether the trigger is
  qualified, and whether the PCM file is present), the `other_sfx` state,
  whether a launch sound was authored, and how many action cues and routes
  the shared `shared-action-sfx.json` recovers for that Borg.
- `preview_declaration` — whether a preview is declared.

## Why recovered action cues do not play

`shared-action-sfx.json` recovers cue sets for 13 Borgs (each with a bank, tone,
site and route list), and `tone_candidate` resolves them to a tone record. None
of that reaches the player.

The reason is structural rather than a missing bind: launch sounds are not
played by the simulation. It records `BorgBattleEventKind::LaunchSound` and the
host plays the PCM, driven by a `launch-sound=projectile|path` rule. There is no
per-move sound key and no corresponding event, so a recovered action cue has
nowhere to attach.

Binding them needs four coordinated pieces:

1. a profile key such as `action-sound=move|path`;
2. a new engine event raised on the move's accepted start;
3. host playback mirroring the launch-sound path;
4. extraction emitting the PCM for the 13 Borgs whose routes already resolve.

That is one unit, not a one-line change, and it is the honest prerequisite for
"action SFX" beyond the landing candidate.
