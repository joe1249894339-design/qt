@echo off
chcp 936 >nul
title 关闭 MySQL 数据库
echo 正在关闭 MySQL（127.0.0.1:3306）...
call :setup
if not defined DRV (
    echo [提示] 未找到数据库目录，尝试直接结束进程 ...
    taskkill /IM mysqld.exe /F >nul 2>&1
    goto :check
)
cd /d "%DRV%\mysql\bin"
"%DRV%\mysql\bin\mysqladmin.exe" -uroot --protocol=tcp shutdown >nul 2>&1
if errorlevel 1 (
    echo [提示] 正常关闭失败，尝试结束进程 ...
    taskkill /IM mysqld.exe /F >nul 2>&1
)
:check
ping -n 3 127.0.0.1 >nul
netstat -ano | findstr /C:":3306" | findstr /C:"LISTENING" >nul
if errorlevel 1 (echo [OK] 数据库已关闭。) else (echo [失败] 3306 仍在监听。)
ping -n 3 127.0.0.1 >nul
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
