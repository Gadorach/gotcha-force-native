# Capsule

[Capsule](https://github.com/UmihaDA/Capsule/tree/bd0c600f3443c8b5bd2b067a1534eb23554d6cb1)
by Umihara Data Architects, MIT. Keep [the license](LICENSE) with copies
and distributions of these files and the ports below.

`samurai_strikes.toml` is an unchanged copy of
`content/import/borgs/shared/samurai_strikes.toml`. The offline importer
reads this file directly. No Capsule installation, scripts, disc images
or network connection are needed at runtime.

Adapted source at that revision:

* `tools/analyze/capsule_strikes.py`: `content/definitions/actions/planned_strike.toml`
  (stage inheritance and starts), `crates/capsule_content/src/import/clip_writer.rs`
  (signed drive units) and `content/import/borgs/pl0703.toml` (strike speed).
* `engine/gameplay/borg_planned_strike.hpp`: the driven attack subset of
  `planned_strike.toml`, `land.toml`, `content/definitions/rules/battle.toml`,
  and `crates/capsule_simulation/src/unit/{sequence_state,body_motion}.rs`.
  The engine uses its own signed angles, pose and collision providers.
* The landing attack test follows `crates/capsule_simulation/tests/real_disc/`
  `attack_start.rs` and `samurai_and_dragons.rs`.
* `engine/gameplay/borg_swing_timing.hpp` and `tests/unit/borg_swing_timing.cpp`:
  fixed-capacity ports of `crates/capsule_simulation/src/unit/swing_clock.rs`,
  `swing_times.rs`, `strike_waits.rs` and the timing tests in `active_swing.rs`.
  The native contact pass uses generation-checked seats for the struck
  and covered units of a repeating swing.
* `tools/analyze/retail_swing.py`: sequence-relative spans and signed repeat
  intervals from `crates/capsule_content/src/import/collider/collider_record.rs`
  and `crates/capsule_content/src/import/strike_table.rs`.

See `docs/source-decoders-from-capsule.md` for the scope and regional checks.
