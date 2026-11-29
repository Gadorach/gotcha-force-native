# Authored size recipient presentation

`size-recipient-effect=…|two-wave-v1|…` adds an optional
visual to the powered size cast. It uses the existing
impact-record pool, static model binding, and shared renderer.
No generated package enables it.

The [installed receipt](api-map/gg4e08-native-size-recipient-effect.json)
uses the same Patra/Sasuke test overlay and `st03` ledge as the
[carrier checkpoint](native-authored-size-carrier-checkpoint.md).
The overlay supplies authored static records 21 and 3 from
the qualified common model archive. It does not change the
previous carrier or support report.

| Visit | Observable result |
| ---: | --- |
| 36 | The accepted zero-HP size cast reserves three impact entries. None draws yet. |
| 37 | The effect snapshots the struck actor's joint 1 with offset `(0, 20, 0)` at applied scale 1.05. The first record submits two meshes. |
| 39 | The carrier slot returns; the visual retains its own slots. |
| 52 | Two delayed parts submit one mesh each at the frozen anchor with authored horizontal offsets. |
| 67 | The visual is hidden; all three entries are still held. |
| 68 | All three entries return; the size lease still has 868 visits. |

The runtime test also fills 14 of the 16 impact entries with
ordinary effects. With only two free, the new visual refuses
without taking a partial reservation; growth still applies.
A stale first anchor releases all three entries and does not
retry. Excluded growth does not start the authored visual.

This uses the recovered two-wave timing shape, but chooses
authored static records and offsets. It does not reproduce
the original type-33 art bindings, random motion, or render
hardware output. The installed draws use the headless backend.

GCC and Clang ASan/UBSan passed the four focused C++ tests and
produced byte-identical installed receipts. Python unit
discovery: **1,275 passed, 146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_size_carrier,native_size_receiver --jobs 1 --opt 0
python3 -B -m tools.analyze.native_recipient_effect_ledge \
  "$GF_RETAIL_ROOT/files/afs_data.afs" "$GF_BORG_ROOT" "$GF_STAGE_ART" \
  build/direct/native_size_receiver /tmp/opencode/native-recipient-effect.json
```
