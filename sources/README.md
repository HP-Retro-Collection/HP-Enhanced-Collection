# Sources

## Documentation

- [Français](../docs/fr/sources.md)
- [English](../docs/en/sources.md)
- [Italiano](../docs/it/sorgenti.md)
- [Español](../docs/es/fuentes.md)
- [Deutsch](../docs/de/quellcode.md)
- [Português](../docs/pt/fontes.md)
- [Nederlands](../docs/nl/broncode.md)
- [Dansk](../docs/da/kildekode.md)
- [Svenska](../docs/sv/kallkod.md)
- [Polski](../docs/pl/zrodla.md)
- [Norsk](../docs/no/kildekode.md)
- [Русский](../docs/ru/ishodniki.md)

## Git

**GooseStation**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/ilyalissoboi/goosestation source
git -C source checkout a95d828a2c8abc5d6c496365737de2e5b1a4ff66
git -C source submodule update --init --recursive
git -C source apply ../goosestation-hpec.patch
```

**RPCS3**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/RPCS3/rpcs3 source
git -C source checkout 0ca5eb0efe50ec4e8aa07892ab86d57842246eb4
git -C source submodule update --init --recursive
git -C source apply ../rpcs3-hpec.patch
```

**Xenia**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/dsons/xenia-kinect2 source
git -C source checkout 2e7d070725f3e2074976fcc944d5b047de9fa98a
git -C source submodule update --init --recursive
git -C source apply ../xenia-hpec.patch
```

**Dolphin (libretro)**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/libretro/dolphin source
git -C source checkout e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed
git -C source submodule update --init --recursive
git -C source apply ../dolphin-libretro-hpec.patch
```

**Ruffle**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/ruffle-rs/ruffle source
git -C source checkout 11e5b0be473d2a4adad1c6202ccf03ecb8093679
git -C source submodule update --init --recursive
git -C source apply ../ruffle-hpec.patch
```

**FreeJ2ME-Plus**

```powershell
git -c core.autocrlf=false -c core.longpaths=true clone https://github.com/TASEmulators/freej2me-plus source
git -C source checkout 281d1a56bab9deafed88b233f34c45d2999b2406
git -C source submodule update --init --recursive
git -C source apply ../correctif.patch
```

**VLC 3.0.24**

```powershell
patch -p0 -i dvdnav.c.diff vlc-3.0.24/modules/access/dvdnav.c
```
