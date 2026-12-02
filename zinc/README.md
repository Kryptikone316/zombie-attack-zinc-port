# Zombie Attack — Zinc SF3500 port

This is a Zinc-language rewrite of the original GPLv3 C/SDL Zombie Attack
source. Zinc owns the game state, timers, movement, spawning, combat, score,
upgrades, the main loop, every picture (the HUD, menus, sprites, both fonts and
the speech bubble) and the saved settings and scores. A small C host layer
supplies only what Zinc cannot do alone: loading the art and sounds, the pixel
operations on the screen, sound mixing, the gamepad, the clock and reading and
writing a named file.

Controls:

- D-pad: move
- A: fire/select upgrade
- B: cancel the upgrade menu
- Start: pause or resume. In Enhanced, a cancelled upgrade offer waits for
  you: the pause panel then includes Choose Upgrade
- Upgrades open automatically when score reaches the next level threshold
- Select + Start: emergency exit to the frontend

The executable opens at a Zinc-built main menu with Play Classic Game, Play
Enhanced Game, Settings, High Scores, How To Play, and Exit Game. How To Play
has Controls, Classic, and Enhanced pages, turned with L1 and R1. Settings are
stored as `data/settings.cfg` so volume and Enhanced Speech choices survive a
return to the frontend. Enhanced Speech defaults on, and can be toggled with
Left/Right in Settings; it only affects Enhanced-mode dialogue bubbles. The
host plays WAV samples in both modes. There is
no music stream, so the music value is retained for future work.

Classic and Enhanced best scores are stored independently in
`data/highscores.cfg`. The High Scores page includes a separate reset entry
under each mode's score.

Classic mode uses the original supplied art and font from `data/classic/`, with
sounds made for this port (see Original sounds below). It follows the supplied
source's spawning, movement,
firing and overheat cycle, bullet collision, HUD, day and night, level-up
thresholds, and one-time upgrade flags (which, as in the source, have no
effect). It runs none of the Enhanced systems. Its deliberate additions are
pause, a way to cancel the level-up menu, and zombie bites (the original
commando cannot be hurt). It also spawns all three zombie types, where an
off-by-one in the source only spawned two. See
`Notes/original-vs-modes.md`. Enhanced mode loads the separate
`data/enhanced/` set and enables the Zinc additions.

## Original sounds (optional)

The 2009 game's sound samples are not covered by its GPL licence, so they are
not included. The game plays replacements made for this port instead, with
the same file names and lengths. If you would rather hear the originals:

