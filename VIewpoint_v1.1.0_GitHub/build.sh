#!/usr/bin/env bash
set -eo pipefail
export LC_ALL=C
printf 'LIBRARY ViceHook.dll\nEXPORTS\n' > sdk/ViceHook.def
printf '%s\n' scriptRegister scriptUnregister scriptWait nativeInit nativePush64 nativeCall keyboardHandlerRegister keyboardHandlerUnregister drawRect drawText showNotification >> sdk/ViceHook.def
mkdir -p sdk/lib obj && x86_64-w64-mingw32-dlltool -d sdk/ViceHook.def -l sdk/lib/ViceHook.lib
for f in src/minhook/*.c src/minhook/hde/hde64.c; do x86_64-w64-mingw32-gcc -O2 -c $f -o obj/$(basename ${f%.c}).o -Isrc/minhook; done
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -shared -static -isystem sdk/inc -Isrc src/*.cpp obj/*.o -o Viewpoint.asi sdk/lib/ViceHook.lib -s
od=x86_64-w64-mingw32-objdump
command -v "$od" >/dev/null || od=objdump
"$od" -p Viewpoint.asi > obj/imports.txt
awk '/DLL Name:/ {print tolower($3)}' obj/imports.txt | sort > obj/dlls
printf '%s\n' kernel32.dll msvcrt.dll vicehook.dll | diff -u - obj/dlls
awk '/DLL Name:/ {vh=tolower($3)=="vicehook.dll";next} vh && $1~/^[0-9a-fA-F]+$/ && $NF~/^[A-Za-z_][A-Za-z_0-9]*$/ && NF>=3 {print $NF}' obj/imports.txt | sort > obj/vh
tail -n +3 sdk/ViceHook.def | tr -d "\r" | sort | diff -u - obj/vh
