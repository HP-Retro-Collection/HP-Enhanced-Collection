@echo off
rem RACINE : dossier qui contient rpcs3_src (la source corrigee), qt6121 (Qt 6.12.1) et vulkan_sdk_min - A ADAPTER
set RACINE=C:\rpcs3_hpec
rem NOTRE RPCS3 (2026-12-04) : construction identique a celle de l'equipe RPCS3 (.github\workflows\rpcs3.yml :
rem msbuild rpcs3.sln Release x64 + buildfiles\msvc\ci_only.targets = optimisation globale, sans debogage).
rem Qt 6.12.1 officiel (%RACINE%\qt6121), Vulkan = en-tetes Khronos v1.4.341 + vulkan-1.lib fabriquee
rem (%RACINE%\vulkan_sdk_min). LLVM CONSTRUIT PAR NOUS (construire_llvm.bat, build\lib\Release-x64\llvm_build) :
rem le precompile de RPCS3 (fait avec VS 2026) est mis de cote dans build\lib_ext\Release-x64.precompile_vs2026_incompatible.
rem ATTENTION : fichier SANS ACCENTS (cmd lit mal un .bat en UTF-8, meme avec chcp 65001 : lignes coupees, 2026-12-04).
rem ATTENTION : "cd /d" : lance depuis C:, un "cd" seul ne change pas de disque.
rem L'etape finale du projet (windeployqt6 ... --no-quick) echoue (code 1) : notre Qt n'a pas le module Quick (inutile a
rem RPCS3), donc l'option --no-quick n'existe pas. rpcs3.exe est pourtant bien assemble : on refait la copie des
rem bibliotheques Qt nous-memes, memes options sans --no-quick (source de RPCS3 laissee intacte).
rem MODE (2026-12-04) : par defaut = ESSAIS, optimisation globale INCREMENTALE
rem (%RACINE%\hpec_ltcg_incremental.targets : seules les fonctions touchees sont reoptimisees) ;
rem "construire_rpcs3.bat livraison" = reglages officiels complets (ci_only.targets, /LTCG entier).
set CIBLES=%RACINE%\hpec_ltcg_incremental.targets
if /i "%~1"=="livraison" set CIBLES=%RACINE%\rpcs3_src\buildfiles\msvc\ci_only.targets
cd /d %RACINE%\rpcs3_src
set QTDIR=%RACINE%\qt6121
set VULKAN_SDK=%RACINE%\vulkan_sdk_min
set MSB="C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\amd64\MSBuild.exe"
%MSB% rpcs3.sln /p:Configuration=Release /p:Platform=x64 /p:PreferredToolArchitecture=x64 /p:UseMultiToolTask=true /m /v:minimal /nologo "/p:CustomAfterMicrosoftCommonTargets=%CIBLES%" > %RACINE%\rpcs3_construction.log 2>&1
echo code %ERRORLEVEL% (mode %CIBLES%) >> %RACINE%\rpcs3_construction.log
if not exist %RACINE%\rpcs3_src\bin\rpcs3.exe goto fin
%QTDIR%\bin\windeployqt6 --no-compiler-runtime --no-opengl-sw --no-patchqt --no-system-d3d-compiler --no-system-dxc-compiler --no-quick-import --plugindir "%RACINE%\rpcs3_src\bin\qt6\plugins" --translationdir "%RACINE%\rpcs3_src\bin\qt6\translations" --release "%RACINE%\rpcs3_src\bin\rpcs3.exe" >> %RACINE%\rpcs3_construction.log 2>&1
echo windeployqt %ERRORLEVEL% >> %RACINE%\rpcs3_construction.log
:fin