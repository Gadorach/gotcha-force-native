# Opt-in normal Remote Bomber X: close only

`--remote-bomber-x-close-test` adds fresh X to the exact
normal `gg4e08:0107` Battle Test. It requires the separate
[`--remote-bomber-placement-test`](remote-bomber-placement-package-checkpoint.md)
and changes no B behavior. Without the X flag, the Remote opt-in
remains B-only. The flag is compatible with either Time Bomber
opt-in; it does not make Remote a reserve.

X closes the oldest published parent owned by the caller, without
spending stock, starting an action, or requesting a child. The
parent's shape closes on the command visit, its stock returns on
the next visit, and its carrier cell becomes reusable one visit
later. A press at full stock refuses, and held X does not close the
next parent.

The extractor pins the [loaded original X receipt](remote-x-sequence-checkpoint.md):
exact normal member 505, channel 0, first-parent selection in both
cell orders, and the same parent return schedule across area
allocation failures. It emits the [shared native command](native-placement-command-checkpoint.md)
as one row in `gameplay.txt`:

```text
placement-command=x|placement-stock|parent|first-placed-v1
```

**This is not retail detonation.** The original issues a key-20
area request. This opt-in makes no such request and adds no damage,
terminal art, X animation, or area allocation behavior. Original
simultaneous B+X, interruption, and airborne behavior are not
inferred.

With either Time option, adding X to a matched 206-package extraction
changed only Remote's `gameplay.txt` (one row), its source index, and
the roster index. A fresh B-only extraction was byte-identical to
the prior baseline. Both generated package combinations passed the
headless X smoke. The sanitizer placement and reserve readiness
checks and the installed reserve queue smoke also passed. Python:
**1,147 passed, 129 skipped**.

## Reproduce

First generate the matching B-only package as described in the
[Remote placement checkpoint](remote-bomber-placement-package-checkpoint.md#reproduce).
Then extract to a new directory:

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  local/remote-bomber-x-close --role-clips --source-pace --action-clips \
  --basic-melee-test --remote-bomber-placement-test --remote-bomber-x-close-test

python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_command_smoke.py \
  build/direct/gf_native local/remote-bomber-x-close local/content/native-battle-mvp-v1 \
  --control local/remote-bomber-placement
```

The smoke uses the generated profiles as-is: it compares the
B-only control with two paid placements followed by two fresh X
commands, checks both stock and carrier returns, and verifies no
child or contact damage appears in this isolated run.
