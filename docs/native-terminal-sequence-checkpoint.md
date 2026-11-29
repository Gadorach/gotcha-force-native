# Live authored Remote terminal sequence

An installed three-Borg test now runs two actual paid Remote B
releases, one X command, and the sibling’s automatic terminal closure.
It uses the shared native scheduler, view, and pre-area receiver
publication. Disposable copies of the normal Sasuke, Remote and Tau
profiles declare the flat pose, opening phases, 20 receiving shapes,
carrier motion, area clock, indexed amount, and reaction. No source
poses, roots, hit state, stock, or clocks are injected after the round
starts. The warmup and input visits are declared test inputs, not a
match to retail cold start.

## What matched

Compared with the pinned [geometry](api-map/gg4e08-remote-area-geometry.json),
[amount](api-map/gg4e08-remote-area-damage.json) and
[cascade](api-map/gg4e08-remote-area-cascade.json) receipts:

- Both paid points are within **0.000035 units**. All eight sampled
  parent countdown and speed values match exactly; carrier roots are
  within **0.00004 units**. Both areas inherit their native parent’s
  committed root, and all **32 published radius words** match.
- The three published spheres selected by the source HP writer have
  native centres within **0.000008 units**. This compares the geometry
  at those descriptors; it does not assert a native descriptor winner.
- Area 3 requests and removes **4**, **4**, and **17 HP** on visits
  **2** (Remote), **3** (Tau), and **8** (Sasuke). It requests **4 HP**
  on the sibling on visit **5**, removes **1**, and writes no body
  credit for that contact. The self-hit adds no outgoing credit,
  and the ally and opponent writes add 4 and 17 to their own ledgers.
- X closes parent 1 on visit **1**. Sibling destruction closes parent 2
  on **6**, without a second X. Stock returns on **2/7**, parent cells
  on **3/8**, area shapes on **18/23**, and area cells on **51/56**.
  Area 4 never writes body HP in this run.

## What differed

| Visit | Area | Source broad diagnostic | Native broad | Source and native narrow | Native narrow without retention |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 3 | `31B85` | `01800` | `01000` | `01000` |
| 3 | 3 | `7FB85` | `41800` | `41800` | `41000` |
| 8 | 3 | `F7BC7` | `E08C3` | `E0842` | `E0042` |
| 19 | 4 | `30B85` | `00000` | `00000` | `00000` |

The broad columns are not equivalent: the source diagnostic uses
published fields with displacement history, while native uses the
current pose bounds. These masks are geometry observations, not pair
admission. In particular, native area 4 does **not** reproduce the
original broad candidates at visit 19.

All three actors remain at their existing roots on the hit visit and
move on the next visit. The first airborne roots differ from the
[source trace](api-map/gg4e08-remote-post-hit.json) by **1.449528**
(Remote), **0.467856** (Tau), and **0.103544** (Sasuke) units. The test
uses an authored 45-degree outward launch, not source per-contact
pitch or yaw. Turning off only retained locals changes two sampled
narrow masks without changing HP or root motion. Turning off flight
and its retention leaves area 3’s three body writes unchanged but
lets area 4 hit all three actors. The normal run’s misses are not a
blanket veto on a second token.

The [authored contact-origin policy](native-area-origin-reaction-checkpoint.md)
now runs as a separate comparison on this same layout. It matches
all 141 above-floor roots without relying on the fixed 45° assumption.

This checkpoint adds only a test. It does not match all intermediate
geometry, joint-12 look/cache, original reaction or landing, carrier
art, requested-HP body credit under overkill, or either retail key
**19/20**. Package defaults are unchanged.

## Reproduce

Use installed normal Sasuke, Tau and Remote packages, with Remote’s
exact B and close-only X opt-ins. Supply the native MVP stage art; the
test uses its own bounded flat floor.

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_terminal_sequence_smoke.py \
  build/direct/bomber_placement_launch "$GF_BORG_ROOT" "$GF_STAGE_ART"
```

The three installed runs agreed under Clang ASan/UBSan and GCC `-O2`.
The placement, opening-pose and retained-pose regressions passed.
The [original geometry receipt](remote-area-geometry-checkpoint.md)
reproduced byte-for-byte using the existing bounded source fixture.
Python: **1,209 passed, 129 skipped**.
