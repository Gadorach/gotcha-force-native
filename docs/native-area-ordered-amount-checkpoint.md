# Authored ordered area damage inputs

A terminal area can opt into the
[portable amount calculation](portable-area-amount-checkpoint.md):

```text
placement-terminal-area-amount=parent|ordered-v1|carrier-relative|tier|quarter
```

`carrier-relative` is in `[0,16]`. The last two fields may instead be
`tier-exempt` and `quarter-exempt`. A defender with indexed defense rows
may declare `area-damage-receive-relative=scale`, also in `[0,16]`
(default `1`). The area's damage and any enabled friendly or
owned-placement damage fields supply raw power on this route. The older
per-hit scalar and chain are not applied a second time.

## Live inputs and contact order

- Each simulation visit snapshots **HP by seat** and **Force by team**
  before any hits. HP ladder selection uses that snapshot, including on
  a second contact after earlier HP or Force writes. The HP writer still
  clamps against the actual recipient's current HP.
- The attacker uses its own indexed credit rows. A body uses its own
  indexed defense rows, while an admitted owned placement uses its
  current owner's defense and skips model matchup. Settings are
  team-keyed; the explicit bank and rank are seat-keyed. A nonexempt
  amount reads the defender's current authored tier without advancing it.
- Geometry, relation, and guard checks run as before. Only then can
  the area log `placement-area-amount-requested`. An amount refusal
  logs `placement-area-amount-refused` and spends no hit token or HP.
  Guarded contacts keep their existing token behavior; they do not
  request damage. Owned placements use the existing shape and
  deferred-destruction path.
- The requested amount and removed HP are intentionally separate
  trace values. `hit` and `placement-area-hit` still report actual
  removal. The existing native body ledgers, per-hit Force behavior,
  KO accounting, and stock writes are unchanged. In particular, this
  does **not** adopt the original requested-HP credit observed in the
  low-HP fork.

The round requires explicit actor banks in `--package-damage-indices`,
complete indexed credit and ladder rows for a publishing package,
and indexed defense and ladder rows for every ordinary normal
recipient. All recipients need an authored tier table if any ordered
area is not tier-exempt. Force reads the round's existing pool and
its initial cap: legacy tracked Force in engine setups, or explicit
`--package-ko-force` in standalone desktop setups. Untracked caps,
borrowed-source movement and reserve handoffs are refused. This option
does not choose a Force result rule or create its own debit.

## Scope and tests

The native roster test varies banks, ranks, settings, relative scale
and HP/Force ladder cells. It distinguishes an earlier self-hit and
an earlier foe's Force debit from the amounts later in the same visit.
It also compares an overkill body request and a paid sibling's last HP,
guard behavior, and refusal without fallback. The desktop smoke
uses authored copies of installed packages; it accepts an explicit
bank selection and refuses a team-only selection.

ASan/UBSan placement, amount, KO Force and reserve tests passed.
The installed desktop smoke passed, and the original amount receipt
reproduced byte-for-byte. Python: **1,199 passed, 129 skipped**.

This is authored gameplay. Existing profiles retain their old damage
route. Original release/receiver poses, terminal admission and retail
keys **19/20** remain unbound.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,battle_area_amount --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native "$GF_BORG_ROOT"
```
