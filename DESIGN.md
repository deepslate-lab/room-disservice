# Room Disservice: one-page plan

*Formerly "Haunted Hotel". Draft 3, 29 December 2026. To play what exists today, see START HERE.md.*

**The pitch:** You and your friends run the worst haunted hotel in the world. The guests are ghosts, the building is falling apart, and one of you might be possessed.

**Feel:** funny, with some real scares. **Players:** up to 8, but it must be fun with 3-4.

## One night (about 25 minutes)
1. **Get ready (5 min).** Paint walls, fix lights, unblock pipes, make beds. The booking list says who is coming, so this matters: the Bride wants a red room, the Miner wants it dark.
2. **Check-in.** Ghosts arrive. Carry their cursed luggage, which bites, screams or runs away.
3. **Demands.** Freeze a room, scream at a guest, find a missing head. Demands start to clash and things break.
4. **Midnight.** The power fails, tempers rise, and possessions begin.
5. **Morning.** Get paid, read rude reviews naming who messed up, buy upgrades. The hotel is saved, so you always want one more night.

## The big hook: possession
- An angry ghost secretly takes over one player for a short time. Only that player knows.
- They get a small sabotage job: paint a room the wrong colour, cut the lights, let the luggage out.
- They leave clues, such as flickering lights nearby or cold breath.
- **The cure:** friends grab them and stuff them in the laundry machine. Put an innocent person in and you waste time, and they come out soaked.
- It is short and moves around, so nobody is stuck as the bad guy.

## What makes it chaos
- **One shared fragile thing:** the hotel. Every mistake makes it worse for everyone.
- **Physical fun:** grab, carry and throw things, including friends. Smoke on your break.
- **Death is still fun:** you come back as a useless ghost bellhop for 30 seconds, or until a friend washes you (built).
- **Jobs are not locked:** anyone can do anything, so people argue over who does what.

## Why you come back
Money buys new rooms, floors, tools and decorations. A better hotel brings stranger, richer and more dangerous guests.

## The first test (small, ugly, and only about fun)
- 2 players, plain grey rooms: a lobby, 3 bedrooms, a laundry and a basement.
- 3 ghosts with one demand each. One prep job: painting walls. One thing that breaks: the lights.
- Grabbing and throwing, plus a simple possession and the laundry cure.
- With only 2 players it is obvious who is possessed, so this checks if sabotage and the cure are funny. The guessing needs a second test with 3-4.
- **Continue only if you and your friends are laughing.** If not, we change the idea cheaply.

## Build order
| Step | What you get |
|---|---|
| 0 | Done: laptop check. Two copies work in small, low-quality windows |
| 1 | Built: two players walking, grabbing and throwing. Tested on one laptop with a pretend slow connection, not yet over the internet |
| 2 | Built: the first test above. **Needs you and a friend to say if it is fun** |
| 3 | Test with 3-4 friends: does guessing who is possessed work? |
| 4 | Started early: rent, upgrades, saving, and a surprise twist each night |
| 5 | Real art, sound and nearby voice chat, then 8 players |

**Later:** moving corridors and the living hotel, more ghosts, more repair jobs, character outfits.

## Technical choices
- **Engine:** Unreal 5.9 (decided). It has multiplayer movement built in and is already installed.
- **Joining friends:** one player hosts and the others join by invite, so there are no servers to rent.
- **Online service:** for early tests, try Steam invites with Steam's shared test ID. Some developers report problems with it, so Epic Online Services (free, says Epic) is the backup.
- **Cost:** nothing planned for the tests. Selling on Steam has a $100 fee per game. Check Unreal's licence terms before selling.
- **Art:** simple and stylised. Ghosts float, so they need far less animation.

## Main risks
- **8 players:** harder on the host's PC and harder to balance. We test 2, then 4, then 8.
- **Your laptop:** memory and graphics are both tight (see the laptop check). Keep lighting and effects light, and measure speed at every step.
- **Physics online:** throwing people is hard to make smooth over the internet, so it comes in step 1.
- **Similar games:** *There Are No Ghosts at the Grand* also mixes hotel repairs and night ghosts, but is single-player. *Ghost'Inn* is co-op ghost hunting in an inn. Ours stands out by serving the ghosts and by possession, so those come first.

## Laptop check results (29 December 2026)
Unreal's near-empty sample level, with your usual apps open. Free memory fell to 1 GB with one copy and about 0 with two.

| Setup | Speed |
|---|---|
| One copy, 1280x720, Medium | mostly 36-45 fps, with dips to 23 |
| Two copies, 1280x720, Medium | mostly 13-20 fps each, dips to 4-6, freezes up to 1.5 seconds |
| Two copies, 640x360, Low | about 40-100 fps, with short stutters (short recording) |
| One normal copy + one invisible player | about 17-35 fps for the visible copy |

**How we test:** two small low-quality windows for multiplayer, one normal copy to judge looks and speed. Close Docker, Chrome, GeForce NOW and Spotify first.

