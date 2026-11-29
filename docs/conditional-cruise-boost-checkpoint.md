# Normal cruise boost: conditional installer branches

The [receipt](api-map/gg4e08-cruise-boost-conditional.json) covers the
remaining **six** normal Borgs with a static type-3 candidate. Alongside
the [earlier five-Borg comparison](cruise-boost-cohort-checkpoint.md),
this resolves all **11** normal candidates in the roster index:
**ten** match the native meter and exit policy on **3,621** bounded unit-rate
visits; **one** installs a different movement type.

| Normal Borg | Selected source spec record | Selected movement type | Source boost clock / debit / refill / delay |
| --- | ---: | ---: | --- |
| Death Head, Machine Head | 0 | 3 | `60 / 50 / 2000 / 0` |
| Eagle Jet | 1 | 3 | `30 / 50 / 50 / 16` |
| Victory Jet | 2 | 3 | `30 / 50 / 50 / 16` |
| Death ICBM | 0 | 3 | `30 / 50 / 50 / 16` |
| Death Bomb | 0 | 10 | Not replayed as cruise |

The fixture supplies each member's entire role-0 spec bank to the real
normal installer, including the sibling rows for the Jets. The installer
selects the observed pointer and configuration; the fixture does not
substitute the desired row. This spec record is independent of the
visual `body-record=0` in the portable packages.

Death Head and Machine Head open the latch on visit **61** and
can exit on **62**. Held depletion exits on **201** without refilling
on that visit. The next released visit, **202**, refills **2,000**;
the fresh press on **203** receives the next refill and spends **50**,
leaving **3,950**. That restart continues past latch readiness until
its own depletion, then exits on **283**. Zero delay does not bypass
the old boost flag or create a fresh press by itself.

`--conditional-cruise-boost-test` opts in the two Heads and two Jets
using the existing cruise row. It preserves the authored height,
steering, trajectory, combat, and the Jets' exact entry clips (`2:0`
and `4:6`). Death ICBM's authored grounded package does not change,
even though its observed source prefix matches. Death Bomb's normal
installer selects type 10, not the shared type-3 controller. Neither
gets a cruise row. No default extraction, form, floor, terrain,
combat timing, or HUD behavior is changed.

The **1,889** new matched visits ran through the same bounded input
and lower-handler prefixes as the earlier comparison, not through an
original scheduled flight. GCC `-O2`/O2-source and Clang
ASan/UBSan/O1-source produced byte-identical receipts. The earlier
Blue Striker and five-Borg receipts also reproduced unchanged.
Across **2,728** file pairs in fresh 206-package extractions, the
flag changes only four gameplay/source-index pairs and the
top-level receipt. All four installed Borgs ran the 123-frame
headless Battle Test against Sasuke. The script counted **5 → 29**
boost updates for each, with unchanged shot and hit totals. These
counts include a scripted restart, so they do not measure the
full source latch.
Python unit discovery: **1,219 passed, 146 skipped**.

## Reproduce

Build [`retail_blue_striker_boost_fixture.cpp`](../tests/host/retail_blue_striker_boost_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate),
then run:

```sh
python3 -B tools/build_native.py --tests native_blue_striker_boost,normal_blue_striker_boost --jobs 1
python3 -B -m tools.analyze.retail_cruise_boost_conditional \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/blue-striker-boost-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_blue_striker_boost /tmp/opencode/conditional-cruise-boost.json
```

Use the [extraction recipe](retail-roster-extraction.md#conditional-cruise-boost-test)
to try the four installed packages.
