# Complete Borg movesets: recovery handoff

GG4E08 USA rev 0 · 30 December 2026 · 10,979 credited / 2,324 open.
Catalog IDs are decimal. Function entries and model IDs are hexadecimal.

## Current priorities

The [historical list](api-map/gg4e08-moveset-gaps.tsv) now has **552 of
643 credited**. All 381 entries above `review` and all 305 originally
identified normal installer/profile functions have credit, including
the shared selector `1393` among the broader 381. The [remaining 91
review leads](api-map/gg4e08-moveset-review-10979.tsv) comprise 81 corrections,
seven verifications and three transition requests. The preceding
export (`15fc686c`, tally at `421a9ed`) has [93 leads](api-map/gg4e08-moveset-review-10977.tsv).
The `00219b6a` export matches the two exact links in `4463ecf`.
The [AI and presentation list](battle-recovery-handoff.md)
has no outstanding reassignment. The separate
[controller calibration request](battle-recovery-handoff.md#controller-calibration)
is `11000/8021286C`.

All 6,781 receipt hashes matched. The contact tally retains all prior
receipts and adds `4004/800E1B64` (372 bytes) and `6082/8013A1FC`
(580 bytes). For `4004`, preserve the beam variant allocation exceptions
and the lack of a stock debit in the initializer. For `6082`, registration
failure masks the entry phase increment. Compare success with persistent
line endpoints and refusal with a slot-zero refund and detach. Check live
pose and endpoint lifetime before integrating either carrier.

The earlier change from the
[previous 96](api-map/gg4e08-moveset-review-10974.tsv) is confined to
`2949/800B5C5C`, `4134/800E89D8` and `4793/80104758`. Their class-three
projectile flight comparisons start in phase one with tracking disabled
and empty collision grids. Launch-to-flight reachability, contact,
allocation and retirement still need scheduled evidence.

| Priority | IDs and next comparison |
|---|---|
| Contact and special carriers | `7309`, `3813`, `967`, `3169`, `4653`, `6316`, `7724`, `9659`, `4624`. Check registration, refusal, lifetime and stock return independently. |
| Later attack phases | `2908`, `2943`, `3543`, `3547`, `3551`, `3980`, `4993`, `5678`, `6353`, `8210`, `8214`. Preserve the exact predecessor, stock operation, selected successor and next visit. |
| Additional gates and stock calls | `1751`, `6173`, `5211`, `5228`, `6647`, `2809`. Confirm reachability from the installed normal path. |
| First-handler transitions | `1208/8006037C`, `1231/80061EF0`, `1233/80062284` at `802D36A8` slots 9, 22, 23. Retain scheduler state on both sides of each transition. |

For the [native rifle test](live-b-p076-checkpoint.md#native-grounded-rifle-test),
the most useful next evidence is a scheduled grounded re-press, an
empty-channel control and an airborne successor. Record the signed upper
event, blend clock, target refresh, action flags, payment and cleanup
through the next accepted input. These are execution gaps even with
credited phase functions.

## Historical audit · 21 December · 10,410 credited

The original first request was `1393 / 80069DD0`. All six probes in the input
arbiter call this normal selector. Its two lookup helpers and the row
commit already have credit. The earlier [64-slot result](battle-recovery-handoff.md)
covers table `802D37A8`; it does not close the selector or the Borg
callbacks. Original execution in a fixture and independent recovery credit
are separate checks.

The [function list](api-map/gg4e08-moveset-gaps.tsv) has **643 unique open
IDs** across 3,044 inspected functions. It includes speculative leads.
**305** are directly named by the normal installers, their callbacks or
their selected action paths for **153 of 206** Borgs. The other 53 still
depend on shared selection and may have missing later phases, weapons or
cleanup. The [completion tracker](borg-recovery-coverage.md) remains at
**0/206**.

### Original first requests

Start with these nine functions. A linked byte match can close a catalog
entry. For behavior comparisons, the controls below distinguish the
relevant outcomes. Retain the caller, pre/post state, return and next
scheduled visit. Keep fixture-supplied inputs explicit.

| ID / entry | Route and comparison |
|---|---|
| **1393 / `80069DD0`** | [Normal selection](../tests/host/retail_action_selector_fixture.cpp) from `80069A88`, `80069B10`, `80069B98`, `80069BF0`, `80069C50`, `80069CB0`. Compare modes −1, 0, 1 and 2, target absent/present, signed sectors, positive counter and flat choice-3 exception. Check refusal versus a zero row (`0205`), disabled first slot and untouched second slot. Use explicit `1397` as a separate control. |
| **2560 / `800A3F74`** | [Tao Master `0801` B](api-map/gg4e08-live-b-stock.json): debit at `800A4028`, type-0 request at `800A403C`. Check visit 23, key 125, repeat and mode-1 refill. Vary carrier and shape availability independently. |
| **6141 / `8013CE30`**, **6150 / `8013D600`** | [Gold Hero `0802` B](api-map/gg4e08-live-b-stock.json): check at `8013CEB4` on visit 52, debit at `8013D74C` and key-45 request at `8013D77C` on 53. Compare the first press (debit on 21), empty stock, and a press during refill. Keep the other form's `8013D78C` arm separate. |
| **3770 / `800D8470`** | [Thunder Robot `0404` X](live-wire-stock-checkpoint.md): debit `800D84B8` then wire request `800D84C8` on visit 28. Compare no press, no carrier, no shape and successful bind. Only the two failed allocations immediately return stock, at distinct sites. Check physical return on visit 30 in the shape-refused case. |
| **3414 / `800C95D8`**, **3415 / `800C96C0`**, **3284 / `800C3D2C`** | Machine Red `0600`: `800C9634` is the call **inside 3414** requesting program `2:0`. Compare [cue, debit and allocation](api-map/gg4e08-attack-transactions.json) and [rifle initialization](api-map/gg4e08-rifle-bucket.json). Check key 21, matrix 7, group bind, no target, late insertion and pool failures. [p076](live-b-p076-checkpoint.md) supplies close-B refusal of the rifle, single versus paired keys, one debit on visit 28 and distinct carrier returns. |
| **4231 / `800EC1F4`** | [Ultimate Cannon `0C04`](api-map/gg4e08-type71-contact.json): type-71 factory, charged-X call sites `800B0FF4` and `800B13EC`. The isolated factory comparison starts after input. Compare owner `+0x6EA` values 0, 1 and 2, including the final segment request on exit, denied segment/shape and an out-of-radius miss. |

The scheduled call sites establish `2560`, `6141`, `6150` and `3770`
as executed callers in those cases. The other five requests have bounded
fixture evidence. None of the nine is a claim that its entire enclosing
move has been observed.

### Original requests by family

| IDs / entries | Why and what to vary |
|---|---|
| **1960 / `80082FC4`**, **1970 / `80083524`**, **1978 / `80083E64`** | Type-0 active update and two helper leads. `1960` and type-2 active `800C4088` both call `1970`; `3284` calls `1978`. Vary target, stage crossing, contact latch and expiry. Separate type-0 contact, shape return and later slot return ([p125](live-b-p125-checkpoint.md)) from rifle continuation. The two static release maps reference 27 and 30 models respectively. |
| **1467 / `8006F11C`**, **1468 / `8006F268`** | Type-14 initializer and its direct child. Check selector byte at factory-row `+3`, group bind at `8006F1AC`, key 0 for Normal Ninja and key 4 for Sasuke. Compare the other five [candidate models](api-map/gg4e08-small-projectile-roster.json) independently. Their B projectile is distinct from the type-15 X bomb. |
| **6410 / `80148874`**, **6411 / `80148968`**, **6412 / `80148AB0`** | B-shot phase table `8033ED0C`, 13 normal models in the `07xx` family. Compare entry, wait, cue, repeat, exit and interruption before/after publication. |
| **4985 / `8010A508`**, **4987 / `8010A5D0`**, **4988 / `8010A6B0`**, **4989 / `8010A78C`**, **4996 / `8010AF04`**, **4998 / `8010B02C`** | Ten `03xx` models reference the family and phases. `4988` and `4996` call `4998`. Compare close versus ranged, stationary versus moving and the actual selected substate before carrying a result to another model. |
| **2842 / `800B0FA0`**, **2843 / `800B1048`**, **2847 / `800B136C`** | Join the two charged-X arms to `4231`. Check charge below/at threshold, interrupted release, ownership and child retirement. Keep the type-11 segment's hit history separate from the parent. |
| **5833 / `801309B8`**, **5840 / `80131080`**, **5841 / `80131184`**, **5844 / `801313BC`**, **5851 / `801316E0`** | Workshop Remote Bomber `0107` and siblings. Check the real model guard: `5844` has indexed calls for `0103` and `0106`. Do not give either payload to `0107` from a shared phase. Compare [B](api-map/gg4e08-bomber-b-sequence.json), [remote X](api-map/gg4e08-remote-x-sequence.json), absent parent and already-retired parent. |
| **3098 / `800BB6E4`**, **3122 / `800BC65C`**, **3123 / `800BC72C`** | Sapphire and Ruby Knight `0208/020E`: ranged family and close phases. Check the distance gate at `800BC6AC`, hit/miss and cancellation with each model's own weapon state. |

The companion table `802D36A8` has open slots 9, 22 and 23:
`1208 / 8006037C`, `1231 / 80061EF0`, `1233 / 80062284`. These are lower
priority until a transition selects them. Ordinary nonzero candidate rows
use `[61,0]`; the zero-row controls attempt first slot 1. Never schedule
a handler solely because its pointer exists.

### Scope of the historical function list

The `priority` column groups by strongest indexed evidence. The requests
above set the work order. Each row retains all other links. `model@site`
names a call instruction, `model:group` a static action candidate,
`callee-of` a caller entry, and `-target` the called function. Model IDs
use lowercase to match the API maps. A dash means no further context.

| Strongest link | Unique open IDs | Interpretation |
|---|---:|---|
| `scheduled` | 4 | Recorded stock, release or wire calls in the selected live replays. |
| `fixture` | 5 | Original selector, input, transaction, bucket or segment comparisons. |
| `payload` | 36 | Actor-linked release, parent or descendant sites from ten roster maps. |
| `installed` | 293 | Remaining installed callbacks and selected profile paths, including guarded alternatives. |
| `direct` | 40 | One direct call or branch from a selected path, shared root, payload, update or fixture. No model attribution inherited. |
| `alternate` | 3 | Additional static installer profiles; no normal selection established here. |
| `review` | 262 | Other gate, stock, shape, return, factory, update or slot leads. Check actual use before assigning. |

Within the 305 open installer/profile functions, there are 11 installers,
13 pre-callbacks, 15 post-callbacks, one main callback, 15 family entries,
17 substate entries and **233 of 469 indexed phase functions**. Those
phases alone touch 113 models. The shared selector is counted separately.
The atlas recognizes phase prefixes and specific guards; later indirect
dispatch, explicit continuations, transformations and class events can add
more dependencies. Static cells can also be unreachable. The report
does not prove a minimal or exhaustive set of functions required to play.

## Native work that remains

- Reuse the credited conditioner and charge logic `1354–1355`, arbitration
  `1386`, lookups and commit `1394–1397`, dispatch `1061`, and program
  request/interpreter `924/926`. Match both saved slots, priority, timing,
  cancellation and the next input. The [installer map](retail-code-atlas.md#standalone-profile-selection)
  enables charge for 62 normal actors, versus 78 across all alternatives.
  Test movement-driven moves too: [19 X Fly actors](type2-fly-cohort-checkpoint.md)
  have no ordinary or charged X row.
- Resolve program choice and event ownership. The [cue map](retail-code-atlas.md#first-cues-in-the-original-vm)
  still stops at 19 unsupported prefixes and one refused choice table.
  A marker alone does not establish the release visit or weapon.
- Bind confirmed operands via portable declarations. Track actual check,
  payment, refill and return (`1440–1442`), attack group (`2087`), contact
  (`585`), HP (`678`), credit and independent retirement of each child.
  Compare interruption, misses, full pools, same-slot reuse, KO and
  replacement. Preserve refusals for unsupported paths. The existing basic
  attacks and scoped native tests do not establish a complete moveset.

## Reproduce

For the current snapshot, use `published-tally-10979-with-contact.json`
and the `00219b6a` export of `retail/gg4e08/reference/unsolved-functions.tsv`:

```sh
python3 -B -m tools.analyze.retail_moveset_gaps "$CONTACT" "$UNSOLVED10979" --credited 10979
```

To compare against the preceding snapshot, use `published-tally-10977-with-flight.json` and the matching
`retail/gg4e08/reference/unsolved-functions.tsv` from `15fc686c`.
Set `CONTACT` to `published-tally-10979-with-contact.json` beside the
local `challenge/` directory. The second command checks both exact
links, the full change in receipt hashes and the new report.

```sh
python3 -B -m tools.analyze.retail_moveset_gaps "$TALLY" "$UNSOLVED" --credited 10977
python3 -B -m tools.analyze.retail_moveset_gaps "$TALLY" "$UNSOLVED" --credited 10977 --contact-tally "$CONTACT"
```

The prior comparison uses `--credited 10974`, the
`published-tally-10974-with-priority-controls.json` tally and the
`d650a9dd` export. For the historical report, omit `--credited`.

Use `published-tally-10410-with-display-animation.json` and the matching
`unsolved-functions.tsv` (reference revision `7be1f4352411e92252633aa30dacb883ac91a01e`).
The [auditor](../tools/analyze/retail_moveset_gaps.py) pins both digests,
the USA DOL identity and the atlas. Keep these external inputs local.

```sh
python3 -B -m tools.analyze.retail_moveset_gaps "$TALLY" "$UNSOLVED"
python3 -B -m unittest discover -s tests/unit -p 'test_retail_moveset_gaps.py'
```

For this snapshot I checked all 6,196 receipt hashes, all 13,303 catalog
address/size pairs against the atlas and all open IDs against project 1.
I also checked the 9,041 indexed calls in the inspected functions and
both 64-entry tables against the original DOL. These are separate source
checks; the default command reproduces the metadata join. For a refresh,
verify the newer tally and export together, update the pins, and pass
`--output` with a fresh path. Review the changed IDs before replacing the
published report. The atlas's older `decomp` column cannot settle status.
