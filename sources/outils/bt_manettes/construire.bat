@echo off
REM bt_manettes.exe : notre outil Bluetooth d'Accio Manettes (C++/WinRT, 64 bits). Voir bt_manettes.cpp.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /EHsc /std:c++17 /O2 /MT /utf-8 /DUNICODE /D_UNICODE bt_manettes.cpp /Fe:bt_manettes.exe /link WindowsApp.lib setupapi.lib cfgmgr32.lib bthprops.lib hid.lib > construire.log 2>&1
echo ==== bt_manettes %ERRORLEVEL% ====
