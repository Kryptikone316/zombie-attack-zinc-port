# Zombie Attack mode and change log

This file is the working record of differences between the supplied original
Zombie Attack source and the H.OS Zinc modes. The original source remains
under `Installer/ZombieAttack/` and is never edited by the port.

## Mode contract

| Mode | Contract | Status |
| --- | --- | --- |
| Classic | The supplied game's rules, art, sound, HUD, and timing, plus the deliberate differences listed below. | Rebuilt from the source on 2026-11-27; checked under QEMU; device test pending |
| Enhanced | Preserve the original as a baseline while adding bounded ranked stat upgrades and optional configuration knobs. | In progress |

## Deliberate Classic differences

These are the only intended differences from the supplied source:

1. Start pauses, with Resume and Exit to Main Menu.
2. B or Start cancels the level-up menu.
3. **Zombies hurt the commando.** The supplied source and the shipped i386
   binary both set life to 20 and only ever read it to draw the life bar, so
   the original commando is immune. New rule: a zombie within its original
   stop-chasing distance (2-6 px on both axes) costs 1 life, at most once a
   second per zombie. Stunned and dying zombies cannot bite. At 0 life the
   Try Again / Exit to Main Menu panel appears and the best score is saved.
4. All three zombie types spawn. The source's `rand_range(0,2)` excludes its
   upper bound, so the original program never spawns the third.
5. **The sounds are the port's own.** The original samples are not covered by the
   game's licence (see `NOTICE.md`), so they are not packaged.
   `zinc/tools/make_sounds.py` synthesizes replacements with the same names and
   lengths and about the same loudness; when each plays is unchanged. A player's
   copies of the originals in `data/original-sounds/` take precedence, file by
   file.

Also unlike the source: the level-up menu drops the "(Shift key)" and
"(Space key)" hints, does not open once nothing is left to choose, and the
volume settings apply to the samples.

Upgrades remain flags with no effect, as in the supplied source.

## Code split

`zinc/src/zombie_game.zc` is in three banner-marked parts: **CLASSIC GAME**,
**ENHANCED GAME**, and **SHARED SHELL** (menus, settings, pause, game over, and
main loop). Dialogue and easter-egg functions near the top are Enhanced only.
Each mode has its own per-frame step (`update classic game`,
`update enhanced game`) and its own drawing. They share actor storage, not
rules. Keep new Enhanced systems out of the Classic step.

Classic's HUD, level-up menu, background layers, sprite frames, and sound
timing are written in Zinc, as is everything Enhanced draws. `zombie_draw.zc`
holds the pictures and fonts, `zombie_dialogue.zc` the commando's speech and
`zombie_store.zc` the saved settings and scores. `zombie_host.c` gives them
generic operations only (sprite, tinted sprite, one-colour glyph, fill, corpse
layer, sample channels, named files).

## Recorded differences

