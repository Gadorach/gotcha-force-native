# Normal Samurai (`gg4e08:0700`)

Reference segment: `00:00:01–00:00:38` in
`【ガチャフォース】全ボーグ紹介 【Gotcha Force】All Gotcha Borg.mp4`
(segment 1 in the X: timestamp reference).

## Current native package

- Source identity: model `0700`, catalogue #39, HP 220/310, ratings 2/2/4/5.
- Display label: `combat-role=short-range`, `display-jump=air:3` from actor
  specification bytes `+0x1A0`/`+0x1A3`, matching the video panel.
- Movement: grounded `4.58` walk pace, three-jump policy, ordinary air dash
  range, authored audio for jump/dash/landing and air-dash windup.
- Parts: exact default hands `right-hand|7|1` and `left-hand|11|2`; both
  dual-sword models render in the current package.
- Attack: authored close-B `opening-slash` using local clip `1:1` from the
  satisfied knight/Samurai close-B registration.

## Video comparison

The reference segment shows two blades, a B shuriken, the close Nitoryu
attack, the X spinning slash, and white/blue slash arcs or impact flashes
during the strikes. The current package renders both blades and the close-B
body animation, but does not yet join the remaining three visual/action
systems:

| Missing item | Source lead | Status |
| --- | --- | --- |
| B shuriken | `B-shot` state 0 callback `801487C4`; source action row exists, projectile/visual binding not qualified | Open; do not substitute a generic bullet |
| X spinning slash | `X` state 2 callback `800C84FC`; `normal_samurai_slash.hpp` has the recovered request/counter/shape planner | Open; live pose, shape registration and visual keys not joined |
| Sword slash arcs/impact presentation | close-B opcode-17 visual keys; source class callbacks `800C7FE8`, `800C805C` and `800C8124` | Open; no invented effect asset or timer |

The next safe correction is the X animation/shape handoff once its exact
local clip and visual keys are qualified. Until then Normal Samurai remains
the active Borg in the one-Borg-at-a-time pass.
