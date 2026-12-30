# Gotcha Force native port: recovery and delivery plan

**Baseline:** `08cd0f5`, GG4E08 (NTSC-U), Linux reference host.
For current battle priorities, use the [battle implementation plan](battle-implementation-plan.md),
[moveset recovery requests](borg-moveset-recovery-handoff.md) and
[AI and presentation handoff](battle-recovery-handoff.md). The first
shared attack request is normal selector `1393 / 80069DD0`.
The [retail atlas](retail-code-atlas.md) and older recovery
notes are evidence and history; their original “next steps” are not a priority
queue. The [architecture](architecture-directions.md) and
[content contracts](portable-content-v1.md) govern shipped code.

## What we are recovering

Recover the original game’s **observable rules and the data that selects them**:
how an exact Borg and form move, select and execute attacks, interact with
other actors and the stage, spend and recover resources, enter and leave battle,
and affect match and campaign state. A faithful ruleset needs the order of
these events, not just the right damage number or animation.

The deliverable is a standalone native engine that runs independently authored
content and a separately supplied GG4E08 content set through the same portable
APIs. Keep the playable authored Battle Tests working while introducing exact,
explicitly scoped compatibility features. Modern controls, presentation, and
community content are separate goals; they need not reproduce GameCube SDK
internals. A matching decompilation, original address layout, opening sequence,
online play, and hardware/pixel equivalence are not prerequisites for the next
playable milestone.

## Current project state

**Normal roster counter:** **206/206** have authored-playable packages;
**0/206** are verified as complete retail behavior, so **206** remain
under that definition. Partial recovery is tracked by mechanism and exact
route in the [per-Borg tracker](borg-recovery-coverage.md), not as a
percentage per Borg. Counts can overlap and should not be added together.

