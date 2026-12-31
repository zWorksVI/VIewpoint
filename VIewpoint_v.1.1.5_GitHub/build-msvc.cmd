@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist obj mkdir obj
cl /nologo /c /O2 /MT /Foobj\ /Isrc\minhook src\minhook\*.c src\minhook\hde\hde64.c || exit /b 1
cl /nologo /std:c++17 /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /O2 /MT /EHsc /c /Foobj\ /Isdk\inc /Isrc src\*.cpp || exit /b 1
lib /nologo /machine:x64 /def:sdk\ViceHook.def /out:obj\ViceHook.lib || exit /b 1
link /Brepro /nologo /dll /incremental:no /opt:ref /opt:icf /out:obj\Viewpoint.asi obj\buffer.obj obj\hook.obj obj\hde64.obj obj\trampoline.obj obj\camera.obj obj\controls.obj obj\lang.obj obj\look.obj obj\menu.obj obj\settings.obj obj\skeleton.obj obj\updates.obj obj\Viewpoint.obj obj\ViceHook.lib kernel32.lib || exit /b 1
dumpbin /nologo /imports obj\Viewpoint.asi > obj\imports-msvc.txt || exit /b 1
