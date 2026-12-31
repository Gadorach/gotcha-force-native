# Borg API map

`docs/api-map/gg4e08-borg-api-map.json` is a generated, metadata-only view of
what the engine was given for each retail Borg. It carries no model, texture
or audio bytes, so it can be published with the portable API documentation.

Generate it from an exported roster:

```sh
python3 -B -m tools.extract.borg_api_map <roster>/borgs docs/api-map/gg4e08-borg-api-map.json
```

The tool is read-only on the roster and refuses to overwrite an existing file.

## Fields

- `id`, `name`, `collection_number`, `tribe`, `hp`,
  `ratings_def_sht_atk_spd` — identity and stats from the manifest and
  catalogue.
- `logical_joints`, `wrapper_slots` — rig extent and how many exact wrappers
  the package carries.
- `movement.candidates` — every movement configuration the extractor found,
  with its source type and flags.
- `movement.pace` — the opt-in source-relative pace, its operand and the
  native target, when the model qualified.
- `movement.operands` — the bound slot-0 record, its SHA-256 and every
  labelled operand value. `movement.operand_uses` is the shared schema in
  `<roster>/shared-movement-operand-schema.json`, which names the offsets
  (for example `02C` travel-entry planar, `050` ascent planar, `058` boost
  planar, `004`/`008`/`006` flight meter).
- `movement.jump_display`, `movement.move_display_slots` — the catalogue
  display slots.
- `air_action_budget` — the combined jump and air-dash budget bound from operand
  `09F` on 181 grounded walkers, or `null` where the profile keeps the older
  jump-only rule. It records the operand, the value and
  `retail_behaviour_verified: false`.
- `stock_channels` — the recovered stock operands per channel (`initial`,
  `limit`, `mode`, `preset`) from `shared-level-stock-operands.json`, or `null`.
  Capacity already agrees with `initial` for 89 of the 94 Borgs that declare a
  stock, so this is published for review rather than used to replace the
  authored numbers: the five exceptions are the deliberately capacity-one field
  pilots, and `preset` is unresolved — only 17 of 94 match it directly and 10
  match twice it, while 67 match neither, so it is not a safe refill interval.
- `audio.bound` — which audio keys the shipped gameplay actually declares:
  `landing`, `action`, `launch`, `release` and `impact`, read from the emitted
  rules. On this roster that is landing 181, action 11, launch 83, release 1 and
  impact 6, so the gaps are visible per Borg instead of inferred.
- `pose_ground_offset` — the authored `pose-ground-offset` value for the 26 rigs
  whose posed floor floated above the actor, or `null`. It is read from the
  emitted gameplay rule, so the map reflects the shipped content.
- `roles` — the locomotion clip roles bound for the package.
- `actions` — per group, the profile identity and the neutral `(0,0)` rows
  only, with state, selector, handler pair, class callback and how many
  contexts the row covers.
- `capability` — the pilot that binds the Borg, or `null` when the package
  carries no executable gameplay.
- `binding` — the fidelity record: the same capability, the fields the receipt
  marks as authored (with its note), the source fields it did recover, and
  `retail_behavior_verified`. On this roster that flag is `false` for all 206
  Borgs: 23 carry an explicit authored `damage` in the receipt and the rest
  keep damage in the generated rules. Nothing here claims retail equivalence.

### Attack-pipeline notes

The damage search and the full melee contact trace live in
[borg-attack-pipeline-recovery.md](borg-attack-pipeline-recovery.md), so this
file stays a description of the map itself.

## Reading it honestly

The map records bindings, not equivalence. An operand value is a recovered
number, while a `capability` label such as `flying-field` names the native
mechanism that carries it. Whether that mechanism reproduces the retail
behaviour is stated per family in `retail-roster-extraction.md`, and every
authored geometry, damage or timing value is listed there as authored.
The [per-Borg recovery tracker](borg-recovery-coverage.md) links this
package inventory to separate static, original-replay and native evidence.

## Model render inventory

`docs/api-map/model-render-inventory.json` is the companion view of what the
renderer is asked to draw:

```sh
python3 -B -m tools.analyze.material_stage_inventory <roster>/borgs docs/api-map/model-render-inventory.json
```

It aggregates each packaged `body.hsd` fingerprint into `unknown_render_bits`,
`texture_formats`, `tlut_formats`, `vertex_attributes` and `pobj_types`, and
lists the models that carry unknown render bits. It records counts and format
names only, never pixels.

