@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist obj mkdir obj
for %%f in (controls-test camera-test skeleton-test menu-test updates-test) do (
 cl /nologo /std:c++17 /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /MT /EHsc /Foobj\%%f.obj /Feobj\%%f.exe /Isdk\inc /Isrc tests\%%f.cpp
 if errorlevel 1 exit /b 1
 obj\%%f.exe || exit /b 1
)

