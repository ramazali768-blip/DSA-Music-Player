@echo off
g++ -std=c++11 -O2 -mwindows -static -static-libgcc -static-libstdc++ main.cpp -o MusicPlayer.exe -lwinmm -lcomdlg32 -lgdi32 -lshell32 -luser32
if %errorlevel%==0 (echo Build OK - run MusicPlayer.exe) else (echo Build FAILED)
pause
