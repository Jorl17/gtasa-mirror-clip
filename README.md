# Mirror Clip

Repairs the mirrors of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) when you use the reversed depth of [SA Proper Shaders](https://www.patreon.com/djjr). Without this add-on, such a mirror shows only the back of the wall instead of the room.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.MirrorClip.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Mirror Clip`, and copy `AppRecipes.MirrorClip.asi` into it.
4. Start the game, load a save and look into a mirror, for example at a barber. Then open `AppRecipes.MirrorClip.log`, which is in the same folder. The line `1.0.0: depth is reversed, on.` means that the add-on works. When it says that depth is not reversed, you do not need this add-on.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** The picture in a mirror is drawn with a camera behind the wall. [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) changes the projection matrix of that camera so that everything between the camera and the mirror is cut off. Its formula is for the usual depth, with 0 near the camera and 1 far away. [Proper Shaders](https://www.patreon.com/djjr) has an option for reversed depth, with 1 near and 0 far. With that option, the formula cuts off the room and leaves the back of the wall.

**The fix.** After [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) has changed the matrix and before anything is drawn, we calculate the matrix again for reversed depth. Afterwards, the original matrix is put back by [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) as usual.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53DFCE` | `FIRST_CALL_IN_RENDER_SCENE` | call CCarFXRenderer::PreRenderUpdate, before the first model is drawn |
| `0x7FA390` | `SET_TRANSFORM` | sets a matrix of Direct3D |
| `0x7FA4F0` | `GET_TRANSFORM` | returns a matrix of Direct3D |
| `0x8E2458` | `PROJECTION_COPY` | the copy of the projection matrix from which the game computes the matrices for its shaders |
| `0xC1703C` | `CAMERA` | the camera |
| `0xC7C61C` | `MIRROR_DISTANCE` | the distance of the mirror along that direction |
| `0xC7C728` | `IS_DRAWING_MIRROR` | whether the picture of a mirror is being drawn |
| `0xC803D8` | `MIRROR_NORMAL` | the direction of the mirror |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test uses the formula from your own `OSAScripts.asi`, which is loaded without starting it, with several mirrors:

    test_mirror_clip.exe <OSAScripts.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
