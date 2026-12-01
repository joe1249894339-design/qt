@echo off
chcp 936 >nul
title 医院诊疗系统
echo ============================================================
echo            医院诊疗系统 - 一键启动
echo ============================================================
echo.
call :setup
if not defined DRV (
    echo [失败] 无法建立虚拟盘，请联系开发者。
    pause
    exit /b
)

netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
if not errorlevel 1 goto :run

echo [1/2] 正在启动数据库 ...
cd /d "%DRV%\mysql\bin"
set "MYSQL_TMP=%DRV%\mysql\tmp"
set "TMP=%MYSQL_TMP%"
set "TEMP=%MYSQL_TMP%"
start "MySQL 8.0.36" /min "%DRV%\mysql\bin\mysqld.exe" --defaults-file="%DRV%\mysql\my.ini" --basedir="%DRV%\mysql" --datadir="%DRV%\mysql\data" --tmpdir="%MYSQL_TMP%"

for /l %%i in (1,1,40) do (
    ping -n 2 127.0.0.1 >nul
    netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
    if not errorlevel 1 goto run
)
echo [失败] 数据库启动超时，仍尝试启动程序 ...

:run
netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
if not errorlevel 1 (echo [2/2] 数据库就绪，正在启动程序 ...) else (echo [2/2] 数据库未就绪，正在启动程序 ...)
rem ---- 优先启动最新编译版 build\debug，找不到再用 bin 下的成品 ----
set "APP=%ROOT%\bin\ClinicSystem.exe"
set "APPDIR=%ROOT%\bin"
if exist "%ROOT%\build\debug\ClinicSystem.exe" set "APP=%ROOT%\build\debug\ClinicSystem.exe"
if exist "%ROOT%\build\debug\ClinicSystem.exe" set "APPDIR=%ROOT%\build\debug"
if not exist "%APP%" (
    echo [失败] 找不到 ClinicSystem.exe，请先用 Qt Creator 编译一次。
    pause
    exit /b
)
rem build\debug 版需要 Qt 运行库，bin 里有 MySQL 客户端库，都临时加进 PATH
set "PATH=%ROOT%\bin;%PATH%"
if exist "D://Qt//6.11.2//mingw_64//bin//Qt6Cored.dll" set "PATH=D://Qt//6.11.2//mingw_64//bin;%PATH%"
cd /d "%APPDIR%"
start "" "%APP%"
echo.
echo 程序窗口应已弹出：账号 admin，密码 123456。
echo 本窗口可以关闭，不影响已启动的程序。
ping -n 6 127.0.0.1 >nul
exit /b

:setup
set "ROOT=%~dp0"
set "ROOT=%ROOT:~0,-1%"
set "DRV="
for %%d in (M N O P Q R S T U V W X Y Z) do (
    if not defined DRV (
        if not exist "%%d:\mysql\bin\mysqld.exe" subst %%d: "%ROOT%" >nul 2>&1
        if exist "%%d:\mysql\bin\mysqld.exe" set "DRV=%%d:"
    )
)
exit /b
