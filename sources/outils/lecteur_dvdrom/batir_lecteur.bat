@echo off
rem Construit lecteur_interactual.exe (32 bits obligatoire : Shockwave n'existe qu'en 32 bits) ; la visionneuse des imprimables (C++/WinRT) est compilée à part en C++20
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
rc /nologo /fo lecteur_interactual.res banc_shockwave.rc
cl /nologo /c /EHsc /O2 /MT /utf-8 /std:c++20 /DUNICODE /D_UNICODE visionneuse_pdf.cpp || exit /b 1
cl /nologo /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE lecteur_interactual.cpp visionneuse_pdf.obj /Fe:lecteur_interactual.exe lecteur_interactual.res /link /LARGEADDRESSAWARE user32.lib gdi32.lib ole32.lib oleaut32.lib advapi32.lib shell32.lib version.lib uuid.lib urlmon.lib shlwapi.lib bcrypt.lib
