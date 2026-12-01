@echo off
chcp 936 >nul
title 医院诊疗系统 - 演示环境启动
setlocal enabledelayedexpansion
set "ROOT=%~dp0"
set "ROOT=%ROOT:~0,-1%"
set "MYSQL=3306"

echo ============================================================
echo   实验3 演示环境启动
echo   1) 检查 MySQL(127.0.0.1:3306)  2) 启动最新版程序
echo ============================================================
echo.

rem ---------- 把中文路径映射成盘符，避免 mysqld 中文路径问题 ----------
set "DRV="
for %%d in (M N O P Q R S T U V W X Y Z) do (
    if not defined DRV (
        if not exist "%%d:/mysql/bin/mysqld.exe" subst %%d: "%ROOT%" >nul 2>&1
        if exist "%%d:/mysql/bin/mysqld.exe" set "DRV=%%d:"
    )
)

netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
if not errorlevel 1 (
    echo [OK] MySQL 已在运行。
    goto :run
)

if not defined DRV (
    echo [失败] 无法映射盘符（M-Z 都被占用），请手动运行 mysql\bin\mysqld.exe
    goto :end
)

echo [..] 正在启动 MySQL 8.0.36 ...
cd /d "%DRV%\mysql\bin"
set "TMP=%DRV%\mysql\tmp"
set "TEMP=%DRV%\mysql\tmp"
start "MySQL 8.0.36" /min "%DRV%\mysql\bin\mysqld.exe" --defaults-file="%DRV%\mysql\my.ini" --basedir="%DRV%\mysql" --datadir="%DRV%\mysql\data" --tmpdir="%DRV%\mysql\tmp"

for /l %%i in (1,1,40) do (
    ping -n 2 127.0.0.1 >nul
    netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
    if not errorlevel 1 goto :ok
)
echo [失败] 3306 端口未监听，请看 mysql\data\*.err 日志。
goto :end

:ok
echo [OK] MySQL 已就绪。

:run
echo [..] 启动程序（最新编译版 build\debug）...
set "PATH=D:/Qt/6.11.2/mingw_64/bin;D:/Qt/Tools/mingw1310_64/bin;%PATH%"
cd /d "%ROOT%\build\debug"
start "" "%ROOT%\build\debug\ClinicSystem.exe"
echo [OK] 程序已启动，请等待登录窗口出现后再开始录制。
goto :end

:end
echo.
timeout /t 3 >nul
exit /b
