## CSHTP(Campus Second-Hand Trade Platform, 校园二手交易平台) 为软件工程课程项目, 采用 CLI(Command Line Interface, 命令行界面)实现, 以课程要求为实现标准.

## 开发环境

- 操作系统: Windows 10/11 x64
- 编译器: MSVC(Visual Studio 2022, "使用 C++ 的桌面开发" 工作负载), 语言标准 C++17
- 构建脚本: PowerShell 5.1+ 与 `run.ps1`
- 构建工具: CMake 3.21+; `run.ps1` 会优先使用 pip 安装的 CMake, 也兼容 PATH 或 VS 2022 自带的 CMake
- 数据库: SQLite 3(随项目自带 `src/store/DB/sqlite3.c` 单文件 amalgamation, 无需另装)
- GUI(图形用户界面, Graphical User Interface): Qt 6.8.3 MSVC 2022 x64, 默认路径 `D:\Qt\6.8.3\msvc2022_64`; 如安装在其他位置, 先设置 `$env:QT_ROOT`; 若不存在, `-G` 会自动用 `aqtinstall` 下载

## 运行环境要求

- 已安装 Visual Studio 2022(含 MSVC x64 工具链); `run.ps1` 使用 CMake 的 Visual Studio 2022 生成器, 无需手工初始化 `vcvars64.bat`
- 首次自动下载 Qt 时需要 Python 3.8+(`python` 或 `py -3`); 如果本机已有 Qt, 可跳过
- 首次运行会创建 `data/cshtp.db` 并写入演示账号, 不需要手工建库; CLI 使用当前目录, GUI 使用可执行文件所在目录
- 运行结束后数据保存在对应 `data/` 下, 重复启动不会重复播种
- GUI 构建需要 Qt 6.8.3 MSVC 2022 x64; 若本机找不到 Qt, `run.ps1 -G` 会自动下载; 编译后 `run.ps1` 会自动调用 `windeployqt` 部署运行所需 DLL

## 一键运行指令

在 `CSHTP` 目录下执行:

```powershell
# 编译并运行 CLI(命令行界面)
.\run.ps1 -C --run

# 编译、部署并运行 GUI(图形用户界面)
.\run.ps1 -G --run

# 编译并运行全部冒烟测试
.\run.ps1 -T --run
```

说明:

- `-C` 只构建 CLI; `-G` 只构建 GUI 并部署 Qt 运行库; `-T` 构建并运行测试.
- 省略 `--run` 时只构建, 不启动程序; 适合先检查编译是否通过.
- 测试退出码 0 表示全部通过(当前 3283/3283).
- `-G` 首次运行若找不到 Qt, 会自动用 `aqtinstall` 下载 Qt 6.8.3 到 `D:\Qt`; 没有 `D:` 盘时下载到 `%LOCALAPPDATA%\CSHTP\Qt`. 需要 Python 3.8+ 和网络, 下载体积约 1 GB.
- 已有 Qt 时可用 `$env:QT_ROOT` 指向 `...\msvc2022_64`, 脚本会跳过下载.
- CLI、测试与 GUI 共用 `build` 构建目录和 `cshtp_core` 静态库, 公共源码只编译一次; 三个可执行文件位于 `build/bin/Release/`(`CSHTP-CLI.exe`、`cshtp_tests.exe`、`CSHTP.exe`).
- 兼容旧用法: `.\run.ps1 run` 等价于 `.\run.ps1 -C --run`; `.\run.ps1 test` 等价于 `.\run.ps1 -T --run`.

