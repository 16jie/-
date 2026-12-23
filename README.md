# 选择困难症患者福音战士

> 把纠结交给随机，把时间留给自己。

一个用 C++17 编写的轻量随机选择工具：输入一个整数范围，选择两端是否取等，立刻得到一个结果。它包含一个干净的 Windows 桌面界面和一个可以直接在终端使用的命令行程序 `cev`。

当前版本：**v0.1**（测试开发阶段：`0` 表示尚未稳定，`1` 表示第一个小版本）。

![桌面界面](docs/screenshot.png)

## 功能

- 自定义整数范围：分别填写下限、上限。
- 两端是否取等可选：默认都包含，可取消勾选任意一端。
- 支持完整的 64 位有符号整数范围（`-9223372036854775808` 到 `9223372036854775807`）。
- 桌面界面与终端两种入口：
  - 桌面：开始菜单 / 桌面快捷方式启动图形界面。
  - 终端：安装后可在新开的终端中运行 `cev`。
- 命令行直接传参时，标准输出只有一个结果数字，适合脚本继续处理。
- 错误提示明确：非法整数、下限大于上限、排除端点后范围为空都会得到说明。
- 安装包按当前用户安装，不需要管理员权限。

## 安装

### 使用安装包（Windows x64）

运行 `dist\ChoiceEvangelion-v0.1-Setup.exe`（或在 GitHub Releases 中下载对应版本）。

- 安装位置：`%LOCALAPPDATA%\Programs\ChoiceEvangelion`
- 默认创建桌面快捷方式和开始菜单快捷方式
- 默认把安装目录加入当前用户的 `PATH`，因此新开的终端可以直接运行 `cev`
- 安装完成后可在 Windows「设置 → 应用」中卸载

> 提示：如果安装时选择了添加到 PATH，请**重新打开**终端后再运行 `cev`。安装包尚未签名，Windows SmartScreen 可能提示「未知发布者」。

### 安装时提示无法创建 Temp 目录

如果安装器一启动就提示类似下面的错误，而 `%TEMP%` 目录本身权限正常：

```text
安装程序无法创建目录“C:\Users\<用户名>\AppData\Local\Temp\is-XXXX.tmp”。
错误 5: 拒绝访问。
```

通常是因为安装包文件被某些传输工具、同步工具或沙箱环境打上了 **Low Mandatory Level（低完整性级别）** 标签。带这个标签的 exe 会以低完整性进程运行，不能写入普通 Temp 目录。

先检查标签：

```powershell
icacls "ChoiceEvangelion-v0.1-Setup.exe"
```

如果输出中包含 `Mandatory Label\Low Mandatory Level`，把安装包的完整性级别改回中等，再重新运行：

```powershell
icacls "ChoiceEvangelion-v0.1-Setup.exe" /setintegritylevel M
```

如果当前账户无权修改标签，请在**管理员 PowerShell**中执行这条命令。也可以先把安装包复制到桌面等普通位置再运行。

打包脚本在生成产物时会尝试自动把完整性标签重置为中等；若所在目录本身是低完整性目录，可能需要手动执行上面的命令或换一个目录运行安装包。

### 从源码运行

直接运行构建产物即可，不需要安装：

```powershell
build\bin\ChoiceEvangelion.exe     # 桌面界面
build\bin\cev.exe --help           # 命令行帮助
```

## 使用

### 桌面界面

1. 在「下限」「上限」中填写整数（默认是 `1` 到 `100`）。
2. 按需取消勾选「包含下限」或「包含上限」。
3. 点击「帮我选一个」，或直接按 `Enter`。
4. 结果会显示在下方的大号结果卡片里，底部会显示本次实际范围。

小技巧：`Tab` / `Shift+Tab` 可以在输入框、复选框和按钮之间切换焦点；按 `Enter` 也可以直接抽选。

### 命令行

```text
cev <下限> <上限> [选项]
cev                            交互式输入
```

选项：

| 选项 | 作用 |
| --- | --- |
| `--exclude-lower` | 不包含下限（默认包含） |
| `--exclude-upper` | 不包含上限（默认包含） |
| `-h`, `--help` | 显示帮助 |
| `-v`, `--version` | 显示版本 |

示例：

```powershell
cev 1 6                              # 在 1 到 6（含两端）中选一个
cev -10 10 --exclude-lower           # 在 -9 到 10 中选一个
cev 0 100 --exclude-upper            # 在 0 到 99 中选一个
cev --exclude-lower --exclude-upper -10 10   # 在 -9 到 9 中选一个
cev                                  # 按提示交互式输入
```

说明：

- 上下限必须是 64 位有符号整数；可以在数字两侧写空白，也可以写前导 `+`。
- 直接传参且成功时，标准输出只有结果数字和换行。
- 默认包含两端；使用排除选项时，必须同时给出下限和上限。
- 退出码：成功为 `0`，参数或范围错误为 `2`。
- 交互模式中，`下限`、`上限` 直接回车使用默认值；包含选项输入 `y` / `n`，直接回车表示包含。

## 版本规划

版本号采用 `v<阶段>.<小版本>`：

- 阶段 `0`：测试开发阶段，接口和行为仍可能调整。
- 阶段 `1`：第一个稳定大版本。
- 因此 `v0.1` 表示“测试阶段的第 1 个小版本”，后续迭代可以是 `v0.2`、`v0.3`……稳定后再进入 `v1.0`。
- Git 标签与界面显示保持同一版本号，例如 `v0.1`。
- 当前版本的变更记录见 [CHANGELOG.md](CHANGELOG.md)。

