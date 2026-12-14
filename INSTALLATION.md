# Installation and Setup Guide

## Project Name
DSA Music Player

## System Requirements
- Windows 10 or later.
- MinGW or Dev-C++ with G++ compiler (only required to compile the source code).
- C++11 support.
- Music files stored on your computer.

## Option 1: Run the Existing Application

The repository already contains `MusicPlayer.exe`, so you can run the application without compiling the source code.

1. Open the GitHub repository.
2. Download the project using the Code button.
3. Select Download ZIP.
4. Extract the downloaded ZIP file.
5. Open the extracted project folder.
6. Double-click `MusicPlayer.exe`.
7. Add music files or folders to the playlist.
8. Select a song and use the playback controls.

## Option 2: Compile from Source Code

To build the application from source:

1. Install MinGW or Dev-C++ with the G++ compiler.
2. Make sure the G++ compiler is available in the Windows PATH.
3. Download and extract the project repository.
4. Open the folder containing `main.cpp` and `build.bat`.
5. Double-click `build.bat`.
6. The script compiles the project using the C++11 standard.
7. If compilation is successful, the message "Build OK" appears.
8. Run the generated `MusicPlayer.exe`.

## Compiler and Linker Requirements

The project uses the following compiler options and Windows libraries:

- C++11
- winmm
- comdlg32
- gdi32
- shell32
- user32

These are specified in the provided `build.bat` script.

## Data Storage

The application automatically saves playlist information in a file named `playlist_data.txt` next to the executable.

Keep the original music files at their saved locations so that the playlist can access them.

## Troubleshooting

- If G++ is not recognized, check the MinGW installation and PATH settings.
- If the build fails, verify that the required Windows libraries are available.
- If the application does not start, check that you are using a compatible Windows system.
- If saved songs cannot be found, check whether the original music files have been moved or deleted.
