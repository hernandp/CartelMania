@echo off
setlocal
rem Run in an x64 Native Tools prompt after building Release x64.
pushd "%~dp0..\.." || exit /b 1
if not exist obj\effects mkdir obj\effects
if not defined FXOBJ set FXOBJ=obj\x64\Release
cl /nologo /EHsc /MT /DNDEBUG /DUNICODE /D_UNICODE /Iwtl\include /Isrc /Foobj\effects\ /Feobj\effects\check.exe tests\effects\check.cpp %FXOBJ%\*.obj user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib /link /subsystem:console
if not errorlevel 1 obj\effects\check.exe %*
set result=%errorlevel%
popd
exit /b %result%
