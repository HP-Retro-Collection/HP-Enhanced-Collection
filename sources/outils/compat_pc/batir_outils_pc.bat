@echo off
rem Construit les outils de compatibilite des vieux jeux PC (32 bits, MSVC x86) : compat_pc.dll (injectee), lanceur_pc.exe
rem (lance le jeu et injecte la DLL), echantillonner.exe (diagnostic : ou tourne un programme).
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
cl /nologo /LD /O2 /utf-8 compat_pc.c advapi32.lib user32.lib /Fe:compat_pc.dll || exit /b 1
cl /nologo /O2 /utf-8 lanceur_pc.c /Fe:lanceur_pc.exe || exit /b 1
cl /nologo /O2 /utf-8 echantillonner.c psapi.lib /Fe:echantillonner.exe || exit /b 1
del *.obj *.exp *.lib 2>nul
