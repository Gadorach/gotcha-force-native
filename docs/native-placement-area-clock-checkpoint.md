# Native scale clock and inert placement-area tail

Two independent opt-ins extend the [authored terminal area](native-placement-terminal-area-checkpoint.md):

- `placement-terminal-area-scaled` uses a binary32 scale accumulator.
  It adds and caps the **scale**, then multiplies by a declared base
  radius. It is an alternative to the linear-radius row, not an
  overlay on it.
- `placement-terminal-area-tail` delays the child carrier's return
  after its shape closes. It applies to either area clock. A tail has
  no shape, drawing, query, or stock token. The parent and the area
  can already have returned both shape slots while the child cell
  is still occupied.

The authored comparison uses the numbers from the
[loaded key-20 shape clock](remote-area-policy-checkpoint.md), not its
recipient or damage rules:

```text
placement-terminal-area-scaled=parent|command|310|0.01|0.1|1.25|16|5
placement-terminal-area-tail=parent|33
```

In this comparison, the child binds on visit **1**, publishes and
queries on **2–17**, closes the shape on **18**, and returns its
carrier cell on **51**. The native test checks all 17 bound radius
bit patterns, including the initial value and saturated 387.5.
The parent still returns stock on visit 2 and its cell on visit 3.
An opponent can enter the old radius during the tail without being
hit. The shape-refusal path never enters the tail.

The delay is counted from normal shape closure, not from binding or
from the last query. If the owner leaves participation before shape
closure, the area follows the usual early close and next-visit
retirement. If the owner leaves during an inert tail and the round
continues, the cell is released on that visit.

No extracted package selects these rows. The test does not bind
original keys **19/20**, SDK view descriptors or their rendering,
self/ally/sibling contact and credit, or changed-rate clocks.

The loaded source receipt reproduced byte-for-byte. The native clock
and tail controls passed in ASan/UBSan and an optimized build. The
desktop smoke exercised scaled and linear areas on both Bomber rigs:
the ring vanished at shape closure, not carrier return. Installed
B-only, close-only X, reserve readiness and legacy gameplay checks
also passed. Python: **1,152 passed, 129 skipped**.

## Reproduce

Prepare the [matched Remote X and Time B packages](native-placement-terminal-area-checkpoint.md#reproduce).
The headless smoke modifies only disposable copies.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_terminal_area_smoke.py \
  build/direct/gf_native local/remote-bomber-x-close local/content/native-battle-mvp-v1 --scaled
```
