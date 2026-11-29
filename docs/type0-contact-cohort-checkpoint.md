# Type-0 contact across 25 normal Borgs

The [cohort receipt](api-map/gg4e08-type0-contact-cohort.json) checks
all **31** normal model/key pairs with a qualified queue in the
[type-0 roster census](api-map/gg4e08-type0-roster.json). This is
**25 Borgs**, not every type-0 factory key. The four indexed
alternate-spec pairs remain refused. Several normal models have
more than one indexed key, so results are keyed by both model
and factory key.

Each pair uses the original factory and its normal archived attack
sphere. The original common archive is loaded; poses, unit scale,
the empty stage and Sasuke's singleton receiver are declared.
Original code builds both registries. Each trial starts with a
fresh carrier; the duplicate control seeds only the receiver's
token history.

| Trial | Result across all 31 pairs |
| --- | --- |
| Centers 256 units apart | No HP write or new token. The carrier continues with its shape registered. |
| Coincident, token already present | No HP write or new token. Its next movement and registration match the miss. |
| Coincident, clear history | Sets the contact flag and records one token. The exact source amount record leads to one HP write and one credit. The next carrier visit stops motion and returns the shape; the third returns the carrier and descriptor. |

The accepted writes span 4–44 HP in this fixed damage setup.
The cohort includes source reaction modes 0, 2 and 4, but it
does not run the full reaction caller after the HP writer.

The result supports the existing `stop-and-hold-slot` policy
for these type-0 hit tails. It does not authorize assigning a
factory to a B press, replacing authored damage, copying the
rule to another family, or changing an alternate form.
The [live ordinary-B replay](live-b-carrier-checkpoint.md)
still qualifies input through retirement only for the exact
normal Tao Master and Gold Hero routes.

## Native opt-in

The existing [`--projectile-contact-tail-test`](retail-roster-extraction.md#type-0-ordinary-b-contact-tail-test)
now covers **15** exact authored single-shot B packages, up from three.
The twelve additions already had reviewed normal release and stock links.
The extractor checks the exact member, key, factory call, stock call,
and single paid release before adding the same one-line hold policy.
No runtime rules or default packages change.

On local copies of installed packages, all 15 passed the headless
comparison: the paid shot hit the same recipient at the same time
for the same authored damage, and slot return moved from the hit
update to three updates later. This checked the binder on existing
extracted packages, not a fresh full-roster extraction.

GCC/O2 and Clang ASan/UBSan with the O1 source module produced
byte-identical cohort receipts. The older three-pilot source
receipt regenerated unchanged. The native projectile-tail unit
test passed; Python unit discovery: **1,294 passed, 146 skipped**.

## Reproduce

Build [`retail_action_input_fixture.cpp`](../tests/host/retail_action_input_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_type0_contact_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/action-input-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/type0-contact-cohort.json
```
