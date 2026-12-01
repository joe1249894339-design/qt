@echo off
chcp 936 >nul
title 启动 MySQL 数据库（clinic）
echo ============================================================
echo            医院诊疗系统 - 启动本地 MySQL 数据库
echo ============================================================
echo.
call :setup
if not defined DRV (
    echo [失败] 无法建立虚拟盘（M 至 Z 均被占用）。
    goto :end
)

netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
if not errorlevel 1 (
    echo [OK] MySQL 已经在运行（127.0.0.1:3306），无需重复启动。
    goto :end
)

echo 正在启动 MySQL 8.0.36 ...
cd /d "%DRV%\mysql\bin"
set "MYSQL_TMP=%DRV%\mysql\tmp"
set "TMP=%MYSQL_TMP%"
set "TEMP=%MYSQL_TMP%"
start "MySQL 8.0.36" /min "%DRV%\mysql\bin\mysqld.exe" --defaults-file="%DRV%\mysql\my.ini" --basedir="%DRV%\mysql" --datadir="%DRV%\mysql\data" --tmpdir="%MYSQL_TMP%"

for /l %%i in (1,1,40) do (
    ping -n 2 127.0.0.1 >nul
    netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
    if not errorlevel 1 goto ok
)
echo [失败] 未能启动 3306 端口。
echo.
echo ---- 最近 8 条 MySQL 错误日志 ----
powershell -NoProfile -Command "$f = Get-ChildItem '%DRV%\mysql\data\*.err' | Sort-Object LastWriteTime | Select-Object -Last 1; if ($f) { Get-Content -LiteralPath $f.FullName -Tail 8 }"
echo ------------------------------------
goto :end

:ok
echo [OK] 数据库已启动成功（127.0.0.1:3306，库名 clinic）。

:end
echo.
pause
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
