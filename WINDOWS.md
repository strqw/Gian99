# NEOGIAN Windows build

After generating the solution, open build/NEOGIAN.slnx in Visual Studio 2026. Select Win32 and Release or Debug, then run NEOGIAN. This build uses a fixed 640x480 client area with an 8-bit DirectDraw backbuffer and GDI presentation. The 16-bit mode switch is disabled. Use Alt+F4 to exit.

Before building, copy ENEMY.DAT, GRAPH.DAT, Graph2.DAT, MUSIC.DAT and SOUND.DAT from your own installation into the repository root. These files are excluded from Git.

To generate from a Visual Studio developer prompt in this directory:

    cmake -S . -B build -G "Visual Studio 18 2026" -A Win32
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Source is from https://github.com/pbghogehoge/ssg at 7dcab4f00881e7d9211b3f9d4229a78fe9a509e9. See LICENSE and README.md. MAIN/MAIN.CPP and NEOGIAN/BOSS.CPP have corrected include paths. The game logic is unchanged. DirectXUTYs/LZ_UTY.cpp and .h implement missing archive and bitstream functions. Native.cpp and MtoB.h provide screenshot support and modern SDK linkage to system DirectInput. New replay files use literal-only compression. Replay compatibility with the old client has not been tested.

Keep the five original DAT files in the project root. Builds copy them alongside the executable. Game data came from the supplied client and is separate from the source license. No client executables, third-party wrappers, previous scores or configuration files are required. Japanese text may appear garbled under a non-Japanese system ANSI code page.


## Playing the reconstruction

The default mode uses a 560 by 400 playfield within the 640 by 480 window. Start opens the seven rows seen at 0:23 in [the reference recording](https://www.youtube.com/watch?v=mIPsX5kBVLc&t=23s). Cactus is the player for Wide, Homing and Laser. The question marks are reserved. Debug choices start at full power with invulnerability and do not save scores.

Use the arrow keys to move or choose an entry, Z or Enter to confirm, Z to shoot, X to bomb or cancel, Shift to slow down and Escape to pause. Config changes difficulty, lives, bombs and frame skipping. The top five scores are local to NeoScores.dat. Run `NEOGIAN.exe --classic` for the previous build's game and menu.

The two stages use the supplied sprites, sound effects, collision code, weapon routines and enemy pools. Stage geometry, wave timing, boss attacks, debug behavior and screens outside the recording are approximations. The title lettering is sampled from the shipped title bitmap. The timing and layout reference is the recording, not recovered 1999 stage files.

Neo Gian starts silently. Before configuring, place [Plastic Space.mid](https://www16.big.or.jp/~zun/data/smf/zun003.mid) for stage one, [Inventive City.mid](https://www16.big.or.jp/~zun/data/smf/zun004.mid) for stage two and Frontal Attack.mp3 for both bosses under Music/. CMake copies these local files beside the executable in Music/. Missing tracks stay silent. Classic mode retains MUSIC.DAT.

## Classic reconstruction notes

This is a reconstruction based on the public Shuusou Gyoku source. The repository name does not establish a historical build number. The screenshot supplies the window caption and the 16 by 16 icon pixels. It does not supply the original icon file.

The classic attract mode uses the commented Comiket selection of stages one through three. Add `-DNEO_WEB_TRIAL=ON` to the configure command to select the alternative website trial routine. Neither option changes playable stage progression.

The old menu position, music restart and spectrum placement, shot and bomb circles, the wide weapon bomb palette, and four-position selector come from commented alternatives in WindowCtrl.cpp, GAMEMAIN.CPP, LOADER.CPP and MAIDTAMA.CPP. They may date to different builds. The spectrum baseline is clamped to row 479. The fourth slot is preview only because SetT_D0 through SetT_D8 and SetCactusBomb have empty bodies. The preview label and start guard are new. The original game data still supplies the music and graphics.