The first run is mostly a negative result worth keeping: every texture is a
standard format (`128x128/CMPR` 4,951 MObjs, `256x256/CMPR` 1,572,
`64x64/CMPR` 540, `128x128/RGBA8` 6), so an untextured look is not a decode
gap. The single dominant "unknown" bit is `0x00000010`, present on 7,061 MObjs
across 204 of 206 models, which makes it a universal flag the analyser does not
name rather than a per-model difference. `0x00000030` appears on four models
only. The remaining work is therefore texture binding, UV/matrix stages and
material-stage support, not extraction.

## Texture binding tally

The packaged battle now prints a per-slot mesh tally on its admission line:

```text
slot=0 id=gg4e08:0004 variant=normal moves=1 textured=28 untextured=0 unresolved=0
```

`textured` counts skinned meshes whose texture index resolves in the decoded
scene, `untextured` counts meshes authored with no texture stage, and
`unresolved` counts meshes naming an index the scene does not carry. It is a
read-only accessor (`CharacterModelScene::texture_tally`), so it never changes
what is drawn.

Running one frame of every packaged Borg gives:

| Measure | Value |
| --- | --- |
| Textured meshes | 5,924 |
| Authored-untextured meshes | 641 |
| Unresolved texture indices | 0 |
| Models with no textured mesh | 2 (`0f05` 3/3, `0f06` 5/5) |

So an untextured or flat look is **not** a missing-index or missing-asset bug:
every referenced texture resolves. The highest untextured shares are ordinary
stages rather than failures — `0806` 7/18, `0d05` 7/18, `0d01` 6/16, `0c02`
10/31, `0d00` 8/26, `0d04` 8/26. The remaining visible causes to investigate
are the CMPR decode path, UV and texture-matrix stages, and the strict
reflection refusals already documented in `retail-roster-extraction.md`.

## Audio state

The map records what is actually bound rather than what is hoped for:

| Measure | Value |
| --- | --- |
| Landing PCM present | 181 of 206 |
| Landing trigger qualified | 0 of 206 |
| Action cues recovered in `shared-action-sfx.json` | 13 of 206 |
| `other_sfx` still `unresolved` | 206 of 206 |

A generic scan was tried and rejected. Walking each action entry's bounded
local CFG for `SOUND_REQUEST` (`800F036C`) calls and accepting only a
same-block literal `r4` recovered nothing: at the sites that exist the id is a
caller argument or a value set earlier in the function. For example the
type-36 factory sets `r4` to 7 at `801321E8` and preserves it through
`8013229C`. The call requires a matching model and successful allocation.
The native flying-boss field does not implement those checks.
Coverage has to come from reviewing individual sites, which is what the curated
`DIRECT`/`RELAY` tables do.

