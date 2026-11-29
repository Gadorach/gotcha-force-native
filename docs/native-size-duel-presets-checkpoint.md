# Pair-scoped authored size duels

`--size-duel FILE` opts one ordered normal caster/receiver
pair into the powered size test. It adds rows in memory and
leaves the installed packages untouched. A mismatched pair
refuses before battle; loading the receiver without the file
still works in ordinary matchups.

Generate the four verified Witch/Sasuke presets without
copying any game assets:

```sh
python3 -B -m tools.extract.native_size_duels local/size-duels
```

From the directory that mounts the unchanged `borgs/` and
`stages/`, select the actors explicitly. Use the applicable
preset and an admitted native stage with two suitable spawns:

```sh
/path/to/gf_native --battle-borg gg4e08:0902 --borg-variant normal \
  --against-borg gg4e08:000a --against-variant normal \
  --size-duel /path/to/size-duels/0902-vs-sasuke.gfsd \
  --battle-stage YOUR_STAGE --stage-spawns CASTER_ENTRY RECEIVER_ENTRY
```

Use X for the authored cast. `--demo-package-battle` in this
mode presses X once, without unrelated B fire. Pickers,
rosters, campaign handoffs, and KO Force options cannot use
these standalone presets. They are not retail movesets.

## Format and boundaries

`GFSIZEDUEL 1` is bounded ASCII. It requires exactly one
`caster=ID|normal` and one `receiver=ID|normal`. `cast=` and
`receive=` prefix ordinary `GFBORG-GAMEPLAY 1` rows. The
caster may append one stock, projectile, fixed socket,
grounded paid X and powered size binding. The receiver may
append one size table, one posed sphere, and optionally one
downhill limit. The base caster must not already have an X.
Both joined profiles pass the existing package validation;
either refusal discards the entire pair.

The optional recipient visual uses the same
`size-recipient-effect` row. An `impact-record-bank` supplied
by the preset is read relative to the preset directory, with
the existing bounded asset loader. Base assets stay with
their Borg packages. Presets cannot redirect model, rig,
animation, audio, or save data.

## Desktop witness

The [headless receipt](api-map/gg4e08-native-size-duel-presets.json)
uses an authored flat stage and the unchanged installed
normal cohort. Each preset paid on **30**, contacted on **36**
without HP damage, and returned its carrier slot on **39**.
The smoke checks an explicit mismatch, picker refusal, a
plain receiver matchup, and unchanged package bytes.
Two desktop runs produced byte-identical receipts. GCC and
Clang ASan/UBSan passed the three targeted C++ tests. Python
unit discovery: **1,279 passed, 146 skipped**.

```sh
python3 -B tools/build_native.py --host --jobs 1 --opt 0
python3 -B -m tools.analyze.native_size_duel_presets \
  "$GF_BORG_ROOT" build/direct/gf_native local/size-duel-headless.json
```
