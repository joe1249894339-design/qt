@echo off
chcp 936 >nul
title 用 Qt Creator 打开医院诊疗系统
echo ============================================================
echo      用 Qt Creator 打开 [医院诊疗系统] 项目
echo ============================================================
echo.
echo 先关闭已运行的 Qt Creator，避免它复用上次的路径。
taskkill /f /im qtcreator.exe >nul 2>&1
ping -n 3 127.0.0.1 >nul
echo 正在打开项目 ...
start "" "D:/Qt/Tools/QtCreator/bin/qtcreator.exe" "D:/lab3src/ClinicSystem.pro" "D:/lab3src/patientpage.cpp"
echo.
echo [OK] 等 10-30 秒。左侧出现 ClinicSystem 项目树、中间显示代码 = 打开成功。
echo      然后按 Ctrl+B 构建，Ctrl+R 运行。
ping -n 3 127.0.0.1 >nul
exit
