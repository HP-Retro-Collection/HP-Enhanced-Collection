@echo off
rem RACINE : dossier qui contient rpcs3_src (la source corrigee), qt6121 (Qt 6.12.1) et vulkan_sdk_min - A ADAPTER
set RACINE=C:\rpcs3_hpec
rem LLVM CONSTRUIT PAR NOUS (2026-12-04) pour NOTRE RPCS3 : le LLVM précompilé de l'équipe RPCS3 (llvmlibs_mt 22.1.8)
rem a été fait avec un Visual Studio plus récent (2026) que le nôtre (2022, MSVC 14.44) → 10 fonctions de la
rem bibliothèque standard introuvables à l'assemblage (__std_rotate, __std_unique_4…). Projet « llvm_build » de la
rem solution RPCS3 (sous-module 3rdparty\llvm\llvm @ca7933e), même réglages que RPCS3 ; installé dans
rem build\lib\Release-x64\llvm_build, prioritaire sur les bibliothèques précompilées.
cd /d %RACINE%\rpcs3_src
set "PATH=%PATH%;C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools"
set MSB="C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\amd64\MSBuild.exe"
%MSB% 3rdparty\llvm\llvm_build.vcxproj /p:Configuration=Release /p:Platform=x64 /p:SolutionDir=%RACINE%\rpcs3_src\ /v:minimal /nologo > %RACINE%\llvm_construction.log 2>&1
echo code %ERRORLEVEL% >> %RACINE%\llvm_construction.log
