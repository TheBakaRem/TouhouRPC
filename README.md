# TouhouRPC
TouhouRPC is a program that creates a Discord Rich Presence status for Touhou games. 

## DLL files
Make sure the *discord_game_sdk.dll* file is in the same folder as the *TouhouRPC.exe* executable before executing it. If it doesn't, an error message will show up and the program will close.  
You can use the .dll file available in the Discord Game SDK zip file provided by Discord. You will find the DLLs under the *lib* folder. ([Download link for v3.2.1](https://dl-game-sdk.discordapp.net/3.2.1/discord_game_sdk.zip))

## Supported games
- Touhou 06 - Embodiment of Scarlet Devil (2002)
- Touhou 07 - Perfect Cherry Blossom
- Touhou 08 - Imperishable Night
- Touhou 09 - Phantasmagoria of Flower View
- Touhou 09.5 - Shoot the Bullet
- Touhou 10 - Mountain of Faith
- Touhou 11 - Subterranean Animism
- Touhou 12 - Undefined Fantastic Object
- Touhou 12.5 - Double Spoiler
- Touhou 12.8 - Great Fairy Wars
- Touhou 13 - Ten Desires
- Touhou 14 - Double Dealing Character
- Touhou 14.3 - Impossible Spell Card
- Touhou 15 - Legacy of Lunatic Kingdom
- Touhou 16 - Hidden Stars in Four Seasons
- Touhou 17 - Wily Beast and Weakest Creature
- Touhou 18 - Unconnected Marketeers

If you want to see other games or fangames supported, contributions are welcome!

## Display examples
![Th17 Example - Fighting](https://relick.me/touhourpc/1-wbawc-playing.png)
  
![Th07 Example - Menu](https://relick.me/touhourpc/2-pcb-menu.png)
  
![Th13 Example - Spell Card Practice](https://relick.me/touhourpc/3-td-spellcard.png)
  
![Th14 Example - Music Room](https://relick.me/touhourpc/4-ddc-musicroom.png)
  
![Th17 Example - Stage Practice](https://relick.me/touhourpc/5-wbawc-practicing.png)

## Develop and compile yourself
To compile the program by yourself, you will need:
- Visual Studio 2022
- MSVC v143 Build Tools
- CMake v3.31 or higher

All commands should be run in a Visual Studio Native Tools Command Prompt, as it handles the `cl.exe` architecture configuration.

### Commands for x64 Native Tools (64-bit, recommended)
To generate the build system (using the Ninja generator): `cmake -S . -B "build/x64" -G "Ninja"`  
To compile the project (in Release mode): `cmake --build build/x64`

### Commands for x86 Native Tools (32-bit, legacy)
To generate the build system (using the Ninja generator): `cmake -S . -B "build/x86" -G "Ninja"`  
To compile the project (in Release mode): `cmake --build build/x86`

### clangd
It is highly recommended to install clangd to benefit from it's features such as code completion and clang-tidy diagnostics.  
To enable it, you can add "C++ Clang tools for Windows" in your Visual Studio Installer and integrate `clangd.exe` to the IDE of your choice through their editor plugins system.  
See the [clangd installation page](https://clangd.llvm.org/installation) for more details.

## Additional tools support
TouhouRPC detects and works with games that use the following tools:
- [Touhou Community Reliant Automatic Patcher](https://github.com/thpatch/thcrap), a game patcher mainly used for language patches.
- [vpatch](https://maribelhearn.com/tools#vpatch), a program used for input delay fixes, setting customizable window resolutions and fixing some bugs on games up to LoLK.
- [neopatch](https://github.com/astral4/neopatch), a modern vpatch alternative.
- [thprac](https://github.com/touhouworldcup/thprac), a standard practice tool and handy game launcher.

Other tools and mods might also work, but have not been tested.

## Linux support
TouhouRPC can be run through Wine or [Proton](https://github.com/ValveSoftware/Proton), however it cannot hook to your Linux native Discord instance by itself.
As a workaround, you can install a bridge service in your Wine/Proton prefix that handles this hook. [EnderIce2's rpc-bridge](https://github.com/EnderIce2/rpc-bridge) works perfectly fine in that regard.

Note: Linux support via Proton has currently only been tested through [Bottles](https://usebottles.com/), installed via Flatpak on Debian 13.
Your mileage may wary depending on your Wine/Proton version, usage, configuration, or even Linux distribution.

## License
TouhouRPC is licensed under the [GNU General Public License v3.0](LICENSE).