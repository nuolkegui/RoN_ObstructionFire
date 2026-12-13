# RoN_ObstructionFire

A small UE4SS C++ mod for **Ready or Not** that lets you fire while your weapon is
**obstructed** (pushed up or down by a wall / another character), instead of the
game performing a bash/melee animation.

Manual low-ready / high-ready behaviour is left completely untouched: pressing fire
while you are manually in a ready stance still performs the vanilla melee/bash and
does not shoot.

## Behaviour

| State | Result |
|---|---|
| Manual low-ready (`bUserLowReady` + `bLowReadyPointDown`) | unchanged (vanilla melee, no shot) |
| Manual high-ready (`bUserLowReady` + `bLowReadyPointUp`) | unchanged (vanilla melee, no shot) |
| Forced low-ready (`bForceLowReady`) | unchanged |
| **Obstructed, gun pushed up** (`bLowReadyPointUp`, no user/forced flag) | **fires**, raised-gun pose is kept |
| **Obstructed, gun pushed down** (`bLowReadyPointDown`, no user/forced flag) | **fires**, lowered pose is kept |
| Normal | fires normally |

## How it works

The mod registers a `UObject::ProcessEvent` pre/post callback through UE4SS and
watches the `BP_BaseController` input function
`InpActEvt_IA_PrimaryUse_K2Node_EnhancedInputActionEvent_1`.

When the player is obstructed but not manually in a ready stance, the mod clears
`bLowReadyPointUp` / `bLowReadyPointDown` for the duration of that input event, so
the controller's own logic takes the "fire" branch instead of the bash branch.
The flags are restored in the post callback, so the obstruction pose itself is not
affected.

The first matching `UFunction*` is cached; afterwards every `ProcessEvent` costs a
single pointer comparison, and a string is never allocated in the hot path.

## Requirements

- Ready or Not (UE 5.3)
- [UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) **v4.0.0** (the version the mod was built against)
- Windows

## Installation (players)

Copy the `RoN_ObstructionFire` folder into:

```
...\Ready Or Not\ReadyOrNot\Binaries\Win64\ue4ss\Mods\RoN_ObstructionFire\
```

The folder must contain:

```
RoN_ObstructionFire/
  enabled.txt
  dlls/main.dll
```

## Building from source

### Prerequisites

- Visual Studio 2022 Build Tools with the C++ workload, or VS 2022
- Windows 11 SDK (10.0.26100)
- UE4SS **v4.0.0** source checkout, with its `deps/first/Unreal` submodule
  (`UEPseudo`) checked out. That submodule is access-restricted by Epic; you need
  a GitHub account linked to an Epic Games account to clone it.
- Third-party headers used by UE4SS headers:
  - `imgui` v1.92.1
  - `ImGuiColorTextEdit` v1.2.0
  - `IconFontCppHeaders`
  - `fmt` 11.2.0
  - `zydis` v4.1.1 + `zycore` 1.5.2
  - `PolyHook_2_0` (UE4SS-pinned commit)

### 1. Generate `UE4SS.lib`

The mod links against the game's installed `UE4SS.dll`. Generate an import library:

```
dumpbin /exports UE4SS.dll > exports.txt
python tools\make_import_lib.py exports.txt UE4SS.def
lib /def:UE4SS.def /out:UE4SS.lib /machine:x64
```

(`dumpbin` and `lib` come with VS Build Tools.)

### 2. Compile

Edit the paths at the top of `build.ps1`, then run:

```
powershell -ExecutionPolicy Bypass -File build.ps1
```

The script calls `vcvars64.bat` and compiles `src/dllmain.cpp` into `main.dll`
with `/std:c++20 /MD /O2`.

### 3. Package

```
RoN_ObstructionFire/
  enabled.txt        (empty file)
  dlls/main.dll
```

## Legal

- This repository contains only original source code.
- It does not include UE4SS, UEPseudo, game assets, or any third-party mod content.
- Ready or Not and Unreal Engine are trademarks of their respective owners.
  This project is not affiliated with or endorsed by them.

## AI assistance

Parts of this project were developed with AI assistance under human direction. The maintainer reviewed and tested the final result and made all final decisions about what to include.

## License

MIT — see [LICENSE](LICENSE).

