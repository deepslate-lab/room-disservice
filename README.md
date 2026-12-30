# Room Disservice

A co-op comedy-horror game for up to 8 players, made in Unreal Engine 5.9. You are the staff of the worst haunted hotel in the world. The guests are ghosts with odd demands, and an upset one may climb inside one of you.

- [START HERE.md](START%20HERE.md): how to play, controls and start files
- [DESIGN.md](DESIGN.md): the plan and what was agreed
- [NIGHT_LOG.md](NIGHT_LOG.md): what was built and tested, and when

## Building it
Needs Windows and Unreal Engine 5.9. The scripts expect it in `D:\Epic Games\UE_5.9`. From the `RoomDisservice` folder:

| Script | What it does |
|---|---|
| `Build.ps1` | Builds the game. `-Map title`, `hotel5`, `room`, `art` or `sounds` also rebuilds that map from its Python script |
| `Package.ps1` | Makes the version for friends in `Packaged` |
| `CheckAll.ps1` | Runs every automatic check on the packaged version |
| `Zip for a friend.bat` | Makes `RoomDisservice.zip` to send |

## Before anything goes public
The Unreal logo video in `RoomDisservice/Content/Movies` needs checking against Epic's logo rules, and its source is not known yet. The two pictures in `RoomDisservice/Art` were made with Gemini.

Furniture and props come from Mnostva Art and ithappy (Fab), Kay Lousberg (CC0) and Kenney (CC0). See the table in [DESIGN.md](DESIGN.md). Keep this repo private while it holds the Fab packs.
Wall, floor and outside textures are painted by `RoomDisservice/Art/tools/make_textures.py`.
