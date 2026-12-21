@echo off
rem Construit importateur_dvd.exe (64 bits, autonome : aucune DLL hors de Windows).
rem libdvdcss 1.4.3 (GPL v2, sources de l'agent DVD : dossier voisin) est compilee dedans, sans modification de ses
rem sources (configuration MSVC : libdvdcss_msvc\config.h).
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set CSS=..\libdvdcss-1.4.3
cl /nologo /c /O2 /MT /TC /W0 /DHAVE_CONFIG_H /D_WIN32_WINNT=0x0601 /D_CRT_SECURE_NO_WARNINGS /Ilibdvdcss_msvc /I%CSS% /I%CSS%\src /Folibdvdcss_msvc\ %CSS%\src\libdvdcss.c %CSS%\src\device.c %CSS%\src\css.c %CSS%\src\ioctl.c %CSS%\src\error.c || exit /b 1
cl /nologo /EHsc /O2 /MT /utf-8 /std:c++17 /W3 /DUNICODE /D_UNICODE /DLIBDVDCSS_STATIC /I%CSS%\src importateur_dvd.cpp libdvdcss_msvc\libdvdcss.obj libdvdcss_msvc\device.obj libdvdcss_msvc\css.obj libdvdcss_msvc\ioctl.obj libdvdcss_msvc\error.obj /Fe:importateur_dvd.exe /link user32.lib advapi32.lib shell32.lib
