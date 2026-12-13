# NFS The Run Input Fix

适用于《Need for Speed: The Run》PC 1.1 的 Windows x86 插件。一个 `NFSTR_input.asi` 提供两项修复。

- **多手柄切换**。在要使用的手柄上按键、拨动摇杆或压下扳机即可接管。当前设备断开时自动回退到可用手柄。
- **按键保存保护**。游戏有时会把其他操作表写入车辆按键栏。插件识别并拦截这次写入，让游戏继续保存进度和正常改键。插件不直接修改存档文件。

## 安装与卸载

1. 退出游戏。首次使用前，建议备份 Windows 文档目录下的 `NFSTR\settings`。
2. 确认游戏已安装支持 x86 的 Ultimate ASI Loader。将发布包中的 `plugins` 文件夹合并到游戏目录中。升级时覆盖同名插件，避免同时加载两份。
3. 启动后查看 `plugins\NFSTR_input.asi.log`。最新启动行包含 `gamepad hook enabled, binding guard enabled` 表示两个功能均已启用。若显示 `unavailable`，请检查 EXE 版本和是否有其他插件改写相同入口。

卸载时先退出游戏，移走 `plugins\NFSTR_input.asi`。可一并移走同名日志和 `NFSTR_input.MinHook-LICENSE.txt`。

## 重新绑定按键

保护可以防止已确认的错写。已经被覆盖的自定义键位无法自动还原。原有按键正常时无需重新设置。

用方向键和 Enter 进入 **Settings → Gameplay → Controls**。用左右键选择 Keyboard 或手柄，选中动作，按 Enter 后按下新键。用 Esc 逐级退回主菜单，等待自动保存完成。仅离开 Controls 时，新的绑定可能仍在内存中。

日志出现 `skipped infantry -> Vehicle Inputs` 表示游戏尝试把另一张表写入车辆栏，插件保留了原有选项。正常的车辆改键与主动恢复默认值仍由游戏处理。

### 可选的只读检查

安装 Python 3 后可从解压目录或仓库根目录运行以下 PowerShell 命令。检查工具无需放进游戏目录，运行插件也无需 Python。

```powershell
$body = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'NFSTR\settings\PROF_SAVE_body'
py -3 .\tools\inspect-input-bindings.py $body
```

附加 `--details` 查看每条绑定，附加 `--compare <备份文件路径>` 对照另一份存档。`observed_layout` 为 `Vehicle Inputs` 表示符合已观测的车辆结构，`infantry` 表示与已确认的错表结构一致。`unknown` 表示工具未收录该结构。

## 手柄和版本兼容性

- 支持 4 个 XInput 槽和游戏已枚举的最多 16 个 DirectInput 手柄。日志用 X0 至 X3、DI0 至 DI15 表示这些设备。设备编号与 Windows 列表顺序可能不同。
- 同帧多个手柄发生新操作时优先当前手柄。保持按下、松开或摇杆轻微漂移不会触发接管。游戏失去焦点时暂停切换。
- 空 XInput 槽每 500 毫秒重试。DirectInput 手柄建议在启动前连接，首次采样时请松开摇杆和扳机。独立方向盘通道和其他插件的专属快捷键保持原有行为。
- 插件会核对进程、映像信息和相关入口指令。已验证的 PC 1.1 EXE 的 SHA-256 为 `61488C6EF13953B92F3B4FAD6E66C3A54D7E0285EB222A0CFF08BC519948A22A`。其他 EXE、实体手柄震动、比赛内驾驶及 DirectInput 热插拔仍需验证。

## 构建与测试

使用 Windows、Visual Studio 2022 的 x86 C++ 工具和 Windows SDK、CMake 3.20 以上版本、Ninja 及 Python 3。脚本会查找 Visual Studio 的 CMake 和 Ninja，也可通过 PATH 提供。脚本通过 `VSINSTALLDIR` 或 `vswhere` 查找 Visual Studio，可设置 `NFSTR_VS` 指定安装目录。默认使用 MSVC。如需 Clang，请将 `NFSTR_LLVM` 设为包含 `bin\clang++.exe` 的目录。也可用 `git config --local nfstr.vs "<VS 目录>"` 和 `git config --local nfstr.llvm "<LLVM 目录>"` 在本地保存路径。环境变量优先。

```powershell
.\scripts\build.cmd
.\scripts\test.cmd
.\scripts\package.ps1
```

构建输出在 `build\bin`。测试覆盖 ASI 加载与重复初始化、手柄切换、保存来源判断及存档解析。打包脚本会重新构建、运行测试，并在 `dist` 生成 ZIP。仅构建插件时也可在 x86 工具环境中运行 `cmake -S . -B build -G Ninja -DBUILD_TESTING=OFF` 和 `cmake --build build`。

可用 `.\scripts\deploy.ps1 -GameDirectory "<游戏目录>"` 部署到指定测试副本，也可先设置 `NFSTR_GAME_DIR` 再运行 `.\scripts\deploy.ps1`。部署前会检查游戏是否已退出，备份旧插件和许可到本地 `research\runtime\deploy-backups`，只更新这两个文件。

## 第三方组件

插件静态链接 MinHook 1.3.4。源码来源和校验值见 `third_party/minhook/provenance.json`。下列许可适用于 MinHook 及其包含的反汇编组件，构建时会校验并提取完整原文。

<details>
<summary>MinHook 及 HDE 许可原文</summary>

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
