# QtMusicClient

基于 Qt5 的本地音乐播放器示例项目，包含播放控制、歌词显示、收藏与历史、SQLite 持久化、系统托盘、以及 WebSocket 心跳连接能力。模仿QQ音乐播放器界面，仅用于学习。

## 功能特性

- 本地音频导入与播放（支持常见音频文件）
- 播放模式切换：随机播放、单曲循环、列表循环
- 自定义音量组件、播放进度拖动
- 歌词窗口（LRC）解析与滚动显示
- 收藏列表（我喜欢）与最近播放列表
- 本地 SQLite 持久化（歌曲基础信息、喜欢状态、历史状态）
- 系统托盘最小化与菜单退出
- WebSocket 连接、心跳与健康检查
- 提取视频音频（调用 ffmpeg）

## 技术栈

- C++
- Qt5：Core、Gui、Widgets、Multimedia、Sql、WebSockets
- SQLite（通过 QtSql）
- CMake（推荐）/ qmake

## 项目结构

- main.cpp：程序入口、单实例检查、主窗口启动
- qqmusic.cpp / qqmusic.h：主窗口与核心业务编排
- music.cpp / music.h：音乐模型、元数据解析、数据库写入
- musiclist.cpp / musiclist.h：音乐集合与去重管理
- commonpage.cpp / commonpage.h：页面列表逻辑（喜欢/本地/历史）
- lrcpage.cpp / lrcpage.h：歌词解析与展示
- wsclient.cpp / wsclient.h：WebSocket 客户端（重连、心跳、健康检查）
- volumetool.cpp / volumetool.h：音量弹窗组件
- musicslider.cpp / musicslider.h：播放进度条组件
- images.qrc：Qt 资源清单
- musics/：示例歌词文件

## 运行依赖

### 必需

1. Qt 5.x（需包含以下模块）
2. 支持 C++17 的编译器（CMake 构建）

Qt 模块：

- Qt5Core
- Qt5Gui
- Qt5Widgets
- Qt5Multimedia
- Qt5Sql
- Qt5WebSockets

### 可选

- ffmpeg（用于“提取视频音频”按钮）

如果系统中没有 ffmpeg，可正常使用播放器其他功能，仅音频提取不可用。

## 构建方式

### 方式一：CMake（推荐）

项目根目录已提供 CMakeLists.txt。

Windows PowerShell 示例：

```powershell
cd d:\workspace\Projects\QQMusic
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019_64"
cmake --build build --config Release
```

说明：

- CMAKE_PREFIX_PATH 需要替换为你本机 Qt5 安装路径。
- 目标可执行文件名为 QQMusic。

### 方式二：qmake（Qt Creator）

项目同时提供 QQMusic.pro，可直接在 Qt Creator 中打开并构建。

## 运行

### WebSocket 地址（可配置）

程序默认连接：

- ws://127.0.0.1:18080

可通过环境变量覆盖：

- 变量名：QQMUSIC_WS_URL

Windows PowerShell 示例：

```powershell
$env:QQMUSIC_WS_URL = "ws://127.0.0.1:18080"
.\build\Release\QQMusic.exe
```

### 首次运行行为

- 自动创建/打开 QQMusic.db
- 自动创建 MusicInfo 表（若不存在）

## WebSocket 协议简述

客户端建立连接后会发送：

- hello
- health

定时行为：

- 每 10 秒发送 ping 与 health
- 每 15 秒进行 health 检查

当收到消息 type = health_ack 时，触发健康就绪状态。

## 音乐与歌词规则

- 音乐导入时会尝试读取媒体元数据（标题、歌手、专辑、时长）
- 若元数据缺失，会根据文件名兜底解析
- 歌词文件路径按音频同名推导：
  - .mp3 -> .lrc
  - .flac -> .lrc
  - .mpga -> .lrc

示例：

- song.mp3 对应 song.lrc

## 常见问题

### 1) CMake 找不到 Qt5

请检查 CMAKE_PREFIX_PATH 是否指向 Qt5 对应编译器目录。

### 2) 点击“提取视频音频”失败

请确认 ffmpeg 已安装并可在命令行直接执行 ffmpeg。

### 3) WebSocket 一直未连接

请确认服务端地址可达，或通过 QQMUSIC_WS_URL 配置正确地址。

## 开发说明

- 代码中存在部分 Qt5/Qt6 兼容判断，但当前构建配置固定为 Qt5
- 主程序包含单实例检查（QSharedMemory）
- 若接入自定义日志库（m_mylog.h），会自动启用日志输出

## License

当前仓库未声明许可证；如需开源发布，请补充 LICENSE 文件。
