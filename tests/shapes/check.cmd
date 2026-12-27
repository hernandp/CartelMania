@echo off
setlocal
rem Run from a Visual Studio Native Tools prompt.
pushd "%~dp0..\.." || exit /b 1
if not exist obj\shapes mkdir obj\shapes
cl /nologo /EHsc /MD /O2 /DUNICODE /D_UNICODE /Iwtl\include /Isrc /Foobj\shapes\ /Feobj\shapes\check.exe tests\shapes\check.cpp src\ShapeTable.cxx src\Geometry.cxx gdiplus.lib user32.lib gdi32.lib
if errorlevel 1 goto failed
obj\shapes\check.exe %*
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
