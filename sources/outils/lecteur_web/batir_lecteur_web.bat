@echo off
rem Construit lecteur_web.exe (64 bits) : moteur web de Windows (WebView2), chargeur lié statiquement (kit officiel Microsoft.Web.WebView2 1.0.4370.26, a prendre sur nuget.org et a deballer dans sdk\webview2_1.0.4370.26)
rem et video_dvd.exe (64 bits) : la vidéo du DVD dans la fenêtre des lecteurs de DVD-ROM (libvlc du VLC portable, chargé à la main)
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set SDK=sdk\webview2_1.0.4370.26\build\native
cl /nologo /EHsc /O2 /MT /utf-8 /std:c++17 /DUNICODE /D_UNICODE /I%SDK%\include lecteur_web.cpp /Fe:lecteur_web.exe /link /SUBSYSTEM:WINDOWS %SDK%\x64\WebView2LoaderStatic.lib user32.lib gdi32.lib ole32.lib oleaut32.lib advapi32.lib shell32.lib version.lib || exit /b 1
cl /nologo /EHsc /O2 /MT /utf-8 /std:c++17 /DUNICODE /D_UNICODE video_dvd.cpp /Fe:video_dvd.exe /link /SUBSYSTEM:CONSOLE user32.lib
