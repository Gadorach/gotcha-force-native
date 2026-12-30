# Battle recovery requests: Borg presentation and AI

**GG4E08 USA rev 0 · 21 December 2026 · 10,375-function snapshot.**
Companion to the [battle implementation plan](battle-implementation-plan.md).
Catalog IDs are decimal; addresses are hexadecimal.

## Controller calibration

Additional request at the 10,979-function snapshot: **11000 / `8021286C`**
(424 bytes, unsolved, unverified draft). `80212A14` calls it with
main-stick radius 56 and deadzone 15 before the radius-30 held-direction
test. Please verify signed input and output pairs, including negative
extremes, diagonals, rounding and both sides of each threshold. The native
desktop currently substitutes routed SDL values. This affects physical
stick calibration for ordinary walking across 181 converted profiles.

## Original AI and presentation requests

The [moveset recovery handoff](borg-moveset-recovery-handoff.md) tracks
additional attack dependencies. The 64-slot tally below covers `802D37A8`.
Normal action lookup `1393` and the companion table `802D36A8` are separate.

**All 33 requests are credited: 18/18 AI and 15/15 presentation.**
Of these, 27 matched the original linked bytes and six passed behavioral
comparisons. No function on this list needs reassignment. Next, compare
Remote Bomber's two-view lighting and overlays against the original pixels
and trace CPU selection through the original actor scheduler.

The original 130 core functions, 64 primary selector slots (61 distinct
functions) and 57 follow-up functions have recovery credit. `641` is
included. The tables below track additional dependencies. Recovery credit
applies to the tested function scope. The native integration tests are
separate.

## 1. Borg presentation

The final four functions matched all 2,328 original bytes after resolving
120 relocations. Their individual matches leave live scheduling and
combined camera behavior to verify.

| Credited ID / entry | Evidence and next native comparison |
|---|---|
| **11898 / `802481F8`** | Camera descriptor loader. Compare repeated loads, default and explicit up vectors, signed roll and the three projection types. The original comparison ends before animation binding. |
| **11877 / `80247810`** | Camera up-vector setter. In vector mode, invalidate the view only when a component changes. All 2,741 surveyed setups used scalar roll. Test the scalar conversion separately before relying on it in a match. |
| **11874 / `802472DC`** | Up-vector to roll conversion. Check degenerate directions, parallel vectors and zero view-space Y. All 80 tested updates bypassed this call under `11883`; trace a mode change before attributing a live camera difference to it. |
| **1014 / `80050D78`** | Kind-2 overlay setup. The exact link resolves the earlier binding failure. Dispatcher `1010` selects this path, but no live producer of a kind-2 packet has been observed. Keep it separate from kinds 5 and 6. |
| **934 / `8004C5FC`**, **911 / `8004A41C`** | Real motion banks matched across 243 paired calls, including four restorations. `911` clears the pending mask before restarting selection. With fixed actor Y, the height control left local joint motion unchanged. With ST42 floor correction it changed actor Y and all 20 submitted matrices on 16 of 54 first requests. Compare carried Y, collision reference and weapon origins across restart. |
| **88 / `80008B90`** | `88` builds cockpit lights. Stage builder `86` supplied ST42's ambient and directional lights to the six queues. Remote Bomber `0107` used a different highlight matrix per view; removing the lights gave a constant matrix. Compare the final pixels, including a restart on the same loaded model. |
| **11705 / `8023D7A0`** | Drawable animation removal under `11945`/`11946`. The Remote Bomber comparison did not reach this call. Test two binds with a changing material or shape and an unaffected sibling. |
| **989 / `8004F384`** | Setup copies the selected position before `990`. Identify the live owner and follow the resulting model through visibility, enqueue and retirement. |
| **1945 / `800820C8`** | Join the camera segment from `638` to the [obstacle draw](stage-viewport-occlusion.md), alternate model and enqueue `103`. Check simultaneous views and unchanged collision. |
| **47 / `80007794`**, **95 / `80009068`** | The type-4 selection display preserved 32 matrices and rebuilt 32 material stages. Check for actual use by a battle body before applying these results there. |
| **207 / `80011510`** | Supplied camera histories covered two mode 3→4 handoffs and two repeats. Verify which view supplies polygons on the switch. |
| **1018 / `80051658`**, **1016 / `8005116C`** | Session quad and textured actor strips, kinds 5 and 6. In the paired software views the strips drew between Remote Bomber body lists 15 and 16; the quad followed all 16. Check native color, unchanged depth and scissor per view. |

