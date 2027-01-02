# NFS The Run Input Fix

`NFSTR_input.asi` is a 32-bit Windows plugin for *Need for Speed: The Run* PC 1.1.

- **Automatic controller switching.** Press a button, move a stick, or squeeze a trigger on the controller you want to use. If the active controller disconnects, the plugin switches to an available one.
- **Key binding protection.** The game can overwrite vehicle controls with bindings from a different input map. The plugin blocks that write while allowing the game to save progress and intentional binding changes. It never edits save files directly.
- **In-race remapping.** Pause a race and open **Controls** to use the same device list and binding screen as in the main menu. When prompted for a new key, pressing Esc assigns Esc to the action.
- **Keyboard hold recovery.** A release and a second press of the same key between samples now preserve the hold on the next frame. New input takes priority.
- **Challenge Series navigation.** Esc can go back without triggering an Autolog connection from the pack or event list. The global Tab shortcut is unchanged.

Version 4.0.0 includes ChallengeOffline. Disable the separate NFSTR.ChallengeOffline.asi and keyboard diagnostic plugin before testing. The two new fixes have been tested offline. In-game verification is pending.

## Installation and removal

1. Close the game. Before installing for the first time, back up `NFSTR\settings` in your Windows Documents folder.
2. Make sure the x86 version of Ultimate ASI Loader is installed for the game.
3. Open the folder containing `Need For Speed The Run.exe`. Create a `plugins` folder there if it doesn't exist, then place `NFSTR_input.asi` inside it. The path relative to the game folder should be `plugins\NFSTR_input.asi`.
4. Launch the game. The plugin runs silently without opening a console or writing to log files.

To upgrade, replace the existing plugin so the game loads only one copy.

To uninstall, close the game and remove `plugins\NFSTR_input.asi`.

## Rebinding controls

The plugin prevents the known overwrite but cannot recover bindings that were already lost. If your controls still work as expected, you can skip this step.

Use the arrow keys and Enter to open **Settings → Gameplay → Controls**. Press Left or Right to select the keyboard or controller. Select an action, press Enter, then press the new key or button. Press Esc to back out to the main menu and wait for autosave to finish. When you first leave Controls, the new bindings may still be in memory only.

The game continues to handle normal changes to vehicle controls and requests to restore defaults.

## Controller support and compatibility

The plugin targets the PC 1.1 x86 layout. It locates code and data relative to the loaded game module, so a different EXE filename, timestamp, or load address alone won't disable it. Each fix checks its own instructions and data before activation. If a check fails, only that fix is skipped.

- The plugin supports four XInput slots and up to 16 DirectInput controllers detected by the game.
- If multiple controllers send new input in the same frame, the active one takes priority. Holding or releasing a button and minor stick drift won't trigger a switch. Switching pauses while the game is out of focus.
- The plugin checks empty XInput slots every 500 ms. Connect DirectInput controllers before launching the game and leave sticks and triggers at rest during the initial reading.
- The game's separate steering wheel input and other plugins' hotkeys keep their existing behavior.

## Building and testing

You need Windows, the Visual Studio 2022 x86 C++ tools, the Windows SDK, CMake 3.20 or later, Ninja, and Python 3. The scripts look for CMake and Ninja in Visual Studio and on `PATH`.

The build script finds Visual Studio through `VSINSTALLDIR` or `vswhere`. Set `NFSTR_VS` to select a specific installation. MSVC is the default compiler. To use Clang, set `NFSTR_LLVM` to the folder containing `bin\clang++.exe`. You can also store these paths in the checkout with `git config --local nfstr.vs "<VS folder>"` and `git config --local nfstr.llvm "<LLVM folder>"`. Environment variables take precedence.

```powershell
.\scripts\build.cmd
.\scripts\test.cmd
.\scripts\package.ps1
```

Build output goes to `build\bin`. Tests cover ASI loading and repeated initialization, compatibility at different load addresses, independent activation of each fix, controller switching, input map checks during saves, and profile parsing. The packaging script rebuilds the plugin, runs the tests, and creates a ZIP archive in `dist`.

To build just the plugin, run `cmake -S . -B build -G Ninja -DBUILD_TESTING=OFF` followed by `cmake --build build` in an x86 developer shell.

To deploy to a test installation, run `.\scripts\deploy.ps1 -GameDirectory "<game folder>"` or set `NFSTR_GAME_DIR` and run `.\scripts\deploy.ps1`. The script checks that the game is closed, backs up the existing plugin and license to `research\runtime\deploy-backups`, and updates only those two files.

## Third-party components

The plugin links statically against MinHook 1.3.4. See `third_party/minhook/provenance.json` for the source and checksums. The build verifies and extracts the complete license text below for MinHook and its bundled disassemblers.

<details>
<summary>MinHook and HDE licenses</summary>

```text
MinHook - The Minimalistic API Hooking Library for x64/x86
Copyright (C) 2009-2017 Tsuda Kageyu.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

================================================================================
Portions of this software are Copyright (c) 2008-2009, Vyacheslav Patkov.
================================================================================
Hacker Disassembler Engine 32 C
Copyright (c) 2008-2009, Vyacheslav Patkov.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE REGENTS OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

-------------------------------------------------------------------------------
Hacker Disassembler Engine 64 C
Copyright (c) 2008-2009, Vyacheslav Patkov.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE REGENTS OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

</details>
