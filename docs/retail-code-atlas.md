# GG4E08 original-code atlas

The [atlas](api-map/gg4e08-code-atlas.json) maps the original executable and
the installer-selected action profiles for **all 206 catalogued Borgs** in
one pass. It is a recovery index, not recovered source or a runtime
implementation. Use it with the [battle engine recovery notes](battle-engine-recovery.md)
and the [native Borg API coverage map](api-map/gg4e08-borg-api-map.json).

## What it recovers

- **Original executable:** 13,303 symbol-bounded functions across both text
  sections. Entry walks found 40,541 direct call sites and 2,692 unresolved
  indirect call/branch sites; code reachable only via unrecognized indirect
  transfers is not counted as visited. Of the bounds, 7,884 exactly join an
  address/size entry marked `matched` in the local matching database. This is
  reported evidence, not a new compile or a statement about the rest of the
  executable.
- **Shared engine:** All 14 previously reviewed battle anchors are located.
  Seven are interior addresses, not distinct function starts. For example,
  the HP reaction tail at `8002F110` is inside `8002E2A8`, and collision
  service `8002C4D0` is inside `8002BB14`. These sites should still be
  traced individually, but should not be counted as separate routines.
- **Borg dispatch:** All 206 resolve an installer and one reaction table;
  they share 119 distinct installers. The installer walks produce 317
  profile references to 170 distinct profiles. The full six action groups
  retain the static controller contexts, explicit refusals, main handlers
  and the available config and program-table identities. The
  [standalone installer run](#standalone-profile-selection) separates the
  observed normal selections from this static superset.
- **Action code:** All 4,142 selector candidate rows (counting profile
  references) now identify a first code entry: 4,140 via a family table and
  2 via a direct main handler. 2,833 rows have a recognized substate entry
  and 1,787 have a reviewed early phase candidate. Neither count means
  those code paths were taken in play.

### Dispatch differences the neutral map missed

| Scope | Observed original dispatch | How the atlas records it |
| --- | --- | --- |
| `gg4e08:000a` in the close-B wrapper at `80070604` | The model comparison selects `802D3BE8` instead of `802D3BD4`. | The actual model selects the subtable; the rest of the roster does not inherit the special case. |
| `gg4e08:0205` | Main handler `80156FFC` uses either `803429C4` or `803429D4`, according to `actor+0x582 == 1`. | Both arms appear for 25 rows; the atlas does not guess the runtime value of the byte. |
| `gg4e08:0d06`, `gg4e08:0d07` | Their X row reaches `801AE7F4` directly, without a family table. | A direct entry, not an absent move or a borrowed sibling route. |

Table lookups stop at the supplied data-object extent. A missing recognized
substate table is not proof that a handler is a leaf: some families use
other dispatch patterns. The original shares executable code between
Borgs; referencing a function does not make it exclusive to that Borg or
establish what action or payload it produces.

## Standalone profile selection

The [installer execution map](api-map/gg4e08-standalone-installers.json)
runs the original installer for all **206** model IDs against isolated
actor records with zero variant/form fields and a declared slot-0
resource pointer. Each execution joined exactly one atlas profile by
its main handler and seven installed action-table pointers: **158**
distinct profiles. **82** Borgs had more than one static candidate.
The actor-data offsets also agreed with the independent static slot-0
record analysis for every model (200 select record 0, five record 1,
and one record 2).

For this inlet, **62** Borgs select a profile with a charge mode,
compared with 78 if all static alternatives are counted. Of the
selected profiles, 44 enable B-charge, 25 enable X-charge, and seven
enable both. In particular, Sasuke selects `p013`, and G-Black's
actual `062A` installer selects `p089` (dual charge). `p088` was a
useful explicit control in the earlier fixture, **not another observed
selection for normal standalone G-Black**.

The report was byte-identical across the original O0, O1 and O2
recomp modules. The CPU fixtures check each module's declared text
chunk hashes against the DOL, and a copy with one changed instruction
byte is refused. No constructor, scene, slot population, combined
form, or full battle was run. The map is not imported as native
gameplay or used to relax package refusals.

To reproduce, compile [`retail_installer_execution_fixture.cpp`](../tests/host/retail_installer_execution_fixture.cpp)
using the same flags and headers as the [phase fixture](#shared-action-gate),
then pass the compiled fixture and the local module to:

```sh
python3 -m tools.analyze.retail_installer_execution \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_CATALOG" "$GF_SYMBOLS" \
  /tmp/opencode/gf-installer-execution-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-standalone-installers.json
```

## Shared action selector

The [action selector map](api-map/gg4e08-action-selector.json) separates
normal lookup (`80069DD0`) from explicit group/choice/sector selection
(`8006A3D0`) and the shared row commit (`8006A104`). These operate on
actor state after an input or script has requested a group; the map
does not yet assign those flags to controller gestures.

- **Mode 1** uses `16 × choice + 4 × sector`, with six possible choices.
  Sector uses a signed angle tested against four per-spec thresholds;
  with no target the sector is zero. **Mode 0** uses `4 × choice`.
  It contains six rows, but the normal selector only chooses 0–4.
  An explicit request can still supply a flat choice of 5.
- When `+0x595` is zero and `+0x694` is positive, normal mode 1
  refuses. Mode 0 still permits choice 3. Mode refusal, row refusal
  (`selector == -1`), and a disabled individual handler are distinct.
- Row commit writes state/substate to `+0x580/+0x581`, always attempts
  the first handler slot, and attempts the second only if the row's
  lane byte is exactly `3`. A lane mask alone does not tell you which
  handlers will execute later.
- Tick dispatch (`80055568`) runs the installed pre-callback, snapshots
  both slots, runs the second then the saved first, and finally calls
  the installed post-callback. Both 64-entry handler tables are now
  mapped. First slot `61` relays to the installed Borg main callback
  at `+0x4B4`; second slot `0` is a no-op.

Across all 206 Borgs and 317 profile references, the tables contain
**14,880 raw cells**. The normal flat lookup cannot select **364**
of them, including 360 previously indexed selector candidates. The
published exception list identifies the exact model, profile, group,
choice and sector. This rules out a normal lookup path, not access
from a continuation or other explicit request.

The zero-filled rows are data, not synonyms for explicit refusal.
In the original recomp module, normal lookup on `0205`'s B-shot
`3:0` and an explicit request on `0207`'s flat B-close `5:0` both
committed state `0:0` and scheduled first handler `1`, leaving the
second handler untouched. In the dispatch table, first slot `1` is
the common handler that requests or resets a program, not the
slot-61 Borg callback. Neither case proves a strike or a live controller
trigger. The portable moves and existing preview refusals remain unchanged.

To reproduce the map, use the same DOL, catalog and symbol inputs as
the atlas, with `python3 -m tools.analyze.retail_action_selector`.
The CPU-only test uses [`retail_action_selector_fixture.cpp`](../tests/host/retail_action_selector_fixture.cpp)
in the same compile command as the [phase fixture](#shared-action-gate).
It covers normal and explicit lookup, guards, signed sector bands,
commit vs. refusal, the two rows from the unmodified DOL, and the
slot-61 relay: 36 checks passed on each of the unmodified O0, O1,
and O2 recomp modules. It does not run the whole live tick dispatcher.

### Processed input and charge operands

The [input map](api-map/gg4e08-action-input.json) joins the shared
processed-pad consumer (`80056900`), conditioner (`800685C0`) and
action arbiter (`800699D8`). In a scoped human-source visit, the
consumer derives pressed and released edges from the current and previous
held masks. A source-switch visit explicitly clears those edges.
Fresh B (`0x200` in the processed packet) generates two candidate
bits; it does not by itself choose ranged or close-B. Fresh X
(`0x400`) supplies its own bit. Holding either button does not recreate
the ordinary fresh-press request.

The original arbiter stops at the first nonzero probe: linked action,
charged X, charged B, ordinary X, close B, then ordinary B. The normal
X or close-B branch can refuse and let the later B branch try. The
linked-actor probe can consume priority without installing a row; that
live path was not tested. The conditioner can also produce requests
that are not acted on by this arbiter. None of this determines when
other handlers run before or instead of the arbiter.

The charge updater reads held buttons and produces separate release
requests when the prior accumulator has reached the actor-spec limit.
The map resolves the standalone slot-0 record for **all 206 Borgs**.
Across 317 profile references, **78 Borgs** have at least one enabled
charge mode: 59 have B-charge, 30 have X-charge, and 11 have both
somewhere in their installer profiles. Group 4 has no enabled profile
in this atlas. The three recorded floats per Borg are source limits,
not measured frames or guarantees that a particular profile is active.

The [bounded original-input fixture](../tests/host/retail_action_input_fixture.cpp)
feeds processed packets into the unmodified functions with declared
actor/scene state and six separate slot records. It reaches Machine
Red's ranged-B and X rows, Sasuke's close-B row, and both G-Black charge
profiles when supplied explicitly. With the same sufficiently long B+X hold and release, profile
`p088` commits charged B (`group 3`, state `3`); `p089` generates both
requests and commits charged X (`group 5`, state `4`). All 12
sequences passed on the original O0, O1 and O2 recomp modules. These are
isolated profile comparisons with a supplied clock step and no live
move during the hold. They neither pick a profile at runtime nor prove
cancel timing, actual release payloads, or a hit.

### From the installed row to the first program request

An extension of the input fixture runs the actual installers, carries
each committed row through the installed pre-callback and slot-61 relay,
and stops before the program or a required service executes. These were
the first observed boundaries for the declared actor state:

| Model and action | Boundary |
| --- | --- |
| Machine Red (`0600`), ranged B | Call `800C9634` to `8004BEB8`: program `2:0` at `8030903E`; requested lane mask `15`, intersecting the config seed to `7`. The idle pre-callback zeroed the old `+0x6EE` choice. |
| Sasuke (`000A`), close B | Call `800FEEA4` to `8004BEB8`: program `3:1` at `802BE3B6`; mask `15` intersects to `3`. The selected close handler supplies choice 1; the fixture does not seed the choice. |
| G-Black (`062A`), charged B | Call `8016CC50` to allocator `80088AA0` with operands `(actor, 3, 8, 0, 1)` before a program request. No allocated object is supplied. |
| G-Black (`062A`), charged X | Call `800677F0` to world-query entry `8003E0A8` before a program request. No world-query result is supplied. |

The program addresses are checked by following the original local-bank
tables with the observed arguments. This first-request check stops before
`8004BEB8` runs; it does not claim the engine accepted that mask or began
executing the program. All four boundaries matched across O0, O1 and O2.

### First cues in the original VM

The [program-cue index](api-map/gg4e08-program-cues.json) follows the
observed standalone profiles of all **206** Borgs into **114** nonzero
local or common banks and **3,798** distinct program addresses. It
preserves aliases and records only the first reviewed cue of each kind
in a decoded prefix:

| Cue candidate | Programs | Before the first wait |
| --- | ---: | ---: |
| Positive upper-lane marker (opcode 2) | 969 | 241 |
| Positive direct melee queue (opcode 10) | 765 | 657 |
| Class event, callback not qualified | 378 | 45 |

These are static program choices, not moves proven to select or fire.
One group's choice table is refused without losing its bank's other
groups, and 19 programs stop at an unsupported opcode. A missing cue
past one of those boundaries does not mean the original has none.

The CPU fixture now follows two observed first requests further:

- **Sasuke:** The same installed close-B path runs `3:1` and reaches
  `8008AC80` from `8004C6F0` with queue **2** before any wait. It stops
  before allocation or the actor's queue-byte write. With only lane
  bit `0x02`, a separate original-opcode check advances the cursor
  but leaves the queue byte alone.
- **Machine Red:** The joined ranged-B path runs `2:0`, clears an
  old marker and installs the upper wait at `80309056` before a
  world query. The fixture stops the action there without supplying
  a query result. It then advances only the resident VM on the
  scratch actor with a declared step of `1`. That reaches positive
  marker `8030906A` on VM-only visit **11**; driving the other two
  active lanes alone did not set the marker in 16 visits, even
  though their interpreter state advanced.

Both checks matched across the unmodified O0, O1 and O2 recomp
modules. The 11 updates are not a native release constant: the
separate rig-backed fixture took 16 VM visits from a supplied
request. Neither cue check measures elapsed battle time. The
transaction checks below continue into allocation, not contact.

```sh
python3 -m tools.analyze.retail_program_cues \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_CATALOG" "$GF_SYMBOLS" \
  docs/api-map/gg4e08-standalone-installers.json /tmp/opencode/gf-program-cues.json
```

### Paid release and pair allocation

The [attack transaction receipts](api-map/gg4e08-attack-transactions.json)
continue from the installed actor and VM-produced rifle cue. The
fixture invokes the original release handler with declared stock, a
null target, and isolated pool lists. It stops at the next world query
without supplying that query's result.

| Rifle case | Original stock result | Carrier result |
| --- | --- | --- |
| Cue, two rounds, both pools available | `2 → 1`, clock `0` | Type 2/key 21 published in bucket 9; its descriptor was popped and linked. |
| Cue, last round, carrier pool empty | `1 → 0`, clock `300` | Allocation attempted; no carrier or descriptor pop. |
| Cue, last round, descriptor pool empty | `1 → 0`, clock `300` | Allocation attempted; the offered carrier remains free. |
| Cue, stock empty | No debit, clock `0` | No allocation attempted. |
| Cue absent, two rounds | No debit, clock `0` | No allocation attempted. |

Both last-round failures retain the debit. In separate visits to the
shared refill helper on the same depleted stock state, one inhibited
visit left the clock alone, then 300 supplied unit steps restored the
cap of five and set both count mirrors. This is not a live reload time.

With Sasuke's original hit block loaded, the same close-B input leaves
queue byte `2` in both pool cases. A free class-4 cell is popped and
published to bucket 49 with physical tag `0x1A`. The record references
step 2, attack table index 2, and the actor's matrix slot 7; it
retains the actor/carrier and credit links. An empty pool publishes
no pair even though the queue byte was written. The fixture does not
populate that matrix, run the pair callback, or accept a collision.

The allocator's own code writes the headers, tags, and lists; the
fixture only supplies the free-list capacity. No carrier launch,
shape activation, collision-registry insertion, contact, or retirement
is claimed. All seven cases produced identical reports on O0, O1
and O2. Native behavior is unchanged. To replay, compile
[`retail_action_input_fixture.cpp`](../tests/host/retail_action_input_fixture.cpp)
using the [phase fixture](#shared-action-gate) build flags and run:

```sh
python3 -m tools.analyze.retail_attack_transactions \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-attack-transactions.json
```

### Machine Red: from paid carrier to attack registry

The [rifle bucket receipt](api-map/gg4e08-rifle-bucket.json)
continues the actual Machine Red ranged-B allocation above. The
fixture supplies an ordinary slot-zero owner, rigid matrices, and
the qualified collision block. `80089A94(8)` walks the original
carrier list; it selects the carrier in bucket 9 and calls its
phase-zero initializer. The original binder uses group 0 to allocate
and link descriptor 15 in bucket 49. Neither live list is seeded.

| Fork after debit `2 → 1` | Carrier | Shape and attack registry |
| --- | --- | --- |
| Scene inhibits slot zero | Phase 0; no initialization | No bind; registry stays empty |
| Slot admitted, no free shape cell | Phase 2; timer initialized to 300 | No bind; registry stays empty |
| Shape pool available, carrier attack bit suppressed | Phase 1; late list inserted | Sphere initializes; registry stays empty |
| Shape pool available, no publication inhibit | Phase 1; late list inserted | Same sphere; original code publishes one attack |

With the supplied identity bases, key-7 translation
`(100, 200, 300)`, and null launch target, the initial sphere
center and both endpoints are approximately `(-149.4, 191, 365)`.
Its source descriptor radius is 20; the original transformed
radius is **32.46753**. The carrier velocity is approximately
`(0, 0, 80)`. The carrier and shape runs use the original
math code, not a host-supplied geometry result.

No effect cell or visual payload is available. The original code
registers the carrier in its late list and reaches the audio call,
where the fixture stops. It then invokes the independent class-4
pass `80089AEC` over the same lists without resuming the stopped
stack. No contact consumer, HP write, retirement, or live pose
schedule is qualified. Native behavior is unchanged.

All four cases matched across O0, O1 and O2. Use the same binary
and inputs as the [transaction fixture](#paid-release-and-pair-allocation):

```sh
python3 -m tools.analyze.retail_rifle_bucket \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-rifle-bucket.json
```

### Machine Red: from registered rifle contact to HP

The [rifle contact receipt](api-map/gg4e08-rifle-contact-hp.json)
adds an original Sasuke body allocation to the same paid rifle
fixture. Only Sasuke's body list is narrowed to descriptor 9;
the rigid placement and ordinary actor/Scene state are supplied.
The original class-4 sweep publishes both shapes and the original
pair loop selects the receiver. No registry entry or hit is supplied.

| Receiver control | Accepted contact | Requested damage | Sasuke HP |
| --- | --- | ---: | ---: |
| Centers 256 units apart | No | No writer call | `180 → 180` |
| Coincident, token already in history | No | No writer call | `180 → 180` |
| Coincident, clear history | Yes | 8 | `180 → 172` |
| Coincident, clear history, reaction class 2 masked | Yes | 0 | `180 → 180` |

Both accepted cases set contact flag `0x10`, record token 1, and
link the carrier and credited Machine Red to the same receiver.
The raw attack record at `8030A398` has power 10. The amount call
receives the **rifle carrier**, not Machine Red's actor pointer;
the HP transaction still credits Machine Red and records 8 in
both damage ledgers in the ordinary case. Masking reaction class 2
leaves the curve unset and the ledgers unchanged, but the HP
writer still records previous HP 180. That is not a rejected hit.

All four cases matched across O0, O1 and O2. The fixture executes
the original HP writer and stops on return without resuming
reaction scheduling. It does not qualify live projectile sweep,
retirement, full hit reactions or native move timing. Native
gameplay is unchanged. Use the transaction fixture binary:

```sh
python3 -m tools.analyze.retail_rifle_contact_hp \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-rifle-contact-hp.json
```

### Machine Red: rifle continuation and pool return

The [rifle lifetime receipt](api-map/gg4e08-rifle-lifetime.json)
follows the same original carrier and shape through separate calls
to the carrier bucket pass, late pass, registry reset, and class-4
sweep. The fixture supplies a bounded empty terrain grid and stage
limits. Visit counts refer to that sequence, not live battle frames.

| Fork | Attack removed | Carrier and descriptor returned |
| --- | --- | --- |
| Timer expiry | Visit 300; timer reaches zero, phase `2:2` | Visit 335, after phase 3 begins at 334 |
| Forward stage-bounds exit | Visit 237; timer still 64, phase `2:2` | Visit 272 |
| Declared carrier stop bit `0x02` | Visit 1, phase `2:1` | Visit 4 |
| Shape pool empty during binding | Never published; starts in phase `2:0` | Visit 2 |
| Accepted rifle hit, contact flag `0x10` | Still registered after one following visit | Not tested past that visit |

For the after-hit control, the original carrier advanced from
`z=365` to `z=445` and the timer went from 300 to 299. The accepted
hit flag alone did not shut down flight or registration. This
does not demonstrate another contact or penetration.

On the stopped paths, the class-4 sweep unlinked and recycled
the attack shape before the carrier was recycled. The later
carrier release removed both its gameplay and late-list links
and returned the descriptor. The fixture did not repair the
lists or refund stock.

All five cases matched across O0, O1 and O2. No live terrain or
full Scene scheduling ran, and native gameplay is unchanged.
Use the same fixture binary and inputs:

```sh
python3 -m tools.analyze.retail_rifle_lifetime \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-rifle-lifetime.json
```

### Machine Red: one carrier, two receivers

The [second-receiver receipt](api-map/gg4e08-rifle-next-receiver.json)
continues the verified first rifle hit. In the same geometry, the
first receiver's token 1 blocks a repeat. Clearing only that
history word in a discarded replay reopens the original amount
call; neither history control writes HP.

The fixture then binds a second original Sasuke body-9 shape to
slot 2 on the same opposing team. Its pose is declared before
the next carrier visit. The original passes publish both
receivers, keep the same attack shape and token 1, and move the
carrier from `z=365` to `z=445`. The two receiver histories
remain independent.

| Second receiver | HP after pair pass | Machine Red's damage ledger |
| --- | ---: | ---: |
| 256 units beyond the next position | 180 | 8 |
| At the next position, token 1 already in history | 180 | 8 |
| At the next position, fresh history | 172 | 16 |

The fresh second contact uses the same amount record and costs
no extra stock. The first receiver stays at 172 HP in all three
forks. Before the second amount call the original contact code
places the carrier at `z=423`; the HP writer does not move it.
The earlier `z=445` sample is a flight result, not its accepted
contact position.

All three cases matched across O0, O1 and O2. This is a second
recipient on a subsequent isolated visit, not simultaneous pair
dispatch, live timing, or a rule for other carrier keys. Native
direct shots still retire on a body hit by default. The authored
[continuation option](borg-gameplay-api.md#travelling-shots-that-continue-after-contact)
uses per-recipient history instead of globally ignoring the next
contact. The original
[Machine Red Workshop extraction test](retail-roster-extraction.md#machine-red-projectile-continuation-test)
was later extended to the other three exact p076 profiles by the
[live two-receiver comparison](live-rifle-team-checkpoint.md).

```sh
python3 -m tools.analyze.retail_rifle_next_receiver \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-rifle-next-receiver.json
```

### Type-2 carriers across the roster

The [type-2 census](api-map/gg4e08-type2-roster.json) checks all
**123** factory rows at `80303138` and scans all **206** profiles
selected by the bounded standalone installers. Of **103** direct
calls to `800C3BE0`, the static action linker associates **58**
calls and **56** keys with **30** Borgs. The remaining **45** calls
stay unjoined. A preceding literal is not treated as proof of
the argument along every incoming branch.

The same carrier dispatch reads **15 distinct speed triplets**.
There are 13 parent-root selectors, distinct from joint zero.
The bearing helper is used even without a target for 64 rows,
only with an available target for 30, and not at all for 29.
These describe the branch after target validation, not a
qualification of the actual target or rendered muzzle.

| Checked static call | Key | Initial / added / cap | Source group | Raw power |
| --- | ---: | --- | ---: | ---: |
| Machine Red ranged B | 21 | `80 / 0.5 / 160` | 0 | 10 |
| G-Red ranged B | 43 | `80 / 0.5 / 160` | 0 | 20 |
| Proto King ranged B | 85 | `160 / 1 / 160` | 9 | 50 |

The census identifies 36 checked normal-record call candidates
with positive raw power, and withholds the queue join for 18
combined-form calls and four alternate-spec calls. It does not
admit a move, infer a single hit amount, or assign Machine Red's
lifetime to another key. The carrier lifetime receipt above is a
separate bounded original execution. The [p076 live follow-up](live-b-p076-checkpoint.md)
joins four exact normal B routes to contact and later retirement, including
the two ordered requests made by each Mars model.

The [speed-order replay](api-map/gg4e08-rifle-speed.json) checked
162 active key-21 updates on a declared empty stage. The first
visit moves 80 units before writing 80.5. Visit 160 moves 159.5
before writing the cap 160, and visits 161–162 move 160. O0, O1
and O2 agree. These are cardinal source visits, not a conversion
to native units or a live battle clock. The native
[speed ramp](borg-gameplay-api.md#travelling-projectile-speed-ramp)
expresses the order without copying raw source speeds into a
package. The separate
[authored key-21 test](retail-roster-extraction.md#machine-red-projectile-speed-ramp-test)
keeps native launch speed 32 and scales the proportions by 0.4.

```sh
python3 -m tools.analyze.retail_type2_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json \
  docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type2-roster.json
```

The speed-order replay uses the transaction fixture binary:

```sh
python3 -m tools.analyze.retail_rifle_speed \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-rifle-speed.json
```

### Ordinary type-0 carriers across the roster

The [type-0 census](api-map/gg4e08-type0-roster.json) covers
**129** rows and **139** direct calls to ordinary factory `80082824`.
Of those, **58** call sites and **35** keys join to static candidates
on **27** of the 206 standalone profiles. The remaining **81**
calls stay unjoined. Violet Attacker's one-bit selector accounts
for two key candidates (16 and 17) at a single call site; the
index does not choose a repeat-shot key. Four alternate-spec
candidates keep their queue joins withheld.

The review also corrected Death Eye's model gate in the action
linker. Model `0F06` reaches key 122 at `801E4754`. Key 123 at
`801E4764` is the **not-equal** arm, not a second Death Eye
shot. That call remains in the inventory without an inferred owner.
The negative basis selector on key 114 remains unresolved.

Ordinary type-0 flight decrements its timer before the bounds
and contact checks. A nonzero contact byte selects phase 2.
The [bounded Gold Hero control](api-map/gg4e08-type0-flight.json)
calls the original factory directly with key 45 and a rigid pose.
With its shape registered and the byte clear, the next update
moves from `z=350` to `z=370` and keeps the attack registered.
With a supplied `0x10` byte, it stays at `z=350`, returns the shape
on visit 1, and returns the carrier and descriptor on visit 3.
Both forks decrement the timer from 300 to 299 first.

This differs from the [type-2 Machine Red comparison](#machine-red-rifle-continuation-and-pool-return),
where the same bit value from the pair loop did not stop the next
update. The supplied-byte control matched across O0, O1 and O2.
The [joined type-0 contact test below](#type-0-contact-hp-and-retirement)
then checks what three source keys actually produce. The
alternate `8008296C` constructor is still outside scope.

```sh
python3 -m tools.analyze.retail_type0_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json \
  docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type0-roster.json
python3 -m tools.analyze.retail_type0_flight \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type0-flight.json
```

### Type-0 contact, HP and retirement

The [type-0 contact receipt](api-map/gg4e08-type0-contact.json)
uses the ordinary factory and exact hit blocks for Kung-Fu
Master (key 12), Tao Master (125), and Gold Hero (45). The
original allocation and sweep register their attack spheres and
the same Sasuke body-9 singleton. The fixture supplies rigid
poses, unit scales, settings/ranks/banks at zero, and an empty
stage. It supplies the factory key directly, not the original
input, cue or stock debit.

| Control across all three keys | Original contact and HP | Following carrier update |
| --- | --- | --- |
| Centers 256 units apart | No contact; 180 HP | Continued and stayed registered |
| Coincident with token already in history | No new contact; 180 HP | Continued and stayed registered |
| Coincident with clear history | Set `0x10` and recorded token 1; raw power 20 became 17 damage, `180 → 163` HP | Entered phase 2 and returned the attack shape without moving |

The original amount call receives the carrier and the distinct
record for each key. The HP writer credits the real owner; neither
amount nor carrier flag is supplied. Its caller is not resumed.
In the independent continuation, all three accepted shots enter
phase 3 on visit 2 and return the carrier and descriptor on visit
3. This differs from the tested type-2 Machine Red shot, which
stays registered after an accepted `0x10` contact.

All nine cases matched across O0, O1 and O2. This does not
qualify moving-body collision, full attack timing, other keys,
KO, or the live Scene. No native runtime rule changed.
The [normal cohort follow-up](type0-contact-cohort-checkpoint.md)
extends the direct-factory hit-tail comparison to 31 model/key
pairs, without promoting static input candidates to live routes.

```sh
python3 -m tools.analyze.retail_type0_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type0-contact.json
```

### Five additional projectile factories and their action arms

The [small-carrier census](api-map/gg4e08-small-projectile-roster.json)
checks the selected profiles for all 206 Borgs and keeps call sites
without a qualified action association in the inventory.

| Family | Rows inspected | Direct sites → action candidates |
| --- | ---: | ---: |
| Type 14 throw | 5 | 8 → 6 |
| Type 15 bomb | 10 | 10 → 10 |
| Type 47 Dragon | 6 | 1 → 1 |
| Type 49 Worm | 2, reviewed prefix | 2 → 2 |
| Type 94 Worm | 3, reviewed prefix | 4 → 2 |

One site can select different keys. For the Dragons, the single
model-gated call selects six distinct rows. The static opening
records have raw power 80 for three models and 40 for the other
three. These are not the power of later area or descendant hits.
The Worm entries cover stationary B only. Type 49's zero-power
opening stays separate from its group-7 follow-up below.

The type-15 review resolves a previously unindexed action branch.
Powered Gunman (`0101`) uses keys **8, 9, 6, 7** in that order on
**charged X, state 3**. State 2, ordinary X, takes a different branch.
The debit at `80167138` belongs to that state-2 arm, so no debit is
assigned to the four-call arm. This does not establish the earlier
charge or stock schedule. Double Ninja's optional second bomb
requires a nonzero actor byte at `+0x7C8`; its queue is withheld
rather than borrowed from the normal actor.

Together with the type-0 and type-2 maps, these receipts inventory
267 direct call sites and associate 137 with static action candidates
on 75 Borgs. The other calls and other carrier families are not
assigned by analogy. No gameplay is emitted or changed.

```sh
python3 -m tools.analyze.retail_small_projectile_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-small-projectile-roster.json
```

### Shared type-5 areas: common records and scoped ancestors

The [type-5 census](api-map/gg4e08-type5-roster.json) inventories all
27 rows and **45 calls** across two allocation entries. The main
entry requests a bucket relative to the credited actor. The other
uses a fixed bucket and a different bind submode, but still copies
the parent and credited actor. Both request two descriptor cells.

Thirty sites have a literal key in `r5`; 13 read a key directly from
a bounded parent table. The remaining two read the type-89 cache at
`+0x17D`; all 17 reviewed type-89 rows write area key 16 there. This
resolves key sources for all 45 sites and accounts for all 27 keys.
A literal key does not identify its owner.

The 27 rows select 21 groups in the scene common collision bank.
Each descriptor is a local-origin sphere with raw radius 310, but
their common reaction records carry raw power **20, 30, 40 or 100**.
The growth and cap also vary by key: the six Dragon areas share
group 60 and raw power 40, but not one common scale curve. These
are neither measured live radii nor HP amounts.

The census ties scoped predecessors to 24 Borgs without calling
the downstream area a direct cast. For instance:

- The normal Ninja type-15 selectors use area key 0; the conditional
  extra Double Ninja bomb remains conditional. The negative selectors
  on the Powered Gunman charged carriers go to a different child path.
- Time and Remote Bomber's reviewed B placements create type-41
  carriers. Their later area keys are 19 and 20. The owner-latch
  call is restricted to parent row 3; it is not a broadcast.
- Roach pays for a placed carrier at `801FAD10`. Its later inner
  phase calls the area factory with **key 26**, not key 0, even
  though both area rows use common group 3. The separate proximity
  exit is not assigned this area.

No gameplay is emitted or changed. The census is static. The
separate bounded replays verify shape registration, recipients,
or damage only on their declared inputs.

```sh
python3 -m tools.analyze.retail_type5_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type5-roster.json
```

### Type-5 sibling exits: contact wins, and type 77 uses the root

Revision 4 joins seven more static routes across six Borgs. These
are the separate area branches of the type-33, 52, 74, and 77
parents, not their zero-HP or expiry type-4 effects. Time Bomber's
type-33 route and earlier type-41 placement both select key 19,
but have different predecessors and callbacks.

| Parent | Scoped area key | Position used on actor contact |
| --- | ---: | --- |
| Type 33, Time Bomber | 19 | Saved hit point (`+0x2A0`) |
| Type 52, Machine Blue / Proto Blue | 11 | Saved hit point (`+0x2A0`) |
| Type 74, Blue Striker | 6 | Saved hit point (`+0x2A0`) |
| Type 77, Red / Violet Attacker | 7 | Carrier root (`+0x20`) |

The [exit replay](api-map/gg4e08-type5-sibling-exits.json) supplies
phase one, a contact latch, HP, and timer values after the original
constructor. A set latch picks the area even with zero HP and
an expired timer. With only one descriptor, the area refuses and
the parent still closes; no type-4 fallback allocates, although
its pools are available. Without the latch, zero HP or expiry
requests type 4/key 0 at the root. An out-of-bounds terminal
control closes with neither request.

The separate stage-probe branches use `+0x20` on all four parents
in the static census. This bounds control is not a terrain probe;
the stage replay below exercises that branch separately. All 36
cases matched across O0, O1, and O2. This replay stops at allocation.

Compile [`retail_type5_sibling_exit_fixture.cpp`](../tests/host/retail_type5_sibling_exit_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type5_sibling_exit \
  "$GF_RETAIL_ROOT/sys/main.dol" docs/api-map/gg4e08-type5-roster.json \
  /tmp/opencode/area-exit "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type5-sibling-exits.json
```

### Type-5 sibling follow-up: shared damage, different reach

The [follow-up replay](api-map/gg4e08-type5-sibling-followup.json)
continues the allocated areas for all six scoped Borgs against a
stationary Sasuke. Visit 1 initializes the area and binds a radius
**3.1** sphere, but does not publish it for attack. Offering a slot
on visit 2 did not make a refused area retry; it retired on visit 3.

| Area key | First published radius (visit 2) | First hit at offset 70 / 90 / 420 | Peak radius | Shape / carrier return |
| --- | ---: | --- | ---: | --- |
| 6, 11, 19 | 34.1 | Visits 3 / 4 / miss | 387.5 | Visits 18 / 51 |
| 7 | 65.1 | Visits 2 / 3 / 8 | 1240 | Visits 22 / 55 |

All four keys hit at offset 22 on visit 2. An accepted hit removed
**17 HP** using that area's common amount record. The same token
wrote nothing more. The original parent returned on visit 2; the
admitted area kept its own shape and resources until its later
return. The parent cell was not reused.

All 30 cases matched across O0, O1, and O2. The parent latch and
initial positions were supplied. This does not replay the
parent's hit, live reaction tail, whole move, or native gameplay.

```sh
python3 -m tools.analyze.retail_type5_sibling_followup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-type5-roster.json \
  /tmp/opencode/area-exit "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type5-sibling-followup.json
```

### Type-5 sibling stage exits: wall effect before area

The [stage replay](api-map/gg4e08-type5-sibling-stage.json) advances
the six scoped parents from `z=900` toward `z=1100` in one
declared active visit. The clear control keeps `z=1100`. With a
wall triangle at `z=1000`, the original intersection moves the
root to `z=1000`, and the area requests that corrected point.
Clipping the probe endpoint to `z=950` instead misses the wall;
the carrier still moves to `z=1100` on that visit.

The wall branch requests a separate **class-2 effect in fixed
bucket 31** before the type-5 area. It takes one descriptor,
the area takes two, and their carrier cells are separate:

| Spare descriptors | Class-2 cell supplied | Wall effect | Area |
| ---: | --- | --- | --- |
| 3 | Yes | Allocates first | Allocates second |
| 2 | Yes | Allocates | Refuses |
| 2 | No | Refuses | Allocates |
| 1 | No | Refuses | Refuses |

Even when both allocations refuse, the root correction and stop
remain in effect. A supplied contact latch bypasses the probe
and uses the previously verified contact origin instead. The
wall helper is not the separate type-4 expiry effect.

All 42 cases matched across O0, O1, and O2. The wall was a
synthetic triangle, and the children were observed only through
allocation. No terrain mesh equivalence, live scheduling, child
damage, or native gameplay was tested.

```sh
python3 -m tools.analyze.retail_type5_sibling_stage \
  "$GF_RETAIL_ROOT/sys/main.dol" docs/api-map/gg4e08-type5-roster.json \
  /tmp/opencode/area-exit "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type5-sibling-stage.json
```

### Wall-effect census: wrapper arguments are not effect selectors

The [wall-effect census](api-map/gg4e08-wall-effect-census.json)
accounts for **55 direct stage-wrapper calls** and **11 direct
effect-helper calls**. The wrapper's callers pass `0`, `1`, `8`,
or `255` in `r4`, but it overwrites that argument before the
probe. On a hit it supplies effect selector **0** in `r5`.
Ten helper calls resolve to selector 0. The contact resolver's
other call reads an amount-record byte at `+9`. The census
below inventories scoped source values without qualifying the
live contact gate.

Ten constructor-to-callback chains trace **72 scoped static
routes across 35 Borgs**. Type 14 calls the effect helper from
a different terrain kernel; the other nine traced parent types
use the shared stage wrapper. This does not qualify live terrain
admission for those routes.

In the selector-0 [lifetime replay](api-map/gg4e08-wall-effect-census.json),
the helper allocates one class-2 cell in fixed bucket **31** and
one descriptor. The original initializer chooses visual record
**21**. With initialization counted as visit 1, the scale samples
are **1**, **2**, and **3** on visits **1**, **5**, and **21**.
Both cells return on visit **23**; no collision shape publishes.
Missing either cell refuses allocation. Owner clock step `0.5`
and an inactive parent with retained storage did not move the
retirement visit.

All six cases matched across O0, O1, and O2. The replay supplies
the effect request directly and uses empty render records. It
does not bind the dynamic contact selector or qualify retail
drawing, damage, live scheduling, or native gameplay.

Compile [`retail_wall_effect_fixture.cpp`](../tests/host/retail_wall_effect_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_wall_effect_census \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/wall "$GF_RECOMP_MODULE" /tmp/opencode/gf-wall-effect-census.json
```

### Contact-effect selectors: scoped records and whole descriptor allocations

The [contact-effect census](api-map/gg4e08-contact-effect-census.json)
reads amount-record byte `+9` for the attack steps in seven pinned
queue receipts. After deduplication, **69 of 73** actor records
carry selector **1** and **four** carry selector **8**, across 86
normal Borg models. All 22 reviewed common type-5 and type-9
records carry selector **0**. The two type-76 receiver-only steps
are excluded from outgoing evidence.

Those bytes are not observations of the hit gate at `8002F87C`.
The isolated allocator replay supplies selectors directly:

| Selector | Descriptor cells requested |
| --- | ---: |
| 0, 1 | 1 |
| 2, 3, 4 | 3 |
| 8 | 8 |

All tested requests need one class-2 cell in fixed bucket 31.
One descriptor short means no allocation and no partial debit;
surplus descriptors stay free. The constructor keeps the
effect family and variant separate and consumes no shape slot.
Selectors 2–4 are direct fixture controls, not assignments to
the inventoried actor records.

All 24 cases matched across O0, O1, and O2. This replay starts
at the helper; the accepted-pair replay below checks the gate
separately. Neither changes native contact-visual support.

```sh
python3 -m tools.analyze.retail_contact_effect_census \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/wall "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-effect-census.json
```

### Contact-effect gate: HP survives effect refusal

The [accepted-pair replay](api-map/gg4e08-contact-effect-tail.json)
runs original published shapes against stationary Sasuke through
the full pair call, with declared state and empty audio/render
support. The amount, helper-entry, and allocator observations
fork from one saved inlet rather than counting separate hits.

| Tested attack | Selector at `8002F87C` | HP removed |
| --- | ---: | ---: |
| Red Attacker / Orange Fighter, type 76 | 1 | 35 each |
| Flying Saucer, type 32/key 8 | 8 | 26 |
| Standalone common type-9/key-4 effect | 0 | 17 |

An open gate writes receiver `+0x2AF = 4` before requesting
the visual. With no class-2 cell or one descriptor short, the
gate still closes, HP and ledgers still reflect the hit, and no
effect allocates. A seeded held gate suppresses the request but
not damage. Reopening just the gate after a hit does not make
the same token apply damage or request another effect.

All 20 cases matched across O0, O1, and O2. The type-9 source was
constructed directly, not emitted by a live floor hit. This
replay does not tick the gate or initialize the new effect. The
separate clock replay below checks the countdown. The joined
replay continues the effect allocated by the accepted hit.

Use the same type-76, type-32, and type-9 fixture executables
as their earlier replays:

```sh
python3 -m tools.analyze.retail_contact_effect_tail \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type76-paid /tmp/opencode/type32-bind /tmp/opencode/type9-bind \
  "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-effect-tail.json
```

### Dynamic contact visuals: separate storage admission and refusal cleanup

The [initialization replay](api-map/gg4e08-contact-effect-init.json)
starts selectors **1** and **8** at the original helper, after the
selector choice already verified in the accepted-pair replay.
Both allocate in bucket 31, then try to obtain a separate type-3
visual object before reaching the heap. The battle descriptors
do not satisfy that later request.

- **Selector 1** stops before advancing the RNG if the scene already
  holds 32 bursts or 512 entries. With space available, a seeded
  request for 19 entries splits **10 + 9**; the same seed at 496
  and 511 entries is trimmed to **8 + 8** and **1 + 0**. Each entry
  requests 56 bytes. The RNG advances even if visual storage is
  refused.
- **Selector 8** requests **256 bytes** regardless of those two
  scene counters in the tested inlet. It does not advance the RNG at
  this allocation boundary.

In a separate fork, supplying one type-3 cell reaches the original
heap entry with the request rounded up to 32 bytes (56 → 64 and
1,064 → 1,088). That fork stops before allocating. With the
type-3 pool empty, or when the selector-1 caps refuse the request,
the effect enters phase 2 on visit 1 and phase 3 on visit 2. Visit
3 returns its class-2 cell and all original descriptors. These
paths do not charge the scene counters or publish an attack
shape, even when a shape cell is available.

All eight cases, including six heap-entry forks, matched across
O0, O1, and O2. This does not qualify successful emitter
initialization, drawing, live scheduling, or native gameplay.
The separate storage replay below continues past the heap entry.

Compile [`retail_contact_effect_init_fixture.cpp`](../tests/host/retail_contact_effect_init_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_contact_effect_init \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/impact-init "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-contact-effect-init.json
```

### Dynamic contact visuals: successful storage and update lifetimes

The [storage replay](api-map/gg4e08-contact-effect-storage.json)
runs the original OS heap initialization and default SDK dispatch
registration on a declared guest arena. The original allocator
splits a free block, returns the aligned payload, and attaches it
to the type-3 visual object. No heap callback or result is supplied
by the fixture. The type-3 row has one declared cell and uses the
source destructor from row `8036F60C`.

| Replay inlet | Heap block including header | Scene budget returned | Heap block and object cells returned |
| --- | ---: | ---: | ---: |
| Selector 1, 16 entries | 928 bytes | Visit 18 | Visit 20 |
| Selector 1, only one entry left | 96 bytes | Visit 17 | Visit 19 |
| Selector 8, empty or full scene budgets | 288 bytes | No debit | Visit 13 |

Selector 1 charges the scene before requesting visual record 2 and
creates one child joint per admitted entry. In the 16-entry case,
eight entries are active on visit 1 and the next eight join on visit
6. The scene counters return when the last entries expire, **two
visits before** the type-3 payload, visual object, and class-2 battle
resources return. Separate HSD object-pool reservations are not
counted as part of that returned payload.

Selector 8 uses the same activity-mask sequence at both tested
scene occupancies: two pieces on visit 1, a peak of six on visits
5–6, and none on visit 11. This replay supplies empty records 53/54
for selector 8 and a single-joint template without animation or
geometry for selector 1. Only the fixed-bucket updater runs; no
collider publishes and no drawing runs.

Four cases and 65 visits matched across O0, O1, and O2. These
observations qualify allocation and update visits under declared
inputs, not retail boot, loaded-match timing, drawing, or native
gameplay. The separate preparation replay below supplies joint
records for both selectors and checks what they enqueue.

Compile [`retail_contact_effect_storage_fixture.cpp`](../tests/host/retail_contact_effect_storage_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_contact_effect_storage \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/impact-storage "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-contact-effect-storage.json
```

### Dynamic contact visuals: per-view model preparation and draw lists

The [preparation replay](api-map/gg4e08-contact-effect-render-prep.json)
loads geometry-free joint templates under the original record IDs:
2 for selector 1 and 53/54 for selector 8. It runs the original
bucket update, early transform walk `80089554`, effect collection,
and selected-view callback `80089EB4`, without running a full scene
frame.

- **Selector 1** writes the active child joints' world translations
  in the matching view callback and enqueues **one group descriptor**
  in draw lane 5, even when all 16 children are active.
- **Selector 8** prepares the active pieces' matrices in the early
  transform walk. The matching view callback does not rewrite them;
  it enqueues **one descriptor per active piece** in lane 5, with
  higher piece indices first. Six descriptors were queued at the peak.

The fixture's effect enters view list 0. With the context byte set
to 1 instead, neither selector queues a descriptor, although selector 8
still prepares its matrices. At phase 2 the effect can still be
collected, but its zero activity mask leaves the draw lane empty.
Phase 3 excludes it from collection. None of these passes changes
the tested scene budgets or publishes a collider.

All **66 view observations** matched across O0, O1, and O2.
The 27 nonempty lists reached the original lane consumer and stopped
at `8025A210`, before light/fog setup touches GX. No joint submission,
pixel output, live camera behavior, or native gameplay is qualified.

```sh
python3 -m tools.analyze.retail_contact_effect_render_prep \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/impact-storage "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-contact-effect-render-prep.json
```

### Dynamic contact visuals: exact common archives and first model installs

The [source-art replay](api-map/gg4e08-contact-effect-source-art.json)
replaces the joint templates with exact local `efct.pzz` blocks
from AFS member 697. The original staging function selects slot
**1** for the declared single view and slot **2** for split.
The fixture stops before DVD, supplies the qualified decompressed
block to that destination, and runs the original owner allocation
and HSD relocation. Both archives publish 157 scene records; all
4,705 single and 4,682 split relocations were checked.

| Selector / declared input | Models loaded on the first update, in either archive |
| --- | --- |
| 0 | Record 21 |
| 1, parent lane 0 / credited actor lane 1 | Record 2 |
| 1, parent lane 1 / credited actor lane 0 | Record 3 |
| 1, same lanes, scene mode byte 3 | Record 2 |
| 8 | Records 53 and 54, both in the same update |

Selector 1 uses the byte copied from the **attacking parent**, not
the credited actor. The scene-mode override is separate from the
archive selection byte. Each selector-1 case leaves only one entry
available, bounding the replay to one real model child. The original
joint loader returned live joints from the selected records and the
matching view queued their descriptors in lane 5.

Ten cases and twelve model installs matched across O0, O1, and O2.
This does not qualify DVD/decompression execution, texture-atlas
upload, later animation and rendering with these models, or a live
split-screen match. The replay below follows the real models through
update, retirement, and reuse, still without drawing. Native bindings
are unchanged.

```sh
python3 -m tools.analyze.retail_contact_effect_source_art \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/impact-storage "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-effect-source-art.json
```

### Dynamic contact visuals: real-model retirement and resource reuse

The [lifetime replay](api-map/gg4e08-contact-effect-source-lifetime.json)
runs two consecutive effects per selector in each qualified common
archive. The first update installs the real models. The fixture then
moves the parent and marks it inactive, but retains its memory. The
effect keeps its saved origin and outlives that change.

| Selector | Last visit queued in lane 5 | Resources returned |
| --- | ---: | --- |
| 0 | 21 | Visit 23: class-2 cell and one descriptor |
| 1, one entry | 16 | Visit 19: class-2 cell, one descriptor, and type-3 storage |
| 8 | 10 | Visit 13: class-2 cell, eight descriptors, and type-3 storage |

Selector 0 still queues its model on its phase-2 visit. Selector 1
returns its scene-budget debit on visit 17 but still refuses a new
effect while the only class-2 cell and descriptor are occupied.
Selector 8 installs records 53 and 54 on visit 1, then installs
one additional record-54 model on each of visits 2–5.

Both phases 2 and 3 refuse a competing request in the one-cell
fixture. After retirement the original helper reuses the battle cell
with a new parent and origin; the selector-1 lane change loads record
3 instead of record 2. The archive owner stays active, and all
relocated archive bytes remain unchanged across both generations.
The replay verifies effect cleanup and reuse, not archive teardown.

All **12 lifetimes and 220 bucket visits** matched across O0, O1,
and O2. GX drawing and live scene scheduling remain unverified.
Native gameplay is unchanged.

```sh
python3 -m tools.analyze.retail_contact_effect_source_lifetime \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/impact-storage "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-effect-source-lifetime.json
```

### Accepted hits through original model preparation

The [joined replay](api-map/gg4e08-contact-effect-join.json)
advances the effect actually allocated by the original pair
call. There is no second helper request or reset between the
accepted hit and its visual update. The fixture stages the
qualified common archive and SDK state after the hit, and
overwrites the shared collision scratch as a control. The
allocated effect still uses the saved hit point.

| Accepted attack | HP lost | Selector | First update models with storage available |
| --- | ---: | ---: | --- |
| Red Attacker B / Orange Fighter X (type 76) | 35 each | 1 | Record 2 |
| Flying Saucer carrier (type 32) | 26 | 8 | Records 53 and 54 |
| Standalone type-9 key 4 | 17 | 0 | Record 21 |

When the later type-3 pool is empty, selectors 1 and 8 queue
no model. Offering a cell after that first refusal does not
restart them; their class-2 cell and descriptors return on
visit 3. Selector 0 still queues record 21 without a type-3
cell. HP, ledgers, token history, gate and shape counts stay
unchanged across these updates. The selector-1 inlet leaves
one scene entry available, so it loads one real child joint.

All 16 cases matched across O0, O1, and O2, including the
single and split common archives. The type-9 attack remains
a standalone inlet, not a live floor follow-up. The replay
stops at draw-list preparation and does not qualify full
frame scheduling, GX drawing, or native gameplay.

```sh
python3 -m tools.analyze.retail_contact_effect_join \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type76-paid /tmp/opencode/type32-bind /tmp/opencode/type9-bind \
  "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-effect-join.json
```

### Contact-effect countdown: four collision-reset visits

The [clock replay](api-map/gg4e08-contact-gate-clock.json) places
the reducer at `8002CDA4`, before pair resolution in `8002BB14`.
An idle collision walk decrements the gate for active actors,
eligible bucket objects, and the 12 view records. The tested
unregistered child, child of an inactive seat, and inactive actor
retain their values. Starting at 4 gives **3 → 2 → 1 → 0**, then
stays at zero on the fifth visit. The idle test has no published
pairs and stops at the later `8005A580` call.

A separate paired replay starts with a genuine type-9 hit that
sets the gate to 4 and removes **17 HP**. It then calls the same
receiver reset leaf between hits. A second original constructor
publishes a fresh token after the first shape is unlinked. At
every delay, the fresh hit removes another **17 HP**; it only
requests and allocates a visual after **four** reset calls.
Reopening the gate naturally still does not admit the old token.

The same results held at declared local clock steps 1 and 0.5:
these count **collision-reset visits**, not elapsed seconds,
live frames, or hit-stop time. Both sets of ten observations
matched across O0, O1, and O2. The combined hit fixture does not
run the entire collision walk with a loaded match or qualify
effect lifetime, live scheduling, or native gameplay.

Compile [`retail_contact_gate_prelude_fixture.cpp`](../tests/host/retail_contact_gate_prelude_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags and reuse the
type-9 fixture executable:

```sh
python3 -m tools.analyze.retail_contact_gate_clock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json /tmp/opencode/gate-prelude \
  /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-gate-clock.json
```

### Contact pose clock: receiver timer and linked rate copying

The [body-clock replay](api-map/gg4e08-contact-pose-clock.json)
separates arming a timer from consuming it. The original pair
has already written the receiver timer at the amount entry,
before writing HP or changing either rate. An existing timer
of 0, 2 or 6 is replaced only by a larger attack-record seed.
The credited fighter never acquires that timer from the tested
non-body collision objects.

| Tested attack | Source seed | Slow body-clock visits from a clear timer |
| --- | ---: | ---: |
| Red Attacker B / Orange Fighter X (type 76) | 1 | 0 |
| Flying Saucer type-32 carrier | 4 | 3 |
| Standalone type-9 key 4 | 0 | 0 |

`8005A378` decrements before testing the remaining timer. A
positive remainder writes **0.03** to both local rates. On
expiry the primary rate restores the base; the secondary rate
restores the base times both local multipliers. For a declared
base of 1.5 and multipliers 0.5 and 0.75, that is **0.5625**.
These visits do not decrement the separate contact-visual gate.

With link kind `+0x4A0 = 2`, the follower reads the linked
body's current rates and leaves its own timer untouched. Reading
before and after the leader's visit gave the old and new rates,
respectively. The separate `+0x4A1` override takes precedence:
it writes three unit rates without using the link or ticking the
timer. Clearing the link resumes the follower's own countdown.
These are tests of declared body fields, not a replay of a live
linked form.

The static census found seeds 0/1/2/4/8 in the 73 scoped actor
records and only seed 0 in the 22 common records. None of these
95 records uses the receiver-timer bypass mask. Twelve accepted
pair cases and 25 isolated clock observations matched across
O0, O1, and O2. Melee timer playback, original frame scheduling,
pose sampling, and native mechanics remain outside this replay.

Compile [`retail_contact_pose_clock_fixture.cpp`](../tests/host/retail_contact_pose_clock_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_contact_pose_clock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/pose-clock /tmp/opencode/type76-paid /tmp/opencode/type32-bind \
  /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-pose-clock.json
```

### Opcode-10 melee arms both body clocks

The [melee replay](api-map/gg4e08-melee-pose-clock.json) uses
the exact opening commands and hit groups for **Tau** (`0807`)
and **G-Red** (`0001`), with declared joint matrices and a
stationary Sasuke receiver. The original opcode consumes four
bytes even when lane zero is disabled. With the lane enabled,
the published shapes keep the executing fighter as the attack
object and the credited actor, rather than using a projectile.

| Original opening | Published steps | Source seed | Slow visits per body from clear timers | HP removed |
| --- | --- | ---: | ---: | ---: |
| Tau group 1 | 2 | 4 | 3 | 20 |
| G-Red group 4 | 6, 5 | 8 | 7 | 41 |

Both timers are armed at the amount entry, before HP or rate
writes. Each body keeps its own longer timer; holding the
attacker longer does not extend the receiver's timer, and vice
versa. A whiff arms neither. Re-running the retained pair after
expiry does not re-arm either body.

G-Red's two steps share amount record `8031B008`. Both overlap
in the control case, but only step 5 reached amount calculation
in that placement. Isolating either step still produced one
41-HP hit and the same two timers. This does not qualify general
shape order or attribution between steps with different amounts.
These direct-pair amounts use attacker phase byte 0. The
[frame-tail replay](#actor-tail-attack-admission-and-the-next-list-rebuild)
separately checks the active-phase amount.

The nine-row reviewed melee map statically references ten
distinct amount records: two with seed 0, seven with seed 4,
and one with seed 8. Only the two openings above were replayed.
All 12 cases matched across O0, O1, and O2. This does not run
live B input, clip progression, whole-frame hit-stop scheduling,
or native gameplay.

Compile [`retail_melee_pose_clock_fixture.cpp`](../tests/host/retail_melee_pose_clock_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_melee_pose_clock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/melee-pose-clock "$GF_RECOMP_MODULE" /tmp/opencode/gf-melee-pose-clock.json
```

### Contact clock consumers: movement, waits, and clip requests

The [consumer replay](api-map/gg4e08-contact-clock-consumers.json)
takes the Sasuke receiver from the exact Tau and G-Red hit and
whiff cases. It runs the original receiver clock and then calls
four original helpers with declared inputs. The tested hit-stop
does not freeze these helpers:

| Original helper | Rate read | First clear-timer visit | First slowed visit |
| --- | --- | ---: | ---: |
| Planar advance `800676D8` | Primary | 100 units | 3 units |
| Heading step `80066E40` | Secondary | 15 angle units | 1 angle unit |
| Finite wait `8004CD24` | Secondary | 0.625 remaining | About 0.97 remaining |
| Relative-frame request `8004C298` | Secondary | 6.375 | About 6.03 |

The original interpreter installs the indexed one-unit terminal
wait at `802BD766`. The excluded lane does not spend it; with
lane zero enabled it completes on visit **3** in the whiffs,
**6** after Tau's hit, and **10** after G-Red's hit. Normal
secondary rate is 0.375 here because the fixture declares
local multipliers of 0.5 and 0.75. An explicit-frame request
stays at **2.5** in both clock states. Both clip probes stop at
the original loading call, before sampling a pose.

The wait and clip operands are original indexed probe commands,
not claims about what Sasuke's controller selects. The atlas
lists 1,128 direct calls to the wait updater; that census does
not qualify their scheduling. All 22 observations matched
across O0, O1, and O2. No moving-body sweep, full actor frame,
live pose sampling, or native gameplay is qualified.

Use the same melee-pose-clock fixture:

```sh
python3 -m tools.analyze.retail_contact_clock_consumers \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/melee-pose-clock "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-clock-consumers.json
```

### Actor update prefix: incoming and refreshed contact rates

The [frame-prefix replay](api-map/gg4e08-contact-frame-prefix.json)
retains the Sasuke receiver from the Tau and G-Red hit and whiff
cases. It runs Sasuke's original installer, then enters the original
actor wrapper `80055568`. The selected lower slot **3** calls the
original wait updater; the fixture stops at Sasuke's post callback,
after the lane visit and before the remainder of the actor update.

The early float counter `+0x694` spends the **incoming** secondary
rate before `80059068` refreshes the body clock. The scheduled lane
wait spends the **refreshed** rate. On the first visit after an
accepted hit, the early counter spends **0.375** while the later
wait spends **0.03**. On expiry those rates are reversed. The
early integer counter `+0x6B8` sees the pre-refresh timer; it
stays held on expiry and resumes on the following visit.

The original scheduled wait completes in **3 visits** after a
whiff, **6** after Tau's hit, and **10** after G-Red's hit, as
in the isolated helper replay. The fixture declares a settled
prepass mode and lane choice and suppresses the separate input
accumulator. These results do not show how the live controller
selects those modes or how a full scene schedules the actor.

All 22 visits matched across O0, O1, and O2. World updates,
original controller polling, and native gameplay remain outside
this replay.

```sh
python3 -m tools.analyze.retail_contact_frame_prefix \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/melee-pose-clock "$GF_RECOMP_MODULE" /tmp/opencode/gf-contact-frame-prefix.json
```

### Actor tail: attack admission and the next list rebuild

The [frame-tail replay](api-map/gg4e08-actor-frame-admission.json)
runs the complete `80055568` actor wrapper with Tau's and G-Red's
original installed callbacks, neutral lanes, and a declared stage.
It begins with their original melee shapes already published.
The fixture sets bit `0x20000000` in actor `+0x5E0`, then clears it
on the next visit. The original late helper `80055EE4` rewrites
`+0x276` to **1** and then **0**, despite the deliberately stale byte
at each inlet.

The wrapper does **not** retroactively edit the attack list. The
next original list rebuild omits the attack shapes while closed;
Sasuke's receiving shape is still present. No amount call, HP
write or body timer follows. After reopening, the next rebuild
re-admits the **same cells and token**, and one hit resolves. This
qualifies original attack-list admission, not a live guard or the
source of the status bit.

Separate forks changed **only** attacker phase `+0x18` before
the original pair. Tau went from **20 to 17 HP**, and G-Red from
**41 to 35 HP**, when the byte changed from 0 to 1. The active
phase amounts match the reopened hits; the change is not an
effect of toggling the admission byte.

All four actor visits and four phase-only controls matched across
O0, O1, and O2. The other explicit `+0x276` accesses, complete
scene scheduling, live input, and native gameplay remain outside
this replay.

```sh
python3 -m tools.analyze.retail_actor_frame_admission \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/melee-pose-clock "$GF_RECOMP_MODULE" /tmp/opencode/gf-actor-frame-admission.json
```

### Tau close B: interruption before publication

The [melee interruption replay](api-map/gg4e08-melee-interruption.json)
uses two independently loaded normal Tau bodies and the original processed-B
input path. In both cases, seat 0 starts close B on visit **8** and allocates
its group-1 cell immediately. Without pressure it first publishes and assigns
the outgoing token on visit **27** (pose **10**), writes **17 HP** of damage,
then returns that cell on visit **32**.

When seat 1 presses B seven visits earlier, its hit reaches seat 0 at
pose **5** (visit **19**). The original collision walk clears the subject's
lower-lane selector before presentation. Its exact cell returns on visit
**20**, without entering the attack list or assigning a token. An allocated
strike is not yet a pending hit.

The replay keeps the original actor, rebuild and collision boundaries
separate. It does not qualify the subject's subsequent original recovery
or fresh re-entry. See the [native comparison and Workshop audit](melee-interruption-checkpoint.md).

### Collision reset and the alternate contact lists

The [alternate-contact replay](api-map/gg4e08-alternate-contact.json)
checks the other `+0x276` store and load. On the declared slot-0
and slot-5 reset probes, `8003CC24` rebinds the slot's hit bank,
clears all 48 token-history entries, clears `+0x276`, and writes
**`0xEF`** to the separate role-exclusion mask `+0x272`. HP, the
body timer and the visual gate stay unchanged. These resets run
before shapes exist; they do not qualify any of the three outer
reset callers or resetting an active pair.

Across **206** normal hit blocks, the static census found **60**
queue-referenced role-`0x80` descriptors on **55** Borgs. Of these,
**46** are the same group-26 step-44 shape bytes; groups 3 and 4
account for the other 14. Sharing those bytes does not establish
the same damage record or a controller route.

The original direct binder loads that exact group-26 shape on
Machine Red and Drill Robot. Setting either its role-`0x80`
exclusion bit or the late outgoing byte withholds it from the
alternate attack list without returning the cell. Independently,
the receiver's role-`0x02` mask removes Sasuke from the receiving
lists while the attack stays published. After both roles reopen,
the ordinary pair pass still does nothing. The alternate pass
`8002DF08` accepts the retained attack once: **26 HP** for Machine
Red and **7 HP** for Drill Robot. Both local body timers arm in
each accepted case.

All **12 observations** matched across O0, O1, and O2. The replay
does not identify a live group-26 trigger, guard behavior, or
whole-scene scheduling. Native gameplay is unchanged.

Compile [`retail_alternate_contact_fixture.cpp`](../tests/host/retail_alternate_contact_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_alternate_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/alternate-contact "$GF_RECOMP_MODULE" /tmp/opencode/gf-alternate-contact.json
```

### Alternate VM contacts: Nurse healing and Patra damage

The [alternate VM replay](api-map/gg4e08-alternate-vm.json)
joins **23** indexed program choices on **nine** Borgs to
role-`0x80` group-3 or group-4 shapes. The bounded scan of 3,798
indexed programs found no group-26 opcode-10 request. No group-26
constant was proved at the 102 direct binder sites either, but
91 arguments remain unresolved. This does not rule out a live
group-26 trigger.

Three exact Angel Nurse and Patra Witch programs run in a
declared lane and pose. Their shapes publish only to the
alternate attack list. With the contacted Sasuke at 90 of
180 HP, the original signed HP writer gives:

| Tested command | Ally | Opponent |
| --- | --- | --- |
| Angel Nurse, groups 3 and 4 | Requests +200 HP; gains 90 HP and reaches cap | Requests and gains 50 HP |
| Patra Witch, group 3 | Removes 2 HP | Removes 8 HP |

Nurse bypasses the damage calculator and still requests healing
on the declared zero-HP receiver, but the writer does not revive
it. Patra calls the damage calculator. Its positive ally or
opponent ledger is already written at the HP entry; the
zero-HP control keeps that distinction between requested damage
and HP removed.

Nurse's group-4 command writes secondary state bytes
`81/7F/FF` even when shape allocation fails. With a cell,
the original VM returns with its first wait installed, and the
shape stays unpublished at frames 0 and 8. The fixture supplies
frame 9 to test admission separately from live pose progression.

All **12 cases** matched across O0, O1, and O2. The original HP
writer completes, but its caller is not resumed. This does not
qualify a live X cast or stock debit, the Patra type-60 Big
Spell route, later effects, or native gameplay.

Compile [`retail_alternate_vm_fixture.cpp`](../tests/host/retail_alternate_vm_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_alternate_vm \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/alternate-vm "$GF_RECOMP_MODULE" /tmp/opencode/gf-alternate-vm.json
```

#### Angel Nurse fallback: shape request precedes stock debit

The [Nurse setup replay](api-map/gg4e08-nurse-setup.json) starts at the
original class substate dispatcher `8007BB6C` with no selected target.
The normal installer supplies the bank; substate 0 selects program `4:0`
at `8007BD84`. An entry cut at the debit called from `8007BDC4`
observes the group-3 bind before the channel-2 debit changes stock.
A separate run completes setup and visits the next fallback substate once.

- **No shape cell:** the bind is refused, but mode-0 stock still falls
  from one to zero and starts the declared refill clock.
- **No stock:** the debit leaves the old stock fields unchanged, leaves
  latch `+0x548` at zero, and overwrites the VM cue at `+0x6E8` from
  `4` to `8`. The admitted shape survives the next fallback substate.
- **Shape lane masked:** the VM does not request group 3, even with a
  free cell. This does not prevent the debit.

The retained shape stays unpublished at the supplied frame 21 and
publishes at frame 22. With or without a successful debit, the
separately scheduled alternate pair requests 200 HP for the declared
ally, raising it from 90 to its 180 cap. This does not establish that
a zero-stock X press starts a cast or that live animation and collision
reach this schedule. Directed setup, later substates, and native gameplay
remain outside the replay.

The same fixture reproduced all **eight cases** across O0/O1/O2:

```sh
python3 -m tools.analyze.retail_nurse_setup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/alternate-vm "$GF_RECOMP_MODULE" /tmp/opencode/gf-nurse-setup.json
```

### Type-60 casts: zero damage and a separate recipient effect

The [type-60 receipt](api-map/gg4e08-type60-contact.json) joins all eight
indexed direct calls to `8014452C` to two X release leaves in each of two
normal controller families. The first leaf of each family was executed;
the second was checked statically. Program `4:0` supplies the indexed
`(1,1)` event, which the replay declares at the release inlet.

| Normal model | Carrier key | Amount index | Type-33 arguments at contact |
| --- | ---: | ---: | --- |
| `0902` | 0 | 5 | `(1,1)` |
| `0909` | 2 | 6 | `(1,1)` |
| `0907` | 1 | 5 | `(2,1)` |
| `090C` | 3 | 6 | `(2,1)` |

The wrong event leaves stock alone. The exact event is consumed even if
the debit fails. A successful debit is not refunded if the carrier
cell, its four descriptors, or the later shape cell is unavailable.
An admitted carrier binds group 6, step 7, at its caster-relative
socket origin and publishes a radius-50 ordinary attack shape.

The tested ally and opponent overlaps both call the amount calculator
and reach the HP writer with **zero**. They leave HP and the tested
damage ledgers unchanged. The type-33 request is separate and names
the struck actor, not the caster or its stored target. It needs its
own cell and three descriptors. Even when those resources are refused,
the retained pair does not request another effect when resources arrive.

All **40 cases** matched across O0/O1/O2. The supplied pose and release
cue do not qualify live casts, continued flight, complete team eligibility,
effect lifetime, or native gameplay. The next replay joins the separate
size-change path.

The [loaded key-0 follow-up](live-type60-checkpoint.md) starts from
ordinary X input, then joins zero-HP contact and the real recipient
size write to the normal Sasuke sphere.

Compile [`retail_type60_fixture.cpp`](../tests/host/retail_type60_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type60_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type60 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type60-contact.json
```

#### Type-60 size changes: receiver mask, scene consumer and expiry

The [size replay](api-map/gg4e08-type60-scale.json) joins a signed recipient
delta at `8043612C + slot` to the original scene consumer `800681E4`.
The pair only queues it; the scene chooses a target scale and starts a
**900-visit** timer on the receiver. The tested ally, opponent, and
opponent-without-an-effect-cell cases gave the same size result:

| Normal caster | Signed size steps | Sasuke target scale from 1.0 |
| --- | ---: | ---: |
| `0902` | +1 | 1.40 |
| `0909` | +2 | 1.80 |
| `0907` | −1 | 0.81 |
| `090C` | −2 | 0.70 |

The normal actor initializer copies spec `+0xA8` to receiver `+0x59C`.
Bits `0x04` and `0x08` **exclude** the corresponding size change.
Both are set on **17 of 206** indexed normal records. In the `0602`
replay, the overlap spawned a type-15 fallback instead of type 33;
it queued no size delta and did not change HP.

The size consumer separates the raw index from its clamped lookup.
For example, the `0909` cast moved Sasuke's raw index from 31 to 33,
but the lookup stayed at 31. Applied scale does not jump at the
consumer: `8005BAB8` moves it toward the target in 0.05 steps.
On visit 900 the temporary offset clears and the return ramp begins
on that visit. The number refers to isolated callback visits, not
seconds or verified live frames.

All **20 cases** matched across O0/O1/O2. The scene, pose and initial
size are bounded inlets. Live movement, type-33 lifetime and rendering,
and native gameplay remain unqualified.

```sh
python3 -m tools.analyze.retail_type60_scale \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type60 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type60-scale.json
```

#### Type-60 repeat contacts: stacking and cancellation

The [repeat-contact replay](api-map/gg4e08-type60-refresh.json) uses
separate original caster, carrier and shape cells for each fresh
contact on Sasuke. The two contacts do not depend on a type-33 cell.

- **Separate scene passes:** after three isolated size ticks, a second
  `+1` or `−1` adds to the existing offset and restarts the timer at
  900. A `+1` followed by `−2` crosses neutral to `−1` and also
  restarts it. A second contact that exactly cancels the offset
  sets the target back to neutral but leaves the timer at 897.
  Applied size starts returning on the next size tick, not at the
  scene write.
- **One scene pass:** two accepted tokens contribute to a single signed
  sum and one size-consumer call. Equal opposing deltas cancel in
  either tested order without starting a timer. Two `+1` deltas start
  at `+2`; `+1` and `−2` start at `−1`.
- **Same retained token:** no new size-consumer call and no refresh.

All **10 cases** matched across O0/O1/O2. HP stayed unchanged and the
isolated callback returned applied scale to its starting value in
each case. This does not qualify live recast timing, order in a full
match, additional recipients, or visual-effect refresh.

```sh
python3 -m tools.analyze.retail_type60_refresh \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type60 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type60-refresh.json
```

#### Size tables: collision radius, movement and secondary clock

The [size-consumer replay](api-map/gg4e08-size-consumers.json) audits all
206 indexed normal specs. **186** use size table `802DD5A0` and
**20** use `802DD720`; the specs contain **15** table/minimum/maximum
combinations. The same signed index change need not select the same
scale. The `0909` cast's `+2` targets **1.80×** on Sasuke (`000A`)
and **1.40×** on `0502`.

The original sphere publication uses applied scale `+0xC0`, not the
target `+0xB8`. The size write alone leaves the hurt radius unchanged.
After the ramp settles, detached queries against the same radius-50
cast sphere pass at axis distance **89** and fail at **90** for Sasuke
(neutral: 72/73). For `0502` they pass at **106** and fail at **107**
(neutral: 90/91). These are coarse sphere checks, not second hits.

In separate forks, the original body clock honors the contact hold
before using the target row's secondary-rate operand `+0x1DD0`.
After that hold, primary rate is **1.0** and secondary rate is **0.96**
for the tested `+2` case. An isolated movement visit with a declared
axial direction and speed 10 consumes the independent `+0x5F8`
operand and travels about **17.46** or **13.58** units respectively.
The rate and distance operands switch with the target row, before
the applied radius finishes ramping; they also reset first on expiry.

All **48 observations** matched across O0/O1/O2. Each clock test
forks from the retained hit timer; isolated size ticks do not advance
it. This does not qualify elapsed live frames, exact moving-body
contact, full poses, input scheduling, or native gameplay.

```sh
python3 -m tools.analyze.retail_size_consumers \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type60 "$GF_RECOMP_MODULE" /tmp/opencode/gf-size-consumers.json
```

### Normal startup: stock channels and size defaults

The [startup replay](api-map/gg4e08-stock-startup.json) runs each original
normal installer and then `8005614C` at each of its ten levels, with
the exact role-0 actor records from the archive. It stops at the first
equipment request or the later material initializer. All **2,060**
visits matched on O0/O1/O2.

The level row writes **channels 0 and 2**. Sentinels for channel 1's
stock and definition fields stay untouched. Channel 0's level-10
`0C06` row retains current 23 and limit 22. The startup previous-count
field receives the limit, not a second copy of current count.
Of 4,120 stock rows, 250 start with nonzero clocks; these are empty
mode-0 or mode-1 rows with nonzero presets. This is not a refill replay.

The original size initializer also selects raw and clamped index
16 and neutral 1.0 scale for every checked normal visit. The original
stock-side prefix copies both recipient masks from the selected actor
record. Neither result qualifies variants, fusion, or a complete actor
constructor. The extraction fix changes evidence links, not native moves.

Compile [`retail_stock_startup_fixture.cpp`](../tests/host/retail_stock_startup_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_stock_startup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup "$GF_RECOMP_MODULE" /tmp/opencode/gf-stock-startup.json
```

### Normal stock lifecycle: checks, debits and refill

The [stock lifecycle receipt](api-map/gg4e08-stock-lifecycle.json)
takes **4,120** exact initialized normal channel/level rows through
one-unit check-only and committed requests, then forks the result
into refill controls. **2,920** requests pass both checks; check-only
writes nothing. The refill wrapper `8005568C` calls the original
`8006DCC0` with a base rate produced by `8005A378`. The declared
zero and nonzero `+0x6FC` cases consume steps **1** and **15**,
respectively. Each inhibit bit holds its own channel without holding
the other. The uninitialized channel 1 is masked in these controls.

For Angel Nurse (`0900`), the emptying debit arms **180** and the
isolated 180th step‑1 visit restores the stock and clears the clock.
For Kung-Fu Master (`0800`), two debits separated by one step‑1 visit
leave **599** on the clock. With step 15, the 20th visit restores one
round; the 40th restores the limit and retains a **−1** clock.
Modes 2 and 3 skip timed refill even with a declared positive clock;
a successful debit clears it. A separately invoked `8006DE10` returns
one stock in those controls, but no event that triggers it was replayed.

The replay also exposes **60 zero-limit mode‑1 rows on six Borgs**.
On the first refill visit the original writes **−1** to both count
fields; the `0705` timeline shows that a one-unit check and debit
still refuse, and expiry restores zero. This is source evidence, not
permission to widen the native stock domain.

All rows and five timelines matched on O0/O1/O2. The requests, clocks
and wrapper visits are bounded; they establish neither live input
or actor ordering nor elapsed wall-clock refill duration.
The [live B stock follow-up](live-b-stock-checkpoint.md)
compares real range-selected B, the refill wrapper, and
factory requests for two exact normal pilots.

```sh
python3 -m tools.analyze.retail_stock_lifecycle \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup "$GF_RECOMP_MODULE" /tmp/opencode/gf-stock-lifecycle.json
```

### Stock returns: owner gates and Thunder Wire exits

The [return receipt](api-map/gg4e08-stock-returns.json) indexes **54**
direct calls to `8006DE10`: 17 pass literal channel 0, 36 pass
literal channel 2, and one receives a signed selector via `800E0E68`.
For the four indexed type-41 factory keys, table keys 0 and 1
supply `−1` (no return), while keys 2 and 3 supply channel 0.
The initializer keeps that selector for the separate retirement
leaf. The [next replay](#type-41-bombs-bucket-order-area-bind-and-stock-return)
executes the qualified keys 2 and 3; keys 0 and 1 remain static.

The original post callbacks for `0200`, `020A`, and `020F` restore
depleted channel 2 when their tested owner gate is open, without a
carrier. The `0403` pre callback instead restores channel 0 and
checks both of its owner bytes. Filling the stock prevents another
grant on the next tested visit; the seeded clock stays unchanged.

Exact normal Thunder Robot `0404` starts with one channel-2 stock.
The bounded X release spends that unit before the type-43 request.

| Boundary | Observed return |
| --- | --- |
| Missing cue or empty stock | No carrier and no return |
| No carrier cell or descriptor | Factory returns one before a carrier exists (`800DA0AC`) |
| Carrier exists but opening shape is refused | Initializer returns one and starts retirement (`800DA274`) |
| Admitted carrier leaves stage bounds | Active callback returns one (`800DA4CC`) |
| Owner phase invalid or model changes | Carrier and shape retire, but stock is not returned |

Returns name the paying actor, not the stored target. Shape, carrier,
and descriptor resources are released at their own boundaries, with
no repeat stock write on cleanup. All **21 cases** matched on
O0/O1/O2. In that replay the cue, pose, and stage controls are
declared. The [live X follow-up](live-wire-stock-checkpoint.md)
qualifies factory and opening-shape refusal under normal input and
world scheduling, plus an admitted prefix. Linked Thunder Wire
contact and native gameplay remain unqualified.

```sh
python3 -m tools.analyze.retail_stock_returns \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup "$GF_RECOMP_MODULE" /tmp/opencode/gf-stock-returns.json
```

### Type-41 bombs: bucket order, area bind and stock return

The [type-41 replay](api-map/gg4e08-type41-bucket.json) runs the
normal owner hook `801304B8` with declared eligible B/X inputs and
the exact initialized stock. Time Bomber spends channel 0 and
requests key 2, pose 10. Remote Bomber spends the same channel
and requests key 3, with poses 12 then 11 from post-debit parity.
Carrier or descriptor refusal returns one immediately through
`800E0E68`. Opening-shape refusal instead returns on the next
phase‑2 visit, after the actual initializer has stored channel 0.

Two paid Remote bombs share the original bucket. One X command
with stock below cap arms the latch without spending stock. The
bucket walk selects the first placed bomb in both tested cell
orders and clears the latch before the area request. Cell or
descriptor refusal does not move the command to the sibling. The
command visit leaves stock at 6; the selected bomb's phase‑2 visit
returns it to 7 while the sibling stays active. At full stock the
tested X request does not arm the latch.

The [loaded Remote X follow-up](remote-x-sequence-checkpoint.md)
reaches this path with processed pad edges and two consecutive live
B placements, without declaring either parent's runtime substate.

Time's declared near-expiry inlet requests area **19** without
consuming the remote latch. Remote requests area **20**. Both use
the parent root and preserve caster credit. With a separate shape
cell, their areas bind common groups **179** and **180** respectively.
Area allocation, shape bind, and stock are separate outcomes. The
tested invalid-owner phase reaches the type‑41 return on that same
visit, unlike the [tested Thunder Wire exit](#stock-returns-owner-gates-and-thunder-wire-exits).

All **16 cases** matched on O0/O1/O2. The original bucket is tested
in isolation; roots, the sibling substate, and Time's near-expiry
counter are supplied. The randomized initialization seeds do not
measure live lifetime. The next replay checks area damage;
live controller scheduling and native gameplay remain unqualified.

The [loaded B placement follow-up](bomber-b-placement-checkpoint.md)
joins the first fresh B and capacity refusals for both normal Bombers
through the original coordinator, without substituting a supplied
processed input.
The [context and origin follow-up](bomber-b-context-checkpoint.md)
isolates the signed-angle initializer from flight and tests the paid
owner hook at two separations.

Compile [`retail_type41_bucket_fixture.cpp`](../tests/host/retail_type41_bucket_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type41_bucket \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type41-bucket.json
```

#### Type-41 area HP: credit, role gate and exact tangent

The [area HP replay](api-map/gg4e08-type41-area-hp.json) follows one
paid Time or Remote bomb into the original child initializer, sphere
publication, ordinary pair and HP writer. Time uses common amount
record `802C49D0`; Remote uses `802C49E8`. Both have raw power 20.
In the tested settings both removed **17 HP** from opposing Sasuke
and **4 HP** from allied Sasuke. The caster's opponent or ally ledger
and Sasuke's receiver ledger record the corresponding amount.

The terminal bucket initializes the child. The next bucket returns
stock **before** the first close hit, and the following visit returns
the parent carrier. Only the child owns the accepted token, which
does not hit the same recipient again. Refusing the opening shape
or masking Sasuke's receiver role prevents damage without preventing
the stock return.

The spheres reach radius **387.5** against Sasuke's radius 22.
At the tested stationary axis separation, **409.5 hits** (exact
tangency), while **410 misses**. The child shape returns on visit
18 and its carrier on 51. Time key 19 also matches the earlier
type-33 sibling replay's shape-refusal, near and middle cases, without
equating their parent routes or stock handling.

All **16 cases** matched across O0/O1/O2. Visit numbers start at
the terminal bucket and use separate original registry/pair passes.
The root and receiver pose are declared; moving-body sweeps, full
scene/input order, rendering and native gameplay remain unqualified.

```sh
python3 -m tools.analyze.retail_type41_area_hp \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type41-area-hp.json
```

#### Type-41 parent contact: bomb HP, exit priority and two hit tokens

The [parent-contact replay](api-map/gg4e08-type41-parent-contact.json)
holds the initialized bomb at a declared root for two publications.
Its radius-20 role-3 sphere enters both ordinary lists. The bomb's
own contact removes **26 HP** from opposing Sasuke and **6 HP**
from allied Sasuke, under the parent's token. At axis separation 42
it hits; 43 misses.

A separate type-9/key-4 projectile requests 17 HP from the bomb and
removes its only **1 HP**. Neither fighter loses HP or gains a damage
ledger entry. The bomb's outgoing latch stays clear; its zero-HP
branch requests the area instead. For Remote, an armed command takes
priority over either the outgoing latch or the zero-HP branch. Stock
still returns only on the later phase‑2 visit.

After a completed outgoing pair, the child hits the same Sasuke
under a fresh token. The original per-pass reset preserves the first
token, and both entries remain in history. The child deals **14 HP**
to the opponent or **3 HP** to the ally, for totals of **40** and
**9**. The parent leaves receiver byte `+0x6CA` at tier 1. Clearing
only that byte in a disposable calculator fork restores the isolated
child amounts of 17 and 4. The retained run uses the original tier.

All **14 cases** matched across O0/O1/O2. The declared roots,
isolated parent bucket, and stationary receiver do not qualify live
input, moving-body collision, full scheduling, or native gameplay.

```sh
python3 -m tools.analyze.retail_type41_parent_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type41-parent-contact.json
```

### Receiver damage tier: normal capacities and independent expiry

The [tier replay](api-map/gg4e08-damage-tier-clock.json) observes the
original reset gauge initialization for all **206** normal records:
**198** initialize to 500, **7** to 700, and **one** to 30,000.

The two exact area pairs use the **old tier** at the HP writer. On
the surviving tail they subtract 100 gauge wear and add 50 tier
charge. Crossing 100 advances one tier and discards overflow;
tier 63 stays capped. Depleting the gauge refills it and clears the
old tier and meter **before** adding the new charge. Receiver flag
`0x80` skips wear, not charge. The scene HP hold leaves HP and the
tested damage ledger unchanged but still runs those tier writes.

The original wrapper checks actor bit `0x01000000`, which can hold
both clocks. Otherwise the gauge and meter idle clocks subtract
raw actor `+0x1DCC`, not the refreshed secondary rate at `+0x1DC8`.
With a declared step of **0.5**, both begin at 60 and expire on
visit **120**. They still spend 0.5 when the separate contact hold
sets the secondary rate to 0.03. Independent near-expiry forks
refill the gauge or clear the tier without expiring the other.

All capacity rows and **16 contact cases** matched across O0/O1/O2.
This is a bounded wrapper replay, not a wall-clock conversion,
full reaction animation, KO schedule, or native gameplay change.

```sh
python3 -m tools.analyze.retail_damage_tier_clock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-damage-tier-clock.json
```

### Ordinary Tau close B: overlapping ally and opponent

The [three-loaded-body comparison](world-team-pair-checkpoint.md) joins the
original pose and pair passes. The same Tau close-B token requests **17 HP**
from an opponent and **4 HP** from a separate ally, with independently credited
ledgers and no repeat writes. Matched-geometry pair forks reproduce admission
for both teams with stock flags `0001`, and exclusion before narrow collision
when the original `0080` bit is added to the attack-rule row. This is not a
universal relationship policy for other attack rows or modes.

The [stock relationship comparison](contact-relationship-checkpoint.md)
separately verifies ally damage for the rifle and type-0 pilots, and finds
an unmodified exclusion row on the group-7 rebind of Alien and Claw Worm.
Their zero-power opening permits allies; the follow-up does not.

The [loaded allied-KO replay](world-allied-ko-checkpoint.md) takes the
same Tau strike through lethal contact, Force debit and the result pass.
The 90-point debit belongs to the victim's team independently of whether
the attacker earns opponent KO credit.

### Normal body knockout: Force cost, reserves and credit

The [knockout replay](api-map/gg4e08-body-knockout.json) completes the
original pair for the two paid Time/Remote Bomber area children
(keys 19 and 20), against stationary Sasuke in declared mode 0.
The original level-1 HP/cost initializer supplies **180 max HP**
and a cached Force cost of **150**. The fixture changes current
HP only; it keeps the amount mirrors and max HP unchanged.

- The opponent pair requests **17 HP**. From 7 HP it removes **7**,
  but each damage ledger adds **17**. Those ledgers are already
  written at the HP-writer entry. The writer clips HP without
  debiting Force; the separate knockout tail consumes the cost.
- With debit enabled, **200 → 50** is nonterminal for Force;
  **140 → 0** clamps and **150 → 0** is exact. Zero Force writes
  the scene's owner/receiver pair. Spending one of two reserves
  can write the same pair without changing Force. A reserve is
  not spent when the receiver's eligibility byte is clear.
- The same-player slot-0, receiver-bank-0 control loses **3 HP**
  from a request of **4** and still debits **150 Force**. It
  records the receiver loss but awards no opponent knockout credit
  or model request. That is not a general friendly-fire rule.
- A credited knockout adds a second ring record and **100** tally
  units beyond the ordinary area's **50**. A scene HP hold
  suppresses HP loss and knockout bookkeeping, not the accepted
  contact record or the surviving tier charge.

The recipient is still active and in phase 1 at the pair's
return. Resolving the retained token did not write again.
All **16 cases** (12 knockouts) matched across O0/O1/O2.
This result stops before actor retirement, scene transition,
respawn, or an enclosing scheduler. Native gameplay is unchanged.

```sh
python3 -m tools.analyze.retail_body_knockout \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-body-knockout.json
```

### Normal body exit: from the collision walk to phase 3

The [body exit replay](api-map/gg4e08-body-phase-exit.json) starts
`8002BB14` on the same published area-key 19 and 20 shapes, with
the installed Sasuke receiver in the contiguous actor scan.
The walk refreshes the receiving HP and Force mirrors. At 1 HP
and 140 of 200 Force the amount helper requests **16 HP**.
Restoring either mirror independently to full in a disposable
calculator fork makes the request **17**. The actual walk uses
the refreshed values and removes **1 HP**.

The walk calls `8005BBC0` after the accepted lethal pair. It does
not call it for a nonlethal hit, a scene-held HP write, or a retained
zero-HP recipient without a fresh receive latch. The initializer
sets **phase 2** and mask `0x0443`. The next original list rebuild
omits the receiver without freeing its shape.

With the scene actor mask clear, the walk takes the first countdown
step itself, leaving **29**. When the mask is set it leaves **30**;
two masked actor visits in the replay do not advance the clock.
After clearing the bit, the real phase-2 dispatch selects upper
slot 63 from Sasuke's installed mapping. The follow-up counts below
are **unmasked visits after the collision walk**, not match frames:

| Boundary | Initially unmasked | Initially masked |
| --- | ---: | ---: |
| First exit timer reaches zero | 29 | 30 |
| Type-13/key-0 effect requested; no cell available | 30 | 31 |
| Remove flag set, actor still in phase 2 | 46 | 47 |
| Actor enters phase 3, cell still active | 47 | 48 |

All **10 cases** and **24 clock samples** matched across O0/O1/O2.
The actor visits stop before presentation. The phase-3 handler,
resource teardown, actual cell reuse, respawn, and scene transition
remain unqualified. Native gameplay is unchanged.

```sh
python3 -m tools.analyze.retail_body_phase_exit \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-body-phase-exit.json
```

### Normal body phase 3: queue, old archive owner, and next body gate

The later [loaded Tau comparison](world-ko-handoff-checkpoint.md) proves
release of a loaded owner and its active wrappers for the exact Tau → Time
Bomber queue, rather than only the empty-owner release below. It also
follows the same seat through a real owner-absent wait, declared archive
delivery, generation advance, pad input and receiver publication.

The [phase-3 replay](api-map/gg4e08-body-phase-cleanup.json) continues
from the real phase-3 inlet with the same normal Sasuke body and both
area keys. It declares a two-row scene roster and independently checks
the ordinary next row, roster exhaustion, and the mode-1 fallback.
The first phase-3 visit arms **60**. Here `scene+0x1F` is an allow mask
when nonzero: `1` holds the receiving player-1 body for the two tested
visits, `2` lets it take the next step, and `0` lets it continue.
These are actor-local visits, not match frames.

| Declared branch | Before any file read | On allowed wait visit 60 |
| --- | --- | --- |
| Ordinary queue has a next row | Selects Time Bomber `0106` / AFS member **504**, marks the new and old rows, wraps cursor **1 → 0** | Same actor cell stays active and returns to phase 0 |
| Ordinary roster exhausted | No file request or archive-owner release | Actor becomes inactive, scene mask **3 → 1**, count **2 → 1**; the old archive owner stays bound |
| Mode-1 fallback | Requests literal `0F07` / member **693**, with no queue advance or row marks | Cell stays active and returns to phase 0 |

The two loader paths return an original pool-owned **empty** archive
context before the disc-entry cut. The post-cut wait is a separately
invoked series of actor visits, not a resumed or completed load. The
ordinary phase-0 control refuses a missing resource owner. Declaring
one present reaches class setup with model `0106`, a generation increase
of one and HP still zero; class setup and the replacement spawn do not run.

All **six cases** matched across O0/O1/O2. This separates an inactive
actor cell, empty resource-owner release, and a replacement request.
It does not yet qualify loaded-rig teardown, allocation of an inactive
seat, a completed respawn, scene transitions, or native gameplay.

```sh
python3 -m tools.analyze.retail_body_phase_cleanup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-body-phase-cleanup.json
```

### Normal replacement: archive delivery, startup, and collision mask

The [replacement replay](api-map/gg4e08-body-replacement.json) continues
the ordinary phase-3 queue for both area keys. Before reentry, the
actual collision list walk returns Sasuke's old marked receiving
shape. The host supplies only the exact decompressed roles **0, 2,
3 and 4** of member **504** to the original request destinations.
An explicitly invoked original completion callback (`800412C4`)
publishes these data for seat 1. A pool-exhaustion control proves
that publishing raw data without an archive owner does not open the
phase-zero gate.

With the archive owner and SDK pools available, the original actor
wrapper installs normal Time Bomber and returns. It builds **four**
source view records with **eight** view wrappers and advances the same
seat's generation by one. Level-1 HP and stock initialize to **220 HP**
and **10 / 3** on channels 0 and 2. The collision reset clears **48**
history entries; the old **16-point** damage ledger and zero Force
snapshot remain.

| Offered collision cells | New body descriptors bound | Ordinary receivers published |
| ---: | ---: | ---: |
| 0 | 0 | 0 |
| 16 | 16 | 0 |

The normal initializer leaves mask `0x00EF`. Clearing only bit `0x02`
in a disposable fork publishes the nine receiving descriptors **4–7
and 9–13**. That control does not establish when the live game opens
the mask or whether input is already accepted.

All **four** cases matched across O0/O1/O2. This qualifies the bounded
archive-to-body startup, not disc I/O, asynchronous scheduling,
loaded Sasuke rig teardown, GX drawing, the first playable frame,
or native gameplay.

```sh
python3 -m tools.analyze.retail_body_replacement \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-body-replacement.json
```

### Replacement entry: input and ordinary receiving open separately

The [entry replay](api-map/gg4e08-replacement-entry.json) starts
from the loaded Time Bomber replacement and runs original actor
dispatch prefixes, each cut before presentation. Scene byte
`+0x45` is declared; the enclosing scene scheduler does not run.
With state **4** from the start, the role mask changes from
`0x00EF` to `0x00C3` on visit **20**. The original wait starts at
60 and reaches zero on visit **80**. Visit **81** clears the
role mask but does not read the processed pad or publish a receiver:
the separate guard at actor `+0x720` is still **58**.

| Boundary after the replacement constructor | State 4 from the start | State 5 until state 4 is declared before visit 161 |
| --- | ---: | ---: |
| Role mask clears | 81 | 161 |
| First processed-pad read and accepted fresh B test | 82 | 162 |
| Nine ordinary receiving shapes first publish | 139 | 161 |

Only the guard field was zeroed in a disposable visit-81 control;
that was enough to publish all nine already-bound receiving shapes.
The late switch opens the role mask with the guard already zero.
That reverses the order of input and receiving publication in this
branch and does not establish a fixed respawn protection period.

An accepted processed B packet maps to the original Time Bomber
key-2/pose-10 request and spends one stock (**10 → 9**). The replay
cuts at the factory entry: no bomb is placed. Setting scene
`+0x1829` in an otherwise eligible input fork keeps the pad reader
call but suppresses the B sample and the debit. The neutral timelines
do not spend stock.

All **four** cases matched across O0/O1/O2. Visit counts are not
match frames or hardware timings. Physical pad polling, the source
scene-state setter, other Borgs' entry branches, complete battle
scheduling and native gameplay remain outside this replay.

```sh
python3 -m tools.analyze.retail_replacement_entry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" /tmp/opencode/gf-replacement-entry.json
```

### Scene entry: readiness, countdown, and actor dispatch

The [scene replay](api-map/gg4e08-scene-entry.json) follows the
original scene coordinator to its actor pass. An active unready
body blocks the scan in **each of the six physical seats**; marking
that seat inactive lets it advance even while its ready byte is
clear. The other ready records have zero HP in these controls:
the scan checks activity and readiness, not HP.

With the scan already clear on visit 1, the short countdown writes
scene status **4** on visit **93**, the extended countdown on
**212**, and the skip-delay branch on **2**. The final countdown
visit selects the next handler but does not write 4. The following
handler, `80029408`, writes it **before** the original body dispatch
and clears HUD byte `+13`. A separate ending inlet reaches the
actor pass with status **5** from `800289FC`. No ending-to-active
transition is implied.

The later [one-row Tau KO comparison](world-match-end-checkpoint.md)
joins the ordinary world hit to `800297C8` result selection and a
transition to the ending handler. Its first ending visit reaches an
unbound audio table and does not return; the separate no-debit branch
deactivates the defeated seat without releasing its archive.

The linked replay runs from the real coordinator through the loaded
replacement's actor update, cut before presentation. The registry
rebuild runs separately:

| Visit | Observed boundary |
| ---: | --- |
| 80 | The readiness scan still blocks; Time Bomber marks ready later in the same prefix. |
| 81 | The scan sees readiness and selects the first delay handler. |
| 172 | The scene timer reaches zero; status is still 3. |
| 173 | The coordinator writes 4. The actor clears its mask; nine receiving shapes publish, with the guard at zero and no pad read yet. |
| 174 | The actor reads the processed pad. A separate fresh B fork spends one stock and reaches key 2 / pose 10 without placing a bomb. |

All six seat controls, three countdowns, the ending control and both
replacement handoffs matched across O0/O1/O2. The extended and
skip-delay clocks use declared actor records rather than the loaded
replacement. These are bounded visits, not full match frames. Other
loaded entry paths, disc or controller hardware, presentation and
native gameplay remain outside scope.

```sh
python3 -m tools.analyze.retail_scene_entry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/scene-entry /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-entry.json
```

### Dual scene entry: two loaded actors share the readiness barrier

The [dual replay](api-map/gg4e08-dual-scene-entry.json) uses the
original six-seat initializer to activate **Sasuke in seat 0** and
**Time Bomber in seat 1**, leaving four seats inactive. The host
supplies exact normal archive roles to the original cold-load
destinations and invokes the original delivery callback for each
seat. Each actor gets its own archive owner. Their constructors
finish on visit 1, binding **32** body descriptors and **46** SDK
view wrappers across the two bodies.

| Boundary | Neither seated actor held | Only seat 1 held on visits 2–11 |
| --- | ---: | ---: |
| Sasuke writes ready | 81 | 81 |
| Time Bomber writes ready | 81 | 91 |
| Coordinator first sees both ready | 82 | 92 |
| Scene writes status 4; each actor publishes nine ordinary receivers on the rebuild | 174 | 184 |
| Both actors first read their processed pads | 175 | 185 |

The hold uses the original scene actor-mask bit. Seat 1 still
participates in the actor pass but skips its phase dispatch while
held. Sasuke is ready first in that control, yet the scene stays
closed until Time Bomber is ready. Both runs execute the original
pass in seat order **0, 1**, cut before the common world tail, and
invoke the receiving rebuild separately.

A fresh B packet on the opening visit is not read. On the next
visit, both pad readers run in order. A B packet on Time Bomber's
port leaves Sasuke neutral and spends only Time Bomber's stock,
**10 → 9**, on the key-2/pose-10 request. The fork cuts at the
factory; it does not place a bomb.

Both cases matched across O0/O1/O2. Visit counts are scoped to
these two actors and the declared hold, not full match frames or
hardware timing. Disc delivery, the world tail, moving-body
combat, other roster combinations and native gameplay are
unqualified.

```sh
python3 -m tools.analyze.retail_dual_scene_entry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-dual-scene-entry.json
```

### Loaded Sasuke: air-point account boundaries

The [air-point replay](api-map/gg4e08-sasuke-air-points.json) reuses the
normal seat-0 actor after the barrier opens. It runs bounded request gates and
lower entry prefixes, not a continuous source match. `80069210` and
`800692BC` gate the relaunch request; its spend occurs later at `80060504`.
Dash gate `800693FC` selects wind-up without spending, and wind-up seeds
only zero at `80061370`. The landing/reset case runs `80060228` before the
next grounded resource prefix through `80055AA0`. See the
[native comparison](sasuke-air-points-checkpoint.md) for the limited binding.

### Loaded Galactic Emperor: placement precedes the airborne pin

The [Emperor replay](api-map/gg4e08-emperor-pin.json) keeps the original
constructor's `801D634C` class pin separate from `80056D28` shared
placement, including `800579DC` on the st42 table route. `80055568` later
visits both installed hooks, `801D6494` and `801D6574`. The first restoring
visit is 22 in both fixtures. The tested steering packet and direct
steering selectors leave the pin unchanged. A separate receiver rebuild
publishes 25 Emperor shapes from its own bank; neither a collision pair
nor support is thereby accepted. See the [native contrast](emperor-pin-checkpoint.md).

### Loaded Angel Nurse and Wing Soldier: pose-offset contact

The [pose-offset replay](api-map/gg4e08-pose-offset-contact.json) joins the
normal actor's `80055DCC → 8004D08C` prepass to `800677B0`, the real
`80065E64` callback and the following landing visit. Nurse's nonzero
contact offset is subtracted from floor Y; Wing's logical offset is zero.
The later [resource comparison](pose-offset-contact-checkpoint.md) keeps
type 0's previous-grounded-cache gate separate from type 2's inhibit-bit
gate. Neither route demonstrates above-floor grounding.

### World callbacks: Time Bomber's first B through natural expiry

The [world replay](api-map/gg4e08-scene-bomb-world.json) retains the
first active B inlet from the two-loaded-actor startup. This time
the original coordinator calls return after the actor pass, bucket
updates, collision walk and world tail. The stage inlet is an
initialized empty collision grid whose original stage dispatcher
selects the no-op handler. Audio is muted.

| First fresh B capacity | Visit 1 | Follow-up |
| --- | --- | --- |
| No carrier cell | The factory-entry fork sees stock **9**; the completed call has already restored **10** | No carrier or shape |
| Carrier cell, no shape cell | Type-41 parent enters phase 2; stock stays **9** | Stock returns on **2**; carrier retires on **3** |
| Carrier and shape cells | Original key **2** / pose **10** claims the parent, clones owner view record **3**, and publishes the same shape in both lists | Lifetime starts at **180**, then decrements on subsequent visits |

The successful parent keeps Time Bomber's seat-1 credit and uses
normal group **15**, token **1**. Its first completed visit has
**one attack shape** and **19 ordinary receivers** (the fighters'
18 plus the parent). No case removes HP or writes a damage ledger.

The successful branch reaches expiry on visit **181**, counting
the placement visit as 1. No position or lifetime was overwritten
after placement.
The parent retires its shape and requests area key **19** at the
original timeout site. There is no second carrier cell, so the
request cannot allocate a child. Stock returns on **182** and the
parent carrier and view allocation return on **183**.

All **eight** cases, covering **384** complete coordinator calls
from the staged active inlets, matched across O0/O1/O2. This is not
a full preceding match, a real arena simulation, a successful
terminal area allocation, a damage comparison, or native gameplay.

```sh
python3 -m tools.analyze.retail_scene_bomb_world \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-bomb-world.json
```

### World callbacks: Time Bomber's terminal area and self-hit

The [terminal area replay](api-map/gg4e08-scene-bomb-area.json) uses
the same two loaded actors and initialized empty grid, with two carrier
slots and either one or two shape slots. It adds the exact common
collision bank and relocates the normal common effect archive in a
third owner. The original parent timer elapses without being reseeded.

- **Visit 181** (placement is visit 1): Time Bomber's parent takes the
  natural key-**19** timeout branch. At child initialization the parent
  shape is still active and marked for close. With one shape slot the
  child carrier allocates but cannot bind a shape. The parent slot is
  returned later on that visit; the refused child does not retry.
- **Visit 182:** With two slots, the shape bound on 181 publishes as
  attack-only on 182. The 18 ordinary receivers are the two fighters'
  shapes. In both cases stock returns on 182 and the parent carrier
  returns on 183. The refused child also returns on 183.
- **Visit 185:** The admitted child still credits Time Bomber. Both
  receivers accept child token **2** (different from parent token
  **1**). The original HP writer visits Sasuke first (**17 HP**),
  then Time Bomber (**4 HP**). Both requests use common amount record
  `802C49D0`, raw power **20**. The owner gets **17** opponent-damage
  credit and **0** ally-damage credit; the self-hit adds **4** only
  to his received-damage ledger. Neither HP write repeats.
- **Visits 198 and 231:** The admitted child returns its shape on
  198 and its carrier on 231. The common archive owner stays loaded.

The four cases cover **828** complete coordinator calls and match
across O0/O1/O2. The observed recipient order is for these two seats
and this collision setup, not a general ordering rule. This replay
does not qualify a constructed arena, original hardware, rendering,
audible playback, or native behavior.

```sh
python3 -m tools.analyze.retail_scene_bomb_area \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-bomb-area.json
```

### World callbacks: reaction clocks and a second Time Bomber placement

The [reaction and second-press replay](api-map/gg4e08-scene-bomb-reaction.json)
extends the same initialized empty-grid setup. The retained stream
adds no input after the first paid B. Each extra press is an
independent fork of the processed-pad boundary.

- The accepted area on visit **185** writes reaction class **10**,
  two impact gate bytes at **4**, and `+0x1DCC = −0.05` on both
  actors. The consumed secondary rate `+0x1DC8` stays **1** on
  that visit and becomes **−0.05** on **186**. Both gates reach 0 on
  **189**, while the secondary rate is still negative on **235**.
  Primary rates remain **1** and the separate `+0x71C` hit-stop
  timers stay **0**. This is not a four-visit freeze.
- Every fresh B fork from **184** through **235** reaches the second
  key-**2**, pose-**10** factory with one stock already spent.
  Completing the calls for **185** and **186** publishes the new
  bomb immediately. The old area can hit the new carrier in the
  same visit, requesting **4** but removing its only **1 HP**
  without adding an actor damage credit.
- In the **10-visit startup-hold** case with a new B on **185**,
  Sasuke receives the new bomb first (**26 HP**, tier **0**, token
  **3**), followed by the old area (**14 HP**, tier **1**, token
  **2**). Both hits remain in his history and add **40** opponent
  damage credit. The old area then hits the new carrier and Time
  Bomber, whose **4 HP** self-hit adds no ally credit. At the same
  press timing in the **zero-hold** case the new bomb did not hit
  Sasuke; the old area used tier **0** and removed **17 HP**.

All four cases match across O0/O1/O2: **940** retained coordinator
calls, **208** factory forks, and **8** completed second placements.
This qualifies the sampled ordering and input path, not general
guard rules, a constructed arena, the replacement bomb's next
terminal callback, or native gameplay.

```sh
python3 -m tools.analyze.retail_scene_bomb_reaction \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-bomb-reaction.json
```

### World callbacks: the old area destroys the next Time Bomber bomb

The [cascade replay](api-map/gg4e08-scene-bomb-cascade.json) keeps the
first area hit and forks before a second B on visit **186**. The old
area (token **2**) removes the second bomb's only **1 HP** with a
**4-HP request**. On **187**, the second bomb still has **180**
lifetime units, but the original zero-HP branch `800E0B18` requests
another key-**19** area. Its shape returns on **187**, its stock on
**188**, and its carrier on **189**, in all three capacity cases.

| Extra cells offered | Second area's outcome |
| --- | --- |
| None | The request cannot allocate a carrier. |
| Carrier only | The carrier initializes while both older shapes still occupy their cells; it binds no shape, never publishes, and returns on **189**. |
| Carrier and shape | The shape binds on **187**, publishes on **188**, returns on **204**, and the carrier returns on **237**. |

With both extra cells, the new area keeps Time Bomber's credit and the
same common damage record as the old area, but it owns a separate
shape and token **4**. It removes **4 HP** from Time Bomber on **188**,
then **17 HP** from Sasuke on **190** or **191**, depending on the
startup schedule used in the replay. The old area is still published
on both hit visits. Both recipients retain tokens **2** and **4**.
Time Bomber ends with **34** opponent-damage credit and **0** ally
credit; combined received totals are **34** for Sasuke and **8**
for Time Bomber. The stored parent pointer equals a reused carrier
address, so it is not proof of a unique parent lifetime.

Both startup schedules and all three capacity cases matched across
O0/O1/O2: **370** shared-prefix and **288** forked coordinator visits.
This qualifies the zero-HP path for this empty-grid setup, not other
arena geometry, further placements, hardware, or native behavior.

```sh
python3 -m tools.analyze.retail_scene_bomb_cascade \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-bomb-cascade.json
```

### World callbacks: outgoing-hit priority over zero carrier HP

The [terminal-priority replay](api-map/gg4e08-scene-bomb-terminal.json)
places the second bomb on **185**, one visit before the cascade
replay's placement. In the 10-visit startup-hold case the second
bomb hits Sasuke and the old area takes the bomb to **0 HP** on
that same visit. The bomb enters the next bucket with outgoing
latch `+0x1D9 = 16`, incoming latch `+0x1DA = 1`, and **180**
lifetime units remaining.

| State at visit 186 | Original branch |
| --- | --- |
| Retained mixed hit: outgoing latch set, HP 0 | Outgoing hit `800E0AD4` |
| Clear only the outgoing latch | Zero HP `800E0B18` |
| Restore only carrier HP to 1 | Outgoing hit `800E0AD4` |
| Clear outgoing latch and restore carrier HP | No area; still active, lifetime **179**, no stock returned on this visit |

The last three rows are declared controls, not new live gameplay
routes. The actual zero-hold schedule provides an independent
zero-HP-only case. Both exit sites request key **19**; with the
offered resources they bind a new shape on **186** and publish
token **4** on **187**, the visit stock returns. In the mixed
case and its two exiting controls, the new area removes **14 HP**
from Sasuke at tier **1** and **4 HP** from Time Bomber; the
zero-hold case removes **17 HP** from Sasuke at tier **0**.
The incoming latch stays set at the inlet in all controls. It
does not cause an exit by itself when carrier HP is positive.

Both second-press schedules and five terminal forks matched across
O0/O1/O2. This closes the tested Time Bomber priority branch, not
unrelated Borgs, a constructed arena, hardware, or native gameplay.

```sh
python3 -m tools.analyze.retail_scene_bomb_terminal \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/dual-scene-entry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-bomb-terminal.json
```

### Normal body queues: roster-wide binding and separate receive lists

The [body registry receipt](api-map/gg4e08-body-registry.json)
checks all **206** exact normal hit banks against their loose AFS
copies. The original binder allocates **2,421** queue entries per
roster pass. All six physical seats agree when tested separately
with capacity for the whole queue. Publication lists traverse the
allocated cells in **reverse queue order**.

Four models (`0901`, `0A04`, `0A08`, `0A09`) list descriptor **13**
at both ordinals **8** and **13**. The original binds two cells
and publishes both as receivers; deduplicating by descriptor number
would lose one. With only one cell, each model binds just queue
ordinal 0, not its first eligible receiver. Only `0E04` publishes
an ordinary receiver in that one-cell control after the mask opens.

| Declared publication inlet | Ordinary receivers | Alternate receivers |
| --- | ---: | ---: |
| Original reset `+0x272 = 0xEF` | 0 | 0 |
| `+0x272 = 0xC3` | 0 | 0 |
| Role mask clear, joints enabled | 1,573 | 1,573 |
| As above, positive `+0x720` | 0 | 1,573 |
| Role mask clear, only joint-enable bit 0 set | 37 | 37 |
| Role mask clear, no joint bits set | 0 | 0 |

Counts sum one seat over the roster. With both lists open, each
uses the same cells. The positive `+0x720` guard is **ordinary-only**;
the role-2 mask excludes both lists. The joint check gates both:
root matrix selector `0x80` and joint selector `0` both use bit 0.
The reset also leaves some nonreceiver roles publishable; the
receipt tracks them separately by raw role bit. No attack roles
publish from these body queues.

The **1,648** bind/close cases and **9,888** publication visits
matched across O0/O1/O2. The close callback returned exactly the
offered cells. This test supplies rigid matrices and declared
eligibility fields. It does not replay each Borg's cold start,
qualify the geometry of any animated pose, or show a live alternate
attack. No native collision behavior was changed.

Compile [`retail_body_registry_fixture.cpp`](../tests/host/retail_body_registry_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_body_registry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/body-registry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-body-registry.json
```

### Replacement entry: alternate HP writes while the ordinary guard is active

The [replacement contact receipt](api-map/gg4e08-replacement-contact.json)
joins the normally loaded Time Bomber replacement to three exact
opcode-10 probes. The replacement's guard and mask come from its
original actor updates under declared scene state 4. Each contact
fork supplies its own caster, pose, relation, and **110/220 HP**
receiver inlet; the retained replacement run is unchanged.

| Replacement visit | Role mask | Ordinary guard | Ordinary / alternate receiving cells |
| --- | ---: | ---: | ---: |
| 80 | `0xC3` | 59 | 0 / 0 |
| 81 | `0x00` | 58 | 0 / 9 |
| 82 | `0x00` | 57 | 0 / 9 |
| 138 | `0x00` | 1 | 0 / 9 |
| 139 | `0x00` | 0 | 9 / 9 |

- **Tau’s ordinary group 1** cannot write HP in the guarded forks.
  On visit 139 it removes **4 ally / 17 opponent HP**.
- **Patra Witch’s alternate group 3** can write HP from visit 81,
  including at guard 58. It removes **2 ally / 9 opponent HP**
  from this Time Bomber inlet without changing the guard or the mask.
- **Angel Nurse’s alternate group 3** also reaches the writer on 81.
  It requests **200 ally / 50 opponent healing**, restoring
  **110 / 50 HP** after capping. The pair caller then ORs `0x43`
  into the role mask at `8002F6EC`. The next rebuild removes both
  receiver lists, without freeing the bound cells or changing `+0x720`.

All **60** contact forks matched across O0/O1/O2; **36** reached
the HP writer. No same-token repeat wrote HP. This demonstrates
separate receiving routes in the tested entry window, not general
respawn immunity, live attack inputs, or the duration of Nurse’s
post-hit closure. Native gameplay was not changed.

```sh
python3 -m tools.analyze.retail_replacement_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-replacement-contact.json
```

### Replacement heal tail: positive-to-zero expiry reopens both lists

The [heal-tail replay](api-map/gg4e08-replacement-heal-tail.json)
retains Nurse’s opponent heal and then runs the Time Bomber actor
prefix and list rebuild for 64 neutral visits. The HP caller
requests a type-21 effect before setting mask `0x43`, but this
inlet supplies no kind-2 cell for that effect.

| Heal and follow-up inlet | First receiving publication after the heal |
| --- | --- |
| Visit 81, original guard 58 | After **58** actor visits |
| Visit 138, original guard 1 | On the **next** actor visit |
| Visit 139, original guard already zero | Neither list reopened in **64** neutral visits |
| Visit 81, control sets guard directly to zero | Neither list reopened in **64** neutral visits |
| Visit 139, control declares guard 1 | On the **next** actor visit |

The original prepass subtracts raw `+0x1DCC` from a positive guard.
When the result reaches zero it clears `+0x272` and both lists can
publish again. Merely starting with zero does **not** run that clear.
The independent 15-visit pose timer slows the secondary rate;
with a one-unit guard, both lists reopen while the timer still
reads **14** and the secondary rate reads **0.03**. The same nine
bound cells return to each list.

The `0x43` receiving closure did not prevent the fresh B factory
fork: Time Bomber spends one stock before the original key-2,
pose-10 allocation boundary. No such B is retained in the neutral
follow-up.

All **10** follow-ups, covering **640** actor prefixes, matched
across O0/O1/O2. This does not establish indefinite closure,
effect-admitted behavior, hardware timing, or native gameplay.

```sh
python3 -m tools.analyze.retail_replacement_heal_tail \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-replacement-heal-tail.json
```

### Replacement heal effect: model lifetime and receiving masks are independent

The [admitted-effect replay](api-map/gg4e08-replacement-heal-effect.json)
offers a kind-2 carrier, a view wrapper, a type-3 heap header and
the exact normal common archive. Nurse’s original pair heals its
receiver, then allocates **type 21, selector 1** in seat 1’s bucket
**26** and sets bit `0x02` at receiver `+0x8C4`. The first bucket
visit allocates a **2,944-byte** payload and loads common model
record **77**. The replacement and common archive owners stay
separate throughout.

- With no further changes, the effect stays active through all
  **64** follow-up visits. A heal with **58** or **1** units
  left on the ordinary guard still reopens both lists after
  **58** or **1** visits, with the effect active. A heal with
  guard already zero leaves both lists closed in this window.
- In the declared control, only owner bit `0x02` is cleared,
  after the actor prefix and before the effect bucket on visit
  **17**. The effect enters phase 2 on **17**, phase 3 on **32**,
  and returns its carrier, view wrapper, heap header and storage
  on **33**. This does not reopen either receiver list by itself;
  the guard still determines publication.

All **12** cases and **768** actor-and-bucket visits matched
across O0/O1/O2. The control does not identify a natural bit
clearer. GX drawing, audible playback, full match scheduling and
native gameplay remain outside this replay.

```sh
python3 -m tools.analyze.retail_replacement_heal_effect \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-replacement-heal-effect.json
```

### Replacement heal effect: original defeat clears the owner bit

The [defeat follow-up](api-map/gg4e08-replacement-heal-exit.json)
retains the admitted effect from a heal on **138**. On **139**,
the original guard expires and the effect loads common model 77.
Separate forks offer Tau’s exact ordinary group-1 contact with a
declared caster and pose. One keeps the healed **160 HP**; the
other declares a **7 HP** inlet. Neither changes the effect bit.

| HP before hit | Requested / removed | Original post-HP route |
| --- | ---: | --- |
| 160 | 16 / 16 | Nonlethal reaction `8005C290`; `+0x8C4` stays at **2**. |
| 7 | 15 / 7 | Defeat `8005BBC0`; actor enters phase **2** and the store at `8005BC24` clears `+0x8C4`. |

Both routes still have the effect bit set at their post-HP handler
entry. The lethal route applies mask `0x443`, which removes both
receiver lists on the next rebuild. The effect is **still active**
at the post-defeat presentation cut. It enters drain phase **2**
on the first subsequent bucket visit, phase **3** on **19**, and
returns its exact heap payload and pool cells on **20**. The
replacement and common archive owners remain loaded. The
nonlethal effect stays active through the four observed visits.

All four cases and **48** follow-up actor/bucket visits matched
across O0/O1/O2. This identifies one original bit-clear path under
a declared contact setup; other bit writers, later actor removal,
GX drawing, original hardware and native gameplay remain unqualified.

```sh
python3 -m tools.analyze.retail_replacement_heal_exit \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type41 "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-replacement-heal-exit.json
```

### Normal body geometry: sphere scale, center history, and basis eligibility

The [body geometry replay](api-map/gg4e08-body-geometry.json) keeps
each normal Borg’s full source queue bound while changing declared
matrices and actor scale. With the role mask open, ordinary and
alternate receiver lists agree in all eleven controls.

- **Core sphere geometry:** Across **770** sphere queue entries
  from **184** Borgs, the bound matrix transforms the local
  center, while descriptor radius times actor `+0xC0` writes
  core radius `+0x88`. Doubling actor scale with an unchanged
  matrix doubles that radius without moving the center.
  Nonuniform bases and a reflected X basis move the center but
  do not rescale the core radius on their own.
- **Broad-phase envelope:** On a rebuild that moves the sphere,
  `+0x7C` adds the distance from the previous center to the core
  radius. **615** entries widen on the nonuniform transition
  and **130** on the following X reflection. On a second
  unchanged rebuild, the broad radius returns to the core
  radius. The independent distance reference matches **6,143**
  of **6,160** observations exactly and the rest within one
  binary32 step; the observed bits are pinned per Borg.
- **Basis eligibility:** A zero column, Y magnitude `0.005`,
  or Z magnitude `0.01` suppresses both lists without freeing
  the shapes. The next binary32 value above `0.01` restores
  all **1,573** receiving cells across the roster. Collapsing
  just the root removes **37**; collapsing only the joint
  matrices instead leaves those same **37** root-bound cells.

All **3,090** registry rebuilds and the sphere observations matched
across O0/O1/O2. This qualifies declared matrices, not animated
pose equivalence, non-sphere geometry, narrow-phase hit or sweep
behavior, or a native collision change.

```sh
python3 -m tools.analyze.retail_body_geometry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/body-registry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-body-geometry.json
```

### Normal receiver capsules: linear initialization, squared updates

The [capsule replay](api-map/gg4e08-body-capsules.json) uses the same
declared matrices for all **726** kind-2 receiver entries across
**173** normal Borgs. The rest of each source body queue remains
bound; both receiver lists still publish their original cells.

The bound matrix transforms the local center and the two local
points at **center ± extent**. Doubling actor scale instead changes
the core radius (`descriptor radius × actor +0xC0`) without moving
those endpoints when the matrix is held fixed. The update retains
the previous center and both previous endpoints separately.

The broad-phase field `+0x7C` is not stored in the same form by the
two callbacks:

| Original callback | Nondegenerate stored value |
| --- | --- |
| `8003B170` initializer | `local extent length × actor scale + core radius` |
| `8003B304` ordinary update | `(center travel + local extent length × actor scale + core radius)²` |

The square at `8003BD5C` also occurs on an **unchanged** second
rebuild. It does not change the core radius. The one zero-extent
entry (`0506`, ordinal **14**, descriptor **6**) still publishes in
both lists with coincident endpoints and zero stored bounds.

All **1,648** rebuilds and **5,808** capsule observations matched
across O0/O1/O2. An independent numeric reference for the
nondegenerate bounds agrees within three binary32 steps; the
original observed bits are pinned per Borg. This does not qualify
how pair tests consume the field, special swept attack geometry,
animated collision, hardware, or native gameplay.

```sh
python3 -m tools.analyze.retail_body_capsules \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/body-registry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-body-capsules.json
```

### Ordinary sphere/capsule pairs: raw broad field, strict narrow test

The [pair replay](api-map/gg4e08-capsule-pair.json) sends Tau’s exact
radius-**70** sphere through the ordinary list against three
singleton, unedited receiver descriptors. Only the body queue is
narrowed; the source descriptors, amount records, and HP writer run
unchanged with declared stationary matrices.

For Sasuke’s radius-**7**, half-length-**15** capsule, the broad
field is **22** at initialization and **484** on the unchanged
update. The original broad helper adds the raw field to the
attack’s 70: the updated pair passes broad phase at **554** units
and fails at **555**. It does not take a square root of 484.
The enlarged candidate region does **not** make the hit larger.

| Declared separation | Broad phase | Sphere/capsule narrow test |
| --- | --- | --- |
| Side 76 | Accepts | Accepts; **17 HP** removed |
| Side 77 (exact tangency) | Accepts | Refuses |
| End cap 91 | Accepts | Accepts; **17 HP** removed |
| End cap 92 (exact tangency) | Accepts | Refuses |
| 554 after the unchanged update | Accepts | Refuses |

The same-model controls distinguish `0506`’s zero-extent descriptor
**6** from its ordinary descriptor **2**. Both publish, but the
zero bound fails the broad helper’s positive-field check even at
coincident centers. Descriptor 2 reaches the writer and removes
**16 HP** in that centered probe. No accepted token writes twice.

All **24** cases matched across O0/O1/O2. This does not transfer the
strict tangency rule to other shape pairs or qualify alternate
contacts, moving sweeps, hardware, or native gameplay.

```sh
python3 -m tools.analyze.retail_capsule_pair \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/capsule-pair "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-capsule-pair.json
```

### Moving sphere attacks: a swept capsule on the changed rebuild

The [sphere sweep replay](api-map/gg4e08-sphere-sweep.json) binds the
same exact Tau sphere once, then changes its declared pose between
rebuilds. Sasuke is stationary with either a singleton sphere or
capsule. Each rebuild's pair test runs in a separate copy, so an HP
write cannot consume the token in the retained geometry sequence.

- A move of **0.25** or **0.5** keeps effective shape 0 and adds
  the full travel to its broad field. A move of **0.75** selects
  effective capsule shape 2, centered on the old-to-new segment.
  Its radius stays **70** and its broad field adds **half** the
  travel. The original descriptor and token do not change.
- A **240-unit** crossing removes **17 HP** from either receiver
  even though both endpoint spheres miss. The unchanged next
  rebuild returns to a sphere at the new endpoint. The swept
  side probes at **92** (sphere receiver) and **77** (capsule
  receiver) reach HP; **93** and **78** miss. These are sampled
  sweep outcomes, not the strict tangency rule from the earlier
  stationary sphere-against-capsule. The reverse sphere/capsule
  case uses the same kernel with operands swapped.
- Masking only the crossing rebuild, using either role bit `0x01`
  or late admission byte `+0x276`, keeps the geometry update but
  suppresses its attack publication. The same cell republishes
  at the stationary endpoint without replaying the withheld sweep.
  Both gates are declared controls, not recovered input routes.

All **42** rebuilds and **16** HP-writing pair forks matched across
O0/O1/O2. This verifies consecutive matrix samples against stationary
targets, not live animation scheduling, a moving receiver, original
hardware, or native gameplay.

```sh
python3 -m tools.analyze.retail_sphere_sweep \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/capsule-pair "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-sphere-sweep.json
```

### Moving receivers: narrow tests use the receiver’s final pose

The later [loaded Tau world comparison](world-moving-receiver-checkpoint.md)
verifies this ordering through real pose publication, the receiver rebuild,
and a returning world visit. Both loaded cases move; the miss reaches the
narrow kernel with its current sphere and writes no HP.

The [moving-receiver replay](api-map/gg4e08-moving-receiver.json)
changes both declared poses between two original registry rebuilds.
The ordinary pair loop tests Tau’s attack against either Sasuke’s
sphere or his capsule. The exact receiver scratch data at the
narrow kernel matches the **current** center and, for a capsule,
the **current** endpoints. The receiver keeps its history and
widens its broad field without gaining an attack sweep.

| Declared paths | Original result for both receiver shapes |
| --- | --- |
| Receiver crosses a stationary attack and ends 120 units away | Broad phase accepts; narrow phase misses. |
| Opposite paths cross; receiver ends on the attack sweep | **17 HP** removed. |
| Opposite paths cross; receiver ends beyond the attack sweep | Broad phase accepts; narrow phase misses. |
| Parallel paths stay **120** units apart; receiver ends inside the attack sweep | **17 HP** removed. |
| Parallel paths stay apart; receiver ends outside the attack sweep | Broad phase accepts; narrow phase misses. |

The simultaneous path distances above are a comparison using
linear interpolation, not the original algorithm. In these
replays, testing an attack sweep against the receiver’s final
pose is not equivalent to synchronized relative motion. The
capsule scratch helper can add owner `+0x1CC` to its endpoints;
that offset is held at zero in these probes.

All **30** rebuilds across **10** cases matched O0/O1/O2. This
does not qualify nonzero owner offsets, live animation or physics,
alternate pairs, hardware, or native gameplay.

```sh
python3 -m tools.analyze.retail_moving_receiver \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/capsule-pair "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-moving-receiver.json
```

### Receiver correction: root, broad center, and scratch endpoints

The [receiver-correction replay](api-map/gg4e08-receiver-correction.json)
passes declared displacements to the original writer `80035CA4`.
The writer moves Sasuke’s root and accumulates the same vector in
`+0x1CC`; two writes of **−10** and **−14** leave **−24**, not a
double application of the first displacement.

The targeted `8002CE90` pass then moves the **broad center** in
bucket **50**. It leaves the allocated capsule endpoints and broad
field unchanged. If broad phase admits the pair, `8003A260` applies
the vector to the capsule’s **scratch endpoints**; the pair does
not write them back to the allocated cell. The sphere’s narrow
preparation has no corresponding endpoint correction.

| Declared lateral case | Without center pass | With center pass |
| --- | --- | --- |
| Capsule separation 78, correction −2 | Old center passes broad; corrected endpoints hit | Corrected center and endpoints hit |
| Capsule separation 76, correction +2 | Broad passes; corrected endpoints miss | Broad passes; corrected endpoints miss |
| Capsule separation 100, correction −24 | Old center fails broad before scratch setup | Corrected center opens broad; corrected endpoints hit |
| Sphere separation 91, correction +2 | Old center still hits | Corrected center fails broad |

The accepted cases remove **17 HP** each. All **12** cases
matched across O0/O1/O2. This qualifies the original writer and
consumers under declared vectors, not how stage or body collision
generates those vectors, linked-actor propagation, hardware, or
native gameplay.

```sh
python3 -m tools.analyze.retail_receiver_correction \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/capsule-pair "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-receiver-correction.json
```

### Stage correction: an original wall response changes HP admission

The [stage correction replay](api-map/gg4e08-stage-correction.json)
uses the original STIH relocator on three declared grids. The
secondary grid is empty or contains one wall triangle at **X=100**.
Sasuke’s original role-`0x08` sphere (**50** radius) drives the
original stage contact pass; no correction vector is supplied.

- At **X=130** the wall produces a **+20** correction and moves
  the root to **150**. The empty-grid control stays at **130**.
  At **150** the contact flags set but the correction is zero;
  at **151** neither sets.
- A move from **170 to 90** produces a **+60** correction, while
  a stationary pose at **90** remains uncorrected. This qualifies
  the tested previous-pose distinction, not a general wall solver.
- The later bucket pass moves the broad centers of both the
  stage sphere and the ordinary capsule. It leaves the capsule’s
  allocated endpoints unchanged. The pair uses the shifted scratch
  endpoints only after broad phase admits it.

In matched poses starting at **X=130**, the empty grid lets Tau
hit for **17 HP** from **X=40** but not **240**. The wall-generated
correction reverses those results. The stage pass itself writes no
HP; the original ordinary pair owns the damage.

All **12** cases matched across O0/O1/O2. This joins original
stage response to original pair admission under a declared
one-wall grid, not a retail arena, a whole scene update, hardware,
or native gameplay.

Compile [`retail_stage_correction_fixture.cpp`](../tests/host/retail_stage_correction_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_stage_correction \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-correction "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-stage-correction.json
```

### Enclosing collision walk: reset, resolve, then admit damage

The [collision-walk replay](api-map/gg4e08-stage-collision-walk.json)
runs original `8002BB14` from entry to the call at `8002C86C`,
stopping before `8005A580`. This time the walk itself orders the
actor reset, stage solver, broad-center pass, ordinary pair, and
the admitted hit reaction.

- Seeding **−64** and the contact flags before visit one leaves the
  results unchanged: the empty grid yields **0**, and the wall
  regenerates **+20**. The same two Tau placements yield the same
  opposing hit/miss results as in the isolated replay.
- Visit two declares matrices at the previous output root, then
  runs the original shape rebuild. With the wall, the root stays
  at **150**: the incoming **+20** resets, and tangent contact
  sets the contact flags with **0** displacement.
- The capsule’s broad field changes from **22** to **484** on the
  next rebuild. Both first-visit misses now reach narrow but still
  miss the current capsule. After either first-visit hit, the next
  rebuild instead has mask **`0x43`** and guard **60**: Tau’s attack
  still publishes, but the ordinary receiver does not. No second HP
  write occurs; this does not establish duplicate-token rejection.

All **16 visits** matched across O0/O1/O2, and the isolated stage
receipt reproduced byte-for-byte. The visits use declared rigid
poses and an authored STIH wall, not two original scene ticks or
a retail arena. Presentation, hardware, and native gameplay are
outside this replay.

Use the same fixture as above:

```sh
python3 -m tools.analyze.retail_stage_collision_walk \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-correction "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-stage-collision-walk.json
```

### Linked correction: a wall response can move a second actor

The [linked-correction replay](api-map/gg4e08-linked-correction.json)
uses two declared seats with Sasuke’s normal collision shapes. The
wall gives the first actor a **+20** correction at **X=130**.
The second actor starts at **X=250** with an ordinary damage
capsule but no stage sphere, so it receives no direct wall correction.

- The original walk calls `8002CB20` just after the stage solver.
  When each actor names the other in **both** `+0x71E` and `+0x71F`,
  the pass gives the second actor the same **+20**. Removing any one
  of the four bits prevents transfer. Reversing the seats uses the
  other writer call site and gives the same result.
- The tested target `+0x204` gate admits the binary32 predecessor
  of **50,000**, but refuses **50,000** and its successor. When
  both actors get their own wall corrections (**+20** and **+10**),
  neither copies the other’s.
- The transfer moves the second actor’s root and broad center to
  **270**. The allocated capsule endpoints remain **235/265**.
  Tau at **X=360** misses without the link; with it, the original
  narrow test uses scratch endpoints **255/285** and removes
  **17 HP** from the second actor only.

All **14** cases matched across O0/O1/O2, and both earlier stage
receipts reproduced byte-for-byte. The fixture declares the link
bits; it does not qualify how retail actions establish or maintain
them, longer chains, live arenas, hardware, or native gameplay.

Use the same fixture as above:

```sh
python3 -m tools.analyze.retail_linked_correction \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-correction "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-linked-correction.json
```

### Type-25 tether: contact, reciprocal masks, and expiry

The [type-25 link replay](api-map/gg4e08-type25-link.json) starts at
the original carrier factory with a declared pending request. The
model callers are pinned separately; the replay does not run the
upstream input, charge cue or debit.

| Borg | Key | Launch socket | Opening group / attack descriptor |
| --- | --- | --- | --- |
| Chainsaw Knight (`0201`) | 0 | 11 | `0 / 25` |
| Walking Bomb (`0809`) | 1 | 12 | `0 / 0` |

Both original attacks record **token 1** and reach the HP writer
with a **0 HP** request. Neither link mask is set during the pair.
On the next carrier callback the attack closes, the receiver is
retained, the timer becomes **600**, and reciprocal `+0x71E` bits
appear. An unchanged pose leaves `+0x71F` clear. Moving the declared
target pose **600 units** farther along X causes the next callback
to request motion on both fighters and set reciprocal `+0x71F`
alongside `+0x71E`. Those are the masks consumed by the prior
collision-walk test; the motion requests are not integrated here.

A miss leaves the attack published without linking. Setting the
target’s non-fighter flag **after** a successful overlap makes the
callback retract without linking. Starting the active callback with
timer **1** clears both mask pairs and starts retraction without
retiring the carrier.

All **6 cases and 18 checkpoints** matched across O0/O1/O2.
This qualifies the tested mask lifecycle, not a full-duration tether,
stock return, type-80 contact, a wall transfer during a live tether,
graphics, audio playback, or native gameplay.

Compile [`retail_type25_link_fixture.cpp`](../tests/host/retail_type25_link_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type25_link \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type25-link "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type25-link.json
```

### Type-80 tether: Carrier Helicopter’s link and busy flag

The [type-80 replay](api-map/gg4e08-type80-link.json) enters
Carrier Helicopter’s (`0D02`) original request handler directly.
It allocates key **0**, uses launch socket **1**, and binds
group **2** / descriptor **2**. A second request while busy takes
the owner’s wait branch rather than allocating again.

- Pool refusal is distinct from contact. Without a carrier or
  view the request clears owner `+0x14A` without consuming the
  other resource. Shape refusal clears `+0x14A` too, but the
  original bucket visits return the allocated carrier and view
  on the **second** visit.
- Accepted contact records **token 1** and writes **0 damage**.
  The next callback closes the attack, publishes reciprocal
  `+0x71E`, and puts the receiver in both the carrier’s target
  field and owner `+0x144`. An excluded receiver can be recorded
  on the carrier without publishing the owner’s target or link.
- As with type 25, the unchanged pose leaves `+0x71F` clear,
  while the declared stretch requests motion on both actors and
  sets both masks. The declared expiry edge clears the masks,
  but the busy flag and both target pointers persist through
  **four** more bucket visits. The owner still takes the wait
  branch. This does not establish how full retraction finishes.

All **6 cases and 18 checkpoints** matched across O0/O1/O2, and
the type-25 receipt reproduced byte-for-byte. This does not run
charged-X selection, integrate actor motion, or qualify a live
rescue, arena, audiovisual output, hardware, or native gameplay.

Use the same fixture as for type 25:

```sh
python3 -m tools.analyze.retail_type80_link \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type25-link "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type80-link.json
```

### Tether and wall joined: transferred displacement can prevent damage

The [joined replay](api-map/gg4e08-tether-wall.json) runs
Chainsaw Knight’s original type-25 carrier and contact against
Sasuke, then feeds the masks written by that callback into the
original collision walk. It does **not** supply link masks or a
displacement vector. The controls hold the same declared final
poses, with a wall at **X=800** or an empty grid.

- Sasuke’s original stage sphere produces **+20**, moving him
  from **830 to 850**. Before the pull callback and after expiry,
  only Sasuke moves. With both reciprocal masks set by the pull
  callback, the same vector moves Chainsaw Knight from **200 to
  220**. His capsule has no direct stage contact in the fixture.
- Tau’s separate attack from **X=105** reaches the original
  narrow test in both cases. Without the wall, it removes
  **17 HP** from Chainsaw Knight under token **2**. With the
  transferred correction, the capsule’s scratch endpoints shift
  from **185/215** to **205/235**, and Tau misses. The allocated
  endpoints stay unchanged, and Sasuke retains tether token **1**.

All **6 cases** matched across O0/O1/O2. The five earlier stage and
tether receipts reproduced byte-for-byte. The replay leaves the
tether’s motion requests unintegrated, uses declared poses and a
declared wall, and does not qualify a full scene tick, a retail
arena, hardware, or native gameplay.

Use the same fixture as for type 25:

```sh
python3 -m tools.analyze.retail_tether_wall \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type25-link "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-tether-wall.json
```

### Retail `st42` walls: the vertex sets the contact edge

The [st42 replay](api-map/gg4e08-st42-wall.json) reads the three
original STIH grids from AFS member **473**, `st42.pzz`. The original
relocator processes all three in guest memory, and the fixture checks
the relocated lists and unchanged triangle bytes. In the matched
control, only the secondary grid’s guest lists are emptied; the
floor and tertiary grids remain original.

Sasuke’s normal **50-unit** role-`0x08` sphere produces a correction
at three probed wall sites facing **+X**, **−X**, and **+Z**.
At each site:

- A front overlap corrects to **50 units from the vertex**. Using
  the stored plane constant instead gives a slightly different
  coordinate and does not reproduce exact tangency.
- At the vertex-based tangent, both contact flags set with **zero**
  displacement. One binary32 step outward misses; one inward is
  corrected back to the tangent.
- Crossing from **80** to **−10** nominal units generates a
  correction, while starting stationary at the same final pose
  behind the wall does not. The matched empty-secondary control
  leaves the front-overlap pose unchanged.

The original projection helper sees the targeted source triangles
in the stationary contact traces. Some visits test multiple
triangles; a projection call alone is not proof of a correction.
The enclosing original collision walk agrees with the isolated
solver on root, vector, flags and broad centers. Neither path
changes HP or the allocated capsule endpoints.

All **27 cases** matched across O0/O1/O2, and three previous stage
replays reproduced byte-for-byte. This uses original static stage
data, but the stage state and poses are declared; no live arena,
dynamic stage construction, hardware, or native gameplay is qualified.

Use the same fixture as for the [declared wall](#stage-correction-an-original-wall-response-changes-hp-admission):

```sh
python3 -m tools.analyze.retail_st42_wall \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-correction "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-st42-wall.json
```

### Roster wall pass: publication, height gate, and accumulated correction

The [roster wall replay](api-map/gg4e08-roster-wall.json)
binds the complete normal body queues of all **206** Borgs. Every
root and joint uses a declared rigid translation. A single declared
wall at **X=100** isolates the shared solver from other surfaces.

- The full queues publish **392** role-`0x08` entries. The original
  stage walk dispatches **369** kind-0 spheres. The **23** kind-1
  entries publish but do not enter that solver; `0E04` has only
  kind-1 entries in this registry.
- With the raised pose, **205** Borgs correct by **20–950** units.
  Spheres visit in reverse queue order and see the accumulated
  actor vector. Five models increase it twice: `0504`, for example,
  enters its second visit with **+570** and finishes at **+610**,
  not the sum of two independent pushes.
- At the same low pose, a declared reference height of **0**
  excludes **37** sphere visits whose bottoms are below it.
  `0D06`, `0E01`, and `0E02` consequently stop correcting.
  Restoring the coordinator’s **−10,000** reset value in that
  same pose restores the visits. The fixture supplies the
  per-seat reference; it does not recover a live floor height.
- Masking role `0x08` removes the stage entries without closing
  the receiving lists. The empty secondary grid retains visits
  without producing a correction. Exact tangent sets the flags
  with zero displacement; one float step outward misses.

The original center pass applies the final vector to all bound
centers without changing HP, registry membership, or allocated
endpoint fields. All **1,442 probes** matched across O0/O1/O2.
The earlier body registry, declared wall, and `st42` receipts
reproduced byte-for-byte on O1. This is not a full battle tick,
a roster replay in a retail arena, or a native mapping.

Use the [body registry fixture](../tests/host/retail_body_registry_fixture.cpp):

```sh
python3 -m tools.analyze.retail_roster_wall \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/body-registry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-roster-wall.json
```

### Roster wall reference: role `0x10` produces the height gate

The [reference replay](api-map/gg4e08-wall-reference.json) runs the
enclosing original collision walk for all **206** normal Borgs,
one at a time in each of the **six** physical seats. It does not
supply the reference used for contact. The walk replaces a stale
active-slot value with **−10,000** at `8002BD28`; `8002CF80`
then writes the published role-`0x10` sphere’s **center Y minus
radius** at `8002CFE0`, before the role-`0x08` wall walk.

At the declared pose, the producer yields **123** for 198 Borgs and
**63** for `0F00`. Seven have no role-`0x10` entry and retain the reset
value. The inactive seats retain their distinct stale values.

- Masking role `0x10` leaves the role-`0x08` registry intact but
  restores the wall solver from **217 to 369 sphere visits** per
  roster pass at one seat. This changes the correction for **46**
  Borgs. For `0D06` and `0D07`, the produced reference prevents
  wall correction altogether in this pose.
- Masking role `0x08` stops the wall walk without blocking the
  reference write. Neither mask closes the ordinary receiving list.

All **3,708 prefixes** matched across O0/O1/O2. The prior body
registry and roster wall receipts reproduced byte-for-byte on O1.
This verifies a per-seat value produced by the original walk, not
a live floor height. Foreign plane candidates, simultaneous actors,
retail arena motion, presentation, hardware and native gameplay
are outside the replay.

Use the [body registry fixture](../tests/host/retail_body_registry_fixture.cpp):

```sh
python3 -m tools.analyze.retail_wall_reference \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/body-registry "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-wall-reference.json
```

### Foreign plane order can change wall admission

The [plane-reference replay](api-map/gg4e08-plane-reference.json)
binds Sasuke’s original role-`0x10` sphere and role-`0x08` wall
sphere, with up to two original role-`0x20` planes on separate
declared owners. It tests the second reference write in `8002CF80`:
`8002D0B8` refreshes the reference from the adjusted sphere
**before** `8002D0CC` tests broad phase.

- The near plane reaches the narrow support path and changes
  Sasuke’s root Y from **128 to 124**. With only that plane,
  the reference stays at its earlier value, **123**.
- If a far plane is considered next, it refreshes the reference
  to **119** but fails broad phase. It is not a second support
  contact. The role-`0x08` sphere has a bottom of **120**, so the
  lower reference admits the wall solver and Sasuke moves
  **+20 X**. Reversing the plane order produces the same Y
  correction but leaves the reference at **123**, blocking X.
- A role-`0x08` bottom exactly equal to **119** passes that
  refreshed gate. Moving its declared joint one float step
  lower blocks it. Publishing the plane on Sasuke’s own body
  does not make it a foreign support candidate.

The original enclosing walk and isolated passes agree, including
the capsule broad center, unchanged allocated endpoints, and
unchanged HP. All **eight cases** matched across O0/O1/O2.
The poses and wall are declared; this does not establish field
construction, animated platforms, live floor behavior, hardware,
or native gameplay.

Compile [`retail_plane_reference_fixture.cpp`](../tests/host/retail_plane_reference_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_plane_reference \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/plane-reference "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-plane-reference.json
```

### Saved support anchor: the height follows the plane matrix

The [support-anchor replay](api-map/gg4e08-support-anchor.json)
starts with the original near-plane contact. It retains the
same allocated plane and the local anchor saved by original
code at actor `+0x1F8`; it does not seed a support flag or
point. Each case then declares a change to that plane’s joint
matrix before invoking the original height queries.

- Both queries transform the saved point through the plane’s
  current matrix and return its **Y**. Raising it by **12**
  makes the original landing helper move Sasuke from **124
  to 136**. A horizontal plane translation does not carry him
  sideways through this helper. Lowering the plane gives a
  height of **112**; the helper returns without lowering Sasuke.
- At the same matrix translation **Y=150**, the upright
  pose returns **187.2** and the tilted pose returns **150**.
  The surface query still returns the saved upward normal
  even after an original geometry rebuild publishes the
  tilted plane’s **−X** normal. The landing helper does not
  republish the allocated receiving capsule.
- The original reset copies active support to the previous
  flag and clears active support. The saved pointer and
  anchor remain, but both queries use the declared empty
  floor fallback instead.

All **eight cases** matched across O0/O1/O2, and the plane
reference replay reproduced byte-for-byte. This qualifies
the queried height and landing helper, not a moving-platform
driver, sideways carrying elsewhere, a full actor tick,
a live arena, or native gameplay.

Use the same fixture as for [foreign plane order](#foreign-plane-order-can-change-wall-admission):

```sh
python3 -m tools.analyze.retail_support_anchor \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/plane-reference "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-support-anchor.json
```

### Support-owner carry: the actor update uses two root transforms

The [support-carry replay](api-map/gg4e08-support-carry.json)
retains the owner and plane from an original support contact.
The original actor update calls `80067A70` at `800590A4`;
the replay stops before the following `80059E58` call.
This is separate from the [support height query](#saved-support-anchor-the-height-follows-the-plane-matrix).

- The carry helper transforms the actor out of the owner’s
  **previous root frame** and into its **current root frame**.
  In the declared pose, translating the owner by **(+32, +12,
  −20)** moves Sasuke by the same vector. Translating the
  plane joint alone does not move him through this helper.
- A quarter-turn moves Sasuke from **(130, 124, 0)** to
  **(100, 124, −10)** around the owner’s pivot. His yaw adds
  the owner’s yaw delta with 16-bit wrap. Holding a nonzero
  owner yaw produces no turn. Allocated capsule centers
  remain unchanged during this prefix.
- A nonzero scene mask must include the **support owner’s**
  seat bit. A mask that only includes Sasuke blocks carry,
  as do inactive or non-running owners and previous support
  without current support.

The fixture captures **GQR5 = `0x00070007`** from the original
boot prefix before arena/OS initialization. This matters: the
angle helper loads a signed 16-bit value through GQR5. A control
with the register left at zero produced only a tiny positional
turn despite adding the same raw yaw delta. That control is
not retail behavior.

All **12 initialized cases and one harness control** matched
across O0/O1/O2. Both preceding support receipts reproduced
byte-for-byte. This qualifies the tested actor-owner prefix,
not moving prop classes, a live platform driver, a complete
actor tick, hardware, or native gameplay.

Use the same fixture as for [foreign plane order](#foreign-plane-order-can-change-wall-admission):

```sh
python3 -m tools.analyze.retail_support_carry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/plane-reference "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-support-carry.json
```

### Original stage prop: construction, support, and masked carry

The [stage-prop replay](api-map/gg4e08-stage-prop-support.json)
loads both original side banks from the retained `set0202.arc`
payload (AFS member **2429**). Its first original placement
row constructs one kind-**22** owner in bucket **40**, with
two model roots and common collision selector **171**.
Descriptor **237** supplies the original role-`0x20` support
plane. The original bucket update and registered world callback
resolve its initial authored position.

Sasuke acquires that exact owner and plane through original
collision; the horizontally separated control does not. A
declared local offset of **(+32, +12, −20)** passes through
the prop’s original world callback, then the original actor
prefix carries Sasuke by the same offset. The already allocated
capsule center does not move during carry.

With a nonzero scene mask, the tested prop has no actor sponsor
and carry is blocked. In a **separate** probe, both the supported
height query and the landing helper still follow the plane
matrix upward from **780 to 792**. Blocking carry does not
clear the support latch in this test.

All **four cases** matched across O0/O1/O2. This qualifies one
original prop constructor, collision owner and carry path. The
prop motion is declared, not an autonomous stage driver; the
absent-support floor query, full arena, graphics, hardware,
and native gameplay are outside the replay.

Compile [`retail_stage_prop_support_fixture.cpp`](../tests/host/retail_stage_prop_support_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_stage_prop_support \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-prop-support "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-stage-prop-support.json
```

### Original stage prop recovery: rebind, rise, and carry

The [prop recovery replay](api-map/gg4e08-stage-prop-recovery.json)
starts from the original stage-side prop and Sasuke’s verified
support contact. It supplies **zero HP** to trigger the break;
the original callbacks own everything afterward.

- The break visit returns both prop collision cells. Sasuke’s
  support stays latched until the next collision pass clears it.
  The stored address remains, but on rebind it now names the
  capsule, not the plane. The new plane uses the other cell.
- On the **600th** bucket visit after the break, the original
  handler restores **100 HP**, rebinds the shapes, and starts
  the prop below its original height. The world rises on the
  first step even though the allocated plane center holds
  until the next visit. After **60** rise steps a small
  single-precision offset remains; step **61** settles at **Y=10**.
- In a separate fork, Sasuke starts at a declared pose and
  acquires the **new** plane through original collision. The
  next original rise carries him upward about **14.493**
  units. The supported height query agrees with his new Y
  even while the plane’s allocated center has not moved.

The **664 post-break updates** and the carry fork matched across
O0/O1/O2, and the earlier prop-support replay reproduced
byte-for-byte. This verifies the original recovery motion, not
the attack that breaks the prop, autonomous actor movement, a
full arena tick, audible playback, hardware, or native gameplay.

Use the same fixture as for [stage prop support](#original-stage-prop-construction-support-and-masked-carry):

```sh
python3 -m tools.analyze.retail_stage_prop_recovery \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-prop-support "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-stage-prop-recovery.json
```

### Original stage prop break from Tau contact

The [attack-to-break replay](api-map/gg4e08-stage-prop-break-contact.json)
joins the constructed kind-22 prop to Tau’s original opcode-10
command at `80377E40`. At declared poses, its attack misses
when offset 600 units horizontally, hits descriptor **236**
at **Y=275**, and hits the support plane (**237**) at **Y=520**.
Reoffering the same token does not write HP again. A separate
bucket visit at **83 HP** leaves the prop and plane intact.

Six original command binds against the plane publish six distinct
tokens. The amount record (`80377AD8`, raw power **20**)
requests **17 damage** each time: **100 → 83 → 66 → 49 → 32
→ 15 → 0 HP**. The last write removes **15 HP**, not 17.
The observed actor damage-credit fields do not change.
The attack cell is reused only after the original close returns
it; reusing that address does not reuse the attack token.

The lethal write does not itself close the plane or clear support.
The next original prop visit requests cue **115** and returns
the two prop cells; the separate collision walk clears current
support. The next **664** prop updates reproduce the timed rebind,
rise, and supported-carry fork above without setting the prop’s HP.
The final attack is held while those prop-only updates run and
returns separately afterward.

O0/O1/O2 matched. This is one attack and one prop, with declared
poses and no full actor or scene scheduling, audible playback,
hardware, or native gameplay qualified. Use the same fixture:

```sh
python3 -m tools.analyze.retail_stage_prop_break_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stage-prop-support "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-stage-prop-break-contact.json
```

### Original side placement census: all 61 archives

The [side census](api-map/gg4e08-stage-side-census.json) replays
every hexadecimal `setNNNN.arc` member separately. The original
loader (`8004279C`) binds **116** HSD banks, then the original
placement loop (`800818D0`) consumes **360** rows and resets its
16 placement masks. This does not replay the selection of those
files during a battle.

- Variant **1** constructs **180** class-2 model-only objects,
  each with one model root and no collision registration. Variant
  **0** constructs **180** class-3 collision owners with two
  roots each. Reused bank records still produce separate mutable
  roots, for **540** total. The first bucket and registered
  world visits resolve the authored positions.
- The shape walk publishes **265** ordinary receiving cells.
  **181** also enter the common `0x20` registry, but only
  **84** are planes (types **0, 2, 4, 6**). A shared descriptor
  or membership in `0x20` does not identify an owner or prove
  support.
- Types **0–7** construct with **100 HP** and a **600** duration
  operand. The **8** collision owners of types **8–11** in
  `set0904.arc` construct with **300 HP** and a **−1** operand.
  These are constructor observations; the type-4 support and
  recovery results above do not automatically bind other types.

O0/O1/O2 matched. This replay stops after initial collision
publication; it does not qualify full arena scheduling, other
variants’ support or recovery, graphics, hardware, or native
gameplay.

Compile [`retail_stage_side_census_fixture.cpp`](../tests/host/retail_stage_side_census_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_stage_side_census \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/side-census "$GF_RECOMP_MODULE" /tmp/opencode/gf-stage-side-census.json
```

### Original side recovery and terminal retirement

The [side lifecycle replay](api-map/gg4e08-stage-side-recovery.json)
breaks all **180** collision owners in their original archive
groups. Zero HP is the declared trigger. The original break
visit releases all **265** collision cells and requests cue
**115** for each owner; no audible playback is tested.

- **172** owners (types **0–7**) restore 100 HP and rebind
  **256** collision cells on the **600th** visit after the
  break. **64** settle in **60** rise steps; **108** need
  **61** because the source accumulates the offset in single
  precision. The model-only companion reads its matching mask
  before the collision owner updates it, so its enable flag
  changes one visit after break or settlement.
- The **8** owners in `set0904.arc` (types **8–11**) enter
  phase 2 on break, advance to phase 3 on the first later visit,
  and retire on the second. The original handler unlinks them
  from the bucket and world callback lists and returns all
  **16** model descriptors. No collision rebind or companion
  re-enable occurs through visit **664**.
- A separate `set0202.arc` fork breaks only row 0. Its
  companion’s enable flag clears on the next visit, but the
  same-type owner on a different bit stays at 100 HP and its
  companion stays enabled.

O0/O1/O2 matched across **40,504 post-break archive visits**;
the initial side census reproduced byte-for-byte. This covers
original side callbacks and pool ownership, not damage admission
for each prop, on-screen visibility, support on other variants,
full battle scheduling, hardware, or native gameplay.

Use the same fixture as for the [side census](#original-side-placement-census-all-61-archives):

```sh
python3 -m tools.analyze.retail_stage_side_recovery \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/side-census "$GF_RECOMP_MODULE" /tmp/opencode/gf-stage-side-recovery.json
```

### Original side support: box faces and planes

The [side support replay](api-map/gg4e08-stage-side-support.json)
tests **all 181** common `0x20` cells from the side census.
Every probe leaves the full original side collision list in
place. Sasuke starts in a declared rigid pose, four units
above the target’s top surface; a separate control starts
1,024 units above it.

- All **84 planes** (`80035698`) and **97 box faces**
  (`800350F8`) produce an exact support cell and owner.
  The two boxes on the type-11 prop both reach narrow phase
  in each probe, but the low and high poses select different
  cells on that same owner.
- The supported height query and the landing helper agree with
  the collision-corrected root. Two `set0b00.arc` planes
  resolve one float step above the reference height used to
  place Sasuke. Neither query nor landing moves him sideways.
- All **181** above-surface controls stay unsupported. They
  do not exercise the absent-support floor fallback.

All **362 probes** matched across O0/O1/O2. Both earlier side
receipts reproduced byte-for-byte. This qualifies support
from above for these poses, not arbitrary box faces, moving
carry on other props, actual arena terrain, full battle
scheduling, hardware, or native gameplay.

Use the same fixture as for the [side census](#original-side-placement-census-all-61-archives):

```sh
python3 -m tools.analyze.retail_stage_side_support \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/side-census "$GF_RECOMP_MODULE" /tmp/opencode/gf-stage-side-support.json
```

### Original side carry on the first two recovery steps

The [rising support replay](api-map/gg4e08-stage-side-rise-support.json)
joins the side lifecycle and support replays. At the **600th**
post-break update, Sasuke is posed above each rebound surface
in a separate fork. Original collision acquires the exact
new cell and owner for **84 planes and 88 boxes**. This
fixture has spare collision cells, so all the rebound addresses
differ from the retired ones. The eight terminal owners have
no rebound surface.

- The first rise moves the owner root and matrix before the
  allocated support center updates. The second rise catches
  that center up. Sasuke’s original carry prefix follows both
  steps without moving his allocated receiving capsule.
- A nonzero scene mask blocks carry for each unsponsored
  prop. In a separate masked fork, the supported height
  query and landing still follow the raised matrix.
- On initial contact with the rebound planes, the actor root
  is **2⁻¹⁶ units** above the anchor query; the boxes match
  exactly. Carry matches the query on both rise steps for
  both kinds. One yawed box produces a small X rounding
  delta (about **−0.000061** units) without changing actor yaw.

The **344 unmasked steps** and **172 masked first-step
controls** matched across O0/O1/O2; the three earlier side
receipts reproduced byte-for-byte. The breaks use declared
zero HP, and no collision pass or full actor update runs
between the two rise steps. This does not qualify full arena
scheduling, rendered movement, hardware, or native gameplay.

Use the same fixture as for the [side census](#original-side-placement-census-all-61-archives):

```sh
python3 -m tools.analyze.retail_stage_side_rise_support \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/side-census "$GF_RECOMP_MODULE" /tmp/opencode/gf-stage-side-rise-support.json
```

### Scheduled side collision: old support survives geometry catch-up

The [scheduled support replay](api-map/gg4e08-stage-side-scheduled-support.json)
uses the original rebound plane (**237**) and box (**238**)
from `set0202.arc`. It separates two original caller paths:

- The normal caller (`80029434`) reaches `80053A2C` after
  the prop’s local rise offset advances but **before** its
  world root changes. Running the carry prefix separately
  on that state admits carry without lifting Sasuke. This
  probe does not resume the normal actor dispatcher.
- The alternate updater (`80029708`) runs the original
  bucket, world, shape publication and collision sequence;
  it has no actor-update call. First-rise collision sees
  the held geometry and writes a lower local anchor against
  the raised matrix. Sasuke stays at the old height.
- On step two, the geometry catches up. With retained
  support, both collisions lift Sasuke from the old pose.
  A fresh actor at the **same current and prior sphere Y**
  reaches the same narrow kernel but acquires neither cell.
  Posing the fresh actor near the new top acquires support
  again.

The supported cases stop before model refresh; their Y matches
a separate landing probe. Unsupported cases stop before actor
presentation and do not qualify the floor fallback. All ten
scheduled probes and the two normal pre-world cuts matched
across O0/O1/O2. The declared rigid poses and stage bounds,
as well as the cut before the normal actor dispatcher, leave
full arena scheduling, hardware, and native gameplay unverified.

Use the same fixture as for the [side census](#original-side-placement-census-all-61-archives):

```sh
python3 -m tools.analyze.retail_stage_side_scheduled_support \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/side-census "$GF_RECOMP_MODULE" /tmp/opencode/gf-stage-side-scheduled-support.json
```

### Normal receiver factors: active records feed portable extraction

The [normal receiver proof](api-map/gg4e08-normal-receiver-factors.json)
executes the original installer and initialization prefix before
four receiver-only amount probes per model. Across **206** normal
Borgs, **200** select record 0, **five** select record 1, and **one**
selects record 2. All **824** probes matched on O0/O1/O2.

The probes exercise both receiving banks with exact archived selector
triples, setting 7, rank 0, and declared high/low HP and force mirrors.
The inactive credit owner deliberately skips outgoing factors and
matchups. This is not a live damage-settings or matchup replay.

The opt-in roster extractor validates the installed record's digest
and selectors before using that record for the existing portable
receiving rows and tier gauge. The new proof covers **18** normal
models missing from the previous loose-file map. It neither changes
the default export nor resolves combined-form components, admits
newly playable actors, or enables unverified moves.

The full opt-in export emitted the receiving, indexed and gauge rows
for **206** normal Battle Test packages, including all six nonzero
record ordinals. The existing headless tier-gauge smoke passed on
generated content, with hits **40/32/32** versus **40/32/20** in
the no-reset control. This smoke does not admit every exported actor.

```sh
python3 -m tools.analyze.retail_normal_receiver_factors \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-normal-receiver-factors.json
```

### Contact rates through an original joint sample

The [joint replay](api-map/gg4e08-joint-clock-sample.json) attaches
Machine Red's exact clip **0:9**, logical joint **2**, to an
isolated instance. Original HSD code relocates the model and
motion archives, constructs the joint, and allocates the AObj
and its three rotation tracks. Only the copied joint descriptor's
child and sibling links are cleared. This does not load the
whole actor hierarchy or qualify its boot.

The original rate writer does not advance the track. The first
sample uses the requested frame; later samples advance by the
current secondary rate. Both clocks give identical Euler
angles and a local quaternion on the first explicit-frame
sample at **2.5**. The second sample diverges at **2.875** and
about **2.53**, respectively. The relative requests instead
differ from the first sample: **6.375** and about **6.03**.
After expiry, the rate returns to **0.375** and advances from
the held track's current frame, without jumping ahead.

Original `8004B76C` copies the local translation and publishes
the quaternion via `8025ACFC`. All **16 samples** matched across
O0, O1, and O2. The timer seed and lane frame are declared, and
the indexed clip request is a probe, not Machine Red's live
controller choice. No world pose, skinning, rendering, full
frame scheduling, or native gameplay is qualified.

Compile [`retail_joint_clock_sample_fixture.cpp`](../tests/host/retail_joint_clock_sample_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_joint_clock_sample \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/joint-clock-sample "$GF_RECOMP_MODULE" /tmp/opencode/gf-joint-clock-sample.json
```

### Contact sound: strict size bands and shared counter bytes

The [sound replay](api-map/gg4e08-contact-sound-replay.json)
executes the original lookup with playback disabled. Size-indexed
codes move to the next band **strictly above** 1.5, 2.5 and 3.5;
the next representable float above each threshold confirms it.
Code 0 stays on IDs 48/49 regardless of size. Code `0xFF`
selects nothing and does not arm the sound gate.

Original alternation is partitioned by the receiver's source
byte `+0x96`, not by receiver object. Two declared receivers in
the same partition share a counter; a held gate leaves it
unchanged. The counter wraps from 255 to zero. The isolated
special-group probe also found an alias: code `0xC8` at band 2
in partition 0 uses counter byte **22**, as does ordinary `0x88`
at band 1 in partition 1. The selected IDs were **92** and **67**
in that sequence.

In the accepted type-9 pair, holding sound `+0x2AE` did not stop
the visual request, and holding visual `+0x2AF` did not stop the
sound counter increment. All four gate combinations removed
**17 HP**. The isolated sound replay observes the selected ID
left in `r3` by the disabled mixer path, not an audible result.

Five of the 73 scoped actor amount records use special codes
`0xC0` or `0xC8`. Those probes do not qualify live special
routes or extend native sound bindings. All 54 cases matched
across O0, O1, and O2; playback, mixing, live timing, and native
gameplay remain outside this replay.

Compile [`retail_impact_sound_fixture.cpp`](../tests/host/retail_impact_sound_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_contact_sound_replay \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/impact-sound /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-contact-sound-replay.json
```

### Contact sound: installed normal receiver configurations

The [normal receiver sound replay](api-map/gg4e08-normal-receiver-sound.json)
checks all **206** normal installations. The config at actor `+0x4B0`
survives the level-1 startup prefix. Calling `80068004` directly
then writes `+0x7FC` from the larger of the two config dimensions
divided by the source constant. The replay checks the exact binary32
result before passing the same actor to the original sound helper.

The installed configurations produce **136 / 26 / 19 / 25** receivers
in bands 0–3. For codes `0`, `0x80`, `0x84`, and `0x88`, all **824**
counter-lane and even-tone checks matched across O0/O1/O2. Each helper
call starts with a clear gate, partition zero and zero counter parity.
The previous sound and stock-startup receipts reproduced byte-for-byte.

The `--contact-audio` extractor now requires this exact normal record
and a matching configuration. In the full opt-in export, all 184
previous bands stay unchanged and **18** more qualify, including
six with a nonzero record ordinal. The four mixed-band receivers
remain unbound. The headless native smoke exercised a band-1 cue
on the newly bound `061B` receiver (record 1), alongside existing
bands 0 and 3. This does not run a full original constructor,
choose live transformed sizes, or qualify audible original playback.

```sh
python3 -m tools.analyze.retail_normal_receiver_sound \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/stock-startup "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-normal-receiver-sound.json
```

### Type-89 exits: cached area key 16

`8016CC24` creates a type-89 carrier with update `8016CD1C`.
The initializer writes row byte 3 to object `+0x17D` at `8016CE48`,
after the carrier's opening bind succeeds. Both exit calls in
`8016D2D0` consume that byte. The bounded rows all select key 16,
whose area uses common group 110, descriptor 150.

The [allocation replay](api-map/gg4e08-type89-area.json) uses exact
normal Nu III key 11 and G-Black key 16. An empty opening shape pool
leaves the byte unwritten. With an initialized carrier, a supplied
contact latch requests the area at `+0x2A0`; the alternate flag
alone requests it at the carrier root. Contact wins if both gates
are set; neither gate means no request. A missing area carrier
or too few descriptors leaves the request visible but creates
no area. Successful requests bind a separate common-group shape.

All 14 cases matched across O0, O1 and O2. This allocation replay
invokes the constructor directly and supplies the exit gates. The
area cue is observed before playback. It does not qualify paid-action
timing, beam damage, or area overlap and HP. No native gameplay changed.

Compile [`retail_type89_area_fixture.cpp`](../tests/host/retail_type89_area_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags, then run:

```sh
python3 -m tools.analyze.retail_type89_area \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type89-area "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-area.json
```

### Type-89 timed stage probe

For normal Nu III key 11 and G-Black key 16, both timer pointers
select `80350598`, with phase durations **25, 6, 10**. Each active
update advances the clock by the owner's `+0x1DC8` value. Upon entering
the last timed phase, `8016D2AC` runs the stage-segment test and
`8016D2B0` stores its return at carrier `+0x17C`.

The [timed replay](api-map/gg4e08-type89-timed.json) calls the original
initializer at visit 0, then advances the carrier without seeding its
subphase or either exit latch. A synthetic intersecting wall clips
the root to `(100, 200, 1000)` and sets the stage latch. The next
update requests and allocates key 16 at that corrected root. An
empty stage and an offset-wall miss still execute the exit leaf,
but allocate nothing.

| Owner clock step | Middle phase | Stage probe | Exit leaf | Main phase 2 |
| --- | ---: | ---: | ---: | ---: |
| 1 | 25 | 31 | 32 | 41 |
| 0.5 | 50 | 62 | 63 | 82 |

All 12 cases matched across O0, O1 and O2. These are carrier-update
counts, not game frames. This qualifies the alternate latch producer,
not the actor-contact latch, downstream area scheduling, HP, or full
disposal. The clip result applies to the tested carrier segment, not
to beam visibility or occlusion in live gameplay.

Use the same fixture executable and inputs as above:

```sh
python3 -m tools.analyze.retail_type89_timed \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type89-area "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-timed.json
```

### Type-89 roster census: guarded requests and ordered casts

The [type-89 roster census](api-map/gg4e08-type89-roster.json) accounts
for all **17 carrier keys** and **11 direct factory call sites**:
nine literal keys and two reads from a paired selector. It records
**36 static action candidates on 12 Borgs**, including model-guarded
X routes for `0304` and `0306` and the shared key-2 X route for
`0602`, `060a`, `060c`, and `060e`. The two neighboring sibling X
routes `0302` and `0308` do not get those type-89 joins.

The shared phase-two handler `800B8D6C` reads a timed cursor at
actor `+0x6EB`. For `0503` and `050f`, charged B starts with keys
**9 then 10 at the same cursor**, then requests **3, 6, 4, 7, 5, 8**
on separate cursor steps. For `0506` and `0512`, ordinary B uses the
same later sequence without the initial pair. A negative first
byte ends the sequence; a negative second byte suppresses only
the second request. This establishes request order, not simultaneous
allocation or hit order. Opening group 3 has raw power 20 on
`0503`/`0506` and 10 on `050f`/`0512`; those operands are not HP.

Four literal calls remain **unjoined**. The paid model-guarded leaf
`800CBA38` needs index 7 at actor `+0x581`, but the installed X
rows of `0600`, `0608`, `0616`, and `061c` select indices 0–4
and reach a different leaf. The census does not promote those
four model checks to a release claim.

Keys 1 and 15 read phase durations **25, 4, 10**; the others read
**25, 6, 10** across two timer programs. Equal durations do not make
the timer programs interchangeable. This is static evidence; the
timed replay above still covers only keys 11 and 16. No gameplay,
damage, or alternate forms are bound by the census.

```sh
python3 -m tools.analyze.retail_type89_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type89-roster.json
```

### Type-89 indexed B replay: cadence and pool refusal

The [indexed cast replay](api-map/gg4e08-type89-cast.json) runs
`800B8D6C` for all four model guards with a supplied phase-two
actor, cursor zero, clock 2.5 and a clock step of 1. The first
request is on visit **4**, not on visit 3 when the countdown crosses
zero. Each timed step reloads **10**, so the next request is **11**
updates later. The negative-pair visit issues no request and
reaches the original actor-return helper at visit **81** for
the paired bank and **70** for the single-only bank.

With eight carriers and descriptors, the first paired step
allocates **9 then 10**. With just one carrier **or** one
descriptor, it still asks for both but allocates only **9**.
With either pool empty, no carrier is created. Refusal does not
delay the next cursor step. If one carrier and one descriptor are
made available after the refused first step, the next step
allocates key **3** for the paired bank and key **6** for the
single-only bank; the failed requests are not retried.

All 24 cases matched across O0, O1, and O2. These are carrier
requests from an actor update, not input admission, a stock
debit, or actually scheduled carrier updates. The allocated
objects stay uninitialized; no shapes, contacts, or damage were
tested. The replay stops at the actor-return call, not after it.

Compile [`retail_type89_cast_fixture.cpp`](../tests/host/retail_type89_cast_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type89_cast \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/type89-cast "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-cast.json
```

### Type-89 opening shapes and timed registration

The [opening replay](api-map/gg4e08-type89-opening.json) takes the
first cast into the original bucket visitor, using each model's
normal group-3 descriptor. Allocation and visitation order are
different:

| Paired cast resource limit | Carrier allocation | Shape bind attempts | Shapes admitted | Later registry |
| --- | --- | --- | --- | --- |
| One carrier or one descriptor | 9 | 9 | 9 | 9 |
| Two carriers, no shapes | 9, 10 | 10, 9 | none | none |
| Two carriers, one shape | 9, 10 | 10, 9 | 10 | 10 |
| Two carriers, two shapes | 9, 10 | 10, 9 | 10, 9 | 9, 10 |

The single-cast controls request only key 3. The paired shapes'
centers reflect different socket offsets, not two hits from one
shape: the fixture sees centers `(800, 600, 300)` and
`(1200, 600, 300)` for keys 9 and 10 respectively.

The initializer writes the exclusion mask `0xFFFF` to carrier
`+0x272`. In the clear-stage, unit-clock replay it clears the mask
on bucket visit **32**, counting initialization as visit 1. The
original shape pass then registers the admitted shapes for that
visit. Visit **33** unlinks them, returns their shape slots, and
requests no area. Shape admission is not attack eligibility.

All 20 cases matched across O0, O1, and O2. The replay does not
schedule input, paid admission, recipients, damage, or full carrier
disposal. Its socket and stage inlets are declared, and the late
transform gets an inert render node rather than retail model data.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_type89_opening \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type89-cast "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-opening.json
```

### Type-89 swept contact and contact-point area

The [contact replay](api-map/gg4e08-type89-contact.json) leaves one
attack shape slot at cast time. It tests key 10 for `0503`/`050f`
and key 3 for `0506`/`0512` against one stationary Sasuke body.
On bucket visit **32**, the registered attack sweeps between the
previous and current positions. The axes differ with the declared
socket pose. The narrow radius is **30**, not the enclosing
broad-phase radius (about 5,030 in this clear-stage setup).

Using Sasuke's radius-22 body, transverse offsets **30 and 51**
from the sweep midpoint hit; **52 and 53** missed. This qualifies
the midpoint comparison, not a general moving-target sweep rule.
The original HP writer removed **17** HP for `0503`/`0506` and
**8** for `050f`/`0512`. Re-resolving the same registry refused the
recorded token without another HP or ledger write.

On visit **33**, actual accepted contact took `8016D30C` and
allocated area key 16 at the saved point. The point was roughly
5,000 units from the carrier root along the tested sweep, so this
was not the alternate root-position branch. Misses made no area
request. The replay ends before the area initializer; it does not
establish area damage, simultaneous recipient order, or native
gameplay. All 16 cases matched across O0, O1, and O2.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_type89_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type89-cast "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-contact.json
```

### Type-5 key-16 follow-up: shape budget, growth, and separate HP

The [follow-up replay](api-map/gg4e08-type89-followup.json) starts
from the accepted type-89 hit on visit **32**. The area attempts
its **group-110** bind on visit **33**, before the original class-4
pass returns the parent's shape. With no spare it refuses that
bind and returns its carrier and two descriptors on visit **35**.
The newly freed parent shape does not trigger a retry.

With a spare shape, the area starts at radius **3.1** with a fresh
token, but is not in the attack registry yet. It uses common
record `802C4988` and removes **17 more HP**, independently of
whether the direct sweep removed 17 or 8:

| Receiver pose after the direct hit | First area hit | Radius at hit |
| --- | ---: | ---: |
| Unchanged, center 22 units from the saved point | 34 | 34.1 |
| Repositioned once, center 100 units from the saved point | 36 | 96.1 |

Re-resolving the area after the hit refuses its recorded token.
The area survives the parent object's return on visit **44**,
peaks at radius **387.5**, unlinks its shape on **50**, and
returns its carrier and descriptors on **83**. Key 16 shares
the reviewed key-0 scale curve but uses a different group and
reaction record.

All 12 cases matched across O0, O1, and O2. This is the bounded
contact-point descendant path, not the wall-root branch or a
claim about other area keys, live match scheduling, or native
gameplay.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_type89_followup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type89-cast "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type89-followup.json
```

### Type-32 roster census: carrier and segment ownership

The [type-32 census](api-map/gg4e08-type32-roster.json) resolves the
selector source for all **24 direct calls** to three factories:

| Factory | Update | Bounded rows | Collision path in reviewed code |
| --- | --- | ---: | --- |
| `800E19A8` | `800E1AB4` | 20 × 32 bytes | Model-relative endpoints; timed type-11 child request |
| `801DEB68` | `801DEC90` | 10 × 40 bytes | Borrowed endpoints; carrier bind or timed type-11 child request |
| `80165184` | `8016528C` | 1 × 24 bytes | Separate class-2, three-part route; collision unqualified |

Twenty-two call sites use literal keys and two use model guards.
The keys are local to each factory. Five rows in the model-relative
table have no resolved direct call source. Eight call sites join to
13 static action candidates on 12 normal Borgs; 16 sites have no
qualified installed action join.

For the borrowed-endpoint family, a zero mode byte at row `+0x24`
selects the **carrier's opening bind**. A positive byte instead
allows the timed type-11 request. The signed byte at row `+0x0E`
selects the group in the branch taken. Flying Saucer's normal
X/key 8 is the **carrier-bind** arm, not the periodic segment
arm. Death Head's X/key 16 uses the separate model-relative
family and requests a type-11 child. Both use group selector 1,
but neither the credited hit queue nor the collision owner is
interchangeable.

Type-11 factory `80139A6C` retains both endpoint addresses and
the parent and credited owner separately. Its opening bind uses
the signed child key as the group selector. The census records the
normal source queues without inferring HP, terrain occlusion,
action timing, or native admission.

```sh
python3 -m tools.analyze.retail_type32_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type32-roster.json
```

### Type-32 borrowed endpoints: carrier bind versus segment bind

The [branch replay](api-map/gg4e08-type32-bind.json) compares normal
Flying Saucer `0d03`/key 8 and `0e02`/key 9 inside factory
`801DEB68`. In both cases the constructor publishes a carrier
before requesting 64 bytes of scratch. An empty scratch pool
returns null from the factory but leaves the published carrier
in phase 2; it is not a refusal to allocate the carrier.

With a supplied scratch block, key 8 attempts group 1 on the
carrier itself. If that bind succeeds, the scoped active
callback clears its attack mask and requests no segment. If the
shape pool is empty, the initializer takes phase 2.

Key 9 skips the opening carrier bind. From a declared active
subphase, it requests a type-11 child with both carrier endpoint
addresses. The child attempts group 1 with the original actor's
reaction table, independently of the parent. A missing carrier
blocks creation; a missing shape allows creation but blocks
binding. A bound child samples the first point during init and
reads the changed second point on its next update, so that point
was not snapshotted at allocation.

All seven cases matched across O0, O1, and O2. Successful scratch
allocation, continuous phase timing, registry insertion, overlap,
damage, and the separate model-relative factory remain outside this
replay. No native gameplay changed.

Compile [`retail_type32_bind_fixture.cpp`](../tests/host/retail_type32_bind_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type32_bind \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type32-bind.json
```

### Type-32 borrowed endpoints: terrain writes and effect refusal

The [terrain replay](api-map/gg4e08-type32-terrain.json) uses the
same borrowed-endpoint modes with a real synthetic floor query.
At the declared active subphase, Saucer key 8 passes its borrowed
second point as both query input and output. The floor crossing
changes `(220, -200, 500)` to `(160, 0, 400)` in the actor's
borrowed storage, then the carrier copies the corrected point.

The worker requests a type-9/key-4 effect at the corrected
point, with the credited actor as its parent. If the effect lacks
a carrier or descriptor cell, its
allocation fails **after** the endpoint write; the correction
still stands. Terrain alone does not request the actor-contact
area. This replay stops at effect allocation; the
[standalone type-9 contact replay](#type-9-census-shared-shape-admission-and-contact)
starts at the effect's constructor.

The exact `0e02` key-9 control does not take the key-8 worker,
even when an independent original query hits the same floor.
It binds its type-11 child with the original far endpoint. This
is a distinction between the two reviewed routes, not a
universal terrain policy for type 32.

All six cases matched across O0, O1, and O2. This replay supplies
scratch and the active subphase, as above. It does not qualify
live action timing, actor contact, HP, or native gameplay.

```sh
python3 -m tools.analyze.retail_type32_terrain \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type32-terrain.json
```

### Flying Saucer key 8: carrier contact and independent descendants

The [contact replay](api-map/gg4e08-saucer-contact.json) publishes
normal Flying Saucer's carrier-bound group 1 and resolves it
against a stationary normal Sasuke on a clear stage. The original
amount record `80362C40` has raw power 30; the accepted hit removes
**26 HP** (180 → 154) and adds 26 to both damage ledgers. Resolving
the retained registry again does not apply the same token twice.

The original contact saves `(160, 200, 900)` on the carrier. On the
next callback, a supplied downward endpoint crosses the synthetic
floor at `(160, 0, 400)`. The type-9/key-4 effect uses the floor point
and the credited actor as its parent. The type-5/key-0 area uses
the saved contact point and the type-32 carrier as its parent.

| Follow-up inlet | Terrain effect | Contact area |
| --- | --- | --- |
| Contact, no floor | No request | Allocates |
| Floor, no contact | Allocates | No request |
| Floor and contact, two carrier and three descriptor cells | Allocates first | Allocates second |
| Floor and contact, one carrier or two descriptor cells | Allocates | Requests but cannot allocate |

All six cases matched across O0, O1, and O2. Scratch and the
active subphase are fixture inputs; the contact latch and saved
point come from the original resolver. The requests are observed
from the same saved follow-up inlet. Neither descendant is
initialized, so this does not qualify descendant damage, live
action or reaction timing, or native gameplay.

```sh
python3 -m tools.analyze.retail_saucer_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-saucer-contact.json
```

### Type-9 census: shared shape admission and contact

The [census and bind replay](api-map/gg4e08-type9-roster.json)
account for five direct calls to the type-9 factory and three
to its type-8 predecessor. Type 8 forwards its own key on
initialization and on a separate active branch. Type-76 rows
0 and 2 select type 8/key 0; rows 1, 3, 4, and 5 select type
9/key 1. The two borrowed-endpoint workers request type 9
with key 3 (type-32 rows 0 and 7) or key 4 (row 8). Only the
row-8 Saucer route has a scoped installed action join here.
Key 2 has a table row but no resolved type-9 call key in this
census.

All seven type-9 rows attempt common group **84**. Its sole
descriptor, **122**, is a sphere with raw radius **150**. In the
14 bind cases, the constructor took one carrier and one
descriptor cell. A spare shape cell let the opening leaf bind
descriptor 122 under the credited actor. With no shape cell,
the same leaf returned in phase 2.

The 28 contact cases instantiate type 9 directly under normal
Saucer and complete initialization with empty stage and render
records. Every key published an opening radius of **150**
despite the differing scale operands. Against stationary Sasuke
(radius 22), offsets **0** and **171** hit, while **172** and
**173** missed. A hit removed **17 HP** and added **17** to each
damage ledger. Resolving the retained registry again did not
apply the same token twice.

**Correction to revision 1:** descriptor +4 is amount index **9**,
selecting common record `802C4838` with raw power **20**. The zero
at descriptor +6 is the first step, not an index into `802C4760`.
The original resolver reached `802C4838` before the HP writer.

All cases matched across O0, O1, and O2. The contact runs start at
the effect constructor, not Saucer's terrain callback, and stop
before the reaction tail. The carrier hit and type-5 contact area
still have separate damage paths. The lifetime replay below
checks cleanup without a recipient.

Compile [`retail_type9_bind_fixture.cpp`](../tests/host/retail_type9_bind_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type9_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-type32-roster.json \
  /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type9-roster.json
```

### Type-9 lifetime: shape returns before the carrier

The [lifetime replay](api-map/gg4e08-type9-lifetime.json)
advances each of the seven keys in the original actor-relative
bucket. Visit 1 is the initializer. The late transform and
registry passes follow each visit.

| Inlet | Published attack visits | Shape returns | Carrier and descriptor return |
| --- | ---: | ---: | ---: |
| Owner clock step 1 or 0.5 | 1–30 | 31 | 33 |
| No spare shape at opening | None | No shape allocated | 3 |
| Owner set to phase 2 before visit 2 | 1 | 2 | 3 |

In the normal expiry cases, the sphere stayed at radius **150**
and kept the same token through the last publication. At age 30,
the active callback requested shape unbind and ended visit 31 in
phase 2. On visit 32 the effect entered phase 3 while still
holding the carrier and descriptor. The owner-exit guard uses a
different unbind site and dispatches phase 2 on the same visit,
so its first post-exit sample is already phase 3.

All 28 cases (504 bucket visits) matched across O0, O1, and O2.
These are counts of callback visits at two supplied clock steps,
not a measurement of match time or pause behavior. No recipient,
HP, or native gameplay path ran.

```sh
python3 -m tools.analyze.retail_type9_lifetime \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type9-lifetime.json
```

### Type-8 trails: distance markers survive child refusal

The [type-8 replay](api-map/gg4e08-type8-trail.json) runs keys
0, 5, and 6 through the original actor-relative bucket on an
empty synthetic stage, without a copied target. The parent
uses no descriptor or attack shape. It requests a type-9 child
with its own key at initialization, then requests another when
its distance from the last request reaches the row threshold.

| Parent key | Travel per active visit | Distance threshold | Request visits (including initialization) | Spawn Z |
| ---: | ---: | ---: | --- | --- |
| 0 | 40 | 250 | 1, 8, 15 | 400, 680, 960 |
| 5, 6 | 50 | 200 | 1, 5, 9 | 400, 600, 800 |

Carrier and descriptor shortages did not change the request
points. When a carrier became available just after the first
spaced request failed, the parent did not retry immediately:
it waited for the next distance threshold. The saved spacing
point had already advanced.

Each allocated child initialized in the same bucket visit.
With one shape slot, the opening child kept it; the two later
children allocated carriers and descriptors but did not publish.
Each refused child returned those resources two visits after its
request. The published shapes belonged to the type-9 children,
not the type-8 parent.

All 12 cases (156 visits) matched across O0, O1, and O2. These
are direct constructor inlets, not installed Borg actions.
Homing, obstacle termination, parent expiry, damage from
overlapping children, and native gameplay were not tested.

```sh
python3 -m tools.analyze.retail_type8_trail \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type9-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type8-trail.json
```

### Type-76 roster: paid socket ordinals and separate exit children

The [type-76 census](api-map/gg4e08-type76-roster.json) accounts for
all six direct constructor sites. Two sites join normal action
routes; the other four test specific model constants in a separate
phase-two leaf. The selected Victory Jet `0620` record is spec 2.
That route and the other three guarded constants remain unbound
for active-form ownership and hit queues.

| Normal route | Parent row | Sockets at ordinals 0 and 1 | Opening carrier group |
| --- | ---: | --- | ---: |
| Red Attacker `0d01`, B-shot / B-close | 0 | 2, 3 | 2 |
| Orange Fighter `0d04`, X | 2 | 8, 10 | 1 |

Both normal queues contain raw powers **40 and 10**. The ordinal
selects a socket, not a different queue. The census alone does not
assign landed steps. The exit selector is also separate: after the
contact-latch or stage-probe stop branch, rows 0 and 2 request type 8/key 0;
rows 1, 3, 4, and 5 request type 9/key 1. The zero-HP and expiry
branches call a different helper, not this selector.

The [paid replay](api-map/gg4e08-type76-paid.json) ran the original
pre-callback and supplied phase one at each visit. Red Attacker
debited channel 0; Orange Fighter debited channel 2. In both, stock
was spent and the ordinal advanced even when the constructor ran
out of carriers or descriptors. Restoring a carrier after the
first refused request admitted ordinal 1, not ordinal 0. Empty
stock caused no allocation request and did not advance the cursor.

All eight cases (24 declared visits) matched across O0, O1, and O2.
The replay stops at carrier allocation; initialization, exit
execution, HP, controller timing, and native gameplay remain
unqualified for these routes.

```sh
python3 -m tools.analyze.retail_type76_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type76-roster.json

python3 -m tools.analyze.retail_type76_paid \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/gf-type76-roster.json \
  /tmp/opencode/type76-paid "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type76-paid.json
```

Compile [`retail_type76_paid_fixture.cpp`](../tests/host/retail_type76_paid_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags.

### Type-76 opening: attack and receiver shapes are separate

The [opening replay](api-map/gg4e08-type76-opening.json) carries
both paid routes through the original initializer for both ordinals.
Distinct declared socket translations verify the lookup. With one
shape slot, the **40-power** descriptor publishes a radius-30 attack
sphere, 25 units ahead of the carrier origin. With two slots, the
**10-power** descriptor publishes a radius-55 sphere at the origin
in the **receiver registry**, not the attack registry.

Stationary Sasuke at the attack sphere's center lost **35 HP** with
either one or two slots. Only the 40-power record reached the amount
routine; a duplicate token did not write again. A position inside
only the carrier's receiver sphere did not reach the amount routine.
This assigns the bounded outgoing hit, not any reaction to an
incoming attack on the carrier.

The real contact latch drove the next callback: it stopped the
carrier and requested **type 8/key 0** at the carrier origin.
The request still occurred without a free carrier cell, and both
type-76 shape cells returned in either case. The type-8 child did
not initialize in this replay.

All 24 cases matched across O0, O1, and O2. Socket poses, phase
entry, pool pressure and recipient position are declared. No terrain
exit, incoming carrier damage, live scheduling, alternate form,
whole-move damage, or native gameplay is qualified.

```sh
python3 -m tools.analyze.retail_type76_opening \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type76-paid "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type76-opening.json
```

### Type-76 incoming hits: carrier HP and the zero-HP exit

The [incoming-hit replay](api-map/gg4e08-type76-incoming.json)
uses the same normal parent rows and both socket ordinals. A
separately constructed type-9/key-4 source, credited to Sasuke,
hits the level carrier receiver while Sasuke's body stays 800
units away. This is not a Sasuke action assignment. With only the
carrier's attack shape admitted, the colocated source did not
hit it. The two-shape control 400 units away also missed.

With both carrier shapes present and the source centered on
the receiver, common record `802C4838` reached the writer with
amount **17**. The carrier had **10 HP**, so the write removed
**10**, not 17. Neither fighter's HP or damage ledger changed.
The carrier recorded the incoming token and receive flag, but
its outgoing contact latch stayed clear.

The next callback used the zero-HP helper and requested
**type 4/key 0**, not the outgoing hit's type-8 child. Both parent
shapes returned on that callback. The carrier and its descriptor
returned on the third follow-up, even if the type-4 effect
could not allocate a class-2 cell or descriptor.

All 20 cases matched across O0, O1, and O2. This replay stops the
type-4 effect at allocation; the standalone lifetime replay below
checks its update. Nonlethal hits, incoming reactions after the
writer, terrain behavior, and native gameplay remain unqualified.

```sh
python3 -m tools.analyze.retail_type76_incoming \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type76-paid "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type76-incoming.json
```

### Type-4 key 0: shared effect, no collision publication

The [type-4 census and lifetime replay](api-map/gg4e08-type4-roster.json)
accounts for 33 direct sites in 20 functions calling `8001BDA8`.
All pass literal key 0 and a `+0x20` position pointer. Revision 2
traces **13 sites** to **15 scoped action routes on nine Borgs**.
The other 20 sites remain unassigned.

The new joins pin each constructor's written type tag and update
pointer, then its exact phase-table entry:

| Normal Borgs and installed contexts | Parent | Type-4 branch |
| --- | --- | --- |
| Time Bomber `0106`, B-shot / X | Type 33, key 2 | Zero HP or expiry |
| Machine Blue `0601` and Proto Blue `0617`, B-shot | Type 52, keys 0 and 1 respectively | Zero HP or expiry |
| Blue Striker `0d00`, X | Type 74, key 0 | Zero HP or expiry |
| Red Attacker `0d01` and Violet Attacker `0d05`, X | Type 77, keys 0 and 1 respectively | Zero HP or expiry |
| Antares `0e03`, X | Type 98, keys 0 or 1 | Phase-two exit with `+0x15B` clear |

These are static routes, not new live releases. The type-52 socket
ordinal remains unbound. The zero-HP and expiry branches are not
the separate actor-contact area branches. Powered Gunman's charged
type-15 negative-selector routes and the two normal type-76 exits
from revision 1 are unchanged.

The object takes one class-2 cell and one descriptor. Counting
initialization as visit 1, it selects visual record **67**, switches
to record **23** on visit **9**, and returns both cells on visit
**41**. It never takes a shape slot or publishes collision in this
replay. Owner clock steps 1 and 0.5 gave the same visit counts.

The original initializer used the parent scale of **2** from
retained storage, not the **0.75** supplied at allocation. A later
parent change to **7** did not override the child's curves; measured
scales at initialization, the visual switch, and phase 2 were
**2**, **2.5**, and **3.125**. Marking the parent inactive before
initialization gave the same result while its storage remained
intact. Parent cell reuse was not tested.

All four cases (164 visits) matched across O0, O1, and O2. The
render records were empty stand-ins. This is key-0 lifecycle and
collision evidence, not a retail draw comparison or a claim about
every object tagged type 4. Native gameplay is unchanged.

Compile [`retail_type4_fixture.cpp`](../tests/host/retail_type4_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type4_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/type4 "$GF_RECOMP_MODULE" /tmp/opencode/gf-type4-roster.json
```

### Type-32 model-relative segments: copied aim and live gate

The [shared replay](api-map/gg4e08-type32-shared.json) runs the
original constructor and initializer for Beam Gunner `0104` key 1,
Death Head `0505` key 16, Machine Head `0511` key 19, and G-Red
`0615` key 15. None requires a shape at parent initialization.
Key 1 skips the scratch request; keys 15, 16, and 19 still emit
segments after their scratch request returns null in this replay.

The carrier copies the owner's target pointer at construction.
Changing the owner's pointer did not retarget any carrier. Moving
the original target changed the emitted direction for keys 1 and
15 when the dot gate passed. A target behind the launch axis did
not. Keys 16 and 19 stayed on the declared axis in all four tests;
their row threshold is 1 and the callback requires a larger dot.
This qualifies a copied pointer with live position sampling,
not an unconditional aim lock or a live-match aim cutoff.

At owner clock step 1, the tested emission requests occurred on
active visits **1 and 2**. At step 0.5 they occurred on **1 and 3**.
The first request bound a type-11 shape with the credited actor's
queue; the second could not allocate another carrier. It still
refreshed the endpoint that the first child read on its next update.
Closing the producer byte stopped requests and took the carrier
to phase 2.

All 16 cases matched across O0, O1, and O2. Matrices, target
positions, and the producer gate are fixture inputs. No terrain,
receiver, or damage pass ran. This does not establish wall
occlusion, paid action admission, or native behavior.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_type32_shared \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type32-shared.json
```

### Type-11 segment contact beyond a stage wall

The [contact replay](api-map/gg4e08-type32-contact.json) follows the
four model-relative examples above into the original class-4 pass.
With no target correction, a type-11 child publishes its near
sphere first, then sweeps to the refreshed far endpoint. Its
narrow radius comes from the shape scale at creation, not the
enclosing broad-phase radius. The stationary Sasuke body hits
one unit inside the sum of narrow and body radii, and misses
one unit outside.

A separate original terrain query hits the synthetic stage
triangle at `z=1000`. With the triangle installed, the segment's
endpoints and HP outcomes match the empty-stage cases: the
on-line receiver beyond the triangle takes the hit and the
off-line receiver still misses.

| Source move | First segment key | HP removed in either hit case |
| --- | ---: | ---: |
| Beam Gunner `0104` X | 10 | 2 |
| Death Head `0505` X | 1 | 3 |
| Machine Head `0511` X | 1 | 1 |
| G-Red `0615` charged B | 27 | 1 |

Only the segment gets the contact latch; the fighter gets damage
credit. The same token cannot hit again. The next segment update
unlinks the shape; the following one returns the segment while
the type-32 carrier stays live.

All 16 cases matched across O0, O1, and O2. This tests one
declared stage triangle and a stationary body, not prop handling,
live aim timing, whole-move damage, or native gameplay.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_type32_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type32-contact.json
```

### Type-11 segment stream under pool pressure

The [stream replay](api-map/gg4e08-type32-stream.json) runs the
original actor-relative bucket for the carrier and its attached
type-11 children. The producer gate is open for six unit-clock
visits and closes before visit **7**. The stationary body at
`z=1000` is beyond each opening sphere but on the tested sweeps.
The body occupies its own slot, separate from the attacker
shape capacity in the table.

| Spare segment cells | Attacker shape cells | Visits that hit |
| ---: | ---: | --- |
| 1 | 1 | 2, 6 |
| 3 | 3 | 2, 3, 4, 6, 7 |
| 4 | 1 | 2, 5 |
| 4 | 2 | 2, 3, 5, 6 |
| 4 | 3 | 2, 3, 4, 5, 6, 7 |

New segments allocate and attempt their first bind before older
segments return their slots that visit. With three segment cells,
visit 4 refuses allocation even though a cell frees later that
visit. With two shape cells, visit 3 allocates a segment but
refuses its bind before the old shape returns. Neither failure
becomes a retry.

Where both a near sphere and a sweep register, the new near
sphere appears first. Only the sweep reaches this receiver.
Fresh tokens land on distinct visits; replaying each token does
not write HP twice. Closing the parent gate stops new requests
but does not cancel a segment already in flight: the ample-pool
case lands token **6** on visit **7**.

All 20 cases (140 traced visits) matched across O0, O1, and O2.
For the four tested pilots, per-hit loss still matches the contact
replay. This does not qualify re-hit cadence with live recipient
updates, whole-move damage, or native gameplay.

```sh
python3 -m tools.analyze.retail_type32_stream \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type32-stream.json
```

### Type-11 roster census: six parent callbacks

The [type-11 census](api-map/gg4e08-type11-roster.json) resolves
the key source at all **six** direct calls to `80139A6C`.
It records **21 static action candidates across 16 normal
Borgs**, including the existing type-32 segment routes.

| Parent factory | Segment call | Selector scope |
| --- | --- | --- |
| `800E19A8` | `800E20C0` | Type-32 key row cached at `+0x14C` |
| `800EC1F4` | `800EC75C` | Type-71 key 0, child group 2 |
| `8018EEA4` | `8018F384` | Type-55 key 0, child group 8 |
| `801DEB68` | `801DF2B0` | Positive-mode type-32 rows only; Saucer key 8 excluded |
| `801F2BF8` | `801F33A4` | Indexed `+0x13` rows 0–7, all child group 1 |
| `801F3784` | `801F3E80` | Indexed `+0x13` rows 0–7, all child group 2 |

Ultimate Cannon `0c04` requests the type-71 carrier from both
reviewed charged-X entry arms. Its normal group-2 descriptor
contains **raw power 5000**. That is not an HP measurement; the
native beam's authored damage, cost, timing, and geometry remain
unchanged. `0704`'s separate type-55 route starts on the scoped
charged-X cue and selects a four-descriptor normal group 8.

For `0e00` and `0e05`, ordinary X remaps the actor row, while the
reviewed charged-X arm uses ordered row pairs whose negative
bytes suppress individual requests. Both reach the same parent
factory and group 1. `0e03`'s paid B route instead uses its own
direction-selected rows and group 2. The last two factories do
not establish a numeric parent type, and zero rows outside the
reviewed actor inlet are not admitted.

These joins resolve a segment request and a normal queue, not
shape admission, contact, active timing, or whole-move damage.

```sh
python3 -m tools.analyze.retail_type11_roster \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  docs/api-map/gg4e08-code-atlas.json docs/api-map/gg4e08-standalone-installers.json \
  /tmp/opencode/gf-type11-roster.json
```

### Ultimate Cannon type-71 segment: amount versus HP

The [contact replay](api-map/gg4e08-type71-contact.json) starts the
original type-71/key-0 carrier directly. It passes through the
real initializer with no effect scratch, then drives the owner
byte at `+0x6EA`: zero stays in warmup, one enters emission, and
two in the emitting callback sets phase 2 **but still issues that
visit's segment request**. The test supplies one segment cell;
the existing child can read the refreshed far point even without
a slot for a second child.

The type-11 child binds normal group 2. On the first tested
sweep, its raw radius 2000 is scaled to about **133.33**. The
in-line Sasuke body hits; a body outside the combined radii
misses. Missing either the segment cell or the shape cell stops
the path before any HP test.

| Boundary | Accepted overlap |
| --- | ---: |
| Raw power in `802FC380` | 5000 |
| Amount passed to original HP writer | 4307 |
| Receiver HP | 180 → 0 |
| Actual HP removed | 180 |
| Credited / received damage ledgers | +4307 each |

The same token does not write again. The write clips HP to zero
but does not clip the measured ledgers to the receiver's remaining
HP. The replay finishes the HP writer, not KO scheduling. All five
cases matched across O0, O1, and O2. Actor launch timing, debit
policy, live-match damage cadence, and native gameplay remain
outside this result.

```sh
python3 -m tools.analyze.retail_type71_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type32-bind "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type71-contact.json
```

### Type-55 segment: partial shapes and a shared hit token

The [type-55 replay](api-map/gg4e08-type55-segment.json) starts
`0704`'s key-0 carrier directly. With no spare segment cell,
it warms up for **10** callbacks, requests group 8 on visits
**11–69** (59 requests), then enters phase 2 on visit **70**.
Owner clock steps 1 and 0.5 produced the same counts in these
controls. These are callback visits, not game frames.

With a spare segment cell, its four-descriptor group binds in
order **13, 28, 29, 30** until the shape pool is exhausted.
The registry lists the admitted shapes in reverse. Additional
slots supplied before the next segment update do not add the
missing descriptors or retry an empty bind.

The four radius-30 spheres sweep at vertical offsets **30, 90,
150, and 210**. The upper receiver is hit only with the fourth
shape admitted. A receiver between the two lowest spheres
overlaps both, but the original resolver removes **4 HP** once
from the group-8 record (raw power 10). Re-resolving the same
registry refuses the shared segment token without another
HP or ledger write.

All nine cases matched across O0, O1, and O2. The owner pose is
declared and the late transform stops at the renderer write.
The replay does not qualify paid action entry, live hit cadence,
multiple recipients, whole-move damage, or native gameplay.

Compile [`retail_type55_segment_fixture.cpp`](../tests/host/retail_type55_segment_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_type55_segment \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/type55-segment "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-type55-segment.json
```

### Direction-row sweeps: floor area before the sibling segment

The [sweep replay](api-map/gg4e08-sweep-area-routes.json) runs
the original `801F2BF8` parent at row 0 for `0e00`/`0e05` and
`801F3784` at row 2 for `0e03`. With the declared socket poses,
the floor probe runs on visit **35** for the first family and
**34** for the second, counting the initializer as visit 1.

The source clips the terrain probe at `z=6000`. A real crossing
of the synthetic floor requests type-5 key **26** at the
intersection. The sibling type-11 request still uses its
untrimmed endpoints, and clearing the floor or changing pool
pressure does not change them. Those siblings bind the normal
credited group **1** for `0e00`/`0e05` or **2** for `0e03`.

| Inlet on crossing visit | Area | Segment |
| --- | --- | --- |
| Clear stage | No request | Allocated and bound |
| Floor, two cells and two descriptors | Allocated first | Allocated second and bound |
| Floor, one cell and two descriptors | Gets the only cell | Still requests, cannot allocate |
| Floor, two cells and no descriptors | Requests, cannot allocate | Allocated and bound |

The type-5 census now records six scoped action routes on these
three Borgs. These are later floor requests, not direct casts;
Roach's separate placed-carrier route still uses its own
predecessor proof for the same key.

All 12 cases matched across O0, O1, and O2. Parent constructors
and socket poses are declared inputs. The replay stops before
area initialization or segment contact, so neither damage path
or native gameplay is qualified.

Compile [`retail_sweep_area_routes_fixture.cpp`](../tests/host/retail_sweep_area_routes_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags:

```sh
python3 -m tools.analyze.retail_sweep_area_routes \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/sweep-area "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-sweep-area-routes.json
```

### Floor-sweep siblings: shape priority and separate HP

The [follow-up replay](api-map/gg4e08-sweep-area-followup.json)
continues the saved floor crossing through the original bucket
visitor. The floor area allocates its carrier first, but the
segment is inserted before it in the update list. The segment
therefore attempts its shape first.

| Spare carrier cells | Attacker shape cells | Shapes bound | HP removed on next visit |
| ---: | ---: | --- | ---: |
| 2 | 0 | None | 0 |
| 2 | 1 | Segment only | 26 |
| 2 | 2 | Segment, then area | 43 |
| 1 | 1 | Area only | 17 |

The stationary receiver's center is 22 units above the saved
floor point. The area binds there at radius **3.1**, but does not
enter the attack registry until it grows to **34.1** on the next
visit. With both shapes, that registry lists the area first.
Successive resolutions against it write **17 HP** for the area
using token 1 and **26 HP** for the segment using token 2.
Resolving again writes nothing. The area uses common record
`802C4778`; the segment uses its own credited actor record.

All 12 cases matched across O0, O1, and O2. Each accepted hit
finishes the original HP writer, then the resolver is entered
again on the retained registry. This is not a continuous
pair-pass tail, live hit-reaction schedule, or whole-move
damage measurement. Native gameplay is unchanged.

Use the same fixture executable as above:

```sh
python3 -m tools.analyze.retail_sweep_area_followup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/sweep-area "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-sweep-area-followup.json
```

### Ordinary X: installed program, VM cue, and paid bomb release

The [X-cue replay](api-map/gg4e08-bomb-x-cue.json) starts at the original
ordinary-X handler with state 2, substate 0 declared. The installed class
requests local program group 4. Actor flag `+0x5E0 & 0x40` selects choice
0 or 1; both choices clear a stale cue at entry. No positive cue is
supplied by the fixture.

| Normal owner | Positive cue, both choices | Factory key if paid |
| --- | ---: | ---: |
| Normal Ninja | Phase-one visit 21 | 0 |
| Double Ninja, clone flag clear | Phase-one visit 21 | 1 |
| Sasuke | Phase-one visit 21 | 3 |
| Alpha II | Phase-one visit 22 | 5 |

On that visit the original VM writes `+0x1CEF = 1` and the **same
handler visit** attempts the channel-2 debit. Empty stock still
advances the phase but never reaches the factory. With stock and no
carrier cell, the factory refuses and the debit remains. Masking the
already-started upper lane leaves its cursor at the first wait through
24 visits: no positive cue, debit, or factory call.

The paid constructors use a later supplied logical-key-11 matrix,
not the matrix present at program entry. All 32 cases matched across
O0, O1 and O2. Movement inhibition, unit VM time and the matrices are
declared inputs. The visit counts are not native release frames, and
this does not qualify live controls, pose evaluation, the clone-active
branch, or target-dependent launch. No native packages changed.

```sh
python3 -m tools.analyze.retail_bomb_x_cue \
  "$GF_RETAIL_ROOT/sys/main.dol" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-x-cue.json
```

### Ordinary X bombs: copied aim, live gate, and gravity refit

The [aim replay](api-map/gg4e08-bomb-aim.json) checks keys 0, 1, 3
and 5 for the same four normal owners. It declares the selected
target references, lets the original refresh cache the target point,
and then runs the paid release and launch. Three inputs are separate:

- **At release**, the factory copies the aim point and both references.
  Overwriting the caster's point after release does not turn the bomb.
- **At launch**, the caster's current `+0xC8` reference gates the
  target solve. That solve uses the *copied* point and the *later*
  logical-key-11 socket. Removing the gate produces body-heading
  launch even if the carrier still has tracking. Adding the gate
  after release enables aimed launch without supplying a tracking
  reference. The measured speed is 40; the high-point case reaches
  the 0.8-radian upward cap.
- **In flight**, a separate validity reference can clear tracking.
  Restoring it did not reacquire tracking through visit four. With
  valid tracking, the fourth visit can refit gravity from the
  tracked actor's current point without changing horizontal heading.
  Moving that point before the fourth visit changed gravity from
  the initial 0.3 to 0.15 in the tested case.

All 40 cases matched across O0, O1 and O2. The replay uses declared
target selection and socket matrices and observes four active
visits, not a verified intercept or live lock-on scheduler. It
does not bind a native launch rule or a retail move.

```sh
python3 -m tools.analyze.retail_bomb_aim \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-aim.json
```

### Type-15 bomb requests under pool pressure

The [bomb release receipt](api-map/gg4e08-bomb-release.json) runs
Powered Gunman's original state split at `8016711C`, after the
cue and movement producers. On state 3 it observes **all four**
factory calls in order **8, 9, 6, 7**, whether current stock is one
or zero. In state 2 it sees the ordinary debit instead. With stock
available, that branch reaches `8016D584` and does not request a
type-15 bomb before the cut.

| State-3 capacity | Factory requests | Published in request order | Active list, head to tail |
| --- | --- | --- | --- |
| Four carriers and descriptors | `8, 9, 6, 7` | `8, 9, 6, 7` | `7, 6, 9, 8` |
| Capacity for two in either pool | `8, 9, 6, 7` | `8, 9` | `9, 8` |
| Either pool empty | `8, 9, 6, 7` | None | Empty |

The ordinary Ninja and Alpha II paid leaves are separate
controls. With Double Ninja's extra byte clear, one debit
requests key 1. With it set, that same debit requests keys 1
and 2. A one-descriptor pool accepts the first and does not
refund the round when the second fails. Sasuke likewise keeps a
last-round debit on empty-carrier refusal. Offering Powered
Gunman's key 8 to Sasuke directly consumes neither pool.

All 16 transactions and the wrong-parent control matched across
O0, O1 and O2. The factory reads declared rigid sockets and the
original lists; the fixture runs no later list visit, shape bind,
bomb impact, or effect. It does not qualify the upstream charged-X
cost or cue schedule. No native package changes.

Compile [`retail_bomb_release_fixture.cpp`](../tests/host/retail_bomb_release_fixture.cpp)
with the [phase fixture](#shared-action-gate) flags, then run:

```sh
python3 -m tools.analyze.retail_bomb_release \
  "$GF_RETAIL_ROOT/sys/main.dol" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-release.json
```

### Type-15 first visit: shape priority and registration

The [first-bind receipt](api-map/gg4e08-bomb-first-bind.json) starts
from the verified release paths, then runs the original bucket visitor
and attack registration passes. It uses the exact normal AFS hit
blocks for Powered Gunman and Sasuke.

| Powered Gunman capacity | Published, in request order | Shapes bound, in visit order | Attack registry order |
| --- | --- | --- | --- |
| Four carriers, four descriptors, two shapes | `8, 9, 6, 7` | `7, 6` | `6, 7` |
| Room for two carriers or descriptors, one shape | `8, 9` | `9` | `9` |
| Four carriers, four descriptors, four shapes | `8, 9, 6, 7` | `7, 6, 9, 8` | `8, 9, 6, 7` |

A scarce carrier or descriptor pool favors the earliest **requests**.
A scarce shape pool favors the newest **published carriers** instead.
Each accepted shape is also prepended, so the registry order is not
the order that decided which bombs got shapes.

With no shape cells at the first visit, both pilots enter phase 2
without a shape. Supplying a free cell before visit two does not cause
a retry: the carriers enter phase 3, then return their carrier and
descriptor cells on visit three. Sasuke's paid release keeps its debit.
The registered shapes identify Powered Gunman's group 15, descriptor 8,
raw power 20, and Sasuke's group 1, descriptor 1, raw power 10. These
are opening records, not verified damage amounts or blast effects.

All eight cases matched across O0, O1, and O2. The fixture declares
an empty stage and unavailable visual/effect
resources; it does not run contact, HP writes, impact effects or live
battle scheduling. No native package changes.

Use the same fixture binary as above:

```sh
python3 -m tools.analyze.retail_bomb_first_bind \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-first-bind.json
```

### Type-15 direct contact and follow-up allocation

The [bomb contact receipt](api-map/gg4e08-bomb-contact.json) joins
two exact opening records to the original pair loop and HP writer.
The receiver is a normal Sasuke with 180 HP and one original body
descriptor at a declared pose. A miss or seeded duplicate token
leaves the bomb flying and produces neither an HP write nor a
follow-up request.

| Bomb key and owner | Opening power → HP removed | Child requested on the next visit | Pool entries consumed when the child publishes |
| --- | ---: | --- | --- |
| Powered Gunman key 8 (only one carrier available at charged release) | 20 → 17 | Class 2, type 4, key 0, bucket 25 | One object and one descriptor |
| Sasuke key 3 (ordinary paid X) | 10 → 8 | Class 3, type 5, key 0, bucket 9 | One object and two descriptors |

Accepted overlap records `0x10` on the parent. The next bomb visit
requests the child at the parent's position, retaining separate
immediate-parent and credited-actor links. The shape pass unlinks
the opening shape. If the child cell is unavailable or there are
too few descriptors, the request publishes nothing. Direct damage,
stock, and retirement are unchanged: the parent returns its carrier
and descriptor on the third visit after the hit.

All ten cases matched across O0, O1, and O2. The replay stops before
Sasuke's same-bucket child callback; it never visits Gunman's child
bucket. This verifies allocation, not child shape binding, blast
damage, terrain impact, or live battle timing. Native gameplay is
unchanged.

```sh
python3 -m tools.analyze.retail_bomb_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-contact.json
```

### Sasuke's type-5 area: growth and a second hit

The [area replay](api-map/gg4e08-bomb-area.json) follows Sasuke's
type-15 key-3 bomb into its type-5 key-0 child. The child binds
**group 3, descriptor 4** from `cmn_data.pzz` block 0. This is the
scene's common collision bank, not Sasuke's normal attack bank.
The common reaction record is `802C4778`, raw power 20.

In the unit-scale fixture, the initial **3.1-unit** sphere binds
but fails the original scale gate, so it is absent from the
attack registry. After one growth visit it registers at **34.1**
units, then reaches **387.5** before unlinking. The same receiver
goes from **180 → 172 → 155 HP**: 8 from the direct hit using token
1, then 17 from the area using token 2. Two later checks of token
2 do not write HP again, including one after the original bomb
has retired.

Counted after area initialization, the successful shape unlinks
on visit 17, and the area returns its carrier and two descriptors
on visit 50. If no shape cell is free at initialization, the
area neither requests its cue nor retries when a cell becomes
free. It returns its resources on visit 2, leaving the direct
hit and ammo debit intact.

Both cases matched across O0, O1, and O2. The successful replay
cuts at the sound request, then runs separate bucket and shape
passes. It does not establish live frame timing, terrain-triggered
areas, other owners' area damage, or audio/visual playback. No
native gameplay changes.
The replay initializes the area separately after removing the opening
shape. It does not imply early shape reuse in the original bucket.

```sh
python3 -m tools.analyze.retail_bomb_area \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-area.json
```

### Ordinary Ninja actor hits: unlink request versus slot return

The [same-pass replay](api-map/gg4e08-bomb-actor-area.json) runs Normal
Ninja's key 0 and Sasuke's key 3 through a direct hit, then leaves the
area in the original bucket pass. Both bombs remove 8 HP. Before the
area tries to bind, the parent has requested unlink, but its attack
shape is still linked and its slot is still occupied. Only the
separate class-4 pass returns that slot.

| Spare shape slots when the area binds | Result | Receiver HP after two growth visits |
| ---: | --- | ---: |
| 0 | Bind refuses; no cue and no retry after cleanup | 172 |
| 1 | Area binds; first growth visit removes 17 more HP | 155 |

Actor and floor impacts therefore both need a spare slot at area
initialization. They differ in when the parent is removed: the
actor hit unlinks in the impact visit's shape pass; the floor hit
keeps the shape registered until the following visit. The optional
[native shape budget](borg-gameplay-api.md#static-stage-impacts)
models the allocation order for authored areas, not the original
pool, source body shapes, or continued contact by that parent.

All four cases matched across O0, O1 and O2. No native packages
or gameplay changed. The fixture uses a declared fixed receiver
and stops at the sound request rather than playing it.

```sh
python3 -m tools.analyze.retail_bomb_actor_area \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-actor-area.json
```

### Ordinary Ninja bombs: floor response and same-pass area bind

The [floor replay](api-map/gg4e08-bomb-floor.json) runs Normal Ninja's
key 0 and Sasuke's key 3 from the original paid X leaves, with
declared sockets, no target and a synthetic collision grid. Both
cross the `y=25` floor on visit 35. The original triangle query
corrects the proposed point `(165, 16.25, 1684.49)` to
`(165, 25, 1651.79)`. The type-5 key-0 request uses that
corrected point. Shifting the triangle off the path exercises the
same geometry query but keeps the bomb flying, as does the empty
grid. The separate stage-bounds exit unlinks without an area request.

Unlike the actor-contact route, the floor route leaves the
parent's attack shape registered until visit 36; the parent
returns its carrier and descriptor on visit 37. The area can
initialize in the **same** bucket pass as impact, while the
parent still holds its shape slot:

- With no spare shape slot, the area refuses the bind. It does
  not retry after the parent frees a slot on visit 36.
- With one spare slot, the area binds on visit 35, then enters
  the attack registry at radius 34.1 on visit 36.

All 14 cases matched across O0, O1 and O2. This checks the real
segment/triangle query and the pool handoff, not live Stage
geometry, actor HP on the terrain branch, or target-dependent
aim. The portable Battle Test is unchanged.

```sh
python3 -m tools.analyze.retail_bomb_floor \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-floor.json
```

### Ordinary Ninja floor blasts: growth timing and HP

The [floor-contact replay](api-map/gg4e08-bomb-floor-contact.json)
follows both verified floor crossings through area damage. A
normal Sasuke body sphere (radius 22, 180 HP) is placed at a fixed
horizontal offset from the corrected crossing after the flight
has ended. The still-registered opening bomb misses that body
in all six cases.

| Shape pool and offset | HP after visit 36 | HP after visit 37 |
| --- | ---: | ---: |
| No spare shape, 56 units | 180 | 180 |
| Spare shape, 56 units | 163 | 163 |
| Spare shape, 57 units | 180 | 163 |

With a spare cell, the registered area radius is **34.1** on visit
36 and **65.1** on visit 37. The first radius plus the receiver's
22-unit radius separates the 56- and 57-unit cases. Both owners
use the common amount record `802C4778`: the area takes 17 HP
once, writes token 2 without a prior parent hit, and credits the
original caster. Duplicate checks leave HP and stock unchanged.

The six cases matched across O0, O1 and O2. They verify the
floor branch through HP on this fixture, not moving receivers,
multi-recipient order, live Stage scheduling or native timing.

```sh
python3 -m tools.analyze.retail_bomb_floor_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-bomb-release "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-bomb-floor-contact.json
```

### Worm paid release, refunds and contact follow-up

The [Worm contact receipt](api-map/gg4e08-worm-contact.json)
enters the original paid dispatch `80119848` with two rounds.
The model branch, debit, allocation, shape bind, and Sasuke
body-9 contact all run in the original code. The fixture does not
run the upstream B cue or the live Scene.

| Borg | Carrier | Empty carrier or shape pool | Opening raw power → damage |
| --- | --- | --- | --- |
| Alien Worm | Type 49, key 0 | Refunds the debit | `0 → 0` |
| Venom Worm | Type 94, key 0 | Keeps the debit | `30 → 26` |
| Claw Worm | Type 49, key 1 | Refunds the debit | `0 → 0` |
| Poison Worm | Type 94, key 2 | Keeps the debit | `15 → 13` |

The two type-49 openings set `0x10`, record token 1, and reach the
HP writer, but remove no HP. On the next isolated visit the
carrier retains the struck actor and unlinks the first shape.
On visit 2 the same carrier binds **group 7 / descriptor 10**
and registers token 2. With the same coincident receiver and
its token history intact, the second original contact deals
**1 HP** for each Worm, using raw power 2 for Alien and 1 for
Claw. Neither carrier spends another round. The HP writer
returns without resuming its caller on either contact.

All 16 cases and both follow-ups matched across O0, O1 and O2.
The fixture supplies rigid poses, unit scales, ordinary damage
inputs, an empty stage and no class-2 effect capacity. It does
not qualify full tether movement, later callbacks, poison effects,
or live timing. Native zero-power opening routes remain unbound:
binding the follow-up power to the opening would change the move.

```sh
python3 -m tools.analyze.retail_worm_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-worm-contact.json
```

### From shape publication to the amount call

The [shape sweep receipt](api-map/gg4e08-shape-sweep.json) carries the
allocated Sasuke close-B pair into the original class-4 pass `80089AEC`.
It also lets the original body allocator create one receiver sphere
from Sasuke's body descriptor 9. The receiver's scratch body list is
narrowed to that descriptor, and both rigid poses and the attack cursor
are supplied. The fixture does not seed either registry.

At cursor **18** the pass registers only the receiver. At **19** it
transforms and registers the attack, unless the owner's bit for
matrix slot 7 is clear. The source attack and receiver radii are
**60** and **22**. The original pair loop accepted distances **81**
and **82** (exact tangency) and rejected **83**. At 81, clearing the
attack's matrix mask, setting the receiver's relation inhibit, or
setting receiver `+0x1DA` bit `0x02` each kept the pair from the
narrow phase. The latter two controls were applied after
publication; `+0x1DA` rejects the pair before the relation helper.

For both accepted fixtures, the unmodified pair loop reached
`8002F108 → 8003CD5C` with the attack record `802D4190` and the
expected attack and body actors. The fixture stops before computing
an amount or writing HP. All six cases produced the same report on
O0, O1 and O2. The cursor values are not battle frames, and the
singleton comparison does not qualify full body geometry, Machine
Red's projectile update, guard, or other receiver types.

Use the same binary and qualified inputs as the transaction fixture:

```sh
python3 -m tools.analyze.retail_shape_sweep \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-shape-sweep.json
```

### From registered contact to HP

The [contact-to-HP receipt](api-map/gg4e08-contact-hp.json) extends the
same Sasuke pair through the original amount routine and HP writer.
Both fighters use the exact normal actor spec and level-one HP cap.
Rank, relative scales, force mirrors, controller source and team
settings are declared inputs, not outputs from a running match.
The fixture stops at the HP writer, then executes that same call
with its original arguments, stack and return address.

| Scoped case | Requested amount | Receiver HP | Credit and receive ledgers |
| --- | ---: | ---: | ---: |
| Overlap or exact tangency, settings 0 | 35 | `180 → 145` | 35 |
| Miss or any of the three publication/receiver gates | No call | `180 → 180` | 0 |
| Overlap with scene HP protection | 35 | `180 → 180` | 0 |
| Receiver starts at 1 HP | 34 | `1 → 0` | 34 |
| Settings 7, receiver controller source 0 | 35 | `180 → 145` | 35 |
| Settings 7, receiver controller source 1 | 40 | `180 → 140` | 40 |

The raw attack row says **40**. That is not necessarily the computed
amount or the HP actually removed. The low-HP clamp control
records 34 in both ledgers with only 1 HP removed. Zero HP is the
writer's return condition, not a test of subsequent KO scheduling.

In the last two controls, only receiver `+0x3E6` changes. The receiver
remains on team 1, both team settings stay 7, and the same contact is
accepted. The original uses that controller-source byte to select
the damage table bank (receiver class factor **0.92** versus **1.04**).
A caller can now supply a third group to native `--package-damage-indices`
to select per-actor banks independently of teams. The asset-free native
fixture reproduces **35** and **40** with the same teams, recipient, and
raw power. Omission preserves the older team-keyed selection. This does
not infer live controller source or admit Sasuke's original melee move.

All ten cases produced the same report on O0, O1 and O2. This does not
exercise the rest of the reaction loop, live rank/force generation, or
other attack and receiver families.

```sh
python3 -m tools.analyze.retail_contact_hp \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-paid-release-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-contact-hp.json
```

### Original damage setup writers

The [damage setup receipt](api-map/gg4e08-damage-setup.json) runs the
original settings writer, the ordinary constructor's controller
selection slice, and the rank initializer, using declared Scene,
mode and slot inputs.

- `80006ABC` in mode 1 writes `bias & 31` and `(31 - bias) & 31`
  to the first two cells, leaving the other two alone. Mode 2
  writes four `7`s. The tested modes 0, 3 and 255 do not write.
- `8005438C` tests the Mode input mask against the actor's assigned
  slot bit. An intersection writes bank and input mode 0; otherwise
  the slice writes 1 to both. It does not change the actor's team.
- The rank initialization slice copies `Scene[62 + slot]` to the
  actor. The byte is copied without a clamp. Values outside the
  table were tested only at the writer, never fed into damage.

Keeping team 0 attacking team 1 with the exact same Sasuke attack
record, the joined original writers produced these results:

| Declared setup | Observed settings / ranks / banks | Amount |
| --- | --- | ---: |
| Mode 2, both slots in the input mask | `7,7:0,0:0,0` | 35 |
| Mode 2, only the attacker in the mask | `7,7:0,0:0,1` | 40 |
| Same mask, attacker rank 3 | `7,7:3,0:0,1` | 47 |
| Mode 1, bias 0, rank 0, same mask | `0,31:0,0:0,1` | 79 |

The asset-free native CLI fixture reproduces these amounts with
explicit rows and authored contact geometry. No native runtime
assignment rules changed. O0, O1 and O2 produced identical reports
for 139 writer checks and all four joined cases. The test doesn't establish who
produces the live mask or ranks, run the separate special
constructors, schedule a hit, or write HP.

Compile [`retail_damage_setup_fixture.cpp`](../tests/host/retail_damage_setup_fixture.cpp)
with the [phase fixture](#shared-action-gate) build flags, then run:

```sh
python3 -m tools.analyze.retail_damage_setup \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/gf-source-damage-setup-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-damage-setup.json
```

### Producers of the source scene inputs

The [scene-input receipt](api-map/gg4e08-scene-damage-inputs.json)
goes one step earlier than the setup writers, on three original
paths:

- The four-slot automatic setup `80018494` runs to completion
  using the original RNG from a fresh declared seed. It writes
  Mode state 2 and **input mask 0**, but the resulting Scene
  **active mask is `0x0F`** with count 4. The settings writer
  supplies 7, and the Scene rank bytes are zero. Passing those
  outputs to the ordinary actor slices yields bank 1 and rank 0
  on both teams. `damage-indices=7,7:0,0,0,0:1,1,1,1` expresses
  that damage selection for a separately authored four-fighter
  preset; it does not reproduce the original lineup or match.
- The admitted-slot slice at `80173680` uses a declared port map
  and tests the mapped port's `0x40` status bit. When clear, it
  adds the slot to the **Scene active mask**, increments the
  count, and writes **rank 3**. A blocked slot leaves those fields
  alone. Neither path rewrites the **Mode input mask**. These
  checks stop before the next random draw.
- The port helper `8019052C` scans four declared port words for
  the first requested-bit match excluding the current port.
  It ORs that port into the Mode input mask, then counts the
  low four bits. For example, selecting port 1 with prior mask
  `0x01` produces `0x03` and count 2. The ordinary source bank
  slice then selects bank 0 for slots 0 and 1, and bank 1 for
  slots 2 and 3, regardless of their team labels.

The receipt matched across O0, O1 and O2. It does not identify
hardware polling, front-end mode transitions, or every rank
producer. Native presets remain explicit; no live policy or
automatic bank assignment was added.

Compile [`retail_scene_damage_inputs_fixture.cpp`](../tests/host/retail_scene_damage_inputs_fixture.cpp)
with the [phase fixture](#shared-action-gate) build flags, then run:

```sh
python3 -m tools.analyze.retail_scene_damage_inputs \
  "$GF_RETAIL_ROOT/sys/main.dol" \
  /tmp/opencode/gf-scene-damage-inputs "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-scene-damage-inputs.json
```

### Processed pad to menu enrollment

The [menu-input receipt](api-map/gg4e08-menu-port-input.json)
joins the processed-pad buffer at `803C727C` (four 32-byte
records) to the original menu update `80190038`. The update calls
`8016E694` to transform the packet's button word, gate it by the
status byte at `+21`, and write button edges against the previous
menu-held word. The battle input consumer reads the same buffer;
it does not use these per-menu edge records.

- In menu branch 2, the update clears the current port's edge
  word and collects the other ports' edges. A held `0x100` does
  not produce a fresh `0x100` edge. Status zero clears the held
  word; both `1` and `255` took the nonzero branch in the fixture.
- Of the tested menu edge bits, `0x200` takes precedence over
  `0x100`, which takes precedence over `0x80`. The `0x200` path
  records a separate port without enrolling it. The other two
  paths call `8019052C` with their respective bits; the first
  matching port in scan order wins.
- Menu branch 1 reads only the current port. The same `0x100`
  and `0x80` edges advance the menu step without updating the
  input mask. The branch selector is not battle Mode state.
- With prior mask `0x01`, enrolling port 1 produces mask `0x03`,
  count 2, and banks `[0, 0, 1, 1]` for four declared ordinary
  actors on teams `[0, 1, 0, 1]`. Re-selecting a port whose bit
  was already set does not increase the count.

All 13 cases matched across O0, O1 and O2. They start from
declared processed packets and menu history and stop before
audio/transition work, or return without it. No hardware polling,
full menu transition, actual actor scheduling, or native runtime
assignment is qualified by this test.

Compile [`retail_menu_port_input_fixture.cpp`](../tests/host/retail_menu_port_input_fixture.cpp)
with the [phase fixture](#shared-action-gate) build flags, then run:

```sh
python3 -m tools.analyze.retail_menu_port_input \
  "$GF_RETAIL_ROOT/sys/main.dol" \
  /tmp/opencode/gf-menu-port-input "$GF_RECOMP_MODULE" \
  /tmp/opencode/gf-menu-port-input.json
```

Generate the metadata locally using the qualified AFS as well as the
atlas inputs. Compile the fixture in place of the phase fixture in the
command below; it takes the same DOL and recomp-module arguments.

```sh
python3 -m tools.analyze.retail_action_input \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  "$GF_CATALOG" "$GF_SYMBOLS" /tmp/opencode/gf-action-input.json
```

## Shared action gate

The [phase-gate map](api-map/gg4e08-action-phase-gate.json) isolates
`80066838` across **250 direct call sites in 249 functions**. It compares
horizontal distance against an actor-scaled threshold. The old notes
reversed its return value: for finite inputs it returns `0` beyond the
threshold and `1` at or below it. A zero actor counter takes priority and
returns `-1`; a separate actor flag can force `1`. Callers test four
different conditions: `> 0` (165), `<= 0` (51), `== 0` (32) and `!= 0` (2).
These branches cannot all be modeled as one Boolean phase delay.

The original helper passed ten synthetic actor inputs on each of the
local unmodified O0, O1 and O2 recomp modules, covering equality, scale,
vertical projection, both early exits, and their precedence. An exploratory live battle run
loaded the read-only hook but captured no call to this helper, so there
is no live phase/tick claim. To repeat the bounded helper check:

```sh
python3 -m tools.analyze.retail_action_phase_gate \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_SYMBOLS" /tmp/opencode/gf-phase-gate.json

c++ -std=c++20 -O2 -Wall -Wextra -Werror \
  -I "$GF_RECOMP_HEADERS/GXRuntime/include" \
  -I "$GF_RECOMP_HEADERS/Source/Core/Core/PowerPC/StaticRecomp" \
  tests/host/retail_action_phase_gate_fixture.cpp -ldl \
  -o /tmp/opencode/gf-phase-gate-fixture
/tmp/opencode/gf-phase-gate-fixture "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RECOMP_MODULE"
```

`GF_RECOMP_HEADERS` points to the local ModernGekko `vendor/dolphin`
tree; `GF_RECOMP_MODULE` is a trusted local unmodified module. The fixture
executes one entry with a dispatch limit and rejects external IO, fallback
and guest exceptions. No retail module is a dependency of the native build.

## Generate locally

```sh
python3 -m tools.analyze.retail_code_atlas \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_CATALOG" "$GF_SYMBOLS" \
  /tmp/opencode/gg4e08-code-atlas.json --db "$GF_DECOMP_DB"
```

Use the qualified GG4E08 DOL and GFBC catalog. `GF_SYMBOLS` is the local
matching project's analysis `symbols.txt`; `GF_DECOMP_DB` is an optional
local SQLite snapshot. Inputs are read-only, revisions and sizes are
checked, and the command refuses an existing output. The symbol input is
identified by digest; omitting the database omits match labels. No retail
executables, assets, instruction bytes, generated or matching source, or
private function names are in the atlas.

## Remaining verification

Use the original actor/action and collision anchors for replay comparisons
before turning these routes into portable behavior. The immediate questions
are which contexts and first payloads fire, whether a move is canceled or
just held on a pose, and when the actor can move or act again. Later phases,
actor-local slowdown and reaction locks remain unqualified. This atlas does
not change native controller timing, collision, or damage.
