# Installed ground-drop limits and the normal-roster census

`--ground-drop-limit-test` originally installed the two downward thresholds from the
[natural st42 walk comparison](natural-ledge-checkpoint.md):

| Normal package | Appended row | Decision on the witnessed 100-unit drop |
| --- | --- | --- |
| Gatling Gunner (`0102/0`) | `ground-drop-limit=40` | Preserve root Y and fall, as in the authored default on this drop |
| Machine Red (`0600/0`) | `ground-drop-limit=140` | Snap to the lower floor instead of falling |

The extractor checks the exact normal AFS member and actor record,
level-one HP, authored animated walk profile, and the pinned source
receipt. Nothing about pace, clips, attacks, body shape, or the upward
step limit is replaced. Default extraction does not enable the row.
The [p076 ledge follow-up](ledge-p076-checkpoint.md) expands the exact
opt-in to Cyber Mars, Proto Red, and Proto Mars. This binding is the
downward decision only: it does not supply the retail fall clock or
Machine Red's later world correction.

Both 206-package extractions compare across **2,712** file pairs.
Only the two gameplay/source-index pairs and the top-level receipt
differ. A repeat of the final opt-in extraction and the census
reproduced their files byte-for-byte. The installed headless runs
load and submit both exact normal bodies with an independently
moving Sasuke:

| Subject | Crossing tick (both) | First lower-floor contact, default → opt-in |
| --- | ---: | ---: |
| Gatling Gunner | 30 | 50 → 50 |
| Machine Red | 20 | 40 → 20 |

At the crossing, Machine Red changes from airborne at Y=110
to grounded at Y=10 without changing the X/Z approach. GCC `-O2`
and Clang ASan/UBSan report the same results. Python unit discovery:
**1,228 passed, 146 skipped**.

## Wider candidates, not bindings

The [ground-step census](api-map/gg4e08-ground-step-census.json)
joins the 206 standalone normal installer selections to their exact
class configurations. For the **138** type-0 selections, these are the
raw `config+0x54` coefficients:

| Limit at unit scale | 35 | 40 | 50 | 60 | 70 | 80 | 140 | 150 | 200 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Candidates | 2 | 70 | 26 | 3 | 2 | 13 | 14 | 4 | 4 |

The source writer computes `+0x674 = binary32(config[0x54] × B4)`.
At unit scale, 116 of these coefficients classify a 100-unit drop
as over the limit and 22 leave it within the limit. Those are
arithmetic buckets, not 138 runtime support verdicts. The census
does not verify live scale, floor selection, contact, alternate
routes, or gameplay admission. The opt-in still requires a
separate loaded witness for each named package.

The [scaled-ledge follow-up](scaled-ledge-checkpoint.md) shows why
the live scale and its refresh boundary cannot be inferred from the
coefficient alone. It does not change these installed constant rows.

## Reproduce

Make two fresh extractions, adding `--ground-drop-limit-test` to
the second. Both use:

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/new/borgs --role-clips --source-pace --action-clips --basic-shot-test
```

Then run the installed-package smoke. It binds the exact primary
st42 collision grid to the native view and checks both rendered
bodies. Stage presentation uses the supplied native art.

```sh
python3 -B tools/build_native.py --tests installed_ground_drop_limit --jobs 1
PYTHONPATH=. python3 -B tests/host/ground_drop_installed_smoke.py \
  build/direct/installed_ground_drop_limit /path/to/base /path/to/enabled \
  "$GF_STAGE_ART" "$GF_RETAIL_ROOT/files/afs_data.afs"
python3 -B -m tools.analyze.retail_ground_drop_binding \
  "$GF_RETAIL_ROOT/sys/main.dol" /tmp/opencode/ground-step-census.json
```
