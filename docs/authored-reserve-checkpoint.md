# A single reserve in a Battle Test preset

A standalone `GFROSTER 1` preset can now name one exact reserve. The
desktop Battle Test uses the shared battle, stage, package, and renderer
paths. It does not contain a Tau or Time Bomber selector.

The [two-entry queue follow-up](authored-reserve-queue-checkpoint.md)
extends this single-row case with a second row on the same seat.

```text
GFROSTER 1
stage=example:workshop
locals=2
fighter=0|gg4e08:0807|normal|west
fighter=1|gg4e08:0807|normal|east
ko-force=180,180
reserve=p2|gg4e08:0106|normal|neutral-attack-v1
```

`ko-force` gives the opening pools for teams 0 and 1 and selects Force
exhaustion for this preset. `p1` or `p2` names the physical local seat;
the reserve uses that fighter's existing spawn marker. The sample
references the [opt-in installed packages](pending-reserve-checkpoint.md)
and the authored Workshop stage. Use stage placements that fit the
fighters' moves; the reserve's spawn must still be clear at the KO.
Package and stage roots are still `borgs/` and
`stages/`; the preset cannot supply file paths for those assets.

```sh
gf_native --check-battle-roster match.roster
gf_native --battle-roster match.roster
```

The check loads and validates the detached reserve but draws only the
two opening fighters at tick zero. Play requires normal grounded melee
packages with KO costs and independently owned incumbent bodies. The
incoming body may have compatible rigid parts. Unsupported rigs, effect
owners, forms, missing placement or missing package data refuse. The
preset does not combine with one-local/CPU play, timer, series, indexed
damage, or command-line overrides for its Force rules.

`neutral-attack-v1` stops at a qualifying KO on the declared seat. The
engine uses both retirement proofs, binds the new generation, waits for
that player's controls to return to neutral, and then accepts a fresh
primary or secondary press. It publishes the receiver on a separate
poll and processes the captured sample on the next shared battle tick.
The survivor's buffered input is not used on that first tick. An
exhausted pool ends the round normally; a wrong-seat KO with Force left
still stops at `continuation-required`. A failed retirement or binding
does not guess a result, pick another reserve, or restart.

`--trace-package-battle` exposes those gates as `borg-reserve` rows.
This mode has no in-round pause/restart, additional reserve, asynchronous
loading, save writes, or Story/Challenge integration. It does not copy
the original post-delivery visit counts. Presets without the reserve
rows and legacy Force flags retain their existing behavior.

## Verify

```sh
PYTHONPATH=. python3 -B tests/host/authored_reserve_smoke.py build/direct/gf_native
PYTHONPATH=. python3 -B tests/host/authored_reserve_smoke.py build/direct/gf_native \
  --installed local/time-bomber-reserve
```

The first smoke builds its own non-retail packages. The second uses the
installed Tau and Time Bomber packages as content only. Both exercise
either declared seat, a held input refusal, and the successor's own
later KO through the same desktop loop in headless mode. Neither
qualifies physical controllers or rendering hardware.

The native parser, reserve, KO Force, and portable-host controls passed
under sanitizers. All five earlier native reserve receipts reproduced
byte-for-byte. Desktop roster tools, browser, damage banks, and legacy
Force smokes passed. Python: **1,121 passed, 129 skipped**.
