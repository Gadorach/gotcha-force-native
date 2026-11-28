# Opt-in normal Remote Bomber B package

`--remote-bomber-placement-test` binds **Set Bomb** only for exact normal
Remote Bomber (`gg4e08:0107`, AFS member **505**). It selects this B
placement instead of the authored close-B Battle Test for that package,
if present. It uses the same paid-placement recipe as
[Time Bomber](time-bomber-placement-package-checkpoint.md) but validates
Remote's own rig, motions, operands, and receipts. No engine branch
names either retail model.

| Boundary | Remote opt-in |
| --- | --- |
| Admission | Fresh grounded B; a five-visit input gate based on source unit rate. Empty stock still arms the gate without starting a move. |
| Payment | One unit from an eight-unit return-only pool at authored frame 1 of a four-tick move. Release keeps the indexed native locomotion pose. |
| Odd stock after debit | Point bone 4 at `(-32.116, 25.874, 0)`, direction bone 1 with yaw `-16384`. Source token 12. |
| Even stock after debit | Point bone 8 at `(32.116, 25.874, 0)`, direction bone 1 with yaw `+16384`. Source token 11. |
| Native parent | One HP and one dual-role shape with radius 20. Initial speed 5, fixed 600-visit lifetime budget, and visual record 5. The body keeps the independently qualified immutable-highlight material path. |
| Closure | Native linear motion and direct contact using raw power 30 as an authored damage proxy. No stage contact, terminal area, remote command, X move, or reserve permission. |

The [context receipt](bomber-b-context-checkpoint.md) qualifies the
distinct origins, the [rig receipt](bomber-pose-binding-checkpoint.md)
matches their bones, and the [consecutive-B receipt](bomber-b-sequence-checkpoint.md)
joins both launch choices and the refund cases to unseeded stock.
The native scheduler chooses only one current-pose query after payment.
Refunding a paid unit changes the remainder available to the next
payment; it neither toggles the launch choice nor rewinds the cooldown.

The release animation and marker, display sampling, flight, full
countdown and damage are not source-matched. The stock gate is qualified
only at unit rate; there is no original slowdown binding. The later
[loaded X receipt](remote-x-sequence-checkpoint.md) verifies original
command and return order without changing this package.
The [native command test](native-placement-command-checkpoint.md)
first added X to a disposable authored copy. The later
[`--remote-bomber-x-close-test`](remote-bomber-x-close-package-checkpoint.md)
adds it to an extraction only when explicitly requested, without
requesting a terminal area.

Both matched 206-package extractions, one with Time placement and one
with the Time reserve, changed only Remote's manifest, catalogue,
gameplay and source index, plus the roster index. Body assets and the
Time profiles were byte-identical. A fresh no-flag extraction also
reproduced all 206 baseline packages and indexes byte-for-byte.

The installed ASan/UBSan tests exercised both launch pairs across all
eight payments, empty stock, unbound X, a refused even placement that
repeats the even choice after the refund, and carrier closure without
a child or area. The desktop smoke exercised the first paid release
and record draw at two distances, with the close-B profile as a
control. Time placement and authored and installed reserve checks also
passed. Python: **1,140 passed, 129 skipped**.

## Reproduce

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  local/remote-bomber-placement --role-clips --source-pace --action-clips \
  --basic-melee-test --remote-bomber-placement-test

python3 -B tools/build_native.py --tests bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-remote-package \
  local/remote-bomber-placement local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/time_bomber_placement_smoke.py \
  build/direct/gf_native local/remote-bomber-placement \
  local/content/native-battle-mvp-v1 --remote
```

The flag can accompany either `--time-bomber-placement-test` or the
separate melee-only `--time-bomber-reserve-test`. Those two Time flags
still conflict with each other. A matched extraction without the
Remote flag can be passed to the desktop smoke via `--control`.
