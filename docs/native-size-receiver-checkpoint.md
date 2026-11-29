# Installed posed size receiver

An authored `size-contact` cast now reaches an opted
`size-receiver` in the native duel scheduler. The one
bone-bound sphere is sampled from the recipient's current pose.
Its core radius multiplies the authored radius by the current
applied scale. It is frozen for the visit; accepted zero-HP
contacts change the target only after collision. Missing poses
refuse the cast rather than falling back to the legacy body proxy.

The headless installed check loads normal Patra Witch and Sasuke
rigs and motion banks. It uses temporary authored gameplay rows,
a declared test muzzle and an authored 50-unit ledge, not Patra's
retail release geometry or the retail floor:

| Probe | Growth allowed | Growth excluded |
| --- | --- | --- |
| Wide of the neutral 22-unit sphere | Miss | Miss |
| Through the neutral sphere | Target changes to 1.4; applied scale stays 1.0 | Size refused |
| Same gap after the ramp, inside the 30.8-unit sphere | Contact | Miss |
| Walk across the 50-unit ledge with a fixed 40-unit limit | Drop | Drop |

The first growth visit applies about 1.05. No cast removes HP,
awards damage credit, or changes the test Force ledger. Each cast
spends its declared stock even if it misses. The ledge
case distinguishes a fixed limit from an accidental scaled one:
`40 × 1.4` would snap to the lower floor. Both runs crossed on
tick **43** and landed on **57**. Repeated pose queries cannot
tick the lease or publish a pose, and the renderer submits both
installed bodies without resizing them.

The [Borg API rows](borg-gameplay-api.md#zero-hp-size-contacts-and-posed-sphere-receivers)
are opt-in. No roster extraction or default package was changed.
The native sweep is not retail type-60 carrier flight. Mesh and
joint scaling, type-33 effects, retail stock allocation and
other attack shapes are still separate. The optional
[entering-scale support row](native-scaled-support-checkpoint.md)
does not affect this test's fixed drop limit or enable a retail row.

The installed proof passed with GCC and Clang ASan/UBSan.
The earlier 189-visit live type-60 receipt reproduced byte for byte;
all 30 detached lease comparisons still passed. Python unit discovery:
**1,235 passed, 146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_size_receiver --jobs 1
build/direct/native_size_receiver "$GF_BORG_ROOT" "$GF_STAGE_ART"
```

The arguments are the supplied normal roster package directory and
a native stage-art directory. Neither is modified. Running without
arguments exercises the authored refusal, contact, timer and ledge
controls without supplied content.
