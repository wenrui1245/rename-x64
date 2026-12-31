# Rename.dll

为 [尤里的复仇 x64](https://github.com/wenrui1245/Yuris-Revenge-x64/tree/modern/x64) 提供自定义窗口标题和资源文件名的开源扩展。支持直接运行和 CnCNet 的 `-SPAWN` 启动方式。

Rename is a startup extension for Yuri's Revenge x64. It sets a Unicode window title and selects the INI, CSF and MIX names the engine uses. The files on disk keep their original names.

## 安装

1. 使用支持 [`YR_Extension_Bootstrap`](https://github.com/wenrui1245/Yuris-Revenge-x64/blob/modern/x64/modern/game/extensions/bootstrap.h) 的 `gamemd_x64.exe`。旧版 x64 引擎会忽略此扩展，原版 32 位游戏不支持它。
2. 把 `Rename.dll` 放在 EXE 旁边，把 [Rename.ini](Rename.ini) 放在游戏数据根目录。通常是同一个文件夹。用 `YR_X64_GAME_DIR` 指定了数据目录时，INI 放在该目录中。它必须是散装文件。
3. 用 UTF-8 保存配置，完全退出游戏后重新启动。示例文件默认保留现有行为。只想换标题，填 `WindowTitle` 一行即可。

默认由引擎自动发现扩展。若启动器用 `YR_X64_EXTENSION` 或 `YR_X64_EXTENSIONS` 指定了加载清单，也要把 Rename 的绝对路径加入清单。无需调整 Phobos 等常规扩展的顺序。

## 示例

以下示例使用 `wod` 作为资源后缀，并继续使用客户端原有的 `RA2MD.INI` 和快捷键文件。

```ini
[General]
WindowTitle=命令与征服：曙光之战
FileSuffix=wod
FallbackToMD=yes

[FileNames]
Settings=RA2MD.INI
Keyboard=KEYBOARDMD.INI
```

引擎会优先查找 `ruleswod.ini`、`artwod.ini` 和 `ra2wod.csf`，按编号从高到低挂载 `expandwod99.mix` 至 `expandwod00.mix`。编号可以跳过。若仅有 91、02 两个自定义包，且它们与原版 99 号包包含同名资源，优先级为自定义 91、02、原版 99。

如果只想改几个文件名，可以不填 `FileSuffix`，直接使用下面的配置。每个名称都要包含扩展名。

```ini
[FileNames]
Rules=WarOfDawnRules.ini
Art=WarOfDawnArt.ini
AI=WarOfDawnAI.ini
Settings=Settings.ini
StringTable=WarOfDawn.csf
Expand=Patch%02d.mix
```

`Expand=Patch%02d.mix` 匹配 `Patch00.mix` 到 `Patch99.mix`。`%02d` 要原样保留。Rename 只改变引擎使用的名称，不会移动、复制、删除或重命名现有文件。

## 配置规则

| [General] | 默认值 | 含义 |
| --- | --- | --- |
| `WindowTitle` | 空 | 支持中文，最多 255 个 UTF-16 代码单元。窗口类名保持 `Yuri's Revenge`。 |
| `FileSuffix` | 空 | 用 1～16 个英文字母、数字、下划线或短横线替换下表文件名中的 `MD`。留空保留原有选择逻辑。 |
| `FallbackToMD` | `yes` | 缺少选定的只读资源时尝试原来的 MD 名称。设为 `no` 时，需自行提供所有被改名的必需文件。 |

**优先级**从高到低为 `[FileNames]` 中的单项名称、`FileSuffix` 生成的名称、原有默认名称。显式名称缺失时，开启回退会直接尝试原来的 MD 名称。回退按文件是否存在判断，已找到但损坏的文件仍可能导致加载失败。

**玩家设置单独读写。** 只写 `FileSuffix=wod` 会选择 `RA2wod.INI`。该文件不存在时按新配置初始化，不会把设置写回 `RA2MD.INI`。快捷键可以回读 MD 默认值，保存到选定的文件。两个可写文件不能与彼此或规则等已登记的 INI 重名。

**客户端和第三方 DLL** 自行打开的文件仍由它们选择。使用客户端时请让 `Resources\ClientDefinitions.ini` 中的 `[Settings] SettingsFile` 与玩家配置文件一致。若其他扩展固定读取 `RA2MD.INI`，建议保留示例中的 `Settings=RA2MD.INI`。

## [FileNames] 可用键

以下名称会跟随 `FileSuffix`，也可以逐项覆盖。

| 键 | 原文件名 | 用途 |
| --- | --- | --- |
| `Settings` | `RA2MD.INI` | 玩家配置及引擎 HUD 保存目标 |
| `Keyboard` | `KEYBOARDMD.INI` | 快捷键 |
| `Rules` | `RULESMD.INI` | 规则 |
| `Art` | `ARTMD.INI` | 美术 |
| `AI` | `AIMD.INI` | AI |
| `UI` | `UIMD.INI` | 用户界面 |
| `Battle` | `BATTLEMD.INI` | 战役列表 |
| `Mission` | `MISSIONMD.INI` | 任务说明 |
| `CoopCamp` | `COOPCAMPMD.INI` | 合作战役 |
| `MPModes` | `MPMODESMD.INI` | 多人游戏模式 |
| `MapSel` | `MAPSELMD.INI` | 战役选图 |
| `RMG` | `RMGMD.INI` | 随机地图 |
| `Movie` | `MOVIEMD.INI` | 影片列表 |
| `Sound` | `SOUNDMD.INI` | 音效 |
| `Eva` | `EVAMD.INI` | 语音 |
| `Theme` | `THEMEMD.INI` | 音乐列表 |
| `StringTable` | `RA2MD.CSF` | 基础语言表 |
| `Expand` | `EXPANDMD%02d.MIX` | 编号扩展包 |
| `MultiMix` | `MULTIMD.MIX` | 多人资源 |
| `ThemeMix` | `THEMEMD.MIX` | 音乐资源 |
| `Maps` | `MAPSMD%02d.MIX` | 地图资源 |
| `Movies` | `MOVMD%02d.MIX` | 影片资源 |

当前战区的 INI 也跟随后缀，例如 `TEMPERATMD.INI` 会优先读取 `TEMPERATwod.INI`。地图和影片系列沿用本地安装的 03 号盘识别规则。散装资源仍优先于 MIX，同名文件在 `-SPAWN` 下优先查找 `CNCNET.MIX`，再查编号扩展包。

以下基础安装包**仅在显式指定时变更**，方便 MOD 与原版共用安装文件。

| 键 | 原文件名 | 键 | 原文件名 |
| --- | --- | --- | --- |
| `LanguageMix` | `LANGMD.MIX` | `GameMix` | `RA2MD.MIX` |
| `CacheMix` | `CACHEMD.MIX` | `LocalMix` | `LOCALMD.MIX` |
| `ConqMix` | `CONQMD.MIX` | `GenerMix` | `GENERMD.MIX` |
| `IsoGenMix` | `ISOGENMD.MIX` | `CameoMix` | `CAMEOMD.MIX` |
| `LoadMix` | `LOADMD.MIX` | `AudioMix` | `AUDIOMD.MIX` |
| `NeutralMix` | `NTRLMD.MIX` | | |

## 常见问题

- **改了没有生效**　加 `-LOG` 启动，在 `Debug\debug.log` 搜索 `bootstrap:` 和 `assets:`。确认引擎版本、DLL 位置、加载清单及游戏数据目录。INI 缺失时保留默认行为。未知键、非法值或重名冲突会使整份命名配置失效。
- **提示行号错误**　INI 最大 64 KiB，可用带或不带 BOM 的 UTF-8，也接受带 BOM 的 UTF-16LE。节名和键名不区分大小写。分号开始行内注释，含分号的标题用双引号包起来。第 0 行表示文件或编码问题。
- **哪些名称能用**　文件名含扩展名最多 63 个 ASCII 字符。主体可用英文字母、数字、下划线、短横线、空格和点。不能以点或空格开头或结尾，不能指定目录、设备名或改变扩展名。三个编号系列的模板必须以 `%02d.mix` 结尾。
- **哪些文件不变**　`Rename.ini`、`spawn.ini`、`spawnmap.ini`、`CNCNET.MIX`、补充语言表、INI 中显式引用的文件及未列出的资源保持原名。联机时请确保各端使用一致的游戏数据。

## 独立构建

在安装了 Visual Studio 2026、桌面 C++ 工作负载、Windows SDK 及 CMake 4.2 或更高版本的 Developer PowerShell 中执行以下命令。

```powershell
git clone https://github.com/wenrui1245/rename-x64.git
Set-Location rename-x64
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -T v145
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix out/Rename-x64
```

安装目录含 DLL、空白配置、本文档和许可证。更新已安装的 MOD 时请保留自己编辑过的 INI。

仓库随附引擎[公开 SDK](https://github.com/wenrui1245/Yuris-Revenge-x64/tree/modern/x64/modern/game/extensions) 所需的三个头文件，构建无需引擎源码或其他扩展。DLL 通过 `YR_Extension_Bootstrap` 和 `YR_Extension_Services` 发布 `yr.bootstrap.names` ABI 1。引擎在读取玩家配置前复制数据并卸载 DLL，游戏帧内没有 Rename 回调。

## 许可证

[GPL-3.0-or-later](LICENSE.md)
