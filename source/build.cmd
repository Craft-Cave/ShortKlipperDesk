@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>&1 || (echo Install MinGW-w64 x64 and add gcc to PATH. & exit /b 1)
windres ShortKlipperDesk.rc -O coff -o ShortKlipperDesk.res.o || exit /b 1
gcc -std=gnu11 -O2 -finput-charset=UTF-8 -ffreestanding -fno-stack-protector -mwindows -nostdlib -Wl,--entry,entry -Wl,--dynamicbase -Wl,--nxcompat app.c ShortKlipperDesk.res.o -o ShortKlipperDesk.exe -lshell32 -ladvapi32 -ldwmapi -luxtheme -lgdiplus -lwinhttp -lshlwapi -lcomctl32 -lgdi32 -luser32 -lkernel32 -lmsvcrt -lgcc
exit /b %errorlevel%
