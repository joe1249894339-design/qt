# Qt 课程实验

计算机网络/软件开发课程 Qt 作业的源码仓库，包含四个独立项目，均为 Qt Widgets 桌面应用。

- 仓库：`https://github.com/joe1249894339-design/qt`
- 开发环境：Qt 6.11.2 · MinGW 64-bit · C++17
- 每个项目都有独立的 `.pro` 工程文件，可用 Qt Creator 直接打开，互不依赖

## 项目一览

| 目录 | 程序 | 主要内容 | 用到的 Qt 模块 |
|---|---|---|---|
| `CalculatorApp/` | Calculator | 带键盘事件支持的简易计算器，界面用代码构建 | `core` `gui` `widgets` |
| `TextEditor/` | TextEditor | 简易文本编辑器，含查找/替换、文件读写、语法高亮演示 | `core` `gui` `widgets` |
| `samp2_4App/` | samp2_4 | 教材示例：主窗口 + 工具栏 + 资源图片的界面布局 | `core` `gui` `widgets` |
| `实验3-医院诊疗系统/` | ClinicSystem | 医院诊疗系统，登录注册 + 患者信息增删改查，数据存 MySQL | `core` `gui` `widgets` `sql` |

## 构建方式

**方式一：Qt Creator（推荐）**

1. 打开 Qt Creator → 文件 → 打开文件或项目
2. 选择某个项目目录下的 `.pro` 文件（例如 `CalculatorApp/Calculator.pro`）
3. 选择 Kit `Desktop Qt 6.11.2 MinGW 64-bit`
4. 按 `Ctrl+R` 构建并运行

**方式二：命令行（MinGW）**

```bat
cd CalculatorApp
qmake Calculator.pro
mingw32-make
```

## 目录结构

```
qt作业/
├── CalculatorApp/              实验1 · 计算器
│   ├── Calculator.pro
│   └── calculator.cpp/.h  main.cpp
├── TextEditor/                 实验2 · 文本编辑器
│   ├── TextEditor.pro
│   ├── codeeditor.cpp/.h        编辑器核心
│   ├── finddialog / replacedialog
│   └── demo/  tests/            演示素材与单元测试
├── samp2_4App/                 教材示例 · 主窗口界面
│   ├── samp2_4.pro
│   ├── qwmainwind.ui/.cpp/.h
│   └── images/                  工具栏图标资源
└── 实验3-医院诊疗系统/          实验3 · 医院诊疗系统
    ├── ClinicSystem.pro
    ├── db/clinic.sql            建库建表脚本
    ├── appinfo.h                学号姓名、数据库连接参数
    ├── 一键启动.bat / 运行说明.txt
    └── *.cpp/.h                 界面全部代码构建，无 .ui 文件
```

## 实验3 运行说明

实验3 依赖 MySQL，仓库中只保留源码，不含数据库程序与运行库（体积约 1.2 GB）。本地运行时需要：

1. 将 MySQL 8.0.36 绿色版放到 `实验3-医院诊疗系统/mysql/`（或直接用本地已有实例）
2. 在 `appinfo.h` 里填写学号姓名与数据库连接参数
3. 首次运行前执行 `db/clinic.sql` 建库建表
4. 双击 `一键启动.bat`（自动启库 + 打开程序），详见 `运行说明.txt`

## 说明

- 编译产物（`build*/`、`*.o`、`*.exe`、`ui_*.h` 等）和本机配置（`*.pro.user`）不纳入版本管理，见 `.gitignore`
- 运行库目录 `bin/`、数据库目录 `mysql/` 不上传，需要时本地自行准备
- 提交信息建议写清改了什么：`git commit -m "实验3 修复患者信息校验"`
