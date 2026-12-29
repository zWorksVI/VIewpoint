set -e
printf 'LIBRARY ViceHook.dll\nEXPORTS\n' > sdk/ViceHook.def
printf '%s\n' scriptRegister scriptUnregister scriptWait nativeInit nativePush64 nativeCall keyboardHandlerRegister keyboardHandlerUnregister drawRect drawText showNotification >> sdk/ViceHook.def
mkdir -p sdk/lib obj && x86_64-w64-mingw32-dlltool -d sdk/ViceHook.def -l sdk/lib/ViceHook.lib
for f in src/minhook/*.c src/minhook/hde/hde64.c; do x86_64-w64-mingw32-gcc -O2 -c $f -o obj/$(basename ${f%.c}).o -Isrc/minhook; done
x86_64-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -shared -static -isystem sdk/inc -Isrc src/*.cpp obj/*.o -o Viewpoint.asi sdk/lib/ViceHook.lib -s
