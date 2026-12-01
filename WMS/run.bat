@echo off
setlocal
chcp 65001 > nul

echo ========================================================
echo   KHOI DONG HE THONG QUAN LY KHO VA BAN HANG (WMS)
echo   Che do: Ung dung Terminal C++20
echo ========================================================

cd /d "%~dp0"

echo Dang bien dich lai ung dung terminal...
call build.bat
if errorlevel 1 (
    echo [!] Bien dich that bai. Khong khoi dong ung dung cu.
    pause
    exit /b 1
)

echo Dang khoi dong ung dung trong cua so terminal...
echo Thoat bang lua chon 0 tai menu dang nhap.
echo ========================================================
backend\wms.exe

if errorlevel 1 (
    echo.
    echo [!] Ung dung da dung lai (Ma loi: %errorlevel%).
    pause
)
