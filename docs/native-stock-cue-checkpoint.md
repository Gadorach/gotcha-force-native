# Native stock checks at entry and at the cue

The [comparison](api-map/gg4e08-native-stock-cue.json) runs
the unchanged installed Tao Master and Gold Hero gameplay
profiles through the native battle scheduler, without loading
their art. The test intentionally supplies no socket provider:
a paid cue reaches native socket refusal, not the
[original fixture's unavailable carrier pool](live-b-stock-checkpoint.md).
Neither path allocates an attack in these tests.

The installed stock settings and cue timing remain authored.
For example, the two Tao Master payments arrive on 24 and 64
with a 180-visit refill setting and clock 320 after the second
payment. The source payments arrived on 23 and 63, with a
300-visit setting and clock 560 after the second. The same
add-on-debit rule does not imply the same timeline.

## Gold Hero: two separate admission checks

| Native trial | Empty-stock press | Refill | Outcome |
| --- | ---: | ---: | --- |
| Installed profile, `entry-stock` present | 718 | 720 | Entry refuses; no cue. |
| In-memory 300-visit clock and frame-9 cue, entry check kept | 839 | 841 | Entry refuses; matching those two operands isn't enough. |
| Same operands, no entry check | 839 | 841 | Starts on 839; pays on 848. |
| Same operands, no press | — | 841 | Refills, but no later payment. |
| No entry check, cue before refill | 829 | 841 | Starts; cue on 838 refuses its debit. No retry. |
| No entry check, cue on refill | 832 | 841 | Refill runs first, then the cue spends one on 841. |

The cue-only trial with a press two visits before refill
spends seven visits after refill, the same relative spacing
as the qualified original Gold Hero trial. But native starts
the authored action immediately; this does not reproduce the
original empty-check path, alternate cue timing or input
buffering. The comparison changes only in-memory operands
and the presence of `entry-stock`; it adds no runtime policy
or generated binding.

Authors can already choose whether a grounded press needs
stock at entry. Omitting `entry-stock` leaves the payment at
the release marker intact. An empty cue still refuses; it
doesn't queue another attempt when stock returns.

The three focused C++ tests passed with GCC and Clang
ASan/UBSan, and both produced byte-identical installed
receipts. Python unit discovery: **1,285 passed, 146 skipped**.

## Reproduce

Use the unchanged normal extraction with `--role-clips
--source-pace --action-clips --basic-shot-test`.

```sh
python3 -B tools/build_native.py --tests native_stock_cue --jobs 1 --opt 0
python3 -B -m tools.analyze.native_stock_cue \
  "$GF_BORG_ROOT" build/direct/native_stock_cue /tmp/opencode/native-stock-cue.json
```
