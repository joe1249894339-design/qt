# 门窗状态监测与家居安防告警系统

Qt 6 桌面课程设计。HomeGuard 负责状态、告警和历史，SensorSim 独立模拟两路门磁及一路人体感应，不需要开发板。项目由 ChatGPT / Codex 根据选题与模拟要求生成、构建和自动化验证。独立源码包保留 Codex 原始开发记录。提交前请本人复核代码、运行并如实补充个人操作记录。

## 在 Windows 上使用

完整解压发布包，双击 Start.cmd 或依次运行 HomeGuard.exe、SensorSim.exe。不要只拷贝 exe。若界面重叠，可把两个窗口并排摆放。每端只开一个实例。监测端显示 3 / 3 后即可操作。上次若已布防，先撤防再按下列步骤演示。

1. 在模拟器开启入户门，尝试布防，查看被拦截的原因。关门后点击布防，观察对应序号的应答。
2. 开启客厅窗，监测端出现待确认记录。保持开启超过两秒，观察心跳没有增加第二条告警。关闭客厅窗，选中原告警行，点击“确认告警”，按“已确认”和“客厅窗”检索。
3. 模拟玄关活动再恢复。取消 D01 上报，等待约 6 至 7 秒，再恢复上报。点击“通信日志”查看节点报文。撤防后可使用“丢弃下次命令”测试布防超时。
4. 默认历史库在 Windows 用户目录的 %LOCALAPPDATA%/HomeGuard/events.db。软件重启会保留事件，当前防护模式以连接后的网关同步值为准。若无法连接，先检查是否已有实例，确认本机 28661 端口可用。

## 升级版操作

- 网关用 %LOCALAPPDATA%/SensorSim/gateway.ini 保存上一次成功切换的布撤防模式。重启前后的实际门窗状态不是历史回放，重启后模拟开关从关闭或静止开始。
- 布防后开窗或模拟活动会产生紧急告警，离线产生提醒。系统提示音可关闭，实际音量受 Windows 设置影响。模拟灯显示在监测台，全部告警确认后熄灭，不控制物理灯。
- 在事件页选择级别、节点及关键字后点“导出 CSV”，用 Excel 打开。七日统计包含已确认和未确认告警，以本机日期统计，不受列表筛选影响。
- 旧监测端与新监测端使用同一事件库。请关闭旧版后再启动新版，两个程序应配套使用。

## Qt Creator 与命令行

验证环境为 Windows 11 x64、Qt 6.11.2 MinGW 64、GCC 13.1.0、C++17、CMake、Ninja。使用 Qt Widgets、Network、Sql、SQLite 驱动及 Qt Test。无额外第三方源码。Qt Creator 打开 CMakeLists.txt，选择对应的桌面套件，构建后分别运行两个目标。若缺少 Qt Test，可配置 -DBUILD_TESTING=OFF 仅构建应用。

在已配置 Qt 和 MinGW 的终端中进入工程目录，依次运行以下命令，Qt 路径按实际安装位置调整。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=D:/qt/6.11.2/mingw_64
cmake --build build
ctest --test-dir build --output-on-failure
.\deploy.ps1 -Build build -Output Release
.\Release\Verify.ps1
```

## 验证材料

- Protocol.md 说明协议和故障操作。checks.cpp 直接创建两端窗口，通过本机临时 TCP 端口通信，自动执行点击、查询及断线测试。测试使用内存库或临时目录，不访问正式历史。
- 独立源码包内的 evidence 存放本次测试证据。GitHub 仓库只需运行 ctest 即可在构建目录重建截图与通信日志。result.txt 记录最终结果，tcp.txt 为报文，四张 PNG 来自 QWidget::grab。before-fix.txt 为早期失败输出，便于核对修复。离屏平台可能打印字体或窗口尺寸提示。
- Verify.ps1 用隔离的 PATH、28662 端口和内存库启动两个发布程序，检查布防、开启客厅窗和入库，两个退出码都应为 0。此项在本机验证，未在另一台全新电脑验证。
- 运行 git log --oneline 可检查开发历史。协议解析见 protocol.h，节点和命令处理见 station.cpp，条件更新及查询见 events.h 与 journal.h。