| Area | Working or verified at this baseline | What is not established |
| --- | --- | --- |
| **Desktop and tools** | The Linux C++20/SDL/OpenGL host uses shared model, material, animation, input and audio systems. The standalone G-Red/Sasuke MVP and package Battle Tests are playable. The latter accept up to six fighters and one or two locals, including authored Workshop presets. Offline disc, AFS, PZZ and HSD tooling is bounded and read-only on inputs. | A complete public disc-to-installed-content workflow, a full retail battle, physical-controller and audible-output qualification for the recovered routes, or support on other platforms. |
| **Borg catalogue and packages** | All **206 normal Borgs** have authored-playable Battle Test packages (documented install v62, **222 combat selections**). The input-to-payload sweep is a native smoke, not a complete moveset test. Exact normal assets, stats, indexed animations and **1,030** alternate wrapper candidates are extracted. [The Borg API map](borg-api-map.md) records authored fields and has **zero** whole-Borg `retail_behavior_verified` flags. | Alternate looks, levels, exact variant admission, temporary forms, and fusion are different questions. Previewable art is not an actor, a collectible, or a playable variant. |
| **Original input, movement and action** | The [atlas](retail-code-atlas.md#what-it-recovers) indexes **13,303 functions** and **4,142 static selector rows**. All 206 normal installers select **158 profiles** in the bounded standalone inlet. There are scoped input/charge and VM replays, and a deep opt-in normal G-Red movement lab. | Static rows are not reachable-move counts. Most per-family input priorities, action exits, locomotion bindings and resource/contact semantics have not been joined into a running native ruleset. |
| **Original combat and match lifecycle** | Bounded receipts cover all normal body queues, initialized stock at all ten levels, many stock and carrier lifetimes, ordinary/alternate hit paths, damage and receiver factors, reaction clocks, KO cost and replacement. Two loaded actors share the tested readiness barrier; six seats have separate readiness controls. Native play has authored contact and opt-in recovered operands or behaviors, e.g. [Machine Red’s rifle continuation](retail-code-atlas.md#machine-red-one-carrier-two-receivers). | Bounded contacts, constructor prefixes and scoped native options do not establish a full input-to-exit move, live release-pose sweeps, loaded-body teardown, inactive-seat reuse, or uninterrupted normal match scheduling. |
| **Stage and support** | Real `st42` static walls and shared roster wall/reference behavior have original receipts. All **61** side archives / **360** placements were replayed through initial publication. The fixtures exercised **181** support cells, **172** timed recoveries and **8** terminal owners. The latest [scheduled comparison](retail-code-atlas.md#scheduled-side-collision-old-support-survives-geometry-catch-up) distinguishes pre-world carry, stale geometry, and retained versus fresh contact on one plane and one box. | Those cuts do not establish a full normal actor/world/collision visit in a loaded arena or authorize moving props in the portable stage contract. Most break triggers were declared zero HP; the Tau-to-prop join is one exact attack. The native Workshop wall is an authored partition, not the retail stage solver. |
| **Modes, saves, presentation** | Portable stages, roster presets and a shared duel request path exist. Story and Challenge have hosted, **read-only duel** slices; Story can progress in memory. Collection/Force editor, save transactions, and portions of retail scene bootstrap and presentation exist independently. | Sequential or reinforced Forces, retail Story/Challenge data and campaign rewards, a complete native front door, and complete menu/HUD/localization/audio integration. Original cue requests, effect allocations and draw-list entries do not establish on-screen output or audible playback. Networking has framing infrastructure, not multiplayer simulation. |

The latest changes to `engine/` or `platform/` at this baseline were at
`f3078e2` (the scoped Ninja X Workshop opt-in). Later evidence checkpoints
should not be read as changes to the playable ruleset. The authored
[mixed Workshop audit](retail-roster-extraction.md#mixed-workshop-roster-check)
admitted all 206; its latest documented 240-tick snapshot had
**191 starts**, **183 damaging hitters**, and **five interrupted melee
subjects with no payload**. These are matchup observations, not missing
packages or a target to maximize at the expense of correct interruptions.

## Method: evidence first, then portable integration

Keep two independent statuses for each feature of an exact route:

| Original evidence | Native implementation |
| --- | --- |
| **Unresolved / observation only**: player report, visual classification or plausible candidate. | **Absent / refused**, with the reason visible. |
| **Static**: exact member, descriptor, table row, initialized operand or dispatch candidate. | **Authored**: playable policy, including rules merely informed by static or executed evidence. |
| **Bounded execution**: original code runs from a documented inlet with positive and refusal controls, stopping at a named boundary. | **Bounded match**: portable feature and exact content binding reproduce the stated source observations in tests. |
| **Joined original execution**: original producers and consumers run together with qualified owners, scheduling and state for that case. | **Integrated match**: the same bounded behavior also passes through the actual native session on the supported inputs. Hardware, graphics and audio still have separate acceptance tests. |

These columns are not a one-to-one ladder. For example, a joined original
route can remain unimplemented, while an authored route can be fully playable.
Grade **features**, not whole Borgs. Keep separate
`revision / Borg / variant or form / input context / move / feature / scenario`
keys and link the best receipt, native test, remaining assumptions and
blocking question. Track counts of admitted packages, reviewed routes,
matched features and fully joined routes independently. Do not use static
candidate counts or the number of replays as conversion progress.

For each recovery ticket:

1. **State the decision.** Name the gameplay consequence, exact scope, current
   native behavior and smallest observation that would change the next
   implementation. Search the atlas and existing fixtures first. Reuse an
   existing witness if it answers the question; don't replay adjacent code for
   its own sake.
2. **Pin the source and inlet.** Establish revision and input digests,
   original entry and caller, owner lifetime and permitted writes. Distinguish
   guest-produced state from declared rig, pose, pad, timer, HP, pool or stage
   setup. Execution stays bounded and stops at unsupported calls; a missing
   hook is not a negative result. Keep executable, assets, reconstructed
   source, saves and raw/private traces out of Git.
3. **Compare causally relevant cases.** Trace request → admission → commit/debit
   → allocation → pose/shape publication → pair selection → HP/credit/effects
   → unlink/retire/refund. These are distinct events; some may not occur.
   Preserve separate team settings/Force pools and actor ranks/explicit banks
   (omitted banks follow team lookup). Keep raw power, requested amount, HP
   removed, positive credit and KO cost separate. Track the actual owner,
   receiver, hit token and allocation lifetime—not just a reused address,
   descriptor, key or aimed target. Compare hit/miss, duplicate/fresh token,
   capacity failure, interruption and relevant boundaries. A visit count is
   not a frame count until the caller's schedule is joined.
4. **Port only the proved contract.** Use `engine/gameplay/` for shared rules
   and capability validation, `platform/` for host/device work, and
   `tools/analyze/` and `tools/extract/` for retail identities and conversion.
   Add portable operands or a named capability only if needed. Prove it with
   authored data as well as the exact retail binding. No retail-ID gameplay
   branches, parallel renderer/controller stack, or new fallback that weakens
   a refusal. Keep the existing authored rules as a separate baseline.
5. **Close the loop.** A promoted feature needs a deterministic, asset-free
   receipt and replay instructions; native positive, negative and unchanged
   baseline tests; and a declared next stop. Compare normalized events rather
   than pointer values. Use O0/O1/O2 for source-boundary work where the modules
   exist; use native headless/unit and sanitizer tests for shared changes,
   then appropriate desktop/device tests for visible or audible claims.
   Publish only reviewed source, tests and metadata. Extraction remains
   read-only, bounded and refuses existing outputs. At most two compiler jobs.

## Work order and exit criteria

| Order | Work | Exit criterion |
| --- | --- | --- |
| **0. Establish the conversion baseline** | Start a small route ledger from the Borg API map, installer and receipt indexes. Record the authored defaults, missing joins and the actual native owner of each first candidate. Capture the 206-package input-to-payload sweep separately from the mixed Workshop matrix. Document a reproducible local import recipe and identify the remaining private-profile dependencies; don't block rule work on converting every historical lab profile. | We can compare authored and compatibility runs against unchanged, named baselines and tell **which feature** changed. A refused route, a late start, an interruption, a miss and a tool stop are different results. |
| **1. Close one shared combat seam in the running native battle** | Start at published shape → accepted contact → HP/credit → retirement. Use the [three ordinary type-0 contact keys](retail-code-atlas.md#type-0-contact-hp-and-retirement) as one shared family and the exact [Machine Red continuation](retail-code-atlas.md#machine-red-one-carrier-two-receivers) as a contrast: its carrier continues after an accepted hit and can hit a second recipient. Reuse the shared targeting, damage and projectile systems. Follow with one existing ordinary melee route, comparing an uninterrupted start against interruption where supported by evidence. Then look upstream only for missing input/pose/debit joins needed to admit the route. | Controlled native traces agree on miss, fresh and duplicate tokens, exact recipient, HP/credit, closure and reuse. Both stop-on-hit and continued-contact policies are explicit. The authored Workshop behavior and unrelated routes don't silently change. A factory-supplied key remains a factory-scoped match, not a verified original button-to-hit move. |
| **2. Qualify shared movement across the roster** | Start with separate normal G-Red meter and Sasuke air-jump witnesses, then one verified representative each for fixed airborne, hover-floor contact, and perpetual-flight boost. Trace input priority, entry/exit, velocity/heading, floor/support state and resource spending/recovery. Automatically index clips and use existing labels/player review as cross-checks only. Keep camera-relative commands, body heading and temporary upper-body aim separate. Expand by exact branch and operand identity rather than by appearance, tribe or a copied G-Red program. | Each admitted family has an entry → airborne/travel → exit/refill trace and a rejection control, a portable binding, and a running native test against a real moving opponent where supported. Hover-floor reset is not perpetual-flight recovery; supported floor and permitted refills are independently recorded. Publish coverage gaps by Borg, not as universal defaults. |
| **3. Join normal battle scheduling, stages and match lifetime** | Use the [loaded Sasuke/Time Bomber inlet](retail-code-atlas.md#dual-scene-entry-two-loaded-actors-share-the-readiness-barrier) and known normal post-world/collision cuts. Aim for consecutive normal visits with an actual moving actor pose, shape republish and accepted/missed contact, then a KO → unlink → archive handoff → ready replacement or end. Resolve the next narrow missing caller or model-refresh input, not all scene setup or rendering. For moving stages, require a normal join across actor-before-world, publication, contact/anchor refresh and removal before binding carry. | A scoped original sequence and native counterpart preserve order across adjacent visits and release/reuse. The native stage/match capability has an authored control and refuses unsupported transitions. Current static stages remain usable. No hardware, full arena, or campaign claim from this slice. |
| **4. Expand exact combat/move and form coverage** | Batch by shared dispatch/factory and failure behavior. Promote other projectile/beam/area, guard, heal, tether, return and reaction profiles only when each binding's exact context is known. Resolve unusual level/variant/form ownership and paired fusion only after the ordinary actor, effect, stock and replacement boundaries are stable. Track each alternate look's art, eligibility and gameplay separately. | A published supported-route manifest lists the tested contexts and outcomes, with refusals for every unbound context in the counted scope. Forms and fusion prove who owns body, resources, effects and control during entry, interruption, return and KO. |
| **5. Ship a complete playable loop for a declared content set** | Use the existing portable battle request and result path to extend sequential Forces/AI, then Challenge and Story content, progress and rewards. Add menu/HUD, fonts/strings, opening and input/audio polish through shared services. Validate result provenance before engine-owned save transactions; stale/edited/unsupported copies, cancel, draw or failed admission must not produce rewards. Keep scripts bounded and capability-based. | A clean, asset-free native build plays authored content; a fresh read-only local import yields the declared retail content set. Players can select a Force, run battles, resolve outcomes and return to the host without diagnostic paths. Optional hardware/display/audio checks have separate results; broaden release claims only to what those checks cover. |

Steps 1 and 2 can share fixture data but should land in small independent
changes. Stage or scene evidence can proceed sooner if it blocks one of those
features. Resuming broad bootstrap, graphics or per-Borg SDK archaeology is
not a dependency of an ordinary combat/movement checkpoint.

### Immediate queue

- **Landed:** the [normal-contact trace comparison](projectile-contact-checkpoint.md)
  separates immediate contact closure from slot return. It retains authored
  defaults, checks the rifle continuation and absent-emission controls, and
  binds the new opt-in only on the three reviewed normal type-0 B routes.
  This does not close the retail geometry, amount or release-timing gaps.
- **Landed:** the [Tau interruption comparison](melee-interruption-checkpoint.md)
  shows original allocation before publication: a pre-publication hit
  cancels the attack and its exact cell returns. Native authored melee also
  cancels before payload, but it never allocated a window at entry. The
  refreshed Workshop audit ran all 206 on authored movement and found four
  pre-payload melee interruptions and one after Roach's emission.
- **Landed:** the [normal Sasuke comparison](sasuke-air-points-checkpoint.md)
  separates jump requests, spends, air-dash seeding and grounded reset. Only
  the count rules enter the optional normal package. The source pose and
  input scheduler remain separate from the native movement.
- **Landed:** the [normal G-Red meter comparison](gred-meter-checkpoint.md)
  matches lift and air-dash debits, zero-meter relaunch refusal and refill
  after committed landing entry on the existing native offer path. No
  new binding; the deliberate Battle Test landing-entry barrier stays.
- **Landed:** the [normal Blue Striker comparison](blue-striker-boost-checkpoint.md)
  matches scoped unit-rate boost entry, latch-gated release, held depletion
  and delayed refill. The exact package can opt into these meter operands
  using the existing cruise row; its terrain and flight trajectory stay authored.
- **Landed:** the [five-Borg cruise boost comparison](cruise-boost-cohort-checkpoint.md)
  matches the same boundaries on four further normal records and verifies Mu's
  partial final debit and refill-funded restart. Three compatible authored
  cruisers can opt in without changing Red Attacker's grounded package.
- **Landed:** the [conditional cruise follow-up](conditional-cruise-boost-checkpoint.md)
  resolves all remaining normal type-3 candidates. The two Heads and two
  Jets may opt in. Death ICBM remains authored grounded; Death Bomb
  installs type 10. Normal boost prefixes are not original flight trajectories.
- **Landed:** the [loaded Galactic Emperor comparison](emperor-pin-checkpoint.md)
  separates constructor placement from the first ordinary class pin and
  verifies steering refusal and receiver publication. Leave the authored
  flying-boss package unchanged until a placement/contact witness justifies
  a portable fixed-airborne owner.
- **Landed:** the [loaded Nurse/Wing comparison](pose-offset-contact-checkpoint.md)
  verifies pose-adjusted contact, landing, and their distinct recovery gates.
  It found no above-floor logical grounding and adds no hover binding.
  Reopen literal hover-floor work when a specific actor and input can
  discriminate it from a visual lift or airborne refill.
- **Landed:** the [moving Tau world comparison](world-moving-receiver-checkpoint.md)
  joins original actor motion, current shape publication and a returning world
  visit. One moving arm hits and the other reaches the narrow kernel and
  misses. The authored native control already uses the current receiver.
- **Landed:** the [loaded Tau KO handoff](world-ko-handoff-checkpoint.md)
  joins the HP write, list suppression, body unlink, release of a loaded
  archive owner and wrappers, and exact queued Time Bomber readiness after
  declared delivery. A surviving hit does not retire the receiver. The
  authored native round still ends without a replacement.
- **Landed:** the [one-row Tau KO comparison](world-match-end-checkpoint.md)
  separates Force exhaustion and result selection from body and archive
  retirement. Without debit, the seat deactivates without releasing the
  archive or selecting a winner. With debit, the combat visit selects the
  winner before the ending handler stops at its missing audio table. Match-end
  return and save behavior remain unqualified.
- **Landed:** the [three-Tau world comparison](world-team-pair-checkpoint.md)
  verifies that one close-B strike hits an opponent and an ally, with
  distinct damage amounts and ledgers. Matched-geometry forks separate team
  admission from amount, and an original exclusion bit rejects the ally
  before narrow collision. Authored native melee remains enemy-only.
- **Landed:** the [stock relationship comparison](contact-relationship-checkpoint.md)
  verifies ally admission for Machine Red and the three ordinary type-0 pilots,
  and a stock exclusion on Alien/Claw Worm's follow-up. Their zero-power opening
  uses a different rule on the same carrier. Relationship, HP/credit and
  carrier close/continuation cannot be represented by one move-wide toggle.
- **Landed:** the [loaded allied-KO comparison](world-allied-ko-checkpoint.md)
  verifies the amount routine's mirrored-HP bands and quartering before
  rounding, then separates ally damage credit, opponent KO credit, victim
  Force debit and result selection. An allied KO can exhaust the attacker's
  own team even while the attacker remains alive.
- **Landed:** [opt-in KO Force accounting](ko-force-accounting-checkpoint.md)
  uses a normal fighter's declared cost, debits only on actual KO, and
  separates exhaustion from the authored result. Exact normal Tau can
  supply 90 via extraction. No damage, admission, or replacement policy
  changes.
- **Landed:** the [explicit Force result rule](force-round-result-checkpoint.md)
  distinguishes an exhausted team with a living teammate from a team
  eliminated with Force remaining. The native rule is independently
  selected, leaves default elimination alone, and refuses continuation
  or a simultaneous-exhaustion tiebreak instead of guessing.
- **Landed:** the [funded handoff comparison](funded-handoff-checkpoint.md)
  follows the explicit Tau → Time Bomber queue after a real Force debit.
  Ninety Force remains through startup even though the incoming fighter's
  future KO cost is 220. The native refusal can validate and prepare the
  exact declared reserve body off-world, without creating an actor.
- **Landed:** the [native release audit](reserve-release-audit-checkpoint.md)
  verifies that a prepared reserve leaves the old seat's action windows,
  slot-indexed history, model binding and shared textures in place.
  It refuses foreign views and still detects carriers from either side.
  Dropping the whole view or renderer is not a per-seat release.
- **Landed:** the [scoped body retirement trial](owned-body-retirement-checkpoint.md)
  gives each body its own texture lease. Either defeated Tau's model and
  textures can return without touching the surviving actor's draw
  binding. An open frame, borrow or partial return cannot yield a receipt.
- **Landed:** the [gameplay retirement trial](gameplay-seat-retirement-checkpoint.md)
  invalidates the old seat's input, contact and history references after
  a complete presentation receipt. Both native seats can retire while
  survivor state and the KO debit remain. Live work, foreign views and
  partial texture return are refused; the reserve is still detached.
- **Landed:** the [pending reserve trial](pending-reserve-checkpoint.md) binds
  exact normal Time Bomber using both retirement receipts. It advances
  only the vacant seat's generation and installs fresh HP, stock and
  rigid-part resources without debiting Force. The survivor is preserved;
  failed upload leaves a vacancy, and neither readiness gate opens.
- **Landed:** the [native readiness trial](reserve-readiness-checkpoint.md)
  accepts fresh input before it publishes a receiving target, with no
  clock advance between gates. An explicit resume consumes that sample
  on the shared melee tick. A second KO uses Time Bomber's own cost
  without overwriting the retired Tau debit. Original timings are not
  used as a native startup clock.
- **Landed:** the [authored reserve preset](authored-reserve-checkpoint.md)
  lets a two-local standalone Battle Test name one exact reserve,
  explicit Force pools and its fresh-input startup policy. The host
  shares the stage and battle paths; no retail ID is needed in the
  scheduler. Ordinary Force rounds still refuse continuation.
- **Landed:** the [two-entry authored queue](authored-reserve-queue-checkpoint.md)
  selects the next row on the same seat after a second qualifying KO.
  Both retirements keep their own history; each new generation needs fresh
  readiness. Missing entries, a partial second return, and an empty queue
  stop without fallback. The intermediate incumbent must be body-only.
- **Landed:** the [portable result consumer](battle-result-consumer-checkpoint.md)
  preserves continuation and tied-Force refusals without mapping either
  to a campaign result. Story and Challenge accept only a return observed
  on the exact admitted duel, and the refused-return smokes leave the
  selected saves unchanged. This does not enable campaign Force queues.
- **Landed:** the [loaded Bomber B placements](bomber-b-placement-checkpoint.md)
  join both normal actors' fresh input, channel-0 debit and actual shared
  type-41 admission. No carrier returns stock on the paid visit; no
  shape leaves a carrier, returns stock on the next visit, and releases
  the cell one visit later. No native package opts into that yet.
- **Landed:** the [authored placement contract](native-projectile-placement-checkpoint.md)
  uses one shape allocation for both contact roles. It distinguishes
  no-carrier and no-shape refunds and requires explicit permission for
  incoming shots. Existing paid-release and close-B defaults are unchanged.
- **Landed:** the [normal Bomber B context and origin](bomber-b-context-checkpoint.md)
  compares near and far loaded starts, confirms the close row is disabled
  in both installed normal configs, and observes the cooldown and stock
  guards. The point uses owner matrix slot 4 or 8; direction uses slot 1
  with a signed boot-initialized yaw.
- **Landed:** the [Bomber pose binding](bomber-pose-binding-checkpoint.md)
  joins SDK point slots 4/8 and direction slot 1 to the exact loaded
  record-zero joints and validated native package bone identities.
  Tagged source controls prove the mapping without assuming pose parity.
- **Landed:** the [split launch query](placement-launch-pose-checkpoint.md)
  samples point and direction from one authorized native release pose.
  It refuses stale or foreign views without a proxy fallback and
  exercises three authored releases on the exact installed rigs.
- **Landed:** the [Time Bomber placement opt-in](time-bomber-placement-package-checkpoint.md)
  gives one extracted normal package a paid B carrier with the verified
  point, direction and visual record. It keeps native locomotion, binds
  no terminal area, and does not replace the default or melee reserve.
- **Landed:** the [consecutive Bomber B receipt](bomber-b-sequence-checkpoint.md)
  joins the unit-rate cooldown, a fresh edge at reopening, both refund
  schedules, and Remote's post-debit pose choice without resetting stock
  or cooldown between presses.
- **Landed:** the [native placement schedule](native-placement-schedule-checkpoint.md)
  binds the unit-rate input gate to the Time Bomber opt-in. The
  shared post-debit launch choice is tested on Remote's installed rig
  without enabling an extracted Remote move.
- **Landed:** the [normal Remote Bomber B opt-in](remote-bomber-placement-package-checkpoint.md)
  binds both post-debit launch pairs on the exact installed rig.
  Time Bomber placement and its separate melee reserve are unchanged.
- **Landed:** the [loaded Remote X receipt](remote-x-sequence-checkpoint.md)
  joins a fresh X edge to first-parent selection in either cell order.
  Holding X leaves the sibling live, and all three child-resource
  refusals preserve the schedule for parent shape closure, stock
  return and cell release.
- **Landed:** the [native placement command](native-placement-command-checkpoint.md)
  opts authored X into first-published-parent order and the existing
  closure/return lifecycle, without spending stock or requesting a
  child. The loaded Remote package is used as a B-only control.
- **Landed:** the [normal Remote X close-only opt-in](remote-bomber-x-close-package-checkpoint.md)
  adds one command row on top of the exact B package. The B-only
  extraction and Time Bomber's placement and reserve are unchanged.
- **Landed:** the [authored placement terminal area](native-placement-terminal-area-checkpoint.md)
  separates the child carrier, shape bind and next-visit publication
  from parent closure, stock and cell return. It reuses the shared
  area contact and renderer; neither extracted Bomber binds it.
- **Landed:** the [loaded area policy receipt](remote-area-policy-checkpoint.md)
  matches the key-20 scale clock and separates shape return from
  carrier/view return. It joins self, ally, opponent and first
  sibling contact without binding a native recipient policy.
- **Landed:** the [native area clock](native-placement-area-clock-checkpoint.md)
  matches the bound-radius samples with an explicit scale accumulator
  and a separate inert carrier tail. Extraction and native recipient
  policy are unchanged.
- **Landed:** the [loaded Remote cascade](remote-area-cascade-checkpoint.md)
  joins the sibling's zero-HP or fresh-X choice to its independent
  stock and cell returns, including all three child resource refusals.
  The admitted second area produced no body HP writes here.
- **Landed:** the [authored area-to-placement contract](native-placement-area-cascade-checkpoint.md)
  uses owned object IDs, independent placement HP, and next-visit
  X/zero-HP arbitration. Child admission does not alter stock or
  cell return. Extracted packages are unchanged.
- **Landed:** the [authored friendly area](native-placement-area-friendly-checkpoint.md)
  opts self and ally body contact into independent bases and
  ledgers, preserving the opponent query and victim-owned KO Force.
  Neither placement HP nor extracted packages changed.
- **Landed:** the [loaded Remote narrow replay](remote-area-narrow-checkpoint.md)
  explains the second area's no-hit window with original capsule misses.
  Moving only the published centre in a discarded fork admits a hit from
  the same token, with the earlier body hit still in history.
- **Landed:** the [authored current-pose area receivers](native-placement-area-receiver-checkpoint.md)
  separate padded broad bounds from sphere/capsule narrow geometry
  without changing proxy defaults or retail packages.
- **Landed:** the [loaded Remote area geometry](remote-area-geometry-checkpoint.md)
  joins the three HP writes to exact sphere descriptors, validates all
  20 published receivers at four inlets, and connects both paid B
  launch origins to the later key-20 centres. Five speed-first
  deceleration updates distinguish the original placement from the
  native constant-speed proxy.
- **Landed:** the [loaded Bomber flight comparison](bomber-flight-checkpoint.md)
  matches both paid travel clocks through the speed-first stop and
  early bob. It separates the floor-dependent anchor, phase draw and
  swept shape from the terminal root.
- **Landed:** the [native placement motion opt-in](native-placement-flight-checkpoint.md)
  separates the speed-first stop, one authorized height query and
  explicitly seeded bob. Carrier motion matches the tested supplied
  source inputs; authored shape publication and extraction are unchanged.
- **Landed:** the [swept placement publication opt-in](native-placement-swept-shape-checkpoint.md)
  reuses one shape cell across sphere and capsule updates and keeps
  the broad midpoint separate from the terminal root. Native direct
  shots query frozen receiving geometry; owned-area hits use current
  publication. This does not bind original outgoing damage.
- **Landed:** the [Remote receiver binding check](remote-receiver-binding-checkpoint.md)
  joins the exact normal rigs, separates Tau's special root from bone
  zero, and records relation refusal independently of publication.
  Installed Remote picks the right bones but has different live
  launch points and axes.
- **Landed:** the [Remote launch basis comparison](remote-launch-basis-checkpoint.md)
  isolates the cardinal direction gap to sampled heading in the neutral
  layout. The observed source cursors and an end-excluding diagnostic
  leave under 0.014 units of point error, mostly in height; they do not
  establish the original loop rule or change the runtime.
- **Landed:** the [Remote idle pose check](remote-idle-pose-checkpoint.md)
  observes a 116-visit neutral period and traces the remaining launch
  Y difference to the original grounded adjustment used by second-world
  composition, not the look tail or the idle clip.
- **Landed:** the [native opening pose opt-in](native-opening-pose-checkpoint.md)
  matches heading and idle-frame diagnostics through the actual
  paid markers and the idle seam without changing aim or defaults.
- **Landed:** the [Remote grounded spring check](remote-ground-spring-checkpoint.md)
  verifies the smaller-foot-lift and prior-velocity inputs, and matches
  the warmed installed height on supplied flat-floor operands. The
  exact original Y-only fork rules out a translation-only match for
  Remote's two leg capsules.
- **Landed:** the [Remote leg-pose check](remote-leg-pose-checkpoint.md)
  joins both leg chains and foot constraints to exact paid matrices.
  The warmed installed probe reproduces the two knee capsule projections
  within 0.00005 units on supplied flat-floor operands.
- **Landed:** the [native flat-ground pose opt-in](native-flat-ground-pose-checkpoint.md)
  binds exact terminal leg rows and advances velocity once through
  the round-bound view. Paid markers and authored current receivers
  read the shared solve without owning its clock or grounding the body.
- **Landed:** the [terminal receiver pose comparison](remote-terminal-pose-checkpoint.md)
  separates held local samples from moving post-hit roots and verifies
  Tau's world-Y collider operand. On supplied current anchors the
  geometric masks agree; replacing just the roots with the opening
  positions gives different terminal overlap.
- **Landed:** an [authored collider-root sphere](native-area-collider-root-checkpoint.md)
  applies a separate world-Y offset without aliasing logical bone zero.
  Its live receiver query follows a turned, moving actor.
- **Landed:** the [post-hit trace](remote-post-hit-checkpoint.md) joins
  the three accepted hits to the same late launch handler, matches
  141 above-floor root updates, and separates local retention, pose
  damping, landing and idle return over 100 visits.
- **Landed:** the [portable above-floor step](portable-airborne-reaction-checkpoint.md)
  matches all three seeds and 141 unedited updates, then refuses to
  advance at each floor handoff. It neither owns the local pose nor
  chooses landing.
- **Landed:** the [authored terminal-area reaction](native-area-airborne-reaction-checkpoint.md)
  consumes the above-floor calculation only after native movement
  checks. It queues after HP, leaves landing to the ordinary motor,
  and does not borrow the pose clock.
- **Landed:** the [authored retained-local pose](native-area-retained-pose-checkpoint.md)
  closes the hit-visit publication boundary and feeds the same
  retained local sample to current receivers and presentation.
  Expiry and handoff resume the advancing animation clock.
- **Landed:** the [original landing and recovery comparison](remote-landing-checkpoint.md)
  joins the separate collider-height probe, its pose-derived offset,
  and the later landing program. Tau's second same-pose offset write
  explains why its root-height crossing alone was not a handoff.
- **Landed:** the [portable flat landing candidate](portable-flat-landing-checkpoint.md)
  separates the pose-produced collider offset from the selected
  floor/approach gate. It matches all measured outputs and controls
  without choosing support or writing grounding.
- **Landed:** the [authored pose-aware landing](native-area-pose-landing-checkpoint.md)
  lets a recipient opt into the flat gate with current bound pose and
  stage authority. The accepted step uses native landing; no source
  recovery is implied.
- **Landed:** the [portable slide and recovery proposal](portable-landing-recovery-checkpoint.md)
  matches the selected handler visits and discarded controls with explicit
  program events. Idle-lane publication, pose mode and lower-state return
  are not interchangeable.
- **Landed:** [authored recovery clip windows](native-area-recovery-program-checkpoint.md)
  supply those events to a native contact-approved slide. Clip end,
  marker publication, and fresh input are separate; no recovered visit
  counts are used as timers.
- **Landed:** the [loaded key-20 damage join](remote-area-damage-checkpoint.md)
  connects selected descriptors to the ordered amount inputs and the HP
  leaf. The sibling uses linked defense without body credit; a live-HP
  fork separates requested damage, credit, and actual removal.
- **Landed:** the [portable ordered area amount](portable-area-amount-checkpoint.md)
  matches the selected original requests with independent credit and
  effective defender banks. Visit mirrors choose cells; the calculator
  cannot admit a pair, decrement HP or credit an actor.
- **Landed:** the [authored ordered amount opt-in](native-area-ordered-amount-checkpoint.md)
  supplies visit-start HP and Force mirrors and explicit indexed banks
  to accepted area contacts. The native writer still owns actual removal
  and the existing credit/Force policy.
- **Landed:** the [terminal publisher stage join](remote-pose-stages-checkpoint.md)
  separates the source spring, leg records, and pre-existing joint-12
  angles. It explains Remote's largest receiver residual without
  changing the paid or terminal timing.
- **Landed:** the [source joint-angle carry](remote-look-carry-checkpoint.md)
  joins completed cache, prefix damping, current receiver publication
  and the post-hit reset and late look writer. A previous-cache fork
  reproduces the receiver shift without running pair admission.
- **Landed:** the [Tau idle scale join](tau-idle-pose-checkpoint.md)
  identifies the exact selected joint-one XYZ scale and the 120-visit
  loop. Unity forks and the unchanged installed clip reproduce the raw
  locals; a Y-only or rounded-percent correction does not.
- **Landed:** the [authored idle-joint scale](native-idle-joint-scale-checkpoint.md)
  joins both live warmed Remote paid points to actual Tau receiving
  samples at the matched idle phase. The sample-only scale neither
  changes root motion nor travels with an unrelated clip.
- **Landed:** the [live authored terminal sequence](native-terminal-sequence-checkpoint.md)
  matches the paid releases, sampled narrow masks, ordered writes and
  both returns on one flat layout. Broad candidates and first airborne
  roots differ. Removing motion admits three body hits from the second
  token; removing only retention changes receiver overlap.
- **Landed:** the [accepted area direction join](remote-area-reaction-checkpoint.md)
  separates the area and recipient roots from shape centres and credit
  ownership. The detached contact-origin helper matches the three
  first airborne roots without supplying source axes.
- **Landed:** the [authored contact-origin reaction](native-area-origin-reaction-checkpoint.md)
  opts a terminal area into the matched seed calculation without
  changing the admission or HP rules, or bypassing native movement approval.
- **Landed:** [receiver broad history](remote-broad-history-checkpoint.md)
  separates centre travel from the squared capsule field which the
  original broad helper consumes as a radius. Removing both effects
  matches the four native broad masks without changing HP or tokens in
  the tested source cuts. Do not emulate the field convention globally.
- **Landed:** the [look-inlet join](remote-look-inlets-checkpoint.md)
  pins the target to the prior completed shape centre and isolates
  the class-list reset leaf. The existing detached native look helper
  derives the same 63 cache pairs from supplied matrices and targets.
- **Landed:** the [authored native look cache](native-pose-look-cache-checkpoint.md)
  carries a prepared target across ordinary and positive-HP late
  publications. Paid and receiving queries remain read-only.
- **Landed:** the [live look cuts](native-remote-look-cuts-checkpoint.md)
  match target seats and prefix gates across the sampled visits.
  Detached controls separate the repeated look-tail reset and body
  yaw from actual query matrices and accepted-hit publication.
- **Landed:** the [source tail lifetime](remote-look-lifetime-checkpoint.md)
  starts after the ordinary hit pose and clears before the first
  publisher after recovery-program completion. It survives landing,
  two-foot pose return, and any discarded fork that delays program end.
- **Landed:** the [authored recurring look reset](native-look-recovery-reset-checkpoint.md)
  follows accepted flight and recovery ownership, and releases at
  clip completion while the terminal sample still closes input.
- **Landed:** [clip-exclusive ground pose recovery](native-ground-clip-recovery-checkpoint.md)
  keeps the admitted clip unmodified by standing leg IK, including at
  the terminal frame. Standing resumes from a zero spring inlet.
- **Landed:** the [authored damped reaction spring](native-reacting-spring-checkpoint.md)
  borrows the previous completed velocity for the late pose and
  current queries. Clip recovery still owns the accepted landing pose.
- **Landed:** the [source body-heading join](remote-body-heading-checkpoint.md)
  separates sector snap and signed body turns from unit-rate flight
  and later look. The shared turn helper matches the observed steps
  on supplied pose rates; the source yaw agrees at all 15 warmed cuts.
- **Landed:** the [authored native body-turn opt-in](native-area-heading-checkpoint.md)
  publishes a separate body turn at a declared pose rate. Landing
  queries use the candidate heading without committing it. Flight,
  camera input, active aim and recovery keep separate ownership.
- **Landed:** the [static support departure comparison](static-support-departure-checkpoint.md)
  joins two ordinary thresholds, landing and renewed direction from
  supplied suspended roots, and contrasts two alternate type-6 routes.
  The shared numeric step matches the strict threshold; no new actor
  permissions or package bindings follow from it.
- **Landed:** the [natural ledge comparison](natural-ledge-checkpoint.md)
  joins a shared 100-unit stage drop to two ordinary thresholds and
  returning world visits. The portable downward threshold is opt-in
  and does not widen climbing or claim the original world correction.
- **Landed:** the [installed drop-limit opt-in](installed-ground-drop-checkpoint.md)
  binds the two exact normal ledge witnesses. The standalone census
  indexes 138 type-0 coefficients but does not use them as runtime
  limits for the rest of the roster.
- **Landed:** the [scaled ledge comparison](scaled-ledge-checkpoint.md)
  follows normal Claw Robot and Machine Red through the same crossing
  with a declared original size-consumer request. The refreshed limit
  can lag the later applied scale and change the actual decision.
- **Landed:** the [loaded type-60 comparison](live-type60-checkpoint.md)
  joins normal Patra's X and zero-HP contact to the recipient's
  target scale, live core radius, and earlier step refresh. One
  declared layout misses; the grounded and jumping layouts each
  grow Sasuke without an available effect cell.
- **Landed:** the [portable size lease](native-size-lease-checkpoint.md)
  accepts fresh zero-HP contacts into a per-recipient batch. Live
  target/applied scale and timer match; detached cases cover expiry,
  clamping, stacking, cancellation and retained-token refusal.
  The lease has no HP, damage credit, pose or effect ownership.
- **Landed:** the [installed posed size receiver](native-size-receiver-checkpoint.md)
  checks that an opt-in zero-HP cast uses the grown current-pose sphere
  without scaling the actor's fixed drop threshold. No retail move or
  mesh resize is bound.
- **Landed:** the [unscaled ledge cohort](ledge-cohort-checkpoint.md)
  matches eight ordinary actor-pass crossings on the same original
  grids. Two slow Worms need a longer approach; Victory Duke repeats
  Machine Red's snap followed by a distinct world correction.
- **Landed:** the [short-ledge comparison](short-ledge-checkpoint.md)
  qualifies the scouted 45-, 50-, and 70-unit routes on `st03` and
  `st01`. Sasuke, Acceleration Ninja, and Alien Worm each have an
  observed limit that changes one native default verdict; the last
  two also show exact equality in the original walk.
- **Landed:** the [installed short-ledge opt-in](installed-short-ledge-checkpoint.md)
  appends only the three named constant limits. The installed
  normal actors change their support verdicts without changing
  their approach or the independently moving peer.
- **Landed:** the [authored scaled support refresh](native-scaled-support-checkpoint.md)
  distinguishes the entering dimension from the later collider
  scale on one installed shrink visit. Fixed rows and dashes stay
  separate; no retail package opts in.
- **Landed:** the [live original cast/ledge join](live-size-ledge-checkpoint.md)
  changes Sasuke's 45-unit `st03` verdict using Patra's ordinary
  zero-HP X and the actual receiving size clock. The shared numeric
  comparison matches both decisions without a retail binding.
- **Landed:** the [native posed cast/ledge comparison](native-posed-size-ledge-checkpoint.md)
  starts from the installed joint socket instead of a supplied
  muzzle. The current pose emits and changes support; a stale pose
  spends stock but refuses emission. The primary stage inlet and
  motion remain native-authored.
- **Landed:** the [original carrier flight comparison](type60-flight-checkpoint.md)
  separates the joint-7 point, lock-dependent aim, pre-motion
  ramp and scheduled shape-centre turns from the authored sweep.
  The contact world can rewrite the root after movement.
- **Landed:** the [carrier turn/contact join](type60-turn-contact-checkpoint.md)
  compares scheduled turns and identifies the pair pass's root
  and midpoint writes. The three actual receiver descriptors
  differ from the shared aim-lock descriptor.
- **Landed:** the [live nearest-pair comparison](type60-selection-checkpoint.md)
  separates broad admission, narrow decisions and actual
  receiver-centre-to-sweep-start ranking. Ranking by the
  selected contact point instead changes all three live winners.
- **Landed:** the [narrow geometry replay](type60-narrow-checkpoint.md)
  matches 37 decisions and their intermediate and final points on the
  captured scratch inputs. Portable admission also preserves the
  three nearest-pair winners. This does not change runtime collision.
- **Landed:** [detached sphere-lock controls](type60-lock-loss-checkpoint.md)
  distinguish owner eligibility, inclusive inner clearance, shape-only
  clearing, and countdown/refresh. An owner that becomes available again
  does not restore a cleared shape pointer.
- **Landed:** the [normalization and steering comparison](type60-normalization-checkpoint.md)
  matches the sampled post-estimate arithmetic, derives the live cosine
  and axis, and tests the original cap, parallel fallback and coincident
  bypass in detached controls. Host square root is not word-exact.
- **Landed:** the [allocated type-33 follow-up](type33-recipient-effect-checkpoint.md)
  joins the two live contacts to original model anchors, two playback waves,
  and resource return. With or without the cell the combat/size reports match.
- **Landed:** the [asset-free authored join](authored-carrier-join-checkpoint.md)
  composes launch, powered flight, lock loss, nearest swept contact,
  and the selected recipient's lease and effect. No runtime binding.
- **Landed:** the [opt-in native size carrier](native-authored-size-carrier-checkpoint.md)
  joins installed socket, powered flight, sphere contact and slot return
  in the shared world. The legacy pose/ledge report and default packages
  are unchanged; no retail move or recipient visual is bound.
- **Landed:** the [authored recipient presentation](native-size-recipient-effect-checkpoint.md)
  reserves the existing impact pool, snapshots the next-visit joint, and
  submits both waves in the shared view. Visual refusal leaves growth and
  carrier custody alone; no generated package opts in.
- **Landed:** the [installed signed-size cohort](native-size-carrier-cohort-checkpoint.md)
  exercises `+1`, `-1`, `+2`, and `-2` on four normal casters with
  in-memory overlays, mask controls, and full native lease returns.
- **Landed:** [pair-scoped authored presets](native-size-duel-presets-checkpoint.md)
  make the four signed size tests launchable from the shared desktop
  Battle Test without installing either half into the base roster.
- **Landed:** the [live source sibling comparison](live-type60-siblings-checkpoint.md)
  joins all four keys to ordinary X input in three shared layouts.
  Their sampled launches, motion and root corrections match; their
  size requests retain all four signed steps.
- **Landed:** the [live B stock comparison](live-b-stock-checkpoint.md)
  checks the original mode-0 and mode-1 clock under actual paid B cues,
  and distinguishes an empty check from later payment after refill.
  No native B buffering or stock defaults change.
- **Landed:** the [native cue comparison](native-stock-cue-checkpoint.md)
  separates entry-stock refusal from a later paid cue, with before/on/after
  refill controls. Existing authored rows suffice for that behavior; no
  original input-buffer or B binding is implied.
- **Landed:** the [live Thunder Wire comparison](live-wire-stock-checkpoint.md)
  separates the paid X cue, factory and shape-refusal grants, and later
  carrier/descriptor cleanup. The admitted prefix publishes but does not
  reach qualified linked contact or retirement; no native binding changes.
- **Landed:** the [live ordinary B carriers](live-b-carrier-checkpoint.md)
  join normal input and debit to type-0 hits for Tao Master and Gold Hero.
  The original shape returns after one visit and the carrier after three;
  refusal does not refund stock. The current authored slot interval
  already matches the observed contact-to-return interval.
- **Landed:** the [normal type-0 cohort](type0-contact-cohort-checkpoint.md)
  compares all 31 indexed normal model/key pairs with a qualified
  opening queue. Accepted contact returns the shape on +1 and carrier
  on +3; misses and duplicate-token controls continue.
- **Landed:** the single-release contact-tail opt-in now covers 15
  exact authored normal B packages. Headless comparisons kept the
  hit and debit and changed only the carrier slot return interval.
- **Landed:** the [per-Borg tracker](borg-recovery-coverage.md)
  joins normal identity and authored playability to scoped movement,
  action, combat, resource and form evidence. It preserves refusals and
  does not count a partial route as complete.
- **Landed:** the [p125 live B comparison](live-b-p125-checkpoint.md)
  joins three exact keys to a shared cue, hit and retirement timeline.
  The tracker links five full type-0 B source slices, not five
  complete movesets.
- **Landed:** the [p076 live rifle comparison](live-b-p076-checkpoint.md)
  keeps close selection, paid ranged fanout, admission and retirement
  separate for four normal Borgs. The two Mars variants each pay once
  for two ordered requests.
- **Landed:** the [live two-receiver rifle comparison](live-rifle-team-checkpoint.md)
  verifies separate carrier history for all six p076 keys. The native
  opt-in covers the four exact normal packages, including two direct
  continuing shots on one paid marker. Defaults remain unchanged.
- **Landed:** the [p076 ledge comparison](ledge-p076-checkpoint.md)
  joins all four exact normal walkers to a 100-unit snap and a
  185-unit fall. The constant downward opt-in covers the other
  three p076 packages; fall clocks and pose clearance stay authored.
- **Landed:** the [p125 short-ledge comparison](ledge-p125-checkpoint.md)
  verifies the effect of the actual step endpoint: four units of
  starting alignment switch slope versus flat for the three p125
  walkers and the Sasuke control. Only the fixed 40-unit verdict is
  bound in the three additional named opt-ins.
- **Landed:** the [p125 air-point comparison](p125-air-points-checkpoint.md)
  verifies the separate three-point count and delayed landing reset
  on the same exact normal actors. The native opt-in changes only
  accounting, not takeoff or landing timing.
- **Landed:** the [live type-4 Dragon comparison](live-dragon-air-checkpoint.md)
  matches the resource schedule for six normal Dragons across two
  profiles. Takeoff and dash charge the meter, and refill follows
  landing cache publication. Root trajectories and the two
  fall-published shapes remain distinct concerns; no binding changes.
- **Landed:** the [live Dragon fall contact comparison](live-dragon-fall-checkpoint.md)
  identifies each wing against Sasuke in opposite close layouts for
  all six normals, with a distant miss control. It separates the raw
  attack record, requested and removed HP, owner credit, and landing
  unlink. Token changes are observed; re-hit policy is not bound.
- **Landed:** the [second type-4 Dragon cohort](dragon-air-cohort-checkpoint.md)
  completes the scheduled meter comparison for all 12 normal type-4
  actors. The second six use an earlier dash handoff; two spend more per
  visit and Space Dragon spends on fewer visits. Meter arithmetic is
  matched, not native type-4 locomotion or additional wing hits.
- **Landed:** the [second Dragon fall comparison](dragon-fall-cohort-checkpoint.md)
  follows both wing hits on the other six normal type-4 Dragons.
  Cosmic Dragon hits through three successive tokens against a jumping
  Sasuke; matched neutral trials hit once. No native attack or general
  re-hit rule is bound.
- **Landed:** the [normal type-2 glide cohort](type2-glide-cohort-checkpoint.md)
  follows all 19 normal Wing and Valkyrie actors through jump, relaunch,
  glide and glide dash to idle. Type-2 landing preserves the used air
  count, and bounded forks match the independent refill-inhibit rule.
  X Fly, steered glide contact and native movement admission remain separate.
- **Landed:** the [normal type-2 X Fly cohort](type2-fly-cohort-checkpoint.md)
  shows movement-state entry from X, metered flight through exhaustion
  or a second press, and refill after the inhibit clears. The Beam Wing
  pair's three attack shapes are observed without damage. No native
  Fly or attack binding changes.
- **Landed:** the [optional native Fly test](native-type2-fly-checkpoint.md)
  installs the observed toggle and meter timings for those 19 exact
  normals. It reuses the native movement and pose systems with authored
  lift and no Fly attack; the default demo remains unchanged.
- **Camera:** the [original camera operand census](retail-battle-camera-recovery.md)
  identifies the selected inputs for all 206 normals. The Fly test's
  stable framing remains an interim native fix. The
  [camera-enabled replay](live-battle-camera-height-checkpoint.md)
  matches continuous target-height smoothing with real camera owners
  in two idle/Fly pairs. The [pre-angle orbit comparison](live-battle-camera-orbit-checkpoint.md)
  matches the low-radius blend from the actual projected opponent inlet.
  The [joined pivot comparison](live-battle-camera-pivot-checkpoint.md)
  verifies ordinary opponent projection from the previous view through
  to that intermediate orbit. Recover later clamps and lock transitions
  before replacing the native camera.
- **Next:** use the tracker to find the next shared profile where
  comparison would decide a reusable behavior. Keep
  charged, paired, and alternate-form actions gated separately. Hardware estimate,
  cumulative trajectory and original type-33 art remain separate.
  Keep alternate aircraft contact and cruise refill separate from
  ordinary grounding. Revisit source pose-rate and later receiver
  residuals when they decide a shared binding; do not bind keys 19/20
  on the warmed cuts alone.
  Keep arbitrary rig teardown, cross-seat queues, and original match-end
  return unqualified unless a specific shared decision needs them.
- **Hold until a decision depends on it:** another side-prop census; the
  absent-support terrain fallback past the unresolved external read;
  live group 26 (direct bind is verified, no proved trigger);
  type-25/type-80 accepted-contact retraction; Worm tether/poison tails;
  type-52 socket coverage; Thunder Wire linked contact; mixed-power hits,
  mixed receiver audio bands and unjoined effects; the three outer
  collision-reset callers; teardown on other rigs and inactive-seat reuse.
  Promote one of these when it blocks a shared feature and there is a
  discriminating witness. Keep the negative result and refusal otherwise.

The next milestone is **a playable, evidence-matched shared battle slice**,
not complete retail admission. If a replay cannot settle a branch safely,
record the open boundary and switch to the next high-coverage decision rather
than supplying the missing state and treating the result as live behavior.

## Review checks

- Python suite with local GG4E08 inputs: **1,054 passed, 129 skipped**.
- Fresh desktop host build via the direct C++20 runner (CMake unavailable in
  the review environment); asset-free three-frame headless launch passed.
  The authored one-local Workshop and the portable Story host smokes passed
  headless, including the Story refusal/no-save-write checks.
- Baseline source checkpoint: ten scheduled side-contact probes and two
  normal prefix cuts matched across O0/O1/O2. This review did not re-run the
  full source replay catalog, the full C++ suite, or device tests.

Baseline setup and commands are linked from the [README](../README.md#build)
and the [atlas reproduction notes](retail-code-atlas.md#generate-locally).
