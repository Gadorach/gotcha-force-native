# Remote Bomber: grounded placement and detonation

`--remote-bomber-battle-test` selects the normal `gg4e08:0107` package
during roster extraction. It requires `--source-pace --action-clips`
with `--role-clips`. It implies `--remote-bomber-placement-test` and
conflicts with `--remote-bomber-x-close-test`. The original placement
and close-only options still work separately. The interactive demo
includes the integrated package in its picker.

The converter verifies member 505, the body, pose and motion inputs,
callback ranges, placement tables and the linked receipts before it
emits [portable declarations](borg-gameplay-api.md#paid-placement).
The simulation and renderer use those declarations without a Borg ID
check. The launch and display offsets are separate.

| Stock after B payment | Part | Joint | Display X, Y | Launch X, Y | Direction joint 1 yaw |
| --- | --- | ---: | --- | --- | ---: |
| Odd, starting at 7 | Left | 4 | −32.6166, 25.574 | −32.116, 25.874 | −16384 |
| Even, including 0 | Right | 8 | 32.6166, 25.574 | 32.116, 25.874 | 16384 |

## Ownership and timing

* `80130330 → 801C621C` creates keys 0 and 1 from `80389F68`.
  `801C6380` immediately visits `801C64E0`. Each shoulder uses record 5
  and grows by 0.05 to 1. `80130590` writes the post-payment bit in
  `+15B` and requests pose token 12 or 11. Each mount consumes its own
  reset. The left stays hidden below two units and the right at zero.
  A refund before the next B can repeat a side. The ordinary draw uses
  mask 1 (`801C6628`). The ten-frame material loop runs while hidden.
* Eight units use return-only stock and a five-visit input gate.
  The [flight](api-map/gg4e08-bomber-flight.json) starts at speed 5.
  Subtract 0.1 in binary32 before each translation; the first stop
  samples the floor once. The bomb then holds its horizontal position.
  Its vertical phase advances by 384, amplitude is 40, and the anchor
  can descend by 0.125 above the retained floor plus 150.
* `80130620` arms the owner's command. On fresh X, the oldest published
  paid bomb consumes it. `800E0A30` checks command, outgoing contact,
  bounds and HP before decrementing the 600-count timer. A surviving
  carrier moves and then checks the stage (`80084170`). A stage hit
  uses the clipped point. The [parent contact cases](api-map/gg4e08-type41-parent-contact.json)
  distinguish outgoing and incoming hits. Direct attacks need the
  explicit `placement-hit` capability to damage a bomb.
* The parent closes on the terminal visit. `800E0E7C` returns its
  credit on the next visit. The cell becomes free one visit later.
  Held X cannot select the next bomb. A [blast hitting a sibling](api-map/gg4e08-remote-area-cascade.json)
  can independently deplete its HP and start another explosion.
* `80085E00` requests type 5 key 20 (`802DA388`, group 180).
  [The area clock](api-map/gg4e08-remote-area-policy.json) binds on
  age 0, checks ages 1–16, returns the shape at 17 and the cell at 50.
  Radius is 310 times a scale starting at 0.01, gaining 0.1 to 1.25.
  The child needs a separate cell and shape before any artwork starts.
  Failed allocation never borrows the parent's shape or retries.
* `80086504` submits the ring and primary model. `80086350` exchanges
  the primary on unlink. Record 18 runs at ages 0–10, record 22 at
  0–16 and record 23 at 17–47, including zero-alpha endpoints.
  `800086B8 → 80007C30 → 80007D40` requests, evaluates and detaches
  the primary material at the row's selector zero. The cosmetic lifetime
  is independent of the damage and cell clocks.
* For Remote and the two opt-in Ninja bombs, member 697 (`efct.pzz`)
  supplies block 1 to `impact-record-bank` and block 2 to
  `area-visual-split-bank`. Both contain records 18, 22 and 23.
  At 960×672, the original banks gave identical Workshop pixels at
  frames 8, 20, 24, 32 and 44 within each layout. Swapping only the
  ring and smoke roots in a disposable split archive changed both
  split views at frame 20 and left solo unchanged. The native effect
  pass still needs comparison with the original mask-68 draw order.

## Explosion comparison and sound

In the four-fighter Workshop exercise, X on tick 17 closes parent 1
and binds child 3. Its hit on tick 21 depletes parent 2, which binds
child 4 on tick 22. Native frames 20–32 show the expanding white ring
and overlapping white balls with orange rims. At frames 44 and 57 the
grey bands are visible and fading. The [Japanese reference](borg-video-reference.md#frame-references)
shows those two phases at frames 24201 and 24216. The camera heights,
terrain and spacing differ, so this comparison only checks the sequence
and appearance. `80086504` submits the primary at `8008652C` and the
optional ring at `80086574`, both with mask 68.

Add `--remote-bomber-audio build/retail_borg_sound` during the integrated
conversion to include the two [placement sounds](borg-gameplay-api.md#paid-placement).
`801305AC` gates the attempt on stock payment. After `800E058C`
returns, `801305F4` plays sound 170 (`snd_com02`, tone 42) on the
fighter. No result test intervenes. The explosion has a different
owner: `80086084` reaches `8008623C` after binding the child and
checks the signed word at row `+20` (hex). For key 20 that word is
12 (`snd_com01`, tone 12). Both calls go through `800F036C` using
the respective object's position and sound partition. Native playback
uses the existing shared dry PCM mixer. Spatialization, voice competition
and original volume envelopes remain open.

The V30 conversion changes only Remote Bomber's gameplay, its two PCM
files and extraction metadata relative to V29. Nine muted OpenGL
captures (frames 8, 16, 20, 24, 28, 32, 36, 44 and 57) were identical
across those versions. A separate run with SDL's dummy device started
two release and two explosion voices, with no dropped cues. This checks
sample delivery through the audio backend, without a speaker comparison.

## Scope and stand-ins

The four-tick B action and frame-1 release are authored. The native
input policy refuses simultaneous B+X and airborne commands. Pose
timing during placement, non-unit clocks and the alternate translucent
shoulder pass remain open. Bob starts at phase zero;
`800055FC` normally supplies four random bits shifted left by 12.
The bounds and body tests use the native arena and body proxies.
The six type-7 scene slots for `80083714` are unavailable in this
match. The ordinary stage requires three grids and retains its existing
refusals. No full original stage or hardware comparison is claimed.

Damage uses stand-in parent/area power 30/20 and friendly area power 5.
The original isolated opponent case gives 26 on direct contact and
14 on the subsequent blast, versus 17 for the isolated blast.
Ordered amounts need the receiver bank, tier and round inputs.
The CPU stand-in approaches within the maximum area radius and
sends a fresh X at an available attack opportunity if the oldest
bomb can reach its target or stock is empty. The ordinary input and
simulation paths own selection, closure, damage and refunds.

## Reproduce

With an integrated roster and the matching stage inputs:

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,bomber_placement_launch --jobs 2
build/direct/bomber_placement_launch --installed-remote-battle \
  "$ROSTER" "$BATTLE_ART" "$GROUND_ASSETS"
python3 -B -m unittest tests.unit.test_retail_bomber_placement tests.unit.test_interactive_battle_demo
```

Set `GF_RETAIL_ROOT` to the local extracted disc root for the optional
source checks. The installed test uses two viewports, eight successive
paid launches, empty stock, a fresh and then held X, a cascade, restart
and isolated expiry. It checks all 48 artwork ages and the separate
child lifetime. The direct fixture covers command priority over both
contact causes, a clipped stage impact, and shape refusal.
