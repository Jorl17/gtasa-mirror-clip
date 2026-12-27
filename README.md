# Mirror Clip

The mirrors of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) show the room with [Proper Shaders](https://www.patreon.com/djjr) and reversed depth.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas (OSA)](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Mirror Clip/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.MirrorClip.asi 1.0.0: makes the mirrors of Open San Andreas (OSA) work with Proper Shaders, in GTA San Andreas 1.0 US.

The picture in a mirror is drawn with a camera behind the wall. OSA changes the projection matrix of that camera, so that
everything between the camera and the mirror is clipped away. The formula in OSA is for the usual depth, 0 near the camera and
1 far away. Proper Shaders has an option for reversed depth, 1 near the camera and 0 far away. With it, the formula clips away
the room and leaves only the back of the wall.

We compute the matrix again for reversed depth, after OSA has changed it and before anything is drawn. OSA puts back the matrix
of the game afterwards.

AppRecipes.MirrorClip.log, next to the .asi, contains whether this worked.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x53DFCE` | `FIRST_CALL_IN_RENDER_SCENE` | call CCarFXRenderer::PreRenderUpdate, before the first model is drawn |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_mirror_clip.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
