# CSHTP GUI

CSHTP 的本地图形界面，使用 Qt 6 Widgets 实现。GUI 与 CLI、测试共用根目录
`CMakeLists.txt` 和 `cshtp_core` 静态库，公共源码只编译一次。

## 依赖

- Qt 6.8.3 MSVC2022 64 位
- Visual Studio 2022（MSVC x64 工具链）
- CMake 3.21+
- 默认 Qt 路径：`D:\Qt\6.8.3\msvc2022_64`

## 构建与运行

在 `CSHTP` 目录执行：

```powershell
# 构建、部署并运行 GUI
.\run.ps1 -G --run

# 只构建并部署，不启动
.\run.ps1 -G
```

GUI 目标由根 `CMakeLists.txt` 通过 `add_subdirectory(src/gui)` 纳入统一构建，
不要单独在 `src/gui` 下执行 `cmake`。

可执行文件位于 `build\bin\Release\CSHTP.exe`，Qt 运行库由 `windeployqt`
自动部署到同一目录。

## 数据库

数据库文件位于可执行文件同目录的 `data\cshtp.db`；删除该文件后重新运行会重建演示数据。

## 演示账号

| 角色 | 账号 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 买家 | `13800000003` | `123456` |
| 卖家 | `13800000001` / `13800000002` | `123456` |

## 代码结构

- `AppContext`：数据库、Store、Service 与会话的组装
- `Theme`：蓝白配色、QSS 与图标
- `LoginWindow`：登录、注册
- `MainWindow`：侧边导航、顶部栏、页面容器
- `Pages`：工作台、商品广场、预约、交易、卖家、管理员等页面
