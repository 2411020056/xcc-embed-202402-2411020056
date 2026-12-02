@echo off
chcp 65001 >nul
cd /d "%~dp0"
set /p LAB7_PORT=输入开发板串口号，例如 COM11: 
if "%LAB7_PORT%"=="" exit /b
py -3 host\server.py --port %LAB7_PORT%
pause
