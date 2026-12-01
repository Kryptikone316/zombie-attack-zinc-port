@echo off
gcc -O2 -c -o zc.o zc.c
gcc -O2 -c -D _WINDOWS -o io.o io.c
gcc -s -o zc.exe zc.o io.o