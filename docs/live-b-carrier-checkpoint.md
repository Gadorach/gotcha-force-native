# Ordinary B: live contact and resource return

The [live carrier receipt](api-map/gg4e08-live-b-carrier.json)
connects the [live B debit](live-b-stock-checkpoint.md) to the
[detached type-0 contact comparison](projectile-contact-checkpoint.md).
Normal Tao Master and Gold Hero press B once, on visit **12**, at the
same wide `st42` spacing against normal Sasuke. The original scene
loads both actors and the normal common archive. The latter matters:
offering a carrier without the archive stopped the probe at the
visual lookup (`80007290`, read `00000010`, return `80082F78`).
The returning trials load that archive through its original callback;
they do not synthesize a visual record or claim rendering parity.

| Normal pilot | Paid and published | Hit for 17 HP | Shape returned | Carrier and descriptor returned |
| --- | ---: | ---: | ---: | ---: |
| Tao Master `0801`, key 125 | 23 | 49 | 50 | 52 |
| Gold Hero `0802`, key 45 | 21 | 68 | 69 | 71 |

The hit visit writes HP and credits the owner once. It sets contact
flag `0x10` while the shape is still in the published list. The next
visit stops motion and removes the shape. The carrier and descriptor
stay occupied for another two visits. The existing native
`stop-and-hold-slot` opt-in already holds the slot for three updates
after a hit. It closes contact in the hit update and does not reproduce
the original shape registry or its intermediate phases.

## Allocation controls

- **No carrier:** the same cue pays, but nothing allocates or publishes.
- **Carrier but no shape:** the carrier and descriptor allocate, the bind
  publishes nothing, and both resources return two visits after the cue.
  No hit or credit occurs.
- Neither failure refunds the debit. With just one press, all three Tao
  Master trials refill on **323**. All three Gold Hero trials end at
  nine stock with a zero clock. These are not the
  [Thunder Wire refund rules](live-wire-stock-checkpoint.md).

The portable stock helpers match all **2,040** world visits and six
paid requests. This is a comparison of two exact normal B routes,
not a new retail package binding, a flight match, or a timing result
for other keys. Kung-Fu Master's loaded opening was not retried. No
runtime or package defaults changed.
The [p125 follow-up](live-b-p125-checkpoint.md) repeats the
resource controls for Angel Nurse, Angel Rescue, and Nao with
their own keys and a shared observed cue on visit 19.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. The native projectile-tail
test passed on both builds. The prior live B stock and Thunder Wire
receipts regenerated unchanged. Python unit discovery: **1,290
passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule,native_projectile_contact_tail --jobs 1
python3 -B -m tools.analyze.retail_live_b_carrier \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-b-carrier.json
```