**Not tested:** real internet play, more than 2 players, or a level with real art and ghosts.

## Speed of the first hotel (29 December 2026)
One copy, 1280x720, Medium, standing in the lobby: typically about 110 fps, slowest moments about 37. Changing the edge smoothing took it from 37 to 113 fps, so avoid Unreal's default (TSR) on this laptop.

## Version 2 (agreed 29 December 2026, after the first real play; the user said "build everything")
Feedback: playable and fun, always something to do, but too small, too few kinds of request, no room to sabotage sneakily, the missing head could not be found, and shouting into the mic did nothing. Played alone so far. Art stays as it is for now.
1. **Quick fixes:** the head mumbles so it can be found by ear, and is never inside a plant. Hints name the button ("press Q to scream"). Shouting into the mic screams. Mic settings: choose the mic, on/off, how loud counts, live level bar. Loudness is measured on the player's own PC only; nothing is recorded or sent. Q still works.
2. **Three floors, simple shapes:** basement (laundry, boiler, fuse box, storage, cellar), ground (lobby, dining room, kitchen, bar, 2 bedrooms, staff room), 1st floor (6 bedrooms, linen cupboard, locked room). Two staircases and a laundry chute; the lift comes later. Small groups start with part of it and buy the rest.
3. **Eight new requests** on different floors, at least three needing two people, with favourites per ghost. Plus breakdowns: leaks, boiler, kitchen fire.
4. **Sneakier sabotage:** delayed (a loosened pipe bursts 30 s later), innocent-looking, and spread over floors.
Later: guests who roam, one big event a night, the lift, the thing in the dark hearing screams, art pack.

## Version 3 (agreed 29 December 2026; the user said "i like all your ideas, lets add them all")
1. **Start-up:** loading banner = the user's Gemini picture without text; then the Unreal logo video (5 s, any key skips); then a title screen on the picture with the game name: Host, Join, Settings, Quit, player name (remembered).
2. **Lobby before a shift:** sign on the main door, closed by default. No timer. Only the lobby and locker room are open. Players fool around; everything resets when the shift starts. Staff list (names, colours, ready ticks) at the side until then. Anyone can flip the sign: 5 s countdown, flip back to cancel. Then the locker room locks, the hotel unlocks and the 100 s of preparation begin. After the morning reviews the sign is closed again.
3. **Locker room:** 12 uniform colours, no duplicates, taken ones show who has them; hairstyles, hats, trousers or skirt, for anyone; a mirror. Late joiners get a free colour.
4. **Names** above heads only while the sign is closed; hidden once it is open.
5. **Toys:** a luggage hoop with a score, Gary as a punching bag.
Before any public release: check Epic's rules for the Unreal logo and where the video came from.

## Version 4 (planned after the first game with 4 real players; the user asked to build all parts at once and test everything together)
Feedback: people enjoyed it. After one night there was enough money to buy every upgrade once ($560). One person got possessed and that was fun.

**Part 1: fixes and money**
- Settings: clicking `<` lowers and `>` raises (now every left click raises). Rename "Leave to the title screen" to "Quit to main menu".
- Morning report stays until each player dismisses it; the morning does not end while people are reading.
- Carried items sit higher, with a proper "place it here" for desks and shelves.
- Costs, first guess for 4 players: rent about $200 on night 1 and rising faster, supplies and revives $100-150 a night, about $250 left after a good night, upgrades $400-900. Aim: one upgrade every 2-3 nights.
- Reception computer: a terrible 1990s hotel website with Upgrades, Supplies and Reviews. Replaces the wall buttons.
- Bulbs and food are limited. Orders land outside the front door and are carried in. Dodgy cheap goods: bulbs that explode, meat that crawls away.
- Medical bay: carry a dead player there and pay to revive. Without money they still come back, slowly. The washing machine still cures possession.
- Bankruptcy still wipes the hotel, but unlocked hats and uniforms stay.

**Part 2: the hotel fights back**
- Uneven planks: trip and drop what you carry. Hammer one down and another comes loose elsewhere. They creak and stick up a little.
- Gym, spa and bar start boarded up; buying them opens them. Ghosts go there and ask for deliveries. Now "gym" is only a throwing bonus.
- At least 5 new ghosts, up to 10 a night. Only 5 exist now, so the second MORE ROOMS adds nobody for 4 players.
- Possession limit so normal staff outnumber the possessed: 3-4 players 1, 5-6 players 2, 7-8 players 3. They do not know about each other. With 2 players one can still be possessed.
- Saboteurs can loosen planks and order rubbish (40 rubber ducks).
- Staff meeting: once a night, ring a bell, accuse, vote; the loser is washed. A wrong vote costs time and money.
- Security cameras: an upgrade with a screen at reception; saboteurs can unplug them.

