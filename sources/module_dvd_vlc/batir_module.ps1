# batir_module.ps1 — construit NOTRE module DVD de VLC 3.0.24 (libdvdnav_plugin.dll) pour la HP Enhanced Collection.
# Sources officielles (empreintes vérifiées, voir LISEZMOI.txt) : VLC 3.0.24, libdvdnav 6.1.1 et libdvdread 6.1.3 avec les
# correctifs que VLC leur applique (contrib/src/dvdnav, dvdread), libdvdcss 1.4.3 (celle de l'agent DVD). Notre correctif
# porte sur modules/access/dvdnav.c (surbrillance et sous-images dans les titres, suivi de la piste son) : voir
# correctifs\dvdnav.c.diff. Chaîne : llvm-mingw (variante msvcrt, comme le VLC officiel). Licence : GPL v2 ou ultérieure.
$ErrorActionPreference = "Continue"    # (PowerShell 5.1 : sinon le moindre message du compilateur sur stderr arrête tout ;
                                      #  chaque étape est jugée sur son code de retour)
$ici  = Split-Path -Parent $MyInvocation.MyCommand.Path
$src  = "$ici\sources"
$vlc  = "$src\vlc-3.0.24"
$nav  = "$src\libdvdnav-6.1.1"
$read = "$src\libdvdread-6.1.3"
$css  = "$src\libdvdcss-1.4.3"
$tc   = "$ici\outils\llvm-mingw-20261117-msvcrt-x86_64\bin"
$cc   = "$tc\x86_64-w64-mingw32-clang.exe"; $ar = "$tc\x86_64-w64-mingw32-llvm-ar.exe"
$obj  = "$ici\construction\obj"; $sortie = "$ici\sortie"
# VLC officiel (pour la bibliothèque d'import de libvlccore.dll) : en paramètre, sinon celui de l'installation d'essai
$vlcdll = if ($env:VLC_OFFICIEL) { $env:VLC_OFFICIEL } else { $(throw "indiquer le dossier de VLC 3.0.24 dans la variable VLC_OFFICIEL") }
New-Item -ItemType Directory -Force $obj, $sortie, "$ici\construction\inc\dvdread", "$ici\construction\inc\dvdnav" | Out-Null
function Ecrire([string]$f, [string]$t) { [IO.File]::WriteAllText($f, $t, (New-Object Text.UTF8Encoding $false)) }
function Compiler([string]$nom, [string[]]$fichiers, [string[]]$options) {
    $objs = @()
    foreach ($f in $fichiers) {
        $o = "$obj\$nom" + "_" + [IO.Path]::GetFileNameWithoutExtension($f) + ".o"
        & $cc -c -O2 -std=gnu11 -w @options $f -o $o
        if ($LASTEXITCODE) { throw "échec de compilation : $f" }
        $objs += $o
    }
    return $objs
}

# 1. en-têtes de version (version.h.in → version.h, comme configure)
Ecrire "$ici\construction\inc\dvdread\version.h" ((Get-Content "$read\src\dvdread\version.h.in" -Raw).Replace("@DVDREAD_VERSION_MAJOR@", "6").Replace("@DVDREAD_VERSION_MINOR@", "1").Replace("@DVDREAD_VERSION_MICRO@", "3"))
Ecrire "$ici\construction\inc\dvdnav\version.h" ((Get-Content "$nav\src\dvdnav\version.h.in" -Raw).Replace("@DVDNAV_MAJOR@", "6").Replace("@DVDNAV_MINOR@", "1").Replace("@DVDNAV_SUB@", "1"))

# 2. libdvdcss 1.4.3 (statique)
$o_css = @(Compiler "css" (@("libdvdcss", "device", "css", "ioctl", "error") | ForEach-Object { "$css\src\$_.c" }) @("-DHAVE_CONFIG_H", "-I$css", "-I$css\src"))
# 3. libdvdread 6.1.3 (statique, avec libdvdcss liée)
#    (mêmes sources que son Makefile.am)
$o_read = @(Compiler "read" (@("bitreader", "dvd_input", "dvd_reader", "dvd_udf", "ifo_print", "ifo_read", "logger", "nav_print", "nav_read") | ForEach-Object { "$read\src\$_.c" }) @("-DHAVE_CONFIG_H", "-I$ici\construction\config_dvd", "-I$ici\construction\inc", "-I$read", "-I$read\src", "-I$css\src"))
# 4. libdvdnav 6.1.1 (statique ; mêmes sources que son Makefile.am)
$o_nav = @(Compiler "nav" (@("dvdnav", "read_cache", "navigation", "highlight", "logger", "searching", "settings", "vm\decoder", "vm\vm", "vm\play", "vm\getset", "vm\vmget", "vm\vmcmd") | ForEach-Object { "$nav\src\$_.c" }) @("-DHAVE_CONFIG_H", "-I$ici\construction\config_dvd", "-I$ici\construction\inc", "-I$nav", "-I$nav\src", "-I$nav\src\vm", "-I$read\src"))
# 5. le module (notre dvdnav.c corrigé)
$o_nav += @(Compiler "nav" @("$ici\construction\hpec_dvdnav.c") @("-DHAVE_CONFIG_H", "-I$ici\construction\config_dvd", "-I$ici\construction\inc", "-I$nav", "-I$nav\src", "-I$nav\src\vm", "-I$read\src"))   # HP Enhanced Collection : champ « STC discontinuity » des cellules
$o_mod = @(Compiler "mod" @("$vlc\modules\access\dvdnav.c") @("-DHAVE_CONFIG_H", "-include", "$ici\construction\config_vlc\module_dvdnav.h", "-I$ici\construction\config_vlc", "-I$vlc\include", "-I$vlc\modules\access", "-I$ici\construction\inc", "-I$nav\src", "-I$read\src"))

# 6. bibliothèque d'import de libvlccore.dll (depuis le VLC officiel), puis édition de liens
Push-Location $obj; & "$tc\gendef.exe" "$vlcdll\libvlccore.dll" | Out-Null; Pop-Location
& "$tc\x86_64-w64-mingw32-dlltool.exe" -d "$obj\libvlccore.def" -l "$obj\libvlccore.dll.a" -D libvlccore.dll
if ($LASTEXITCODE) { throw "échec de la bibliothèque d'import" }
& $cc -shared -O2 -o "$sortie\libdvdnav_plugin.dll" @o_mod @o_nav @o_read @o_css "$obj\libvlccore.dll.a" -lws2_32 -ladvapi32 -lshell32 -luser32
if ($LASTEXITCODE) { throw "échec de l'édition de liens" }
Get-Item "$sortie\libdvdnav_plugin.dll" | Select-Object FullName, Length