### Rendering work that already has recovery credit

The shared native model renderer reproduces the two recorded highlight
rows and the light-removal control in `character_model_scene`. The
split Workshop smoke also exercises a real Remote Bomber package. The
native view now submits bodies and attachments before the stage in
queue 0 and separates translucent queues 2 and 5. The camera, exact
per-object masks and actor-strip/session-quad ordering still need original
frame comparisons. In the Workshop restart test the entire native
640×449 OpenGL readback at frame 0 (tick 1) matches frame 86 (tick 1
after restart). Frame 85 (tick 0) differs. This checks repeatability
within the same renderer and driver.

The next useful evidence here is a continuous sequence from the actor to
the displayed image. Reuse the existing functions:

- `1071 → 994` and the view/queue path through `189`, `103`, `104`,
  `2140`: capture a body, a changing part and its shadow or effect if
  present. Record all six queue visits, camera identity and ordering.
  `997–1001` already cover the part handlers. Try `0208`/`020E` for
  handler 3 and `0503`/`0504`/`050F`/`0510` for handler 4. Confirm
  actual visibility; the normal part census found no slots 5–6.
- `11842` light selection, `11730` texture matrix, `11796` animation,
  `11802`/`11803` material expressions, `12183`/`12186`/`12189`/`12192`
  texture-combiner construction and scheduling: carry a real textured
  `0107` highlight into a draw and capture the final pixel output. Include
  a second instance with a different tint and an overlapping translucent
  object. Keep missing normals and absent lights as distinct tests.
- `149`, `159–161`, `163`, `169`, `208`, `11866`: identify the camera
  that actually supplies polygons to each viewport on the switch visit
  and the following visit. The interlaced control uses field query
  `10994` (`80212418`) and sampler `10992` (`80212374`). Field zero
  changes viewport Y by half a pixel without moving the scissor.
  The noninterlaced control reads neither VI register. Keep the desktop
  viewport progressive; this query has no priority for that path.

## 2. Borg AI

**All 18 requested functions are credited.** The five called directly
from controller `403` are **410, 411, 412, 470 and 476**. Controllers
`410` and `411` matched 500 supplied starts per class through the next
command. The remaining integration question is which requests the live
actor accepts and how that changes its following decision.

The native [CPU fixture](../tests/host/retail_battle_motion_smoke.py)
now records the selected seat and generation, requested stick and button
edges, then verifies ordinary attack acceptance and repeat hits. The
first start/hit pairs with the recovered walk are `58/67` for `0001`,
`1/22` for `0000` and `000A`, and `40/49` for `0107`. These are
Workshop controls. `465` uses the prior
goal and `474/475` test inclusive arrival. In the original Ninja control,
`470` produced signed axes `(-19,38)` and `2108 / 8008B73C` selected
`00090000`. Replaying just the direction words reproduced the walking
history. Replaying just the stick bytes left the Ninja stationary.
The native controller now feeds the selected directions to the pad.
With a 21-HP stationary opponent, Sasuke's launches on ticks 7, 37
and 67 hit on ticks 22, 54 and 84. The previous single-lane release
pose gave 22, 55 and 85 with the same launch ticks. Swapping just the
pose profile and throw pose rows reproduced each result independently
of the hand and star graphics. Headless and split OpenGL agree on the last
command, knockout, surviving slots, final health and result.
Lane entry, node choice, RNG and class dispatch remain open.

Both eligibility helpers called by `481` already have byte matches:
`482 / 80025A14` selects other teams in mode zero and allies in modes
one and two; `484 / 80025CFC` checks candidate state including the
positive `+720` exclusion. The scan uses native participating enemies.
Check the original timer and receiver scheduling on damage and
reacquisition before adding additional filters. Neither helper needs
a new recovery assignment.