**Part 3: reasons to come back**
- Star rating (richer, fussier guests, or the health inspector), nightly goals, risky contracts picked before opening, unlockable hats and uniforms, end-of-night awards with an Employee of the Month photo, a wedding or VIP every fifth night, and the DO NOT ENTER room opened with key pieces found over many nights.

**Separate, bigger job:** in-game voice with distance, and walkie-talkies that crackle for the possessed.

### Version 4 as built (30 December 2026)
- Everything above is built, voice chat included (off until a player turns it on).
- Prices for 4 staff: upgrades $400-900, half as much again per level. Rent (175 + 25 x night + 0.5 x night squared) x team size, about $200 on night 1. Supplies: 3 bulbs $45, 3 dinners $60, bargains $15-20, 20 ducks $30.
- `Balance/simulate.py` first showed big hotels always going bankrupt around night 6-10, so guests rest longer when there are more of them than usual, and patience shrinks more slowly. These are guesses until real nights are played.
- In the closed lobby nothing beyond the lobby, locker room and front step can be reached. The computer works there and in the morning.

## Version 5 (built 30 December 2026)
Feedback from a two-player Steam game (invite and join worked, 23 minutes): very fun, but requests repeat (lights, hot and cold), no cooking or water came up, everything feels small, comfortable for 2-4 players only.

**Why it repeats:** 2 of the 5 opening requests are Dark and Cold, later ones are drawn at random with only the last one excluded, and the boiler and midnight power cut add more of the same. A rough estimate gives no dinner order at all in about 4 nights out of 10. Water does not exist yet.

**Requests**
- Deal requests like cards: nothing repeats until the others have been used. At most one light and one temperature request each per night. At least one kitchen order every night, from night 1.
- New: glass of water, coffee, cocktail by recipe, run a bath, unblock the toilet, make the bed, catch the bats, feed the plant that bites, find the noise in the wall, wake-up call, wrap a present, photo of the guest, fix the TV aerial, carry the guest's coffin, hold a seance (3+), pillow fight. Chains with two or three steps, such as bath + towel + candle.

**Cooking:** ticket with a recipe; food from the fridge; pan on the stove; salt and pepper by shaking (each shake counts); flip; plate; carry. Too salty, raw or burnt: less pay, or the guest slaps the cook. Burnt long enough: fire. Two stoves; the second is boarded up until the hotel grows. Water dispenser and cups that spill when you run or trip.

**Size (now -> planned, metres):** lobby 12x14 -> 20x18; bedrooms 5x5.5 -> 7x7; kitchen 8x5.5 -> 12x10; corridors 3 -> 4.5; stairs about 1.7 -> 3; medical bay -> 9x8. Small teams keep a wing closed so they do not walk too far. Add a lift.

**Outside:** forecourt with a drive, lamps, fog, graves, a delivery truck that drives up, and a skip. Trash cans inside.
**Medical bay:** three beds, shock paddles timed by the player, a price board.
**Closed lobby:** bowling with ghosts as pins, whack-a-ghost, luggage cart race, paint target, high scores.
**Horror:** torch with a battery, more places to hide, lights failing one by one, footsteps and breathing that come closer, it opens doors, a chase, a second creature on later nights, fake scares.

**Art:** one look. Main packs: Mnostva Art Interiors FREE 1 and 2, plus ithappy Cute Furniture FREE. Possible CC0 additions: KayKit Restaurant Bits (food), KayKit Halloween Bits or Kenney Graveyard Kit (outside), Kenney Car Kit (truck). The user downloads them and checks each licence; record source and licence here. Keep the repo private while it holds pack files.

### Version 5 layout (built 30 December 2026, separate map `Hotel5`)
- Built by `Content/Python/build_hotel5.py`; started with `Walk the new hotel.bat` (`-RoomWalk`: no clock, no guests, no saving). The Version 4 map `Hotel` is untouched until the size is agreed.
- Lobby 22x18 m, two floors high, grand staircase and gallery; games room, locker room, gym, bar and back stairs around it. West wing: 2 bedrooms, kitchen, dining room, cold store, medical bay, toilets, lift shaft, west stairs. First floor: 6 bedrooms, linen, brooms, lounge, the Previous Manager's rooms. Basement: storage, boiler, laundry, spa, generator, cellar.
- Orange blocks mark things still to come. Lamps fade out with distance: 44 to 86 fps on the laptop.
- Still tied to the old layout: the closed-lobby fence, delivery spot, guests' arrival, sounds at fixed places, the stalker's floors, and the fixed places in the automatic tests.

### Art packs (raw files in `Assets/`, kept out of git)
| Pack | Maker | Source | Licence |
|---|---|---|---|
| Interiors FREE, Interiors FREE 2 | Mnostva Art | Fab | user still to confirm commercial use |
| Cute Furniture FREE | ithappy | Fab | user still to confirm commercial use |
| Halloween Bits, Restaurant Bits 1.0 | Kay Lousberg (KayKit) | itch.io | CC0, in the zip |
| Car Kit 2.0 | Kenney | kenney.nl | CC0, in the zip |
