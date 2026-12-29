# Night log: 29 December 2026

The user went to sleep and asked for building, testing and improving until they wake up and say stop.
Pause a couple of minutes before the 5-hour usage limit, resume after it resets. Reset times: 9:50 AM local first.

Rules: work only inside `D:\Projects\Haunted Hotel`. No purchases, accounts, sign-ins, downloads or publishing. Don't close the user's programs.

Asked for: keyboard/mouse plus Xbox and PlayStation with matching button names; settings with show FPS, mouse sensitivity, quality presets.

## To do, in order
1. Grey throwing room, settings menu, two-copy test (plan step 1)
2. Hotel test: lobby, 3 bedrooms, laundry, basement, 3 ghosts with one demand each, painting, lights, possession and laundry cure (plan step 2)
3. Look at pictures, fix, improve feel, measure speed
4. Start files and plain-language morning notes

## Done
- 07:45 Grey room works with two connected copies (walk, grab, throw, wriggle free, knock over). Settings menu done. `RunTests.ps1` (-Lag 60, -Shots), `Build.ps1 -Room`.
- Next: hotel map and night loop. Design: RDHotel (game state: phases Prep/Night/Morning, money, power, reviews), RDRoom (3 paintable walls, lamp, cold), RDGhost (3 guests, wants with a timer), RDFixture (switches, fuse box, bell, washing machine), props add paint buckets, head, bulb. Player adds Use (E), Scream (Q), possession with a secret job. Ghost runs out of patience -> possesses a player -> washing machine cures.
- 08:00 Hotel code written and compiles (RDHotel, RDRoom, RDGhost, RDFixture, plus use/scream/possession/wash in RDPlayer). `Build.ps1 -Map hotel` builds M_Ghost and the Hotel map (first time slow: compiles graphics). `RunTests.ps1` now plays a whole hotel night by default; `-Map GreyRoom` for the old test. Default map is now Hotel. 18 home-made sounds in SoundSource, imported with `Build.ps1 -Map sounds` once build_sounds.py exists (import_sounds.py). Start files: Play.bat, Play two windows.bat, Play grey room.bat.
- Fixes waiting to be confirmed by tests: grey room "thrown colleague knocks friend over" (now uses FlightVelocity); jerky flight at -Lag 60 (server waits 0.6 s).
- Still to do: run both tests, look at pictures (-Shots), hook up sounds (RDSounds), measure fps in Hotel at 1280x720, controller check that GameInputWindows starts when not -unattended, morning notes in DESIGN.md, delete the hourly cron job when the user says stop.
- 08:15 Hotel night test: 27/27 with two copies. Sounds imported and connected. Pictures checked (Saved/sheet.png), all features visible. Knock-over fixed. STILL OPEN: thrown friend jumps ~180 cm once at `-Map GreyRoom -Lag 60` (test logs ROOMTEST NOTE jump). In progress: M_Surface material (stripes/checks) for walls and floors in build_hotel.py, replacing the grey grid.
- (about 8:15-8:30) New wallpaper/carpet/wood/stone map built. Jerk cause found: host flew ahead by one round trip. Fix: host waits for ServerTakeOff from the thrown player's computer (RDPlayer.cpp). Needs testing with -Lag 60 on GreyRoom, then the Hotel test again, then pictures of the new look and an fps check.
- (about 8:15-8:30) Jerk FIXED: GreyRoom -Lag 60 gives 31/31, worst jump 2 cm. Next: hotel pictures with new surfaces and -Lag 60, then fps at 1280x720.
- (about 8:15-8:30) Hotel at -Lag 60: 27/27, new look checked in pictures. Next: fps for one copy at 1280x720 Medium in Hotel, and GameInput check in a normal launch log.
- (about 8:15-8:30) fps: TSR was the cost (37 fps -> 113 with r.AntiAliasingMethod 1). Putting FXAA in DefaultEngine.ini. MeasureSpeed.ps1 measures. GameInput logs kind 'Unknown' = no controllers handled: fixing via config.
- (about 8:15-8:30) FXAA saved: 111 fps typical at 1280x720 Medium (slowest 1% 37). Controllers: gamepad handling was OFF by default in the plugin, now on in DefaultInput.ini (log says kind 'Gamepad'); still no real pad tested. Next: upgrades bought between nights (host-replicated), later nights harder, natural-length idle night headless for stability, 3-copy test, DESIGN.md morning notes.
- (about 8:15-8:30) Added rent (bankrupt = start again), 5 upgrades on lobby boards (ERDUpgrade), twists from night 2 (ERDTwist), plus tests for them. Needs build, -Map hotel, test.
- (about 8:15-8:30) Rent, upgrades, twists built: 33/33. Running a natural-length idle game without pictures (soak.log) for stability.
- 08:30 Added saving (URDSavedHotel, slot Hotel; tests never touch it), Join a friend.bat (same Wi-Fi), Reset my hotel.bat. Not built yet: soak game was running. Next: build, save test, 3 copies, package a standalone copy for friends, Steam invites.
- 08:36 Built with saving and card changes: 33/33, SoakTest 2 nights 0 problems. Next: Steam invite code (only on with -RoomSteam start file; do NOT start it overnight, it uses the user's Steam account), then package Windows build in background.
- 08:42 Packaging running (Saved/Logs/package.log). Writing URDInvites (GameInstanceSubsystem: session + Steam invite UI + accept) and an 'Invite friends' menu row.
- 08:40 Invites compiled, tests 33/33 with Steam off by default (Play with Steam.bat turns it on; UNTESTED, needs the user). Restarted packaging. Next after it: test packaged exe (host + join), then zip/notes.
- 08:45 Packaged OK (6 min, 680 MB, Packaged/Windows). Testing it with RunTests.ps1 -Packaged. START HERE.md written.
- 08:50 Packaged version passes 33/33. Added -RoomBot robot players (RDBot) and BotTest.ps1 for 3-4 players.
- 08:52 BotTest with 3 players OK, no crashes. Next: cursed luggage (ERDPropKind::Luggage, ERDWant::Luggage), -RoomMoney=N for save test, 4 bots.
- 08:58 Cursed luggage built (36/36). Save/reload verified, test save removed. Next: 5 bots, picture check, repackage with friend start files (Package.ps1), DESIGN/START HERE update.
- 08:56 5 editor bots ran out of memory (stopped safely). Repackaging with luggage; then BotTest -Packaged -Players 6, RunTests -Packaged.
- 09:01 Updated package passes 36/36; 8 packaged robots for 80 s, no crashes, 4 GB free. Next: smoke break (F / D-pad down), possessed people sometimes blow purple smoke; then build, test, repackage.
- 09:10 Smoke break done (37/37). Building the scare: ARDStalker 'The Previous Manager', hunts during blackouts, freezes while looked at. Then test, bots, repackage.
- 09:20 Stalker done: hotel 40/40 at -Lag 60, grey room 31/31. Repackaging, then RunTests -Packaged, BotTest -Packaged 8 players at speed 8, MeasureSpeed. After: tidy, 09:50 usage window resets.
- 09:20 Package good: 40/40, 8 robots OK, 135 fps in lobby. Safe to send. Now balancing with SoundSource-free model Balance/simulate.py, scaling demand by number of staff.
- 09:30 Balance: gentler early nights, rent/patience/rest scale with staff count, guaranteed possession ~25 s after midnight with 2+ players. Needs build + tests.
- 09:30 Balance + guaranteed possession built: 41/41 at -Lag 60. Repackaging, then RunTests -Packaged and BotTest -Packaged 8 players. Next ideas: music, a death/ghost bellhop, second look at the sounds, controller menu walk-through.
- 09:36 Package with new balance: 41/41, 8 robots OK, safe to send. Now: music (Lobby, Sneak), Music/Sound volume rows, controller-button menu test.
- 09:42 Music (Lobby/Sneak/Drone), volume rows, pretend-controller test: grey 36/36, hotel 41/41. MeasureSpeed now muted (it had been audible). Repackaging, then RunTests -Packaged. Next ideas: ghost bellhop, more demands/guests, second floor. Ask user before big new directions.
- 09:50 Package with music tested (see next lines).
- 09:52 Bookings shuffle from night 2 (TakeBookings). Building/testing.
- 09:57 Shuffled bookings: 42/42 at -Lag 60, soak 2 nights fine. 5-hour window reset (0%). Repackaging, then RunTests -Packaged + 8 bots. If that passes, the friend package is current. Next candidates (small, safe): a fourth guest type, ghost bellhop, paintings/furniture for looks. Rebuild only while no packaging is running; tests muted; never start Steam.
- 10:02 Package with shuffled bookings tested OK = current friend package. Now decorating build_hotel.py (paintings, rugs, plants, shelves, chandelier; map only).
- 10:04 Decorations in map (paintings, plants, rugs, bookcase, chandelier, bedside tables): 42/42, pictures look right. Running MeasureSpeed, Package, RunTests -Packaged, 8 bots. Compare speed with 135 typical / 81 / 43 before. Next: fourth guest type, then ghost bellhop.
- 10:09 Decorated package tested OK = current friend package (129/96/49 fps). Now adding guests Diva + Chef: TakeBookings picks 3 of 5 kinds from night 2.
- 10:16 Diva + Chef added (3 of 5 guests from night 2, favourites: scream / head): 43/43 at -Lag 60, picture OK. LESSON: after adding guest parts, always rebuild with -Map hotel (placed guests keep the old parts list). Packaging + RunTests -Packaged + 8 bots running. Next: ghost bellhop (needs a way to die first; probably the stalker), or wait for user feedback.
- 10:24 Diva/Chef package tested OK (43/43, 8 bots) = current friend package. Ghost bellhop patched in (stalker kills for 30 s, washing revives, only with 2+ staff). Building/testing.
- 10:31 Ghost bellhop done: 48/48 at -Lag 60, pictures OK. Packaging + RunTests -Packaged + 8 bots running. After that: user feedback matters most; small candidates = guests' tantrum variety, kitchen job, second look at START HERE.
- 10:40 Bellhop package results read. Next: robustness when a friend leaves/joins mid-night (possessed, carrying, carried, dead, in the washer).
- 10:48 Bellhop package tested OK. Added: message when a join fails/connection lost (URDInvites::Trouble, 20 s wait), rejoiners get their colour back, test for a friend dropping out while possessed+carrying. 50/50 at lag 0 and 60. HUD text of the message not seen in a picture yet. Packaging + tests running.
- 10:56 Package with connection fixes tested OK (50/50, 8 bots) = current friend package. Adding RejoinTest.ps1 and a picture of the failed-join message.
- 11:01 RejoinTest.ps1: killed friend rejoins with the same colour, 0 problems. Failed-join message seen on screen, moved below the bookings list. Rebuilding, tests, packaging.
- 11:09 Package tested OK = current friend package. Building the kitchen job: stove cooks a dinner, new want Dinner.
- 11:17 Kitchen: cooker (8 s, needs power, max 4 dinners) + want Dinner. 54/54 at -Lag 60, pictures OK. Packaging + RunTests -Packaged + 8 bots running. Next: MeasureSpeed in a dark/busy scene; tantrum variety; otherwise wait for playtest feedback.
- 11:24 Kitchen package results read. Added -RoomBusy=1/2 and MeasureSpeed -Busy 1/2 (8 staff + guests, lit / power cut).
- 11:37 Kitchen package tested OK (54/54, 8 bots) = current friend package. Speed with 8 staff in view: lit 115-129 fps typical, power cut 127-133, slowest 1% 44-64 (pictures checked; excludes network work). Next: a different tantrum per ghost.
- 11:46 Signature tantrums (Bride red paint, Miner power cut, Diva breaks bulbs, Chef throws plates, Colonel knocks somebody): 56/56 at -Lag 60. Packaging + RunTests -Packaged + grey room + 8 bots. Then: enough features; next work should be polish/bugs unless the user is awake.
- 11:42 Tantrum package results read. Long robot run over many nights next (BotTest -Money).
- 11:55 Tantrum package tested OK (56/56, 36/36, 8 bots) = current friend package, SAFE TO SEND. 5 robots x 7 nights at speed 12: 0 problems. Added How to play.txt to the package. Nothing is building now. Remaining ideas need the user (fun, balance, sounds, controller, Steam).
- 12:27 Polish round: every setting row works, settings survive a restart (SettingsTest.ps1), 150 ms each way: hotel 56/56, grey room OK after fixing an impatient check, 6 robots 0 problems. Only test code changed, so the friend package from 11:42 is still current.
- 13:19 Packaged game: saves/reloads (night 5), memory flat over 6 nights. Added 'Zip for a friend.bat' -> RoomDisservice.zip (387 MB, tested by unzipping and starting). After any new package: run it again (argument quiet).
- 15:08 USER AWAKE, played alone, said 'build everything' = DESIGN.md Version 2, steps 1-4. Overnight cron deleted.
- 15:22 V2: mic, three floors, 8 requests, breakdowns, delayed sabotage WRITTEN, not compiled yet. Old version saved in Backups/v1_src.
- 15:37 V2 editor tests: half 1 all but a flaky luggage grab (fixed), half 2 all but the friend dancing (test lacked it, fixed). Now packaging, then CheckAll.ps1 (new, side by side), BotTest -Packaged, MeasureSpeed, Zip.
- 16:00 V2 PACKAGED AND TESTED: 123/123 checks (half 2 at -Lag 60), tour 60 stops 0 stuck incl. chute, 8 robots 0 problems, 119 fps typical (110 with 8 staff), 3 mics found (tests show 0 because of -nosound). New RoomDisservice.zip made 16:00 = friend package. Not tested: real mic shouting, real people, internet/Steam, controllers. User asked how to connect with friends (answered).
- 16:21 V3 agreed (see DESIGN.md Version 3). Backup of V2 sources in Backups/v2_src. Building.
- 16:39 V3 code, map script, tests and guides WRITTEN; standalone version compiles. Editor build waits for the user's own running game to close. Then: maps (title, hotel), TitleTest, RunTests, pictures, Package, CheckAll, zip. LAST: the user asked for a private GitHub repo with everything pushed (gh is signed in; leave out Intermediate, Saved, Binaries, Packaged, DerivedDataCache, zip, LaptopCheck).
- 17:36 V3 PACKAGED AND TESTED: 145/145 packaged checks (half 2 at 60 ms lag), tour 60 stops 0 stuck, 8 robots 0 problems, full screen + logo video confirmed from the log. New RoomDisservice.zip = friend package. Not tested: Steam, internet, real controllers, real mic, real people. Pushing to a private GitHub repo.
- 29 Dec 23:52 V4 STARTED: build parts 1-3 in one go (user has to gather people to test), voice chat last. V3 is the checkpoint in git (tag v3).
- 30 Dec V4 written, compiled, maps + sounds rebuilt, voice chat (RDVoice, off by default) added. RunTests -Part 3 = version 4 checks (55/55 in the editor with pictures). Balance retuned from Balance/simulate.py: rent (175+25n+0.5n^2) x crowd, patience drop 4/night with floor 70, guests rest longer when a big hotel has more of them. Found and fixed: friend's copy counted loose planks wrong, settings list overlapped its hint. Packaged; CheckAll, 8 robots, speed, settings/rejoin tests and the zip follow.
- 30 Dec 01:05 V4 FINAL: 201/201 packaged checks, tour 77 stops 0 stuck, 8 robots 0 problems, save/reload/rejoin/settings OK, 88-90 fps typical. Zip 390 MB = friend package. Pushed + release v4 on the private repo. Not tested: real people, Steam/internet, real controllers, real voices/mic.
