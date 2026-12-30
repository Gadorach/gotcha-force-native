# Normal Borg recovery tracker

**206/206 normal Borgs have authored-playable packages. 0/206 are
verified as complete retail recoveries; 206 remain at that bar.**

For open function IDs and the distinction between missing recovery and
native integration, see the [moveset handoff](borg-moveset-recovery-handoff.md)
and [per-function list](api-map/gg4e08-moveset-gaps.tsv).

The [generated tracker](api-map/gg4e08-recovery-coverage.json) joins the
[Borg API map](borg-api-map.md), the bounded normal installers and
selected published replays. Each normal Borg has a row for its authored
capability, selected actor-data record, static action profile, and linked
movement, action, combat, resource and form evidence. It is a starting
index, not an inventory of every historical replay.

| Area | What the linked evidence covers |
| --- | --- |
| Movement | A declared wall pass for all 206, plus scoped movement or resource comparisons. Forty-nine have a native-matched movement slice in this index, not complete locomotion. |
| Action selection | All 206 are mapped to 158 installer-selected profiles. The atlas's 4,142 static selector candidates are not a move count. Sixteen Borgs have at least one scheduled source action route linked here. |
| Combat | The bounded receiver-factor pass covers all 206. The type-0 contact study covers 31 model/key pairs on 25 Borgs, and the slot-return interval is matched in 15 authored packages. There are five live type-0 B routes and four live type-2 rifle B routes joined from input through retirement. |
| Resources | All 206 have source stock startup observations at levels 1–10. Ten have matched stock accounting for exact live routes. |
| Forms | Six normal participants have detached source/native comparisons across two temporary forms and two fusion pairs. None establishes live form publication, a full split, or separate roster admission. |

## Read a row

- **Static** names a code or data candidate. **Source-bounded** means
  original code ran with declared test inputs or at isolated call cuts.
  **Source-live** means the specific route ran in a scheduled original
  replay. Neither means hardware or whole-match equivalence.
- **Native-authored** means native behavior ran but was not matched to
  retail. **Native-matched** applies only to the named comparison
  (for example, slot return at hit +3, not the rest of the shot).
- **Blocked** preserves a refusal or unsupported boundary; it is never
  counted as a pass. Receiver-only roles appear in the row without
  adding another attacking subject. Counts overlap; don't sum them
  or turn them into a percentage.
- An actor-data record can be nonzero on the normal roster. For example,
  `0620` selects record 2 and has a matched boost slice, but the
  type-0 contact study explicitly declines its two record-2 keys.
  Likewise, Gold Hero's `0803` destination is evidence under `0802`,
  not a standalone normal roster entry.

Absence of a link means this tracker hasn't indexed a qualified witness,
not that the move is absent or has never been studied. Marking a Borg
complete will require an explicit per-Borg review of reachable
movement, moves, contact/resources and any applicable forms; no number
of partial links flips that flag automatically.

The [p125 checkpoint](live-b-p125-checkpoint.md) used this index to
choose Angel Nurse (`0900`), Angel Rescue (`0908`), and Nao (`090d`):
they shared a profile and already had linked type-0 contact tails.
They now also have a scheduled B cue and hit through retirement
under their distinct keys. Sharing a profile alone still doesn't
qualify a move or key.
Their [short-ledge comparison](ledge-p125-checkpoint.md) also
links a movement verdict to the actual selected floor, not
merely the geometric edge.
[Air-point verification](p125-air-points-checkpoint.md) adds
separate jump/dash accounting and the observed landing reset,
not complete locomotion.
The [type-4 Dragon flight comparisons](dragon-air-cohort-checkpoint.md)
cover meter timing for all 12 exact normal type-4 actors without treating
their static five-action field as a verified jump-count policy.
The [Dragon fall contact comparisons](dragon-fall-cohort-checkpoint.md)
track both wings through HP removal, credit, and landing unlink on all
12 normal type-4 Dragons. The repeated-contact evidence is specific
to Cosmic Dragon and the two jump controls against Sasuke.
The [type-2 glide comparison](type2-glide-cohort-checkpoint.md) adds
all 19 exact Wing and Valkyrie normals, with scheduled return to
idle and bounded meter checks independent of airborne state.
The [X Fly comparison](type2-fly-cohort-checkpoint.md) adds live
X admission, inhibit timing, debit, and airborne refill for those
same 19 exact actors. Beam Wing attack shapes are publication-only.
The [p076 follow-up](live-b-p076-checkpoint.md) verifies a
different split: four models share B arbitration, but their one
debit can fund either one or two rifle requests.
The [two-receiver follow-up](live-rifle-team-checkpoint.md)
now matches per-carrier continuation semantics in the four
exact authored p076 opt-ins.
The [p076 ledge comparison](ledge-p076-checkpoint.md) joins
the same four actors to scoped movement evidence without
inferring their fall or pose clocks from the shared limit.

## Query or verify

The tool reads only published metadata and audit notes. No disc,
executable, or extracted assets are needed. It refuses to overwrite
an output file.

```sh
python3 -B -m tools.analyze.retail_recovery_coverage
python3 -B -m tools.analyze.retail_recovery_coverage --borg "Gold Hero"
python3 -B -m tools.analyze.retail_recovery_coverage --borg gg4e08:0620
python3 -B -m tools.analyze.retail_recovery_coverage --check
python3 -B -m tools.analyze.retail_recovery_coverage --output /tmp/opencode/coverage.json
```
