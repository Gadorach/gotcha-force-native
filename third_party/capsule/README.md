# Capsule

[Capsule](https://github.com/UmihaDA/Capsule/tree/bd0c600f3443c8b5bd2b067a1534eb23554d6cb1)
by Umihara Data Architects, MIT. Keep [the license](LICENSE) with copies
and distributions of these files and the ports below.

`samurai_strikes.toml`, `samurai_shot.toml` and `pl0703.toml` are unchanged
copies of `content/import/borgs/shared/samurai_strikes.toml`,
`content/import/borgs/shared/samurai_shot.toml` and
`content/import/borgs/pl0703.toml`. The offline importer checks each
digest before reading its plans. No Capsule installation, scripts, disc images
or network connection are needed at runtime.

Adapted source at that revision:

* `tools/analyze/capsule_effects.py`: placed piece and track reading from
  `crates/capsule_content/src/import/effect/effect_reader.rs`. The
  `boost_ring` binding follows `content/import.toml` and the dash effect
  selection in `content/definitions/actions/planned_strike.toml`.
* `tools/analyze/capsule_strikes.py`: `content/definitions/actions/planned_strike.toml`
  (stage inheritance and starts), `crates/capsule_content/src/import/clip_writer.rs`
  (signed drive units) and `content/import/borgs/pl0703.toml` (strike speed
  and `near_in_step`). The special-action conversion also uses that
  Borg's `special` and `special_in_air` plans,
  `content/definitions/actions/planned_special.toml` and the attachment
  rules in `content/definitions/behaviours/placed_swing.toml`.
* `engine/gameplay/native_battle_mvp.hpp`: full-body rush momentum from
  `crates/capsule_simulation/src/battle/battle_unit/casting.rs` and
  `crates/capsule_simulation/src/unit/body_motion.rs`, with the US
  entry order and native root history.
* `tools/analyze/capsule_strikes.py`, `engine/gameplay/borg_shot_travel.hpp`
  and `native_battle_mvp.hpp`: shared Samurai shot roles, inherited speed,
  heading and recovery from `samurai_shot.toml`,
  `content/definitions/actions/{planned_shot,planned_strike}.toml` and
  `content/definitions/rules/battle.toml`. The US checks qualify the
  movement and effect order for the native integration.
* `engine/gameplay/native_battle_mvp.hpp` and `tools/analyze/retail_sonic_moves.py`:
  the `blade_wave` layout in `content/import.toml` and projectile owner,
  wall and lifetime handling in
  `crates/capsule_simulation/src/battle/projectile/projectile_state/flight.rs`.
  The US dispatch supplies the order and carrier return phases.
  `tools/analyze/retail_target_hud.py` and the socket flight adapter
  use the target part's radius from `battle/battle_unit/outline.rs`
  and the surface release rule in `flight.rs`, with the period and
  delay from `crates/capsule_content/src/import/layout/draft.rs`.
* `engine/gameplay/borg_step_dash.hpp`, `native_battle_mvp.hpp` and
  `tests/unit/borg_gameplay.cpp`: `crates/capsule_simulation/src/input/stick_push.rs`,
  `content/definitions/rules/battle.toml` and
  `content/definitions/actions/dash{,_hold,_end,_rest}.toml`.
* `engine/gameplay/borg_planned_strike.hpp` and `borg_gameplay.hpp`: the
  buffered chain, landing and step attacks of
  `planned_strike.toml`, `land.toml`, `content/definitions/rules/battle.toml`,
  and `crates/capsule_simulation/src/unit/{sequence_state,layer_state,animation_state,body_motion}.rs`.
  The engine uses its own signed angles, pose and collision providers.
* The running, landing and step exercises in `platform/pc/native_main.cpp` follow
  `crates/capsule_simulation/tests/real_disc/attack_start.rs` and
  `samurai_and_dragons.rs`, with the running tilt from `support.rs`.
* `engine/gameplay/borg_swing_timing.hpp` and `tests/unit/borg_swing_timing.cpp`:
  fixed-capacity ports of `crates/capsule_simulation/src/unit/swing_clock.rs`,
  `swing_times.rs`, `strike_waits.rs` and the timing tests in `active_swing.rs`.
  The native contact pass uses generation-checked seats for the struck
  and covered units of a repeating swing.
* `tools/analyze/retail_swing.py`: sequence-relative spans and signed repeat
  intervals from `crates/capsule_content/src/import/collider/collider_record.rs`
  and `crates/capsule_content/src/import/strike_table.rs`. Body push,
  foot and wall roles follow `collider/{collider_file,collider_record}.rs`.
* `engine/gameplay/borg_push_body.hpp`, `native_battle_mvp.hpp` and
  `borg_planned_strike.hpp`: body separation and previous target contact
  from `crates/capsule_simulation/src/battle/{crowd,battle_state,battle_unit/contacts}.rs`
  and `content/definitions/actions/planned_strike.toml`. The native
  geometry tests follow GG4E08's sphere and capsule dispatch.
* `engine/gameplay/stage_body_contact.hpp` and `tests/unit/stage_body_contact.cpp`:
  stage geometry and contact tests from
  `crates/capsule_simulation/src/arena/push/{pushed_sphere,stage_contact}.rs`.
  `engine/gameplay/borg_stage_body.hpp` and `native_battle_mvp.hpp` adapt
  sphere selection and response order from
  `crates/capsule_simulation/src/battle/battle_unit/limits.rs` and
  `battle/stage_limits/{kept_body,kept_bodies,stage_keeper}.rs`.

See `docs/source-decoders-from-capsule.md` for the scope and regional checks.
