# Installed short-ledge limits

`--ground-drop-short-ledge-test` originally installed one constant
`ground-drop-limit` row on each of these three exact normal packages:

| Package | Limit | Original witness |
| --- | ---: | --- |
| Sasuke (`000A`) | 40 | Departs at the 45-unit `st03` crossing |
| Acceleration Ninja (`0004`) | 50 | Snaps at exact equality on `st03` |
| Alien Worm (`0501`) | 70 | Snaps at exact equality on `st01` |

The extractor checks the pinned [short-ledge receipt](short-ledge-checkpoint.md),
the normal archive member and actor role, and the authored
animated walking profile. The [p125 follow-up](ledge-p125-checkpoint.md)
adds three exact normal packages at `40`. The older `--ground-drop-limit-test`
is still a separate option for [Gatling Gunner and p076](installed-ground-drop-checkpoint.md). Neither
option is on by default; their sets are disjoint and the flags
can be used together. No other normal or form inherits a row
through a shared coefficient.

Across **2,712** file pairs, only three gameplay files, their
three source indexes, and the top-level extraction receipt
changed. The default and repeated outputs were byte-identical
to their respective baselines. Adding the new flag to the
legacy-enabled extraction changed the same seven files.

The headless test loads the actual generated profiles, rigs,
and motion banks and walks each actor on the matching primary
stage grid. It compares the entire approach, the accepted X/Z
and the independently moving peer at the crossing before
comparing the support decision.
The view uses supplied arena art and submits both installed
bodies. This does not reproduce the original world correction
or the source approach pace.

| Package | Actual native drop | Crossing tick | First lower-floor contact, default → opted in |
| --- | ---: | ---: | ---: |
| Sasuke | ≈42.977 | 38 | 38 → 52 |
| Acceleration Ninja | ≈46.020 | 23 | 37 → 23 |
| Alien Worm | 70 | 42 | 59 → 42 |

At the native walking pace, the two `st03` actors sample a sloped
lip before taking the decisive step. Those shorter drops still
distinguish 40 and 50 from the 45-unit default. The installed
`st01` walk keeps the full 70-unit equality case.

GCC and Clang ASan/UBSan produced identical installed results.
Enabling both extractor flags kept those results, and the earlier
Gatling Gunner/Machine Red test was unchanged. Python unit
discovery: **1,243 passed, 146 skipped**.

## Reproduce

Make two fresh extractions. Pass `--ground-drop-short-ledge-test`
only to the second:

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/new/borgs --role-clips --source-pace --action-clips --basic-shot-test
```

```sh
python3 -B tools/build_native.py --tests installed_ground_drop_limit --jobs 1
PYTHONPATH=. python3 -B tests/host/ground_drop_installed_smoke.py --short-ledges \
  build/direct/installed_ground_drop_limit /path/to/base /path/to/enabled \
  "$GF_STAGE_ART" "$GF_RETAIL_ROOT/files/afs_data.afs"
```
