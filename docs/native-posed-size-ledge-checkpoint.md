# Installed pose socket to short-ledge support

The [native receipt](api-map/gg4e08-native-posed-size-ledge.json)
uses the unchanged installed normal Patra Witch and Sasuke
packages. A temporary test overlay adds an authored size cast
and scaled support; it writes no package files. The native view
uses the exact `st03` primary floor grid with supplied arena art.
It does not use the original secondary grids or stage correction.

Patra presses X at visit **12**. The native marker on frame
**18** spends one of two stock at visit **30**, reads the
current joint-7 socket from local clip `4:1`, and launches the
orb from that point. No world-space muzzle is supplied.
The moving radius-50 sphere stops at contact with Sasuke's
current 22-unit core on **34**. The cast retires without
removing HP or writing damage credit. The target becomes **1.4**
on contact; applied growth begins on **35**. The sweep uses
authored speed and the native target-height aim rule.

| Installed arm | Release | Contact | Limit at tick-92 crossing | First lower-floor contact |
| --- | --- | --- | ---: | ---: |
| No X | — | — | 40, drop | 105 |
| Current pose | Paid and emitted at 30 | 34 | 56, snap | 92 |
| Stale pose | Paid but refused at 30 | — | 40, drop | 105 |

The stale control skips the publication immediately before
release. It spends stock, reports a socket refusal followed
by an emission refusal, and never creates a projectile. The
three walks use the same native approach and accepted X/Z.
At native speed they sample a sloped lip before the decisive
step, which drops from about **46.367 to 5**. The grown arm
stays on the lower floor on the next visit.

This is an installed native pose and collision witness, not
the original type-60 trajectory or exact lane timing.
The [original cast-to-ledge result](live-size-ledge-checkpoint.md)
hits on visit 36 and samples a different approach clock.
The [original flight comparison](type60-flight-checkpoint.md)
also separates its joint-space birth, pre-step ramp, and
scheduled shape-centre updates from this authored sweep.
No runtime rules, generated package rows, or default
extraction options changed in this checkpoint.

GCC and Clang ASan/UBSan produced byte-identical receipts.
The previous installed sphere and scaled-support traces were unchanged.
Python unit discovery: **1,249 passed, 146 skipped**.

## Reproduce

Use the unmodified normal roster extraction with
`--role-clips --source-pace --action-clips --basic-shot-test`.

```sh
python3 -B tools/build_native.py --tests native_size_receiver --jobs 1
python3 -B -m tools.analyze.native_posed_size_ledge \
  "$GF_RETAIL_ROOT/files/afs_data.afs" "$GF_BORG_ROOT" "$GF_STAGE_ART" \
  build/direct/native_size_receiver /tmp/opencode/native-posed-size-ledge.json
```

The comparison reads the qualified inputs without modifying
them and refuses to overwrite the receipt.