1. Download `ZombieAttack-prealfa-src.tar.gz` from the original project, in the
   [Zombie Attack - prealfa demo
   folder](https://sourceforge.net/projects/zombie-attack/files/Zombie%20Attack%20-%20prealfa%20demo/)
   on SourceForge.
2. Open the archive and find `ZombieAttack/Data/`.
3. Copy `gun.wav`, `zombie_hit.wav`, `zombie_sound01.wav` to
   `zombie_sound08.wav` and `surround01.wav` to `surround03.wav` to
   `roms/ports/zombieattack/data/original-sounds/` on the SD card. `menu.wav` is
   not used.
4. Start the game. `zombieattack/log.txt` has a line like
   `classic sounds: 13 original, 0 from the port`.

The game checks each file separately, so any you leave out keeps the port's
sound. Delete the copies to go back. Updating the port leaves them in place.
Those samples keep their creators' terms, which allow less than the GPL does:
read `NOTICE.md` before passing them on.

The package root `data/` remains an Enhanced-compatible fallback for older
launchers. New mode-aware launches select the explicit variant before the first
game frame, so selecting Classic cannot inherit Enhanced artwork.

To build from the source repository, see "Building" in its top-level
`README.md`. The Zinc compiler is needed only for building, not on the device.

The current baseline uses score as experience/currency: tapping Start cannot
bypass the threshold. Bullets use the original red sprite sheet and their
collision position follows the player’s battlefield position, while sprite
depth is drawn in front/behind the player according to Y position.

Enhanced mode also includes typed walkers, feral zombies, heavy tank zombies,
and diseased/zombified farm animals: chickens, pigs, sheep, goats, cows,
uncommon llamas, and exceedingly rare unicorn elites. Sheep, goats, and llamas
occupy distinct stat tiers between pigs and cows. Occasional tinted mutations
can inflict poison damage-over-time or temporarily cripple movement; status
icons appear above the commando. Rare farm-themed pickups provide health
restoration, damage, movement speed, firing-rate, ammunition replenishment, or
gun coolant (see Gun heat, below).
Rifle ammunition is finite; at zero, the commando falls back to a weaker,
slower pistol shot that remains combat-viable. Enhanced ammo pickups are
common enough to sustain rifle use, become guaranteed when reserves are low,
and replenish a larger portion of the magazine. Every shot has a cooldown and
ordinary fire has bounded spread, while Laser Aim improves both accuracy and
damage.

Rare zombie crows fly in irregular vertical weaving patterns while drifting
toward the commando's area. They have low health and contact damage, making
them a nuisance that is advantageous to clear rather than a major threat.

A neutral squirrel keeps daylight hours: it periodically emerges beside the
tree hole, and goes in to sleep at nightfall. It throws small
"bad nuts" that lightly damage nearby things, then retreats back into the
tree. The squirrel cannot be targeted or killed; its nuts are the only active
hazard.

The Enhanced commando can occasionally speak through a comic-style dialogue
bubble. Each stays up for 3.8 seconds, and two-part jokes and stories always
finish before anything else is said. Lines are throttled so combat remains readable and varied
comments are tied to enemy types, piglet rescue, wolf encounters, crows,
unicorns, support upgrades, the Beagle Buddy, and pickups.

The rare Yeti distraction is also visual: a subdued, distant Yeti silhouette
briefly appears at a random rear-field location during the three-part Yeti gag.
It is decorative only, has no collision, and is never targetable.

Enhanced mode also contains a very rare skeletal farmer easter egg that peeks
from behind the tractor for a few seconds. It is decorative and non-targetable.

Enhanced mode also contains twelve rare three-part ambient commando stories.
These combine farm anecdotes, tactical observations, arrogant war-hero
bravado, and light fourth-wall humor. They use a no-repeat cycle and yield to
event, enemy, pickup, and support-system dialogue.

Enhanced `BEAGLE BUDDY` has five ranks. The beagle fights nearby enemies,
shows a health bar, retreats to the broken-fence position when exhausted, and
returns after a rank-scaled recovery period.

After the rescue event begins, three piglets flee zombies and the Big Bad Wolf
strongly while lightly avoiding the commando. Carry them to the barn one at a
time; the HUD tracks the saved count. The wolf arrives after a short search
delay, hunts the piglets, and becomes vulnerable to gunfire only after all
three are safely inside. Before then, gunfire cannot hurt him but does slow his
movement briefly, giving the commando room to reach the barn.

Enhanced rescue scoring gives a small bonus for each piglet recovered, a larger
completion bonus for saving all three, and a bonus for defeating the wolf. Each
piglet eaten applies a small score penalty.

The pause and death panels provide Resume/Try Again and Exit to Launcher
choices. Exiting from pause abandons the current run and forfeits its score.

In Enhanced, every enemy that dies leaves its body on the field (64 at most,
oldest cleared first). Zombie rabbits come out day and night, hop erratically,
and flee coyotes. Zombie coyotes come out only at night: they go after rabbits
ahead of the commando, stop to eat bodies, and run off at dawn. A finished meal
may call in another coyote, and rabbits that stay close may breed. Anything
called or born is weaker than whoever brought it. These numbers add targets, not
a faster rate of harm: all coyotes share one bite against the commando and all
rabbits another.

Each rank of More Life also makes a health pickup heal one point more (5 at
rank 0, 10 at rank 5). From rank 1 a pickup then starts a slow regrowth, from 2
points over 5 s at rank 1 to 8 over 13 s at rank 5. Another pickup restarts it
without stacking.

Time Stop also brings a yeti, a nod to the time-saving yeti of Discworld. On a
blow that would kill the commando, the yeti takes it instead: he is wound back
to where he stood about three seconds earlier, with the health he had then
(at least a quarter, more at higher ranks), while time stands still. The yeti
then pounces on whatever struck the blow, and needs 150 s to rest, falling to
75 s at rank 5. The HUD shows YETI READY or the time left.

**The difficulty curve.** Enhanced has no end. Arrivals start 2.2 s apart and
close up smoothly: half that after five minutes, a third after ten, down to
0.25 s. Every enemy moves at its own speed whatever the frame rate, growth with
level stops at level 10, and nothing exceeds 105 px/s (the commando walks at
100). A level-up gives back a quarter of full health and a 3 s lull, badly hurt
commandos find more health, and a zombie bites every 0.55 s. The tuning values
are `equ` constants near the top of `zombie_game.zc`. `tools/make_yeti.py` draws
`assets/yeti-ally.bmp`.

An arriving unicorn may fix the commando with a hypnotic stare. After a short
warning he is drawn slowly towards the nearest unicorn for a moment. He can
still fire, and hurting it breaks the spell.

`tools/make_coyote.py` and `tools/make_rabbit.py` draw those two sheets, and
`tools/make_corpses.py` builds `assets/corpses.bmp` from the living sheets; run
it again after repainting any of them (it replaces hand edits to the corpses).

Cows occasionally leave visible cow-pie land-mines behind them. A pie lasts
10 seconds, deals 2 damage on contact, and is subject to an eight-hazard cap.

All farm-animal enemies use visibly undead artwork: sickly coloration, dark
faces, red eyes, and wound marks. The humanoid enemy classes retain the
original zombie artwork.

The Enhanced visual pass now uses a consistent limited-palette pixel-art
treatment for the undead animals, crow, squirrel, human zombie classes,
commando, Beagle Buddy, lawn mower, and wood chipper. Existing sprite-sheet
dimensions and animation contracts are preserved so this is a visual-only
replacement.

The primary HUD uses larger, separated text and displays a sun icon during
daytime or a crescent moon at night. Under it is a row of two meters, as in
Classic: a **Life** bar that is green, then yellow below half and red below a
quarter, and a **Gun** bar that shows the heat of the rifle: green while it is
cool, yellow past half, orange near full and red, with **Overheat** in red
beside it, once it has jammed. The ammunition is the number in the top row; the
Gun label reads **Pistol** once the rifle is out of it.

Gun heat (Enhanced). The rifle heats with every shot and cools all the time. A
full gun jams, and stays jammed until it has cooled to 40 percent, which takes
about two seconds; the pistol makes so little heat that it never jams. The
upgrades change how it behaves: **More Shots** makes room for more heat (a fifth
more at each rank, twice as much at rank five) as well as more ammunition, while
**Fast Shoot** makes the gun fire faster, with each shot making somewhat less
heat but the heat arriving sooner. A rare blue **coolant** crate (more likely to
turn up when the gun is hot) takes half the heat off at once and, for twelve
seconds, cuts the heat of each shot to two fifths and doubles the cooling. The
buff shows as a snowflake above the commando, the Gun bar turns blue and its
label reads **Cool**. In that time the gun does not jam even if it is fired
without a pause.

Enhanced Game has sound of its own: a rifle shot, a lighter pistol shot, a thump
for anything struck or bitten, a chime for pickups and good news, the original
game's zombie-hit sound when a zombie falls, and its groans and surrounding
sounds (the groans only while there are zombies about), and the hiss of a gun
that has jammed. The five sounds that are the Enhanced Game's alone are in
`data/enhanced/`.

Enemy sprites face the commando based on their position, and the depth renderer
draws every active enemy consistently.

The Laser Aim upgrade displays a thin light-red line that ends at the first
aligned target and modestly improves projectile accuracy and damage.

All ten Enhanced upgrades have five ranks. The Lawn Mower runs down whichever
lane holds the most ground zombies, from the nearer side, and makes a second
pass at ranks 4 and 5. The Wood Chipper sets up where it covers the most
targets: it shreds every crow in front of it and splinters the nearest ground
zombies, and from rank 3 can move once its targets are gone. Both wait if there
is nothing to hit, and improve with rank; Time Stop periodically freezes
hostile enemies with a longer freeze and shorter cooldown at higher ranks.
The rescue-pig event repeats after its wolf encounter ends.
Start pauses the game, and Select+Start remains the emergency frontend exit.

`tools/defringe.py` removes the magenta outline that appears when art is
painted on a magenta background; run it on new sheets. Note that
`tools/make_pickups.py` also writes the first placeholder versions of the
animals and equipment, so running it as it stands would overwrite the painted
sprites.