| Area | Original behavior | Enhanced behavior | Classic requirement |
| --- | --- | --- | --- |
| Assets | Original `Data/` BMP/WAV files | Original baseline plus Zinc replacement/additional artwork | Load byte-identical original art from `data/classic/`, with the port's sounds unless the player adds the originals; never inherit Enhanced shared sprites |
| Platform | SDL 1.2 desktop executable | Zinc game logic with a small H.OS C ABI host | H.OS rendering must not alter game rules |
| Display | 640x480, 8-bit SDL surface | 640x480 RGB565 software framebuffer presented by `hwdisp` | Same logical viewport |
| Input | Keyboard events | SF3500 `joykey`; D-pad/A/B/Start/Select mapping | Map controls without changing rules |
| Exit | SDL quit / escape path | Select+Start emergency exit | Preserve safe return path |
| Bullets | Original red 6x3 directional sheet | Finite rifle ammunition, slower pistol fallback, cooldown, bounded spread, nearest-target collision, and Laser Aim accuracy/damage assistance | Match original collision model |
| Rifle timing | 80 ms fire delay, 16-shot heat limit, 250 ms heat decay, 2 s overload | Finite ammo; heat that builds with each shot (100,000 units, 4,250 a shot at 90 ms), jams when full and frees itself at 40 percent, with More Shots adding room, Fast Shoot changing the heat per shot, and coolant crates | Restore original heat and overload cycle |
| Upgrades | Ten one-time flags; no rank system | All ten Enhanced choices have five meaningful ranks; packed rank state remains Zinc-side | Ten one-time flags |
| Upgrade menu | Blocking level-up menu | Threshold-triggered menu; B/Start cancel; owned ranks disabled | Preserve original selection semantics where possible |
| Audio | SDL mixed WAV channels | The same samples (stand-ins for the original's) plus four of its own, mixed on five channels | The original sounds, timed as in the source |
| Enemies | Three base zombie types with shared life behavior | Typed zombie, farm-animal, and aerial crow profiles, player-level scaling, armor, contact damage, rare mutations, and status effects | Preserve original three-type behavior |
| Spawn/movement | Off-screen x positions, 75 ms-ish randomized per-pixel movement, original Y pursuit window | On-screen level-scaled movement and target selection | Restore original spawn geometry and movement cadence |
| Pickups | None | Rare weighted health, damage, speed, rapid-fire, coolant, and ammo-crate pickups plus cow-pie hazards with farm-themed sprites | No pickups |

## Enhanced rank policy

All ten Enhanced upgrades now have five meaningful ranks:

- Fast Walk, More Shots, Fast Shoot, More Life, and More Damage improve player
  statistics at each rank (More Shots also adds a fifth to the gun's heat room);
- Laser Aim improves shot accuracy and bonus damage at each rank;
- Wood Chipper and Lawn Mower improve support duration, cadence, and damage;
- Time Stop increases freeze duration while shortening its cooldown;
- Beagle Buddy improves health, active duration, attack strength, and recovery.

The rank count is stored in a packed Zinc dword so the menu can display
current/max ranks without adding a platform-sensitive ABI structure.

## Update entries

### 2026-11-26 — Enhanced ranked-upgrade foundation

- Added packed per-upgrade rank state to Enhanced mode.
- Added caps and threshold progression for repeatable stat upgrades.
- Kept utility upgrades one-time and visible as owned/disabled.
- Added this mode/difference log as the source of truth for future Classic vs
  Enhanced work.

### 2026-11-26 — H.OS gameplay corrections

- Restored the original red bullet asset in both directions.
- Corrected bullet collision to use the battlefield Y coordinate.
- Added Y-based foreground/background sprite ordering.
- Removed free Start-key upgrades; offers are score-threshold gated.

### 2026-11-26 — Enhanced enemy variation and pickups

- Added walker, feral, and heavy/tank stat profiles.
- Added rare type-aware mutations with altered life, speed, armor, and contact
  damage; mutation tinting makes them distinguishable on the battlefield.
- Added diseased/zombified farm animals: fast chickens, bruising pigs, sturdy
  sheep, mobile goats, cow tanks, uncommon llamas, and exceedingly rare
  unicorn elites. Sheep, goats, and llamas have separate silhouettes and stat
  profiles between the pig and cow tiers.
- Reworked every farm-animal sprite to read as undead at a glance, using
  sickly coloration, darkened faces, red eyes, and visible wounds. The original
  zombie sprite remains the visual basis for the humanoid enemy classes.
- Added mutation-driven poison damage-over-time and cripple movement effects,
  with status icons above the commando.

### 2026-11-26 — Enemy facing and render stability

- Added per-enemy facing so enemies entering from the left mirror the right-side
  spawn presentation and enemies turn toward the commando as they approach.
- Fixed the painter's-algorithm loop to reset after pickup rendering; the old
  loop skipped zombie slots 0–2 whenever those enemies were above the player,
  producing apparent blinking or disappearance.

### 2026-11-26 — Laser Aim visual guide

- Added a thin light-red laser line extending from the commando toward the
  current facing direction when Laser Aim is owned.
- Kept Laser Aim visual-only; projectile collision and damage rules are not
  changed by the guide.
- Added limited health and temporary damage-boost pickups.
- Added farm-themed 24×24 palette sprites: a barn health pickup and pitchfork
  damage pickup.
- Added temporary Speed Boost and Rapid Fire pickups aligned with the ranked
  Fast Walk and Fast Shoot upgrade paths. Pickup rarity is weighted to 40%
  health, 30% damage, 20% speed, and 10% rapid fire.
- Added capped, temporary cow-pie land-mines. Cows periodically leave a pie
  behind them; contact deals 2 damage and consumes the hazard.
- Added rare zombie crows with a two-frame wing animation and irregular
  vertical weaving. Crows are weak nuisance enemies that create a moving area
  hazard without becoming a full tank threat.
- Added a three-rank Beagle Buddy Enhanced upgrade. Each rank increases the
  dog's health, active time, attack strength, and recovery cadence; damage can
  send it retreating to the broken-fence position until it recovers.
- Added the three-pig rescue event: piglets flee hostile enemies strongly and
  the commando lightly, can be carried one at a time to the barn, and display
  a saved counter. The Big Bad Wolf arrives after a search delay, prioritizes
  piglets, remains invulnerable until all three are saved, and can then be
  defeated by gunfire.

### 2026-11-27 — Enhanced combat, pacing, and support systems

- Laser Aim now stops at the first aligned target, modestly narrows shot spread,
  and adds a small damage bonus; ordinary fire still misses occasionally.
- Added rifle ammunition, ammo-crate replenishment, a reload/cooldown between
  shots, and a weak single-shot pistol fallback when the rifle is empty.
- Corrected bullet selection to damage the nearest intersected target rather
  than whichever enemy happened to occupy the first array slot.
- Replaced doubling level thresholds with an unbounded escalating threshold;
  elite, llama, unicorn, and crow frequency increases with level.
- Start now pauses/resumes gameplay; Select+Start remains the emergency exit.
- Beagle Buddy protects the nearest threats to the commando, retreats behind
  the broken fence at zero health, uses a subdued health bar, and returns after
  its rank-scaled recovery period.
- The pig rescue sequence now re-arms after the current wolf leaves, allowing
  the “the piglets got loose again” event to recur.
- Added visible Wood Chipper and Lawn Mower support upgrades. The mower clears
  ground enemies; the chipper periodically attacks airborne crows.
- Converted every upgrade entry to a five-rank progression with a measurable
  effect per rank; Time Stop now periodically freezes hostile zombies and the
  wolf instead of being an inert menu choice.

### 2026-11-27 — Neutral tree squirrel and HUD readability

- Added a recurring neutral squirrel that emerges beside the tree hole, tosses
  cracked bad nuts, and retreats after a short visit. Nuts lightly affect
  nearby player, enemies, dog, wolf, and rescue piglets; the squirrel itself
  is never a target and cannot be damaged.
- Enlarged the primary HUD text, gave it dedicated spacing, and added compact
  sun/day and crescent-moon/night indicators to prevent text collisions.

### 2026-11-27 — Piglet delivery and firearm spread correction

- Widened and lowered the barn entrance hand-off zone so carried piglets can be
  delivered without pixel-perfect positioning at the far-left edge.
- Tightened normal rifle grouping from a broad ±12-pixel spread to a small
  ±4-pixel grouping, while retaining a low-probability wide miss.
- Tightened Laser Aim grouping further and raised its accuracy without making
  every shot guaranteed to hit.

### 2026-11-27 — Zinc main menu and settings shell

- Added an in-game Zinc launcher with Play Classic Game, Play Enhanced Game,
  Settings, How To Play, and Exit Game entries.
- Added persisted sound, music, and global volume settings under the port's
  existing data directory; music is stored for future stream playback because
  the current H.OS host produces generated effects only.
- Kept Select+Start as a global emergency exit from the launcher and every
  gameplay/menu state.
- Wired the mode choice into the baseline rules: Classic restricts enemy
  spawning to the original three humanoid classes, restores straight unlimited
  shots, suppresses enhanced support/event systems, and caps upgrades at one
  purchase; Enhanced retains the expanded systems and five-rank progression.

### 2026-11-27 — Separate original Classic asset/code path

- Added explicit `data/classic/` and `data/enhanced/` asset sets to the build.
- Classic assets are copied only from the supplied original `Data/` directory;
  SHA-256 checks confirm its commando, zombie, and bullet sheets match the
  originals byte-for-byte. Enhanced replacements are isolated to its own set.
- Added a mode-aware host asset reload before gameplay starts, with a fallback
  to the root data directory for older development cards.
- Restored the Classic gameplay path to the supplied source's off-screen spawn
  geometry, three humanoid classes, randomized movement cadence, narrow hit
  checks, original bullet stepping and scoring, rifle heat/overload cycle,
  source level/spawn escalation, and one-time upgrade-flag behavior.
- Classic intentionally does not apply the Enhanced contact-damage/game-over,
  ammo, spread, support, pickup, mutation, rescue, or ranked-upgrade systems.
- Classic's only deliberate gameplay additions are Start pause/resume and B or
  Start canceling the otherwise blocking upgrade menu. Canceling an offer
  resumes play and does not apply that upgrade.

### 2026-11-27 — Menu contrast and Enhanced ammunition balance

- Replaced the bright yellow menu selection fill with a dark neutral highlight
  so the existing white text remains legible.
- Increased Enhanced starting rifle ammunition from 60 to 100 rounds.
- Increased the ammo-crate weighting to 40%, increased crate replenishment to
  30 rounds, expanded the active pickup slots, and shortened pickup intervals
  to reduce first-level ammunition starvation.

### 2026-11-27 — Commando Speech setting

- Added a persisted `COMMANDO SPEECH` toggle to the launcher Settings page.
- Left/Right switches the option between ON and OFF; A on BACK returns to the
  launcher, while B/Start still return immediately.
- Existing three-field `settings.cfg` files remain compatible and default the
  new option to ON. New saves use a fourth field for the speech choice.
- Disabled speech suppresses Enhanced dialogue bubbles and scripted ambient
  speech without changing combat, enemy, pickup, or rescue behavior.

### 2026-11-27 — High scores and wolf pressure

- Added separate persisted Classic and Enhanced best scores in
  `data/highscores.cfg`.
- Added a launcher High Scores page with independent reset entries directly
  below each mode's score.
- Corrected the death overlay so the score label and number have separate,
  centered lines regardless of score length.
- While the Big Bad Wolf is invulnerable, aligned gunfire now consumes the
  bullet and slows him briefly without reducing his health. Once all piglets
  are safe, gunfire resumes normal damage behavior.

### 2026-11-27 — How To Play refresh

- Updated the in-game guide to explain that shooting the invulnerable wolf
  slows him, all three piglets must be saved before he can take damage, and
  High Scores is available from the launcher.
- Clarified that the day/night cycle changes field visibility and presentation
  only; enemy movement and spawning rules remain unchanged.

### 2026-11-27 — Numeric font glyph correction

- Replaced malformed number glyphs and corrected the affected letter glyph
  lengths in the embedded 5×7 font table. Every glyph now has a complete,
  bounds-safe 35-pixel pattern, preventing digits from borrowing neighboring
  glyph data and rendering as letters or corrupted shapes.

### 2026-11-27 — HUD, help text, and piglet event readability

- Reduced the in-game HUD typography to the compact scale while retaining the
  larger dedicated menu/help typography.
- Reflowed the How To Play page so its instructional lines use the larger scale
  without running outside the 640×480 viewport.
- Corrected the settings digit glyph rows with verified 5×7 patterns.
- Increased piglet pickup tolerance and rescue durability so all three targets
  remain practically deliverable one at a time instead of being lost while the
  player reaches the next piglet.

### 2026-11-27 — Menu typography pass

- Enlarged launcher, settings, upgrade, pause, and game-over menu text while
  retaining panel bounds and readable contrast.
- Kept the How To Play page on its larger, reflowed layout.

### 2026-11-27 — Two-column control guide

- Reworked How To Play into a two-column control/action table for D-Pad, A, B,
  Start, and Select+Start.
- Added a dedicated plus-sign glyph so the emergency-exit control is rendered
  correctly by the menu font.
- Added a dedicated hyphen glyph and corrected the control label to `D-PAD`.

### 2026-11-27 — Throttled Enhanced commando dialogue

- Added two-line comic-style dialogue bubbles above the commando with dark
  text on a pale speech panel and a small tail.
- Added varied farm-pun, zombie-action, and 1980s-action-spoof lines for each
  enemy family, piglet pickup/delivery, wolf sighting/defeat, crow and unicorn
  sightings, support equipment, Beagle Buddy activation, pickups, and the
  squirrel.
- Added a 2.8-second speech duration and active-bubble suppression so lines
  remain occasional rather than becoming combat spam.
- Added dedicated apostrophe and period glyphs for punctuation such as the cow
  variation `DON'T HAVE A COW! WAIT...`.
- Added a rarer chicken variation: `STOP CHICKEN ME OUT... / IT'S CREEPY`.

### 2026-11-27 — Expanded anti-hero enemy banter

- Expanded every zombie family to at least three selectable kill lines, with
  four for sheep and unicorns; rare chicken and cow branches retain their
  dedicated farm puns.
- Reworked the delivery toward an original snarky action-hero voice: groan-
  level wordplay, cynical one-liners, and light fourth-wall flavor without
  making every kill produce a comment.

### 2026-11-27 — Occasional farm jokes

- Added a separate 24–42 second farm-joke cooldown with a small pool of
  standalone cow, bull, scarecrow, and fog puns. Jokes only appear when no
  combat caption is active, keeping the commando chatty without making him
  constant background noise.
- Added a second, event-gated joke pool with Red Riding Hood and fairy-tale
  references; those lines cannot appear until the piglet rescue has actually
  summoned the Big Bad Wolf.
- Added a rare chicken-kill punchline: `WHY DID THE CHICKEN CROSS THE FARM? /
  WE'LL NEVER KNOW NOW THAT YOU'RE DEAD!`.
- Added a rare goat-kill punchline: `TOTES MA'GOATS. / YOU'RE GOING TO MAKE A
  LOVELY TOTE!`.
- Added a rare llama-kill punchline: `OH GREAT... / LLAMA DRAMA...`.

### 2026-11-27 — Ambient commando story pool

- Added twelve three-part ambient monologues for Enhanced mode. They mix farm
  anecdotes, tactical observations, self-important war-hero taunts, and light
  fourth-wall humor.
- Stories are shown one bubble at a time, with a long cooldown and a separate
  anti-repeat mask so all twelve are used before any can recur. Ambient stories
  yield to enemy, event, pickup, and support-system dialogue.
- Added rare generic combat quips for the humanoid zombie classes: `TAKE THAT!
  / AND THAT!` and `EAT LEAD... / OR AT LEAST IT MIGHT BE LEAD`.
- Added restrained colloquial speech to selected ambient lines, including
  `SHOOTIN'`, `LOSIN'`, `MAKIN'`, `SOMETHIN'`, and `UNDERSTANDIN'`.

### 2026-11-27 — Damage reaction dialogue

- Added occasional Enhanced-mode reactions when the commando takes damage,
  including generic impact quips, a poison-specific complaint, and a farm-
  hazard reaction. Damage dialogue is throttled by the existing speech bubble
  suppression so repeated hits and poison ticks remain readable.
- Added four Beagle Buddy retreat lines. They trigger once when the buddy is
  exhausted or its active duty period ends, then it runs back to the fence for
  recovery.
- Expanded pickup reactions to four choices per category, adding obvious-but-
  cheeky lines for ammo, damage, health, speed, and rapid-fire pickups.
- Added a separate six-line pickup-denial taunt pool aimed at enemies who miss
  the item: `FINDERS KEEPERS`, `TOO SLOW, CORPSE`, and similar anti-hero
  remarks. These appear occasionally and do not immediately repeat.
- Added eight long-cooldown scenery comments covering the barn, tree, broken
  fence, crops, day/night cycle, and the generally questionable scenery. They
  are context-aware for day versus night and avoid immediate repeats.
- Added four rare soundtrack-awareness quips, including `A RADIO MIGHT HAVE
  BEEN NICE...`, to acknowledge the game's intentionally music-free presentation
  with light fourth-wall snark.
- Added a separate rare six-line “director commentary” pool. The commando can
  argue with the nonexistent director, demand more zombies, reject a stunt
  double, or complain about billing as if the farm were a film set.
- Added eight rarer transitional lines that blend the farm setting, tactical
  duty, movie framing, oversized bravado, and the possibility that this is the
  commando's last day. These bridge the other dialogue pools into a more
  coherent character voice instead of making each joke feel isolated.
- Added the rare crow-specific reaction: `EVEN THE CROWS HAVE THE BUG? / SIGH...`.
- Added six occasional livestock-duty quips for zombified barn animals,
  including `I SIGNED UP FOR ZOMBIES / NOT FARM ANIMALS` and `I'M A COMMANDO /
  NOT A BARNHAND`.
- Added two scenery observations about the absent horses and motionless
  tractor: `NO HORSES? / DID THEY READ THE SCRIPT?` and `WHY DOES THAT TRACTOR
  NEVER MOVE? / IS IT ON BREAK?`.
- Added a rare three-beat zombie distraction sequence: `IS THAT A YETI OVER
  THERE?`, followed by `DANG... DIDN'T WORK. / WORTH A TRY.`, then `BACK TO
  SHOOTING / PLAN B IS BULLETS`.
- Added a generated 40x48 distant Yeti sprite. It appears in a random rear-
  field location for the duration of the Yeti distraction, is decorative only,
  and never enters collision, targeting, or enemy state.
- Added a 32x40 skeletal farmer easter-egg sprite. Enhanced mode rarely shows
  its upper body peeking from behind the tractor, with no collision, targeting,
  scoring, or enemy state.

### 2026-11-27 — Unified enemy and character art pass

- Replaced the placeholder-style farm animal, crow, squirrel, human zombie,
  commando, and Beagle Buddy artwork with a consistent limited-palette
  pixel-art treatment matching the Yeti's visual language.
- Preserved the original asset dimensions and sprite-sheet layouts, including
  the three human zombie rows, commando pose rows, Beagle Buddy frames, and
  two-frame squirrel/crow sheets. Gameplay, collision geometry, and targeting
  behavior are unchanged.
- Refreshed the lawn mower and wood chipper equipment sprites to match the
  same farm-themed pixel-art treatment. All regenerated multi-frame BMPs were
  quantized to the 8-bit palette format required by the H.OS loader.
- Corrected the generated BMPs to use uncompressed 8-bit palette data. The
  first generated sheets were RLE8-compressed, which the host loader rejects
  during startup even though the MIPS executable itself compiles successfully.
- Corrected zombie rendering to match the refreshed right-facing source art:
  left-side spawns now visibly face right and right-side spawns face left for
  human zombies, animals, and crows.

### 2026-11-27 — Pig delivery and enhanced ammunition balance

- Reworked piglet delivery to require entering the large black barn doorway's
  actual footprint rather than the lower battlefield area. The zone is
  forgiving across the doorway width while remaining spatially intentional.
- Increased Enhanced starting ammo, refill size, pickup capacity, and pickup
  cadence. Ammo is now guaranteed when reserves fall below one-third of the
  magazine, removing the prior 40% drop-roll dependency.
- Improved the empty-ammo pistol to deal 75% of normal attack damage with a
  300 ms cooldown, preserving an emergency fallback without making it equal to
  the rifle.
- Added a rare sheep-specific counting joke: `IF YOU GUYS COUNT YOURSELVES /
  DO YOU FALL ASLEEP? GUESS NOT.`.

### 2026-11-27 — Mode selection, run abandonment, and rescue stakes

- Fixed Classic asset selection: its four required original runtime sheets are
  now loadable without requiring Enhanced-only sprites, preventing fallback to
  the merged Enhanced directory.
- Added `TRY AGAIN` and `EXIT TO MAIN MENU` choices to the death screen. Retry
  preserves the active mode; leaving returns to the launcher.
- Expanded the pause panel with `RESUME` and `EXIT TO MAIN MENU`. Exiting
  abandons the active run and forfeits its current score without recording a
  game-over result.
- Added a small rescue-event scoring layer in Enhanced mode: +10 per piglet,
  +50 for saving all three, +50 for defeating the Big Bad Wolf, and a -25
  penalty per piglet eaten. The score is clamped at zero and each outcome is
  counted once.

### 2026-11-27 — Classic rebuilt against the source; mode split

Fixed in Classic:

- Firing: the two muzzle frames alternate every 90 ms (they borrowed the walk
  and idle counters before), the first round leaves on the press, shooting
  roots the commando, and after an overheat he stays put until a new direction
  press or until fire is released.
- Shots no longer pass through zombies. Bullets are tested after each 2 px
  step; testing once per drawn frame hit only 87% / 41% / 30% of aligned shots
  at 16 / 33 / 50 ms frames. Now 100%.
- Restored the Gun warm and Life bars, the original HUD and font, and the
  original level-up menu.
- Original `gun`, `zombie_hit`, groan, and surround samples replace tones.
- Restored the sky and sun/moon layers (the see-through sky showed magenta),
  60-second days and nights, dying animations, bodies left on the field, and
  the 5x5 hit marker at the point of impact.
- Zombies no longer walk backwards (the original sheet faces left).
- Commando speed is 100 px/s again (rounding gave about 60), the idle
  animation runs at 500 ms, and he starts at x=400.
- Corrected the zombie vertical-chase range and spawn speed-up rounding, and
  seeded each run from the clock.
- Time Stop chosen in Classic no longer runs the Enhanced time freeze.

Split and shared shell:

- Classic never falls back to the merged data directory.
- Menus reload the Enhanced art after a Classic run.
- Help separates Classic from Enhanced; the speech setting is labelled
  `ENHANCED SPEECH`.
- Leaving a run no longer draws one extra game frame.
- The menu font gained `:`, `,`, and `/` (they printed as `9`), and `V` no
  longer looks like `U`.
- Audio is topped up to a fixed cushion instead of 800 frames per game frame,
  which fell short whenever the game ran below 60 fps.

Enhanced gameplay rules are unchanged: with speech off and a scripted input
run of 4,611 frames, all matched the previous build pixel for pixel except the
two exit-to-menu transition frames (compared before the `V` glyph fix).

### 2026-11-27 — Enhanced sky, art cleanup, pause, and random seed

- The see-through sky in `farm.bmp` showed as solid magenta in Enhanced and
  behind the menus. Both now draw the original sky and sun or moon behind the
  farm (composed in Zinc). At night only the ground is shaded. Enhanced keeps
  its 30-second days and nights.
- Removed the magenta outline from 16 sprite sheets with
  `zinc/tools/defringe.py`, which rewrites palette entries only. Run it on any
  newly painted sheet.
- Removed crop debris: two dashes under the sheep's hooves, slivers beside the
  goat and llama and on both crow frames, and specks under the lawn mower.
  Kept on purpose: the squirrel's thrown nut and motion lines, wood chips,
  cow-pie flies, the farmer's loose straw, and the pickup and status icon
  wings and speed lines.
- Start now always pauses. While a cancelled offer is waiting, the pause panel
  adds **Choose Upgrade** and the HUD says so. Before, Start reopened the
  offer, so Enhanced could not be paused.
- Every run, including Try Again, is seeded from the milliseconds since power
  on. Enhanced used a fixed seed, so every run was the same.
- The sprite copy routine now clips once per sprite. Its output is unchanged
  and it is faster.

With the old fixed seed patched back into a test copy, all hashed Enhanced
game state matched the previous build after each of 30,000 scripted frames.

### 2026-11-30 — Help pages and box art

- How To Play is now three pages, Controls, Classic, and Enhanced, turned with
  L1 and R1, with all text at the larger size. It is laid out in Zinc.
- Added `boxart.png` (500x500, transparent, from the `screenshot.png` master).
  The build copies it into the port folder and to
  `.res/Zombie Attack.png`, which is where TreeFrogUI looks.
- Device test of the previous build: logs clean, and the Classic best score
  saves after a death.

### 2026-11-30 — Enhanced upgrade cursor

- The selected Enhanced upgrade was a thin dark grey outline, and rows 2 px
  apart let the button below paint over its lower edge. The cursor is now a
  filled button in a white frame (yellow with black text, or red at full rank),
  with wider row spacing. The menu is laid out in Zinc. Classic keeps the
  original menu and its yellow outline.

### 2026-11-30 — Lawn Mower and Wood Chipper combat

Found: the mower always ran along y=445; rounding slowed it so far that at rank
1 it vanished near mid-field; it skipped stunned zombies; and both helpers
deployed with nothing to hit. The chipper hurt only crows (0.3% of spawns before
level 3) from one fixed spot.

Lawn Mower:

- Takes the lane that catches the most ground zombies (ties: nearest the
  commando), enters from the side nearer that group, and always crosses the
  whole field. Cuts each zombie once a pass, stunned or not.
- Waits for two in a lane, or 4 s with only one.
- Damage is `12 + 6*rank + 2*level + attack damage`; half-width of the lane is
  `23 + 3*rank`. Ranks 4-5 turn round for a second pass down the new busiest
  lane.

Wood Chipper:

- Stands at the left or right post, level with the group it covers most of; a
  crow counts three times. Waits as the mower does.
- Each volley hits every crow in front (damage unchanged) and, new, splinters
  the nearest ground zombies for `4 + level/3`: one at ranks 1-2, two from rank
  3. Ranks 3-4 can move once, and rank 5 twice, when nothing is left in front.
- Wood chips fly to the nearest thing being hit.

Both are written in Zinc; tuning values are `equ` constants.

Same 300 ten-zombie hordes per rank at level 3, one 12 s window, only the
helper doing damage; share of the horde's health removed, old to new:

| Rank | Lawn Mower | Wood Chipper |
|---|---|---|
| 1 | 25% to 46% | 1% to 10% |
| 3 | 35% to 60% | 1% to 33% |
| 5 | 38% to 95% | 1% to 58% |

### 2026-11-30 — Commando speech and the squirrel

- Four two-part farm jokes were stored as eight separate lines and one was
  picked at random, so a setup often had no punchline, and a punchline could
  turn up alone. A joke now starts only at its setup and its punchline follows
  in the same frame.
- Bubbles last 3.8 s (was 2.8 s). Text is drawn at twice the size, wrapped to
  28 characters a row; the bubble grows upwards.
- The squirrel comes out only in daylight and goes into the tree at nightfall.
  The wait for its next visit passes only during the day.
- Fixed: thrown nuts stopped in mid-air when the squirrel left, because they
  were only moved while it was out.

### 2026-11-30 — Corpses, zombie rabbits and coyotes, unicorn stare (Enhanced)

None of this touches Classic.

- **Corpses.** Every Enhanced death leaves a body, stamped into the farm layer
  (no per-frame cost); eating one repaints only its patch. Cap 64.
  `assets/corpses.bmp` is generated from the living sheets: people on their
  backs, animals belly up, llama and unicorn with the neck laid flat.
- **Zombie rabbit** (enemy type 12). Arrives day or night, 3 at most from
  outside. Moves in arcing, ragged hops, drifting to the commando; flees a
  coyote with longer hops, can vault back past it from a wall, and cannot be
  bitten in mid-hop. Bites for 1.
- **Zombie coyote** (type 11). Night only; runs off at dawn. Hunts rabbits ahead
  of the commando unless he is within 70 px. Most arrive hungry and walk to a
  body to eat it (2.6 s); being hurt or crowded breaks off the meal.
- **Calls.** A finished meal calls another coyote with an 8% chance, +3 points
  per night, at most 25%; only one past the usual pack (2, or 3 from level 6),
  and at least 20 s apart.
- **Breeding.** Two rabbits staying within 64 px may have a baby between them
  (about 6 s on average for a pair that stays put). Parents wait 15 s, the baby
  18 s and cannot bite for 3 s. None within 100 px of the commando. Field limit 6.
- **Summons are weaker** than their caller or weaker parent: 75% of its starting
  health, 90% of its pace, bite one point softer (minimum 1), compounding.
- **Fairness.** All coyotes share one bite on the commando every 0.9 s and all
  rabbits one every 1.5 s. Held on a motionless commando, 4 coyotes and 6
  rabbits cost 2.9 health a second, the same as one walker (17.7 before the
  limits, with 5 and 8). Same bot, 120 runs each: typical run 71 s without the
  new animals, 68 s with them.
- **Unicorn stare.** 25% of arriving unicorns, at least 25 s apart: 0.9 s of
  visible warning, then 1.6 s drawn at 45 px/s toward the nearest unicorn, never
  closer than 70 px sideways. Firing still works; hurting or killing the
  unicorn, or Time Stop, ends it.
- Rabbit and coyote art is drawn by `tools/make_rabbit.py` and
  `tools/make_coyote.py`. All behaviour is in Zinc; tuning values are `equ`
  constants.

### 2026-11-30 — The yeti, true speeds, and a new difficulty curve (Enhanced)

**Yeti** (with any rank of Time Stop), a nod to Discworld's yeti; no text from
the books is used. A fatal blow winds the commando back to his place about 3 s
earlier with his health as it was then, at least 25/30/35/40/45% by rank, and
cures poison and cripple. Time stops for the 2.6 s scene; nuts and nearby cow
pies are cleared. The yeti pounces on the killer (a zombie dies; the wolf is
driven off; the squirrel is sent home). Rest: 150/130/110/90/75 s, not counted
while paused. A rescued death records no high score.

**True speeds.** Rounding each frame's movement to whole pixels had flattened
most enemy speeds into one, made the commando slow (about 62 px/s at 16 ms
frames instead of 100), and made difficulty depend on frame rate. Enemies,
commando, piglets, beagle and wolf now carry the remainder over. The wolf's
written 110 would outrun the commando, so it is set to 60 (32 when shot, 90
leaving), about how it actually moved before.

**Curve.** The old arrival gap fell 10 ms per zombie, from 2 s to 0.5 s in about
three minutes: a cliff. Now `2200 * 300 / (300 + seconds)` ms, floor 250. Also:
3 s lull and 25% heal per level; health pickup 45% likely (before the usual roll)
at half health or less if ammo is above a sixth; zombie bite every 550 ms (was
350); speed growth stops at level 10, cap 105. The shared coyote and rabbit bite
limits were lengthened to 1.4 s and 2.4 s so that all of them together still
cost about what one walker does (1.9 against 1.8 health a second).

Measured with a scripted stand-in player (80 runs each, 25 ms frames). It is
not a person; use it to compare builds, not to predict anyone's times.

| | Median run | 10th to 90th percentile |
|---|---|---|
| Skilled, before | 3.6 min | 3.2 to 7.2 min |
| Skilled, now | 9.4 min | 6.4 to 16.1 min |
| Casual, before | 3.4 min | 1.4 to 4.5 min |
| Casual, now | 6.4 min | 2.6 to 10.7 min |

Before, 70% of skilled runs ended in minutes 4 and 5. Now health lost per minute
stays at 0-2 for five minutes, runs about 4-9 through minute 12, then climbs
past 13. Results are similar at 16 and 40 ms frames. Without rabbits and
coyotes the medians are 10.5 and 7.4 min.

### 2026-11-30 — More Life improves health pickups (Enhanced)

- A health pickup heals `5 + rank` (was always 5).
- From rank 1 it also starts regrowth: one point every `2750 - 250*rank` ms for
  `3 + 2*rank` s, giving 2, 3, 4, 6, 8 points at ranks 1-5. Another pickup
  restarts the time; it never stacks, stops at full health, and cannot revive.
  Green crosses rise beside the commando while it runs.
- Stand-in player, 80 runs each: median skilled run 9.4 min before and after,
  casual 6.4 to 6.5. A player who always takes More Life first still lasts less
  than one with mixed choices (7.6 against 9.4 min, skilled).

### 2026-11-30 — Replacement sounds and licence notes

- Removed the 2009 sound samples from the repository's current files and from
  the package. Earlier commits still contain them.
- Added thirteen synthesized replacements (`zinc/sounds/`, 8-bit mono,
  11025 Hz) and the optional `data/original-sounds/` folder. The log reports how
  many of each were loaded.
- Added `LICENSE` (GPL version 3), `NOTICE.md` (credits and where the art and
  sounds come from) and licence headers.

### 2026-12-01 — Building from the repository alone

- Added the Zinc 1.3 source (`third_party/zinc-1.3/`, unchanged) and moved the
  H.OS profile into `zinc/platform/`.
- Removed one computer's paths from the build script: the toolchain is named by
  `SF3500_TC`, or in the ignored `zinc/build.local.sh`.
- Rewrote the top-level README.

### 2026-12-01 — The rest of the game moved into Zinc

- Moved everything the C host drew into Zinc (`zombie_draw.zc`): every sprite,
  the HUD, the launcher, settings, high score, pause, game over and upgrade
  panels, the 5x7 menu font, the original game's font, and the speech bubble
  with its 202 lines (`zombie_dialogue.zc`).
- Moved the saved settings and best scores (`zombie_store.zc`): the formats, the
  defaults, the clamping and the "keep the higher score" rule.
- The C host went from about 1,600 to about 780 lines. Three small primitives
  were added to it for this (a tinted sprite, a one-colour glyph, and read/write
  of a named file); the rest is what was already there.
- Checked against the C code it replaced: every frame of an 8,000-frame
  Enhanced run and a 500-frame menu tour hash the same, 5,285 drawing calls
  across wide parameter sweeps (every sprite, menu, dialogue line, font
  character and number) produce identical screens, and 523 settings and score
  cases (damaged and old-format files included) give identical values and
  identical file bytes. All 281 gameplay checks pass.

### 2026-12-01 — Enhanced Game gets its sounds and its meters

- Enhanced Game had only four generated beeps, so a player heard a faint buzz
  when firing and nothing else. It now plays the same kinds of sound Classic
  does: a rifle shot or, with no ammunition, a pistol shot (`shot.wav`,
  `pistol.wav`); the zombie-hit sound when a zombie falls; `hurt.wav` for
  anything struck or bitten; `chime.wav` for pickups, a rescued piglet, Time
  Stop and the yeti's rescue; and the groans (only while a zombie is about) and
  surrounding sounds at the original's intervals. The four new sounds are made
  by `make_sounds.py` into `zinc/sounds/enhanced/` and shipped in
  `data/enhanced/`, with a fifth, `overheat.wav` (below). The beep generator is
  gone from the host, which gained a fifth sound channel.
- Choosing a groan uses a random number generator of its own, so sound cannot
  change what the game does next. All 8,500 recorded frames below the HUD are
  identical to those from before the change.
- The Enhanced HUD gained a third row with a colour-coded Life bar and a Gun
  bar, like Classic's two bars. The HUD is 13 pixels taller, and the speech
  bubble keeps clear of it. (A first version also had a thin ammunition strip
  under the Gun bar; it moved with every shot, so it was taken out.)
- Gun heat is back in Enhanced. It had been dropped on 2026-11-27 when the
  rifle got finite ammunition (and the original's "More shoots before warm"
  upgrade became More Shots, +20 rounds), so the Gun bar showed only the pause
  between shots, which at 90 ms is hardly visible. The rifle now heats with each
  shot (2,000 plus 25 per millisecond of fire delay, in units where a full gun
  is 100,000; the pistol makes 2,000) and cools at 16,000 a second all the time.
  A full gun jams, plays `overheat.wav`, cools at twice the speed, and is free
  again at 40 percent. From cold, holding fire jams the gun after about 3.7 s
  (38 shots) and frees it after about 1.9 s. More Shots adds 20,000 of room at
  each rank (7.4 s and 75 shots at rank 5). Fast Shoot shortens the delay, so the
  gun fires faster and each shot makes a little less heat. The Gun bar is the heat:
  green, yellow past half, orange past four fifths, red and labelled OVERHEAT
  when jammed.
- A new pickup, the coolant crate (blue canister with a snowflake), takes half
  the heat off at once and for 12 s cuts each shot's heat to two fifths and
  doubles the cooling, so the gun does not jam however long it fires. While it
  lasts, a snowflake shows above the commando, and the Gun bar turns blue with
  the label COOL. It is about 7 in 100 of the crates that appear, and about 17
  in 100 when the gun is half hot or more. The commando has four lines for
  picking one up and three for a jam (said one time in three). Art:
  `pickup-coolant.bmp` and `status-coolant.bmp` from `make_pickups.py`.
  How To Play's Enhanced page describes the heat.
