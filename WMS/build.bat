@echo off
setlocal
chcp 65001 > nul

echo ========================================================
echo   DANG BIEN DICH HE THONG QUAN LY KHO VA BAN HANG (WMS)
echo   Ngon ngu: C++20 - Trinh bien dich: g++ (MinGW/MSYS2)
echo ========================================================

cd /d "%~dp0backend"
if not exist "main.cpp" (
    echo [!] Khong tim thay thu muc backend hoac tep main.cpp.
    exit /b 1
)

echo [1/3] Dang kiem tra trinh bien dich g++...
set "GPP="
where g++ >nul 2>nul
if not errorlevel 1 set "GPP=g++"
if not defined GPP if exist "C:\msys64\ucrt64\bin\g++.exe" set "GPP=C:\msys64\ucrt64\bin\g++.exe"
if not defined GPP if exist "C:\msys64\mingw64\bin\g++.exe" set "GPP=C:\msys64\mingw64\bin\g++.exe"
if not defined GPP if exist "C:\mingw64\bin\g++.exe" set "GPP=C:\mingw64\bin\g++.exe"
if not defined GPP if exist "C:\MinGW\bin\g++.exe" set "GPP=C:\MinGW\bin\g++.exe"
if not defined GPP (
    echo [!] Khong tim thay trinh bien dich g++.
    echo Hay cai MinGW-w64/MSYS2 hoac them thu muc bin g++ vao bien moi truong PATH.
    exit /b 1
)

echo [2/3] Dang bien dich ung dung terminal OOP C++...
if exist wms.exe del /f /q wms.exe
"%GPP%" -std=c++20 -Wall -Wextra -O2 main.cpp CoSoDuLieu.cpp SanPham.cpp HoaDon.cpp QuanLyKho.cpp QuanLyBanHang.cpp NguoiDung.cpp AuthService.cpp EmailService.cpp OTPService.cpp -lbcrypt -o wms.exe

if errorlevel 1 (
    echo.
    echo [!] Co loi xay ra trong qua trinh bien dich!
    exit /b 1
)

echo [3/3] Bien dich thanh cong tep backend\wms.exe!
echo ========================================================
echo San sang khoi chay! Hay chay run.bat de mo ung dung terminal.
echo ========================================================
exit /b 0
