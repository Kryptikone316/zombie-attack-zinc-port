@echo off

set TMPDIR=.\obj
set SRC=.
set ZC=bootstrap\zc.exe
set CC=gcc
set CCOPT=-O2
set PLATFORM=default

md %TMPDIR%

echo Bootstrapping...
pushd bootstrap
call build.bat
popd

echo Compiling zinc
%ZC% -I %SRC%\lib -I %SRC%\lib\platform\%PLATFORM% -I %SRC%\src -o %TMPDIR%\zc.c %SRC%\src\main.zc
echo Compiling zc.c...
%CC% %CCOPT% -c -o %TMPDIR%\zc.o %TMPDIR%\zc.c
echo Compiling io.c...
%CC% %CCOPT% -c -D _WINDOWS -o %TMPDIR%\io.o %SRC%\lib\libc\io.c
echo Linking...
%CC% -s -o zc.exe %TMPDIR%\zc.o %TMPDIR%\io.o