| Batch | Credited ID / entry | Native integration test |
|---|---|---|
| A | **470 / `80024D1C`** | Compare modes 0, 1 and 2 at the cutoff of 30, including zero, diagonal, opposed and saturated inputs. Capture signed output, direction, flags and the next sampled command. |
| A | **481 / `80025944`** | `478`, `448`, `420`, `422` select a candidate. Vary occupied slots, team, eligibility, distance ties, absent candidates and retirement. Verify target identity and whether `478` refreshes the goal. |
| A | **465 / `80024824`**, **460 / `8002400C`** | On the populated-node path, `460` calls `465` before replacing the previous goal. Verify that the first timer uses the old goal, then check the next refresh. |
| A | **474 / `8002507C`**, **475 / `8002512C`** | `413` uses `475` (XZ) for actor class 2 and `474` (XYZ) otherwise on its arrival checks. Test inclusive thresholds and equal XZ with vertical separation 4 at threshold 3. |
| A | **494 / `80027704`** | `419` and `492` consume a signed heading to a point. Compare coincident, behind, wraparound and threshold cases, including the downstream action. |
| B | **410 / `8001D934`**, **411 / `8001DD20`** | `403`, movement classes 3 and 6 respectively, mode 1. Pair the same situation across classes. Exercise dodge, attack readiness, no target, arrival and continued travel. Follow through steering on the next visit. |
| B | **471 / `80024DEC`**, **472 / `80024EA8`** | Direct children of `411`. Vary relative direction, distance and elevation to distinguish the two calculations. Record returned values and affected commands. |
| B | **412 / `8001E04C`** | `403`, movement classes 8, 9, 11 in modes 1 and 2. Compare a goal refresh, a retained goal and transition into battle state. |
| B | **416 / `8001EF84`**, **418 / `8001F438`** | Movement dispatcher `408`. Capture the actual step selecting each. For `418`, reuse the `462` radial search witness, then test blocked and clear paths, failed retries and carried state. |
| B | **486 / `80025F7C`**, **421 / `8001FDF4`** | `419 → 486 → 470` and `420 → 421 → 423/424`. Compare steering before and after a state change, with the same target and random stream. |
| C | **476 / `800251D0`** | `403`, movement class 7, types `0603`, `060B`, `060D`, `060F`. Compare a qualifying type and a nonqualifying peer through the following mode dispatch. |
| C | **493 / `80027634`** | `492` passes different scalar operands for specific types. Compare `0505`, `0511` and both linked-slot states of `0D02`, including the next movement and action request. |

For every batch, retain the effective input mode, movement class, actor
generation, target and teammate generations, actor/terrain/projectile
registries, initial RNG state and ordered draws, requested inputs and
accepted action on consecutive visits. Include a disabled CPU and a
human-controlled seat. If selection requires supplied state, label it
and identify the next missing producer. The original `403` comparison
already establishes a controlled call from its parent; a naturally
scheduled CPU encounter with populated registries is the stronger test.

## 3. How to refresh the list

1. Use the USA rev-0 recovery snapshot `published-tally-10375-with-battle33.json`
   (10,375 credited, 2,928 remaining) and its matching unsolved catalog
   export. The inspected TSV SHA-256 was
   `d0f0daf3c53f32b653ad3dcf944ba10c708766c9d7bd3a449dbe343473a3b663`.
   Check each requested ID against the pinned result receipts and any
   associated behavioral receipts. None of the 33 IDs remains in the TSV.
   Join by project 1 catalog ID, address and retail size to the
   [atlas](retail-code-atlas.md). All 13,303 catalog address/size pairs
   matched. Use the newer export for status; the atlas's `decomp` field
   predates behavioral credits.
2. Walk direct PowerPC branch instructions (primary opcode 18, including
   tail branches) in each bounded original text function. For AI, start
   at `403` and follow edges to function starts within IDs `403–494`,
   including edges through open functions. This visits 91 distinct IDs;
   intersect with the unsolved list. The range is a search boundary.
   Indirect callbacks, other ranges and live selection require separate
   checks. The presentation list is curated from caller and table checks.
3. For `934`, use [the program index](api-map/gg4e08-program-cues.json)
   and the bounded `decode_program` in
   [the animation analyzer](../tools/analyze/gred_animation_controller.py)
   on the exact indexed DOL. Count distinct program starts with opcode
   `08`, then join local/common bank choices to normal installer IDs.
   **318 of 3,798 program starts**, 316 distinct command sites, **145 of
   206 normal Borgs**. Programs can share command tails. This measures
   potential reach; it does not count visible changes or live dispatches.
4. Return the smallest reproducing input, original caller and return,
   ordered state changes, a negative control, the first downstream
   consumer and any supplied inputs. For visuals include camera, model,
   part, pose sample and draw order on the same visit. Keep source, assets,
   raw traces and original captures in private evidence storage.
