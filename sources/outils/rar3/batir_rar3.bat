@echo off
rem Construit rar3.exe (64 bits, MSVC 2022) a cote de ce fichier.
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
rem /O2 seul : mesure faite, /Oi /GS- donnait un exe 20 % plus lent sur la boucle LZ
cl /nologo /O2 /W3 /utf-8 /MT rar3.c /Fe:rar3.exe || exit /b 1
del /q rar3.obj 2>nul
echo rar3.exe construit.
