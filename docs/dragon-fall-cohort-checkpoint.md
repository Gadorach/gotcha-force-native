# Normal type-4 Dragon fall contact, second cohort

The [receipt](api-map/gg4e08-dragon-fall-cohort.json) follows the two
falling attack shapes for Cyber Death, Cosmic, Cyber, Machine, Space,
and Mechanical Dragon. Combined with the [first fall checkpoint](live-dragon-fall-checkpoint.md),
both wings have now reached the original HP writer on all 12 exact
normal type-4 Dragons. These are scheduled two-actor replays on the
original `st42` grids, not tests of a native fall attack.

| Normal Dragons | Archive group / wing steps | Radius | Right-side contact | Left-side contact |
| --- | --- | ---: | --- | --- |
| Cyber Death, Cyber | 6 / 7, 6 | 380 | 188: 44 HP | 185: 44 HP |
| Machine, Mechanical | 6 / 7, 6 | 190 | 186: 22 HP | 182: 22 HP |
| Space | 4 / 5, 4 | 195 | 190: 22 HP | 191: 22 HP |
| Cosmic | 4 / 5, 4 | 390 | 194: 44 HP | 193: 44 HP |

The table lists the no-jump receiver trials. Each side selects a
different wing, verified from the attack and receiver descriptors at
the live amount call. The Cyber pair needs a wider left-side
placement. The six distant controls publish both shapes but produce
no HP write. Both shapes leave on landing entry. The actual landing
visit depends on the layout; Machine and Mechanical also have a
slightly raised root on the visit that selects landing in the hit
layouts. Root Y and selector change are recorded separately.

## Cosmic Dragon can hit again during one fall

From each of the two same opening positions, Sasuke either remains
neutral or holds jump on visits 170–201. The neutral controls get one
44 HP hit with token 4. In the jump trials, each wing independently
produces the following sequence against one Sasuke:

| Visit | Receiver history after the hit | HP before → after | Requested / removed / credited |
| ---: | --- | --- | --- |
| 185 | `2` | 180 → 136 | 44 / 44 / 44 |
| 189 | `2, 3` | 136 → 101 | 35 / 35 / 35 |
| 190 | `2, 3, 4` | 101 → 79 | 22 / 22 / 22 |

The original amount record and the selected wing stay the same
within each trial. This rules out a one-hit-per-fall rule for Cosmic
Dragon in those layouts. It does not establish a universal re-hit
rule, explain the decreasing requests, or prove that other Dragons
can hit again. There are no further HP writes through visit 260.

The additional cohort covers **5,200 visits and 18 original HP
writes**, including **six distant miss controls**. No native attack,
collision, reaction, or package defaults changed.

GCC with the O2 source module and Clang ASan/UBSan with the O1 module
produced byte-identical receipts. The first fall and second flight-meter
receipts regenerated unchanged.
Python unit discovery: **1,327 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_dragon_fall_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/dragon-fall-cohort.json
```
