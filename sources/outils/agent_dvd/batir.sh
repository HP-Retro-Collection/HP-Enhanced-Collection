#!/bin/sh
# Construit agent_dvd.exe (Windows 7 64 bits, sans DLL externe), libdvdcss 1.4.3 compilée dedans
export PATH=/c/msys64/mingw64/bin:$PATH
cd "$(dirname "$0")"
L=../libdvdcss-1.4.3
gcc -O2 -Wall -D_WIN32_WINNT=0x0601 -DHAVE_CONFIG_H -I$L -I$L/src -o agent_dvd.exe agent_dvd.c     $L/src/libdvdcss.c $L/src/device.c $L/src/css.c $L/src/ioctl.c $L/src/error.c     -static -lws2_32 -s