`audio.bound.ground_entries` lists the optional `jump`, `dash` and
`landing` declarations from the [ordinary movement conversion](retail-roster-extraction.md#interactive-ninja-comparison).
The legacy `audio.landing` candidate and `audio.bound.landing` contact
edge stay separate. The reviewed action-SFX index covers thirteen models
(`0007`, `0104`, `0203`, `020c`, `0619`, `061b`, `061f`, `0620`, `0625`,
`0804`, `080c`, `0c05`, `0f05`). Its count excludes other owners such as
motion scripts, child initialization and movement entries.

## Posed floor

The package battle reports the posed body's vertical extent on its per-tick body
line, for actor 0:

```text
borg-body: round=0 tick=1 actor=0 draws=29 floor=9.35..292.29
```

`floor` comes from `NativeBattleMvpView::package_body_bounds`, which reads the
same posed scene the renderer uses (`model_slot` indirection, so it is the right
model). It is read-only.

Two things it separates immediately:

- **Airborne models read their spawn height.** `0d00` BLUE STRIKER reads
  `250.0`, `0620` VICTORY JET `250.6`, `061b` EAGLE JET `432.0` — those are the
  cruise heights from their own `cruise-boost` rows, not errors.
- **The verified dragon scale works.** `050c` FIRE DRAGON, `0515` THUNDER
  DRAGON and `0516` read `-8.04`, which is what the reviewed
  `animated-translation-percent=50` should produce. Full-size keyed
  translations would have put them about 281 units high.

Among grounded packages most read within ±10 units. The stable outliers, all
present at ticks 1, 10 and 30, are:

| Model | Name | floor low |
| --- | --- | --- |
| `0109` | DEATH BORG BETA | 215.72 |
| `0a07` | DEATH WING | 83.93 |
| `050d` | CLAW WORM | 83.33 |
| `0517` | POISON WORM | 83.33 |
| `0d01` | RED ATTACKER | 74.30 |
| `0d02` | CARRIER HELICOPTER | 71.30 |
| `0401` | DRILL ROBOT | 67.99 |
| `0b00`/`0b03`/`0b06` | VALKRIE family | 49.52 |
| `0d07` | DEATH BOMB | -50.00 |
| `0d06` | DEATH ICBM | -134.54 |

No level-record field correlates with these values (`050b` sits at 9.35 with
`180/180` while `050d` sits at 83.33 with `0/0`), and `translation_scale` is a
verified per-cohort fact for the six dragons rather than a general rule. So the
remaining offsets cannot be recovered from the data read so far; forcing them
to zero would be an authored presentation offset, not a recovered behaviour.
They are therefore left as-is and recorded here instead of being quietly
"fixed".

### Corrected offsets

Those measured values are now bound through `pose-ground-offset`, with each
package recording `retail_behaviour_verified: false` and its provenance
(measured posed floor, stable at ticks 1, 10 and 30):

| Model | Name | before | after |
| --- | --- | --- | --- |
| `0109` | DEATH BORG BETA | 215.72 | −0.28 |
| `0a07` | DEATH WING | 83.93 | −0.07 |
| `0517` | POISON WORM | 83.33 | 0.33 |
| `0b00` | QUICK VALKRIE | 49.52 | −0.48 |
| `0619` | TITAN TANK | 21.81 | −0.19 |
| `0f06` | DEATH EYE | 26.40 | 0.40 |
| `0004` | (not in the table) | 9.92 | 9.92 |

Twenty-six rigs were bound in this measurement. The shift happens inside the pose
evaluation, so `bounds()`, the camera fit and the draw use the same corrected
geometry while the actor itself never moves.

The [grounded movement extraction](retail-roster-extraction.md#grounded-battle-test-movement)
now retires the eight Valkyrie offsets when it replaces the preview's
`0:1` with the verified `0:0` idle. Those offsets were measured on
the walking pose and put the new idle below the floor.

## Binding families

How the 206 Borgs are bound today, from the map itself:

| Count | Capability | Examples |
| --- | --- | --- |
| 91 | basic-melee | `0001` `0005` `0006` |
| 42 | opt-in authored Battle Test rules; not retail  | `0000` `0002` `0003` |
| 8 | authored single ground shot | `0104` `0303` `0802` |
| 8 | opt-in authored pose-free Battle Test; not ret | `0604` `0613` `0618` |
| 6 | authored sustained breath beam on a pose-free  | `0502` `0504` `0506` |
| 6 | charge-field | `0004` `0308` `0806` |
| 6 | flying-field | `0e00` `0e01` `0e02` |
| 6 | opt-in authored grounded Dragon orb; not retai | `0500` `0509` `050a` |
| 4 | authored normal tank single shot | `0c00` `0c01` `0c05` |
| 4 | opt-in authored Worm orb; not retail combat | `0501` `050b` `050d` |
| 4 | opt-in authored static-cruise Battle Test; not | `0505` `0511` `0d05` |
| 4 | zeta-field | `0705` `070b` `070c` |
| 3 | authored normal ground shot pair | `0619` `061f` `0625` |
| 2 | authored sustained breath beam | `0503` `050f` |
| 2 | icbm | `0d06` `0d07` |
| 2 | opt-in authored cruise-entry Battle Test; not  | `061b` `0620` |
| 2 | opt-in authored static-cruise B-charge; not re | `0d00` `0d04` |
| 1 | held-fire | `0102` |
| 1 | nu-field | `0f03` |
| 1 | roach-bomb | `0f05` |
| 1 | spawner-shot | `010a` |
| 1 | spawner-static | `0f04` |
| 1 | staged-field | `0205` |

The two largest families dominate any B/X improvement: **91 melee** Borgs use a
stockless body proxy with no weapon collision, and **42** use the generic
authored Battle Test rules. Everything else is one of the named pilots, whose
geometry and damage are authored but whose route is bound.

That ordering is deliberate: changing the melee proxy and the generic shot
rules reaches 133 of 206 Borgs, while a further named pilot reaches a handful.
