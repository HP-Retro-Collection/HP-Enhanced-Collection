param([switch]$Configurer, [switch]$LTO, [int]$Fils = 2)
# NOTRE cœur Dolphin libretro (2026-12-03) : source libretro/dolphin (GPL v2+) dans .\source, construite avec
# le GCC MinGW de MSYS2 comme la chaîne officielle de libretro (MXE, -DLIBRETRO=ON -DENABLE_LTO=ON, tout en statique :
# le cœur ne dépend que des DLL de Windows). Dossier de construction : .\construction (ou .\construction_lto).
# Usage : construire.ps1 -Configurer [-LTO]   puis   construire.ps1 [-LTO]
$ErrorActionPreference = 'Continue'
$racine = $PSScriptRoot
$env:PATH = 'C:\msys64\mingw64\bin;' + $env:PATH
$bld = if ($LTO) { "$racine\construction_lto" } else { "$racine\construction" }
$n = (Get-ChildItem $racine -Filter 'compilation_*.log' | Measure-Object).Count + 1
$journal = "$racine\compilation_{0:D2}.log" -f $n
if ($Configurer) {
  & cmake -S "$racine\source" -B $bld -G Ninja -DCMAKE_BUILD_TYPE=Release -DLIBRETRO=ON `
    ("-DENABLE_LTO=" + $(if ($LTO) { 'ON' } else { 'OFF' })) -DUSE_SYSTEM_LIBS=OFF `
    -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ `
    "-DCMAKE_SHARED_LINKER_FLAGS=-static -static-libgcc -static-libstdc++" *> $journal
  "configuration : code $LASTEXITCODE, journal $journal"
} else {
  & cmake --build $bld -j $Fils *> $journal
  "compilation : code $LASTEXITCODE, journal $journal"
  Get-ChildItem $bld -Recurse -Filter 'dolphin_libretro.dll' | ForEach-Object { "{0} {1:N1} Mo {2}" -f $_.FullName, ($_.Length/1MB), $_.LastWriteTime }
}