## 构建

### 环境要求

- CMake 3.20 或更高版本
- 支持 C++17 的编译器（MinGW-w64，或 CMake 支持的 MSVC）
- 仅制作安装包时需要：Inno Setup 6.4 或更高版本（v0.1 在 6.4.3 上验证）
- 桌面界面仅在 Windows 上构建；核心库和命令行前端不依赖 Windows API
- v0.1 的本地构建环境为 w64devkit GCC 16.2 + CMake 4.5.2

> 路径提示：部分 Windows 工具链在处理包含中文或其他非 ASCII 字符的项目路径时会出现找不到源文件或编译器检测卡住的问题。如果遇到构建异常，请先把仓库移动到纯英文路径（例如 `D:\dev\ChoiceEvangelion`）再构建。

### 构建与测试（MinGW）

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### 构建与测试（Visual Studio）

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

构建产物位于 `build\bin\`：

- `ChoiceEvangelion.exe`：Windows 桌面界面
- `cev.exe`：命令行程序
- `cev_tests.exe`：单元测试程序

如果在非 Windows 平台构建，链接动态库、桌面界面等只针对 Windows 的部分会被自动跳过：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCEV_BUILD_GUI=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### 制作安装包

先完成 Release 构建，然后运行：

```powershell
powershell -ExecutionPolicy Bypass -File scripts/package.ps1
```

脚本会把可执行文件和文档整理到 `dist\`，调用 Inno Setup 的 `ISCC.exe`，最终生成：

```text
dist\ChoiceEvangelion-v0.1-Setup.exe
```

如果找不到 `ISCC.exe`，可以用 `-IsccPath` 显式指定：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\package.ps1 -IsccPath "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
```

### 自动化与发布

仓库中已经准备了两个 GitHub Actions 工作流：

- `ci.yml`：在 Linux 上构建核心库和命令行、运行测试，以确认可移植部分；在 Windows 上构建命令行和桌面界面并运行测试。
- `release.yml`：推送 `v*` 标签（例如 `v0.1`）时构建、测试、生成 Inno Setup 安装包并创建 GitHub Release。

工作流需要等仓库推送到 GitHub 后才生效。发布前请确保 Git 标签与 `CMakeLists.txt` 中的 `project(VERSION ...)` 保持一致。

## 项目结构

```text
.
├─ src/
│  ├─ core/                  可移植核心
│  │  ├─ integer.*           64 位整数解析
│  │  ├─ range.*             范围解析与端点包含规则
│  │  ├─ random_engine.*     mt19937_64 均匀随机数
│  │  └─ version.hpp.in      CMake 生成的版本信息模板
│  ├─ cli/                   命令行参数解析与入口
│  └─ platform/windows/      Win32 桌面界面、资源和 UTF-8 控制台适配
├─ tests/                    单元测试与 CLI 端到端测试
├─ installer/                Inno Setup 脚本与简体中文语言文件
├─ scripts/                  图标生成、打包等辅助脚本
├─ assets/                   应用图标
├─ docs/                     截图等文档资源
└─ .github/workflows/        CI 与 Release 工作流
```

### 可移植性设计

- `src/core` 只使用 C++ 标准库，不包含 `<windows.h>`，可直接在 Linux/macOS 上编译。
- 参数解析和随机逻辑与输入输出分离，方便未来做其他平台的前端。
- `cev` 的 Windows 特有代码只有控制台代码页适配，且被 `#ifdef _WIN32` 隔离。
- Windows 桌面界面是一个独立的平台适配层，当前用 Win32 编写，没有引入大型界面框架；后续如果需要跨平台图形界面，可以保留 `core` 和 `cli`，替换 `platform` 层。

## 测试

`ctest` 当前包含两组测试：

- `cev_unit_tests`：整数解析、范围解析（含 `int64` 极值）、随机数边界与确定性、命令行参数解析、版本文本。
- `cev_cli_integration`：对真实构建出的 `cev.exe` 做端到端测试，覆盖直接输出、单点范围、双端排除、完整 `int64` 范围、空范围失败、参数错误、帮助和版本输出。

## 已知限制

- `v0.1` 的桌面界面仅支持 Windows，且只提供整数范围选择。
- 安装包是 x64 的；32 位 Windows 和原生 32 位系统不受支持。
- 安装包与可执行文件均未签名。
- 通过 `PATH` 使用 `cev` 时，安装完成后需要重新打开终端。
- 结果卡片只展示本次结果，不保存历史记录。

## 后续可以做的事

- 范围预设、常用范围、最近使用记录。
- 结果复制按钮与键盘快捷键。
- 更多选择模式（例如从一组候选项中抽取）。
- 跨平台桌面前端，或更完整的命令行配置。
- 为安装包和可执行文件增加代码签名。

## 参与和反馈

欢迎提交 Issue 或 Pull Request。提交前请先运行 `ctest`，并保持核心库不依赖特定操作系统 API。

## 许可证

本项目使用 [MIT License](LICENSE)。

安装向导的简体中文界面语言文件来自 Inno Setup 官方源码仓库的 `Files/Languages/Unofficial/ChineseSimplified.isl`（维护者 Zhenghan Yang），随安装脚本一起放在 `installer/ChineseSimplified.isl`。
